#include "GraphController.h"
#include "PortLayout.h"
#include "runtime/core/NodeMetadata.h"
#include <cmath>
#include <algorithm>
#include <map>
#include <utility>

namespace {

bool id_exists_in_graph(const GraphModel& g, const std::string& id) {
    for (const auto& n : g.nodes) {
        if (n.id == id) {
            return true;
        }
        if (n.subgraph && id_exists_in_graph(*n.subgraph, id)) {
            return true;
        }
    }
    return false;
}

} // namespace

GraphController::GraphController() {
    graph_stack_.push_back(&model);
}

GraphModel& GraphController::editingGraph() {
    return *graph_stack_.back();
}

const GraphModel& GraphController::editingGraph() const {
    return *graph_stack_.back();
}

void GraphController::resetEditStack() {
    graph_stack_.clear();
    subgraph_path_ids_.clear();
    graph_stack_.push_back(&model);
}

NodeModel* GraphController::findNodeInEditing(const std::string& id) {
    for (auto& n : editingGraph().nodes) {
        if (n.id == id) {
            return &n;
        }
    }
    return nullptr;
}

const NodeModel* GraphController::findNodeInEditing(const std::string& id) const {
    for (const auto& n : editingGraph().nodes) {
        if (n.id == id) {
            return &n;
        }
    }
    return nullptr;
}

bool GraphController::selectedIsSubGraphNode() const {
    const NodeModel* n = findNodeInEditing(selected);
    return n && n->type == "SubGraph";
}

bool GraphController::isAtRoot() const {
    return graph_stack_.size() <= 1;
}

std::string GraphController::breadcrumbText() const {
    std::string s = "根图";
    for (const auto& id : subgraph_path_ids_) {
        s += " > SubGraph [" + id + "]";
    }
    return s;
}

void GraphController::navigateToBreadcrumbIndex(int index) {
    if (index < 0) {
        return;
    }
    const size_t target_size = static_cast<size_t>(index) + 1;
    while (graph_stack_.size() > target_size && graph_stack_.size() > 1) {
        if (!leaveSubGraph()) {
            break;
        }
    }
    selected.clear();
}

bool GraphController::enterSubGraphFromSelection() {
    if (selected.empty()) {
        return false;
    }
    NodeModel* n = findNodeInEditing(selected);
    if (!n || n->type != "SubGraph") {
        return false;
    }
    if (!n->subgraph) {
        n->subgraph = std::make_shared<GraphModel>();
    }
    GraphModel& inner = *n->subgraph;
    const std::string p = selected + "_sg_";

    auto find_getvar_id = [&](const std::string& var) -> std::string {
        for (const auto& nn : inner.nodes) {
            if (nn.type != "GetVariable") {
                continue;
            }
            const auto it = nn.params.find("var");
            if (it != nn.params.end() && it->second == var) {
                return nn.id;
            }
        }
        return {};
    };

    auto find_setvar_id = [&](const std::string& var) -> std::string {
        for (const auto& nn : inner.nodes) {
            if (nn.type != "SetVariable") {
                continue;
            }
            const auto it = nn.params.find("var");
            if (it != nn.params.end() && it->second == var) {
                return nn.id;
            }
        }
        return {};
    };

    auto link_exists = [&](const std::string& from, const std::string& to, int from_port, int to_port) -> bool {
        for (const auto& l : inner.links) {
            if (l.from == from && l.to == to && l.from_port == from_port && l.to_port == to_port) {
                return true;
            }
        }
        return false;
    };

    std::string gv0_id = find_getvar_id("__sub_in0");
    if (gv0_id.empty()) {
        gv0_id = p + "gv0";
        inner.nodes.push_back(NodeModel{gv0_id, "GetVariable", 80.0f, 100.0f, false, false,
                                          std::map<std::string, std::string>{{"var", "__sub_in0"}}});
    }

    std::string gv1_id = find_getvar_id("__sub_in1");
    if (gv1_id.empty()) {
        gv1_id = p + "gv1";
        inner.nodes.push_back(NodeModel{gv1_id, "GetVariable", 80.0f, 220.0f, false, false,
                                          std::map<std::string, std::string>{{"var", "__sub_in1"}}});
    }

    std::string pr_id;
    for (const auto& nn : inner.nodes) {
        if (nn.type == "Print") {
            pr_id = nn.id;
            break;
        }
    }
    if (pr_id.empty()) {
        pr_id = p + "pr";
        inner.nodes.push_back(NodeModel{pr_id, "Print", 280.0f, 160.0f, false, false,
                                          std::map<std::string, std::string>{{"message", "(SubGraph flow)"}}});
    }

    std::string sv_id = find_setvar_id("__sub_out0");
    if (sv_id.empty()) {
        sv_id = p + "sv0";
        inner.nodes.push_back(NodeModel{sv_id, "SetVariable", 480.0f, 160.0f, false, false,
                                          std::map<std::string, std::string>{{"var", "__sub_out0"}}});
    }

    // 默认：out0 = in0，且通过 Print 生成流程以驱动 SetVariable 执行。
    (void)gv1_id;  // 当前默认模板不自动使用 in1。
    if (!link_exists(gv0_id, sv_id, 0, 1)) {
        inner.links.push_back({gv0_id, sv_id, 0, 1});
    }
    if (!link_exists(pr_id, sv_id, 0, 0)) {
        inner.links.push_back({pr_id, sv_id, 0, 0});
    }
    graph_stack_.push_back(n->subgraph.get());
    subgraph_path_ids_.push_back(selected);
    selected.clear();
    return true;
}

