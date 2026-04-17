#include "IgleAddChainCompiler.h"

#include "IgleBytecodeEmit.h"
#include "IgleStackVm.h"
#include "editor/PortLayout.h"

#include <ostream>
#include <map>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <unordered_set>

namespace {

const NodeModel* find_node(const GraphModel& m, const std::string& id) {
    const auto it = std::find_if(m.nodes.begin(), m.nodes.end(), [&](const auto& x) { return x.id == id; });
    return it == m.nodes.end() ? nullptr : &*it;
}

std::string get_param(const NodeModel& n, const std::string& k, const std::string& d = "") {
    const auto it = n.params.find(k);
    return it != n.params.end() ? it->second : d;
}

bool find_incoming_data(const GraphModel& m, const std::string& to_id, int to_port, std::string& out_from, int& out_from_port) {
    for (const auto& l : m.links) {
        if (l.to == to_id && l.to_port == to_port) {
            out_from = l.from;
            out_from_port = l.from_port;
            return true;
        }
    }
    return false;
}

double parse_double_default(const NodeModel& n, int port_idx) {
    const std::string s = get_param(n, defaultInputParamKey(port_idx), defaultInputValueFor(n.type, port_idx));
    char* end = nullptr;
    const double v = std::strtod(s.c_str(), &end);
    if (end == s.c_str()) {
        return 0.0;
    }
    return v;
}

std::uint16_t push_pool_double(std::vector<DataValue>& pool, double v) {
    if (pool.size() >= 65536) {
        return 0;
    }
    DataValue d;
    d.storage = v;
    const auto idx = static_cast<std::uint16_t>(pool.size());
    pool.push_back(std::move(d));
    return idx;
}

double data_value_to_number(const DataValue& v) {
    if (v.is_null()) {
        return 0.0;
    }
    if (const auto* d = std::get_if<double>(&v.storage)) {
        return *d;
    }
    if (const auto* i = std::get_if<std::int64_t>(&v.storage)) {
        return static_cast<double>(*i);
    }
    if (const auto* b = std::get_if<bool>(&v.storage)) {
        return *b ? 1.0 : 0.0;
    }
    return 0.0;
}

bool emit_add_subtree(
    const GraphModel& model,
    const std::string& nid,
    std::unordered_set<std::string>& visiting,
    IgleBytecodeEmit& em,
    std::vector<DataValue>& pool,
    std::string& error
) {
    if (!visiting.insert(nid).second) {
        error = "cycle in Add data flow";
        return false;
    }

    const NodeModel* node = find_node(model, nid);
    if (!node || node->type != "Add") {
        error = "internal: not Add";
        visiting.erase(nid);
        return false;
    }

    for (int port : {1, 2}) {
        std::string from_id;
        int from_port = 0;
        if (!find_incoming_data(model, nid, port, from_id, from_port)) {
            const std::uint16_t idx = push_pool_double(pool, parse_double_default(*node, port));
            em.push_const(idx);
            continue;
        }
        const NodeModel* src = find_node(model, from_id);
        if (!src || src->type != "Add" || from_port != 1) {
            error = "Add chain compiler: input " + std::to_string(port) + " must be unwired or from Add sum (out 1)";
            visiting.erase(nid);
            return false;
        }
        if (!emit_add_subtree(model, from_id, visiting, em, pool, error)) {
            visiting.erase(nid);
            return false;
        }
    }
    em.add_num();
    visiting.erase(nid);
    return true;
}

void collect_tree_nodes(const GraphModel& m, const std::string& id, std::unordered_set<std::string>& acc) {
    if (!acc.insert(id).second) {
        return;
    }
    for (int port : {1, 2}) {
        std::string from_id;
        int from_port = 0;
        if (!find_incoming_data(m, id, port, from_id, from_port)) {
            continue;
        }
        const NodeModel* src = find_node(m, from_id);
        if (src && src->type == "Add" && from_port == 1) {
            collect_tree_nodes(m, from_id, acc);
        }
    }
}

} // namespace

