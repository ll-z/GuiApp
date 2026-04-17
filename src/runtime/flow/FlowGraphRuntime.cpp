#include "FlowGraphRuntime.h"

#include "editor/PortLayout.h"
#include "network/HttpClient.h"
#include "runtime/core/ExecutionContext.h"
#include "runtime/core/FlowNodeContext.h"
#include "runtime/core/NodeMetadata.h"
#include "runtime/factory/NodeFactory.h"

#include <algorithm>
#include <sstream>
#include <unordered_map>

static std::string get_param(const NodeModel& n, const std::string& k, const std::string& d = "") {
    const auto it = n.params.find(k);
    return it != n.params.end() ? it->second : d;
}

static bool input_connected(const GraphModel& m, const std::string& nid, int port) {
    for (const auto& l : m.links) {
        if (l.to == nid && l.to_port == port) {
            return true;
        }
    }
    return false;
}

static const NodeModel* find_node(const GraphModel& m, const std::string& id) {
    const auto it = std::find_if(m.nodes.begin(), m.nodes.end(), [&](const auto& x) { return x.id == id; });
    return it == m.nodes.end() ? nullptr : &*it;
}

static bool is_exec_flow_link(const GraphModel& m, const LinkModel& l) {
    const auto* from = find_node(m, l.from);
    const auto* to = find_node(m, l.to);
    if (!from || !to) {
        return false;
    }
    return outputPortKind(from->type, l.from_port) == PortKind::Flow
        && inputPortKind(to->type, l.to_port) == PortKind::Flow;
}

static std::unordered_map<std::string, std::unordered_set<std::string>> build_data_preds(const GraphModel& m) {
    std::unordered_map<std::string, std::unordered_set<std::string>> preds;
    for (const auto& n : m.nodes) {
        preds[n.id] = {};
    }
    for (const auto& l : m.links) {
        if (is_exec_flow_link(m, l)) {
            continue;
        }
        preds[l.to].insert(l.from);
    }
    return preds;
}

static bool node_has_exec_in_port(const NodeModel& n) {
    const int ic = NodeMetadataRegistry::portCounts(n.type).first;
    if (ic <= 0) {
        return false;
    }
    return inputPortKind(n.type, 0) == PortKind::Flow;
}

static bool input_must_wait_wire(const NodeModel& n, int port) {
    return get_param(n, inputMustWaitWireParamKey(port), "1") != "0";
}

static std::unordered_map<int, DataValue> gather_inputs(
    const GraphModel& m,
    const NodeModel& node,
    const std::unordered_map<std::string, std::unordered_map<int, DataValue>>& wire_values
) {
    const int ic = NodeMetadataRegistry::portCounts(node.type).first;
    std::unordered_map<int, DataValue> in;
    for (int i = 0; i < ic; ++i) {
        if (input_connected(m, node.id, i)) {
            if (!input_must_wait_wire(node, i)) {
                in[i] = DataValue::from_wire_string(get_param(node, defaultInputParamKey(i), defaultInputValueFor(node.type, i)));
                continue;
            }
            const auto itn = wire_values.find(node.id);
            if (itn != wire_values.end()) {
                const auto itp = itn->second.find(i);
                if (itp != itn->second.end()) {
                    in[i] = itp->second;
                }
            }
        } else {
            in[i] = DataValue::from_wire_string(get_param(node, defaultInputParamKey(i), defaultInputValueFor(node.type, i)));
        }
    }
    return in;
}

static bool all_preds_done(
    const std::unordered_set<std::string>& pred,
    const std::unordered_map<std::string, bool>& done
) {
    for (const auto& p : pred) {
        const auto it = done.find(p);
        if (it == done.end() || !it->second) {
            return false;
        }
    }
    return true;
}