bool GraphController::leaveSubGraph() {
    if (graph_stack_.size() <= 1) {
        return false;
    }
    graph_stack_.pop_back();
    if (!subgraph_path_ids_.empty()) {
        subgraph_path_ids_.pop_back();
    }
    selected.clear();
    return true;
}

void GraphController::moveNode(const std::string& id, float x, float y) {
    for (auto& n : editingGraph().nodes) {
        if (n.id == id) {
            if (n.pinned) {
                return;
            }
            n.x = std::max(0.0f, x);
            n.y = std::max(60.0f, y);
            break;
        }
    }
}

void GraphController::selectNode(const std::string& id) {
    selected = id;
}

std::string GraphController::generateNodeId() {
    while (true) {
        const std::string candidate = std::to_string(next_id_++);
        if (!id_exists_in_graph(model, candidate)) {
            return candidate;
        }
    }
}

std::string GraphController::addNode(const std::string& type) {
    const std::string id = generateNodeId();
    GraphModel& g = editingGraph();
    const float x = 80.0f + static_cast<float>(g.nodes.size() % 6) * 160.0f;
    const float y = 120.0f + static_cast<float>(g.nodes.size() / 6) * 120.0f;

    NodeModel node{id, type, x, y, false, false, {}};
    if (type == "Print") {
        node.params["message"] = "New Print Node";
    } else if (type == "Delay") {
        node.params["ms"] = "1000";
    } else if (type == "Http") {
        node.params["host"] = "api.github.com";
        node.params["path"] = "/repos/slint-ui/slint";
    } else if (type == "Branch") {
        node.params["mode"] = "if";
    } else if (type == "Loop") {
        node.params["max_iter"] = "100";
    } else if (type == "SubGraph") {
        node.subgraph = std::make_shared<GraphModel>();
        GraphModel& inner = *node.subgraph;
        const std::string p = id + "_sg_";
        const std::string gv0_id = p + "gv0";
        const std::string gv1_id = p + "gv1";
        const std::string pr_id = p + "pr";
        const std::string sv_id = p + "sv0";

        inner.nodes.push_back(NodeModel{gv0_id, "GetVariable", 80.0f, 100.0f, false, false,
                                          std::map<std::string, std::string>{{"var", "__sub_in0"}}});
        inner.nodes.push_back(NodeModel{gv1_id, "GetVariable", 80.0f, 220.0f, false, false,
                                          std::map<std::string, std::string>{{"var", "__sub_in1"}}});
        inner.nodes.push_back(NodeModel{pr_id, "Print", 280.0f, 160.0f, false, false,
                                          std::map<std::string, std::string>{{"message", "(SubGraph flow)"}}});
        inner.nodes.push_back(NodeModel{sv_id, "SetVariable", 480.0f, 160.0f, false, false,
                                          std::map<std::string, std::string>{{"var", "__sub_out0"}}});

        // 默认：out0 = in0
        inner.links.push_back({gv0_id, sv_id, 0, 1});
        // 通过 Print 生成流程以驱动 SetVariable
        inner.links.push_back({pr_id, sv_id, 0, 0});
    } else if (type == "GetVariable") {
        node.params["var"] = "my_var";
    } else if (type == "SetVariable") {
        node.params["var"] = "result";
    }

    const auto ic = NodeMetadataRegistry::portCounts(type).first;
    for (int i = 0; i < ic; ++i) {
        node.params[defaultInputParamKey(i)] = defaultInputValueFor(type, i);
    }

    g.nodes.push_back(std::move(node));
    selected = id;
    return id;
}