bool igle_try_compile_add_expression_tree(const GraphModel& model, IgleCompiledChunk& out, std::string& error) {
    out.code.clear();
    out.const_pool.clear();

    for (const auto& n : model.nodes) {
        if (n.type != "Add") {
            error = "graph contains non-Add node";
            return false;
        }
    }

    if (model.nodes.empty()) {
        error = "empty graph";
        return false;
    }

    for (const auto& l : model.links) {
        const NodeModel* from = find_node(model, l.from);
        const NodeModel* to = find_node(model, l.to);
        if (!from || !to) {
            error = "invalid link endpoint";
            return false;
        }
        const PortKind ok = outputPortKind(from->type, l.from_port);
        const PortKind ik = inputPortKind(to->type, l.to_port);
        if (ok == PortKind::Flow || ik == PortKind::Flow) {
            error = "pure Add compile: remove flow/exec links";
            return false;
        }
        if (ok != PortKind::Number || ik != PortKind::Number) {
            error = "only number data links between Adds";
            return false;
        }
    }

    std::vector<std::string> sinks;
    for (const auto& n : model.nodes) {
        bool is_sink = true;
        for (const auto& l : model.links) {
            if (l.from != n.id || l.from_port != 1) {
                continue;
            }
            const NodeModel* to = find_node(model, l.to);
            if (to && to->type == "Add" && (l.to_port == 1 || l.to_port == 2)) {
                is_sink = false;
                break;
            }
        }
        if (is_sink) {
            sinks.push_back(n.id);
        }
    }

    if (sinks.size() != 1) {
        error = "need exactly one Add sink (sum not used by another Add)";
        return false;
    }

    const std::string& sink_id = sinks[0];
    std::unordered_set<std::string> tree_nodes;
    collect_tree_nodes(model, sink_id, tree_nodes);

    if (tree_nodes.size() != model.nodes.size()) {
        error = "Add nodes must form one tree (disconnected or extra nodes)";
        return false;
    }

    for (const auto& n : model.nodes) {
        int out_count = 0;
        for (const auto& l : model.links) {
            if (l.from == n.id && l.from_port == 1) {
                const NodeModel* to = find_node(model, l.to);
                if (to && to->type == "Add") {
                    ++out_count;
                }
            }
        }
        if (out_count > 1) {
            error = "shared subexpression not supported (out degree > 1)";
            return false;
        }
    }

    IgleBytecodeEmit em;
    std::unordered_set<std::string> visiting;
    if (!emit_add_subtree(model, sink_id, visiting, em, out.const_pool, error)) {
        return false;
    }
    em.halt();
    out.code = em.take();
    return true;
}

bool igle_run_compiled_add(const IgleCompiledChunk& chunk, ExecutionContext& ectx, std::ostream& log, double& out_result) {
    IgleStackVm vm;
    vm.set_code(chunk.code);
    vm.set_constants(chunk.const_pool);
    vm.set_natives({});
    vm.reset_frames(0);
    if (!vm.run(ectx, log, nullptr)) {
        return false;
    }
    if (vm.operand_stack().size() != 1) {
        log << "[IgleAdd] expected one value on stack, got " << vm.operand_stack().size() << "\n";
        return false;
    }
    out_result = data_value_to_number(vm.pop());
    return true;
}

void igle_add_chain_compiler_self_test(std::ostream& log) {
    {
        GraphModel g;
        g.nodes.push_back(NodeModel{
            "1",
            "Add",
            0.0f,
            0.0f,
            false,
            false,
            std::map<std::string, std::string>{{"in_default_1", "2"}, {"in_default_2", "3"}},
        });
        IgleCompiledChunk ch;
        std::string err;
        if (!igle_try_compile_add_expression_tree(g, ch, err)) {
            log << "[IgleAdd] compile fail (single): " << err << "\n";
            return;
        }
        double r = 0.0;
        ExecutionContext ectx;
        if (!igle_run_compiled_add(ch, ectx, log, r)) {
            log << "[IgleAdd] run fail (single)\n";
            return;
        }
        log << "[IgleAdd] self_test 2+3 -> " << r << "\n";
    }
    {
        GraphModel g;
        g.nodes.push_back(NodeModel{
            "1",
            "Add",
            0.0f,
            0.0f,
            false,
            false,
            std::map<std::string, std::string>{{"in_default_1", "2"}, {"in_default_2", "3"}},
        });
        g.nodes.push_back(NodeModel{
            "2", "Add", 0.0f, 0.0f, false, false, std::map<std::string, std::string>{{"in_default_2", "10"}}});
        g.links.push_back(LinkModel{"1", "2", 1, 1});
        IgleCompiledChunk ch;
        std::string err;
        if (!igle_try_compile_add_expression_tree(g, ch, err)) {
            log << "[IgleAdd] compile fail (chain): " << err << "\n";
            return;
        }
        double r = 0.0;
        ExecutionContext ectx;
        if (!igle_run_compiled_add(ch, ectx, log, r)) {
            log << "[IgleAdd] run fail (chain)\n";
            return;
        }
        log << "[IgleAdd] self_test (2+3)+10 -> " << r << "\n";
    }
}