static bool wired_inputs_ready(
    const GraphModel& m,
    const NodeModel& node,
    const std::unordered_map<std::string, std::unordered_map<int, DataValue>>& wire_values
) {
    const int ic = NodeMetadataRegistry::portCounts(node.type).first;
    for (int i = 0; i < ic; ++i) {
        if (inputPortKind(node.type, i) == PortKind::Flow) {
            continue;
        }
        if (!input_connected(m, node.id, i)) {
            continue;
        }
        if (!input_must_wait_wire(node, i)) {
            continue;
        }
        const auto itn = wire_values.find(node.id);
        if (itn == wire_values.end() || !itn->second.count(i)) {
            return false;
        }
    }
    return true;
}

static std::unordered_map<int, DataValue> run_node(
    const NodeModel& node,
    const std::unordered_map<int, DataValue>& in,
    ExecutionContext& ectx,
    HttpClient* http,
    std::ostream& log
) {
    std::unordered_map<int, DataValue> out;

    if (node.disabled) {
        const int oc = NodeMetadataRegistry::portCounts(node.type).second;
        for (int o = 0; o < oc; ++o) {
            if (outputPortKind(node.type, o) == PortKind::Flow) {
                out[o] = DataValue::from_wire_string("ok");
            } else {
                out[o] = DataValue{};
            }
        }
        log << "[flow] node " << node.id << " (" << node.type << ") disabled -> skipped\n";
        return out;
    }

    if (node.type == "SubGraph") {
        if (!node.subgraph || node.subgraph->nodes.empty()) {
            log << "[SubGraph] " << node.id << " empty inner graph\n";
            out[0] = DataValue::from_wire_string("ok");
            out[1] = DataValue{};
            return out;
        }
        ectx.push_scope();
        try {
            const auto it0 = in.find(1);
            if (it0 != in.end()) {
                ectx.set_local("__sub_in0", it0->second);
            }
            const auto it1 = in.find(2);
            if (it1 != in.end()) {
                ectx.set_local("__sub_in1", it1->second);
            }
            flow_graph_run(*node.subgraph, ectx, http, log);
        } catch (...) {
            log << "[SubGraph] " << node.id << " inner execution error\n";
        }
        const DataValue inner_out = ectx.get("__sub_out0");
        ectx.pop_scope();
        out[0] = DataValue::from_wire_string("ok");
        out[1] = inner_out;
        return out;
    }

    std::unordered_map<int, std::string> in_str;
    for (const auto& [k, v] : in) {
        in_str[k] = v.to_wire_string();
    }

    auto impl = NodeFactory::create(node.type);
    if (!impl) {
        log << "[stub] unknown type " << node.type << " node " << node.id << "\n";
        out[0] = DataValue::from_wire_string("ok");
        return out;
    }
    impl->instance_id = node.id;
    impl->attributes = node.params;
    FlowNodeContext ctx;
    ctx.attrs = &impl->attributes;
    ctx.inputs = &in_str;
    std::unordered_map<int, std::string> out_str;
    ctx.outputs = &out_str;
    ctx.http = http;
    ctx.log = &log;
    ctx.exec = &ectx;
    impl->executeFlow(ctx);
    for (const auto& [k, s] : out_str) {
        out[k] = DataValue::from_wire_string(s);
    }
    return out;
}

bool FlowGraphStepper::init(const GraphModel& model) {
    if (model.nodes.empty()) {
        return false;
    }
    model_ = &model;
    data_preds_ = build_data_preds(model);
    done_.clear();
    for (const auto& n : model.nodes) {
        done_[n.id] = false;
    }
    exec_latched_.clear();
    for (const auto& n : model.nodes) {
        if (!node_has_exec_in_port(n) || !input_connected(model, n.id, 0)) {
            exec_latched_[n.id] = true;
        } else {
            exec_latched_[n.id] = false;
        }
    }
    wire_to_port_.clear();

    while (!q_.empty()) {
        q_.pop();
    }

    auto try_enqueue = [&](const std::string& nid, std::queue<std::string>& Q) {
        if (done_[nid]) {
            return;
        }
        const auto* node = find_node(model, nid);
        if (!node) {
            return;
        }
        if (!exec_latched_[nid]) {
            return;
        }
        if (!all_preds_done(data_preds_.at(nid), done_)) {
            return;
        }
        if (!wired_inputs_ready(model, *node, wire_to_port_)) {
            return;
        }
        Q.push(nid);
    };

    for (const auto& n : model.nodes) {
        try_enqueue(n.id, q_);
    }
    if (q_.empty() && !model.nodes.empty()) {
        try_enqueue(model.nodes[0].id, q_);
    }

    return true;
}