bool GraphController::deleteSelectedNode() {
    if (selected.empty()) {
        return false;
    }
    return deleteNodeById(selected);
}

bool GraphController::deleteNodeById(const std::string& id) {
    if (id.empty()) {
        return false;
    }

    GraphModel& g = editingGraph();
    const auto old_size = g.nodes.size();
    g.nodes.erase(std::remove_if(g.nodes.begin(), g.nodes.end(), [&](const auto& n) {
        return n.id == id;
    }), g.nodes.end());

    if (g.nodes.size() == old_size) {
        return false;
    }

    g.links.erase(std::remove_if(g.links.begin(), g.links.end(), [&](const auto& l) {
        return l.from == id || l.to == id;
    }), g.links.end());

    if (pending_link_from == id) {
        pending_link_from.clear();
    }
    if (selected == id) {
        selected.clear();
    }
    return true;
}

void GraphController::togglePinNode(const std::string& id) {
    if (NodeModel* n = findNodeInEditing(id)) {
        n->pinned = !n->pinned;
    }
}

void GraphController::toggleDisableNode(const std::string& id) {
    if (NodeModel* n = findNodeInEditing(id)) {
        n->disabled = !n->disabled;
    }
}

bool GraphController::startLinkFromSelected() {
    if (selected.empty()) {
        return false;
    }
    pending_link_from = selected;
    return true;
}

bool GraphController::completeLinkToSelected() {
    if (pending_link_from.empty() || selected.empty() || pending_link_from == selected) {
        return false;
    }

    GraphModel& g = editingGraph();
    const auto exists = std::any_of(g.links.begin(), g.links.end(), [&](const auto& l) {
        return l.from == pending_link_from && l.to == selected;
    });
    if (!exists) {
        g.links.push_back({pending_link_from, selected});
    }
    pending_link_from.clear();
    return true;
}

bool GraphController::connectNodes(const std::string& from, const std::string& to, int from_port, int to_port) {
    if (from.empty() || to.empty() || from == to) {
        return false;
    }
    GraphModel& g = editingGraph();
    const auto it_from = std::find_if(g.nodes.begin(), g.nodes.end(), [&](const auto& n) { return n.id == from; });
    const auto it_to = std::find_if(g.nodes.begin(), g.nodes.end(), [&](const auto& n) { return n.id == to; });
    if (it_from == g.nodes.end() || it_to == g.nodes.end()) {
        return false;
    }

    const auto [out_n, in_n] =
        std::make_pair(NodeMetadataRegistry::portCounts(it_from->type).second, NodeMetadataRegistry::portCounts(it_to->type).first);
    if (from_port < 0 || from_port >= out_n || to_port < 0 || to_port >= in_n) {
        return false;
    }

    const auto exists = std::any_of(g.links.begin(), g.links.end(), [&](const auto& l) {
        return l.to == to && l.to_port == to_port;
    });
    if (exists) {
        return false;
    }

    const PortKind out_k = outputPortKind(it_from->type, from_port);
    const PortKind in_k = inputPortKind(it_to->type, to_port);
    if (!portKindsMatch(out_k, in_k)) {
        return false;
    }

    g.links.push_back({from, to, from_port, to_port});
    return true;
}

void GraphController::setInputDefault(const std::string& node_id, int port_idx, const std::string& value) {
    for (auto& n : editingGraph().nodes) {
        if (n.id != node_id) {
            continue;
        }
        n.params[defaultInputParamKey(port_idx)] = value;
        break;
    }
}

void GraphController::setInputPortSettings(
    const std::string& node_id,
    int port_idx,
    const std::string& preset,
    const std::string& description,
    bool must_wait_wire,
    bool skip_preset_update
) {
    for (auto& n : editingGraph().nodes) {
        if (n.id != node_id) {
            continue;
        }
        if (!skip_preset_update) {
            n.params[defaultInputParamKey(port_idx)] = preset;
        }
        n.params[inputDescriptionParamKey(port_idx)] = description;
        n.params[inputMustWaitWireParamKey(port_idx)] = must_wait_wire ? "1" : "0";
        break;
    }
}

bool GraphController::hasSelectedNode() const {
    return !selected.empty();
}