bool FlowGraphStepper::is_done(const std::string& id) const {
    const auto it = done_.find(id);
    return it != done_.end() && it->second;
}

bool FlowGraphStepper::step(ExecutionContext& ectx, HttpClient* http, std::ostream& log) {
    const GraphModel& model = *model_;

    auto try_enqueue = [&](const std::string& nid, std::queue<std::string>& Q) {
        if (done_[nid]) {
            return;
        }
        const auto* node = find_node(model, nid);
        if (!node) {
            return;
        }
        if (!exec_latched_[nid]) {
            return;
        }
        if (!all_preds_done(data_preds_.at(nid), done_)) {
            return;
        }
        if (!wired_inputs_ready(model, *node, wire_to_port_)) {
            return;
        }
        Q.push(nid);
    };

    while (!q_.empty()) {
        const std::string nid = q_.front();
        q_.pop();
        if (done_[nid]) {
            continue;
        }

        const auto* node = find_node(model, nid);
        if (!node) {
            continue;
        }
        if (!exec_latched_[nid]) {
            continue;
        }
        if (!all_preds_done(data_preds_.at(nid), done_)) {
            continue;
        }
        if (!wired_inputs_ready(model, *node, wire_to_port_)) {
            continue;
        }

        const int ic = NodeMetadataRegistry::portCounts(node->type).first;
        bool all_preset = true;
        for (int i = 0; i < ic; ++i) {
            if (inputPortKind(node->type, i) == PortKind::Flow) {
                continue;
            }
            if (!input_connected(model, nid, i)) {
                continue;
            }
            if (!input_must_wait_wire(*node, i)) {
                continue;
            }
            all_preset = false;
            break;
        }

        const auto inputs = gather_inputs(model, *node, wire_to_port_);

        if (all_preset) {
            log << "[flow] node " << nid << " (" << node->type << ") all inputs preset -> run now\n";
        } else {
            log << "[flow] node " << nid << " (" << node->type << ") all upstream data ready -> run\n";
        }

        const auto outs = run_node(*node, inputs, ectx, http, log);
        done_[nid] = true;

        for (const auto& l : model.links) {
            if (l.from != nid) {
                continue;
            }
            const auto ito = outs.find(l.from_port);
            if (ito != outs.end()) {
                wire_to_port_[l.to][l.to_port] = ito->second;
            } else if (is_exec_flow_link(model, l)) {
                wire_to_port_[l.to][l.to_port] = DataValue::from_wire_string("ok");
            } else {
                continue;
            }
            if (is_exec_flow_link(model, l)) {
                exec_latched_[l.to] = true;
            }
        }

        for (const auto& n : model.nodes) {
            try_enqueue(n.id, q_);
        }
        return true;
    }
    return false;
}

void flow_graph_run(const GraphModel& model, ExecutionContext& ectx, HttpClient* http, std::ostream& log) {
    if (model.nodes.empty()) {
        log << "(empty graph)\n";
        return;
    }

    FlowGraphStepper stepper;
    if (!stepper.init(model)) {
        return;
    }
    while (stepper.step(ectx, http, log)) {
    }

    for (const auto& n : model.nodes) {
        if (!stepper.is_done(n.id)) {
            log << "[warn] node not executed: " << n.id << "\n";
        }
    }
}
