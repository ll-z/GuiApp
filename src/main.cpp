#include <slint.h>
#include "main.h"
#include "editor/GraphController.h"
#include "editor/LinkDrag.h"
#include "editor/PortLayout.h"
#include "utils/JsonHelper.h"
#include "runtime/core/NodeMetadata.h"
#include "runtime/flow/FlowExecutor.h"
#ifndef NDEBUG
#include "runtime/vm/IgleAddChainCompiler.h"
#include "runtime/vm/IgleVmSelfTest.h"
#endif
#include "network/HttpClient.h"
#include <asio.hpp>
#include <algorithm>
#include <functional>
#include <sstream>
#include <string>
#include <thread>
#include <unordered_set>

static void build_palette_rows(std::vector<PaletteRowData>& rows) {
    rows.clear();
    std::vector<NodeTypeMetadata> items(NodeMetadataRegistry::all().begin(), NodeMetadataRegistry::all().end());
    std::sort(items.begin(), items.end(), [](const NodeTypeMetadata& a, const NodeTypeMetadata& b) {
        const int ga = NodeMetadataRegistry::paletteGroupRank(a.group);
        const int gb = NodeMetadataRegistry::paletteGroupRank(b.group);
        if (ga != gb) {
            return ga < gb;
        }
        if (a.order_in_group != b.order_in_group) {
            return a.order_in_group < b.order_in_group;
        }
        return a.type_id < b.type_id;
    });
    std::string last_group = "\xff";  // sentinel
    for (const auto& m : items) {
        const std::string g = m.group.empty() ? "其他" : m.group;
        if (g != last_group) {
            last_group = g;
            PaletteRowData hdr;
            hdr.is_header = true;
            hdr.type_id = slint::SharedString();
            hdr.label = slint::SharedString(g);
            hdr.depth = 0;
            rows.push_back(std::move(hdr));
        }
        PaletteRowData r;
        r.is_header = false;
        r.type_id = slint::SharedString(m.type_id);
        r.label = slint::SharedString(m.display_name + "  |  " + m.type_id);
        r.depth = 1;
        rows.push_back(std::move(r));
    }
}

static std::string to_std_string(const slint::SharedString& value) {
    return std::string(value.begin(), value.end());
}

static slint::SharedString to_shared_string(const std::string& value) {
    return slint::SharedString(value);
}

static std::string default_input_description(const std::string& type, int idx) {
    const auto* meta = NodeMetadataRegistry::find(type);
    if (meta && idx >= 0 && idx < static_cast<int>(meta->inputs.size())) {
        return meta->inputs[static_cast<size_t>(idx)].name;
    }
    return "";
}

static std::string get_param_or(const NodeModel& n, const std::string& key, const std::string& fallback) {
    const auto it = n.params.find(key);
    if (it != n.params.end()) {
        return it->second;
    }
    return fallback;
}

static const NodeModel* find_node_ptr(const GraphModel& m, const std::string& id) {
    const auto it = std::find_if(m.nodes.begin(), m.nodes.end(), [&](const auto& x) { return x.id == id; });
    return it == m.nodes.end() ? nullptr : &*it;
}

static void open_node_context_menu(
    const slint::ComponentHandle<MainWindow>& ui,
    GraphController& controller,
    const std::shared_ptr<slint::VectorModel<ContextMenuRowData>>& ctx_menu_model,
    const std::string& node_id,
    float mx,
    float my
) {
    const auto* n = find_node_ptr(controller.editingGraph(), node_id);
    if (!n) {
        return;
    }
    std::vector<ContextMenuRowData> rows;
    if (const auto* meta = NodeMetadataRegistry::find(n->type)) {
        for (const auto& it : meta->context_menu_items) {
            ContextMenuRowData r;
            r.action_id = slint::SharedString(it.action_id);
            r.label = slint::SharedString(it.label);
            rows.push_back(std::move(r));
        }
    }
    {
        ContextMenuRowData r;
        r.action_id = slint::SharedString("delete_node");
        r.label = slint::SharedString("删除节点");
        rows.push_back(std::move(r));
    }
    {
        ContextMenuRowData r;
        r.action_id = slint::SharedString("toggle_pin");
        r.label = slint::SharedString(n->pinned ? "取消钉住" : "钉住");
        rows.push_back(std::move(r));
    }
    {
        ContextMenuRowData r;
        r.action_id = slint::SharedString("toggle_disable");
        r.label = slint::SharedString(n->disabled ? "启用节点" : "禁用节点");
        rows.push_back(std::move(r));
    }
    ctx_menu_model->set_vector(std::move(rows));
    ui->set_ctx_menu_rows(ctx_menu_model);
    ui->set_ctx_menu_node_id(to_shared_string(node_id));
    ui->set_ctx_menu_x(mx);
    ui->set_ctx_menu_y(my);
    ui->set_ctx_menu_visible(true);
}

static std::string build_inspector_text(const NodeModel& n) {
    const auto* meta = NodeMetadataRegistry::find(n.type);
    std::ostringstream o;
    o << "类型: " << n.type << "\n实例 ID: " << n.id << "\n";
    if (n.pinned) {
        o << "钉住: 是\n";
    }
    if (n.disabled) {
        o << "禁用: 是\n";
    }
    o << "\n";
    if (meta) {
        o << "分组: " << meta->group << "\n\n";
        o << meta->description << "\n\n—— 输入 ——\n";
        for (size_t i = 0; i < meta->inputs.size(); ++i) {
            o << "[" << i << "] " << meta->inputs[i].name << " : " << portKindLabel(meta->inputs[i].kind) << "\n    "
              << meta->inputs[i].description << "\n";
        }
        o << "\n—— 输出 ——\n";
        for (size_t i = 0; i < meta->outputs.size(); ++i) {
            o << "[" << i << "] " << meta->outputs[i].name << " : " << portKindLabel(meta->outputs[i].kind) << "\n    "
              << meta->outputs[i].description << "\n";
        }
    } else {
        o << "(该类型尚未注册元数据，可在 NodeMetadataRegistry 中扩展。)\n";
    }
    return o.str();
}

static void build_tree_rows(const GraphModel& model, std::vector<TreeRowData>& rows) {
    rows.clear();
    std::unordered_set<std::string> incoming;
    for (const auto& l : model.links) {
        incoming.insert(l.to);
    }
    std::vector<std::string> roots;
    for (const auto& n : model.nodes) {
        if (!incoming.count(n.id)) {
            roots.push_back(n.id);
        }
    }
    if (roots.empty() && !model.nodes.empty()) {
        roots.push_back(model.nodes[0].id);
    }
    std::unordered_set<std::string> visited;
    std::function<void(const std::string&, int)> dfs = [&](const std::string& id, int depth) {
        if (visited.count(id)) {
            return;
        }
        visited.insert(id);
        const auto* node = find_node_ptr(model, id);
        TreeRowData r;
        r.id = slint::SharedString(id);
        r.depth = depth;
        r.label = slint::SharedString(node ? (std::string(node->type) + " [" + node->id + "]") : id);
        rows.push_back(std::move(r));
        for (const auto& l : model.links) {
            if (l.from == id) {
                dfs(l.to, depth + 1);
            }
        }
    };
    for (const auto& rid : roots) {
        dfs(rid, 0);
    }
    for (const auto& n : model.nodes) {
        if (!visited.count(n.id)) {
            dfs(n.id, 0);
        }
    }
}

static bool input_port_connected(const GraphModel& model, const std::string& node_id, int port_idx) {
    for (const auto& l : model.links) {
        if (l.to == node_id && l.to_port == port_idx) {
            return true;
        }
    }
    return false;
}

void sync_links_model(
    const slint::ComponentHandle<MainWindow>& ui,
    const GraphModel& model,
    const std::shared_ptr<slint::VectorModel<LinkData>>& links_model
) {
    std::vector<LinkData> ui_links;
    for (const auto& l : model.links) {
        const auto from = std::find_if(model.nodes.begin(), model.nodes.end(), [&](const auto& n) { return n.id == l.from; });
        const auto to = std::find_if(model.nodes.begin(), model.nodes.end(), [&](const auto& n) { return n.id == l.to; });
        if (from == model.nodes.end() || to == model.nodes.end()) {
            continue;
        }

        LinkData link_data;
        link_data.from_id = slint::SharedString(l.from);
        link_data.to_id = slint::SharedString(l.to);
        link_data.from_index = static_cast<int>(std::distance(model.nodes.begin(), from));
        link_data.to_index = static_cast<int>(std::distance(model.nodes.begin(), to));
        link_data.from_port = l.from_port;
        link_data.to_port = l.to_port;
        ui_links.push_back(link_data);
    }
    links_model->set_vector(std::move(ui_links));
    ui->set_links(links_model);
}

static void fill_node_row(NodeData& row, const NodeModel& n, const GraphModel& model) {
    const auto ports = NodeMetadataRegistry::portCounts(n.type);
    row.id = slint::SharedString(n.id);
    row.node_type = slint::SharedString(n.type);
    row.x = n.x;
    row.y = n.y;
    row.pinned = n.pinned ? 1 : 0;
    row.disabled = n.disabled ? 1 : 0;
    row.in_count = ports.first;
    row.out_count = ports.second;

    for (int i = 0; i < 6; ++i) {
        const std::string def = (i < ports.first)
            ? get_param_or(n, defaultInputParamKey(i), defaultInputValueFor(n.type, i))
            : "";
        const bool on = (i < ports.first) && input_port_connected(model, n.id, i);
        switch (i) {
        case 0:
            row.in_d0 = slint::SharedString(def);
            row.in_on0 = on ? 1 : 0;
            break;
        case 1:
            row.in_d1 = slint::SharedString(def);
            row.in_on1 = on ? 1 : 0;
            break;
        case 2:
            row.in_d2 = slint::SharedString(def);
            row.in_on2 = on ? 1 : 0;
            break;
        case 3:
            row.in_d3 = slint::SharedString(def);
            row.in_on3 = on ? 1 : 0;
            break;
        case 4:
            row.in_d4 = slint::SharedString(def);
            row.in_on4 = on ? 1 : 0;
            break;
        case 5:
            row.in_d5 = slint::SharedString(def);
            row.in_on5 = on ? 1 : 0;
            break;
        }
        const std::string desc =
            (i < ports.first)
                ? get_param_or(n, inputDescriptionParamKey(i), default_input_description(n.type, i))
                : "";
        const bool must_wait =
            (i < ports.first) ? (get_param_or(n, inputMustWaitWireParamKey(i), "1") != "0") : true;
        switch (i) {
        case 0:
            row.in_desc0 = slint::SharedString(desc);
            row.in_wait0 = must_wait ? 1 : 0;
            break;
        case 1:
            row.in_desc1 = slint::SharedString(desc);
            row.in_wait1 = must_wait ? 1 : 0;
            break;
        case 2:
            row.in_desc2 = slint::SharedString(desc);
            row.in_wait2 = must_wait ? 1 : 0;
            break;
        case 3:
            row.in_desc3 = slint::SharedString(desc);
            row.in_wait3 = must_wait ? 1 : 0;
            break;
        case 4:
            row.in_desc4 = slint::SharedString(desc);
            row.in_wait4 = must_wait ? 1 : 0;
            break;
        case 5:
            row.in_desc5 = slint::SharedString(desc);
            row.in_wait5 = must_wait ? 1 : 0;
            break;
        }
    }
}

void sync_ui_model(
    const slint::ComponentHandle<MainWindow>& ui,
    const GraphModel& model,
    const std::shared_ptr<slint::VectorModel<NodeData>>& nodes_model,
    const std::shared_ptr<slint::VectorModel<LinkData>>& links_model,
    const std::shared_ptr<slint::VectorModel<TreeRowData>>& tree_model,
    const std::shared_ptr<slint::VectorModel<PaletteRowData>>& palette_model
) {
    std::vector<NodeData> ui_nodes;
    for (const auto& n : model.nodes) {
        NodeData row;
        fill_node_row(row, n, model);
        ui_nodes.push_back(std::move(row));
    }
    nodes_model->set_vector(std::move(ui_nodes));
    ui->set_nodes(nodes_model);

    sync_links_model(ui, model, links_model);

    std::vector<TreeRowData> tree_rows;
    build_tree_rows(model, tree_rows);
    tree_model->set_vector(std::move(tree_rows));
    ui->set_tree_rows(tree_model);

    std::vector<PaletteRowData> palette_rows;
    build_palette_rows(palette_rows);
    palette_model->set_vector(std::move(palette_rows));
    ui->set_palette_rows(palette_model);
}

static void apply_subgraph_chrome(
    const slint::ComponentHandle<MainWindow>& ui,
    GraphController& c,
    const std::shared_ptr<slint::VectorModel<BreadcrumbSegmentData>>& breadcrumb_model
) {
    ui->set_breadcrumb_text(slint::SharedString(c.breadcrumbText()));
    std::vector<BreadcrumbSegmentData> segs;
    BreadcrumbSegmentData root_seg;
    root_seg.label = slint::SharedString("根图");
    root_seg.segment_index = 0;
    segs.push_back(std::move(root_seg));
    const auto& path = c.subgraphPathIds();
    for (size_t i = 0; i < path.size(); ++i) {
        BreadcrumbSegmentData s;
        s.label = slint::SharedString(std::string("SubGraph [") + path[i] + "]");
        s.segment_index = static_cast<int>(i + 1);
        segs.push_back(std::move(s));
    }
    breadcrumb_model->set_vector(std::move(segs));
    ui->set_breadcrumb_segments(breadcrumb_model);
    ui->set_subgraph_can_leave(!c.isAtRoot());
    ui->set_subgraph_can_enter(c.selectedIsSubGraphNode());
}

static void sync_full_ui(
    const slint::ComponentHandle<MainWindow>& ui,
    GraphController& controller,
    const std::shared_ptr<slint::VectorModel<NodeData>>& nodes_model,
    const std::shared_ptr<slint::VectorModel<LinkData>>& links_model,
    const std::shared_ptr<slint::VectorModel<TreeRowData>>& tree_model,
    const std::shared_ptr<slint::VectorModel<PaletteRowData>>& palette_model,
    const std::shared_ptr<slint::VectorModel<BreadcrumbSegmentData>>& breadcrumb_model
) {
    sync_ui_model(ui, controller.editingGraph(), nodes_model, links_model, tree_model, palette_model);
    apply_subgraph_chrome(ui, controller, breadcrumb_model);
}

int main() {
#ifndef NDEBUG
    igle_vm_self_test(std::clog);
    igle_add_chain_compiler_self_test(std::clog);
#endif
    auto ui = MainWindow::create();
    GraphController controller;
    asio::io_context io;
    HttpClient http_client(io);
    auto nodes_model = std::make_shared<slint::VectorModel<NodeData>>();
    auto links_model = std::make_shared<slint::VectorModel<LinkData>>();
    auto tree_model = std::make_shared<slint::VectorModel<TreeRowData>>();
    auto palette_model = std::make_shared<slint::VectorModel<PaletteRowData>>();
    auto ctx_menu_model = std::make_shared<slint::VectorModel<ContextMenuRowData>>();
    auto breadcrumb_model = std::make_shared<slint::VectorModel<BreadcrumbSegmentData>>();

    struct LinkDragState {
        bool active = false;
        std::string from_id;
        int from_port = 0;
        PortKind from_kind = PortKind::Flow;
    } link_drag;

    LinkDragSnap link_snap;

    controller.addNode("Print");
    controller.addNode("Delay");
    controller.connectNodes("1", "2", 0, 0);
    sync_full_ui(ui, controller, nodes_model, links_model, tree_model, palette_model, breadcrumb_model);
    ui->set_ctx_menu_rows(ctx_menu_model);
    ui->set_breadcrumb_segments(breadcrumb_model);

    ui->on_node_moved([&](auto id, float x, float y) {
        const auto node_id = to_std_string(id);
        controller.moveNode(node_id, x, y);

        GraphModel& g = controller.editingGraph();
        for (size_t i = 0; i < g.nodes.size(); ++i) {
            const auto& node = g.nodes[i];
            if (node.id == node_id) {
                NodeData row;
                fill_node_row(row, node, g);
                nodes_model->set_row_data(i, row);
                break;
            }
        }
        sync_links_model(ui, g, links_model);
    });

    ui->on_node_selected([&](auto id) {
        const auto node_id = to_std_string(id);
        controller.selectNode(node_id);
        ui->set_status_text(to_shared_string("选中: " + node_id));
        const auto* node = find_node_ptr(controller.editingGraph(), node_id);
        if (node) {
            ui->set_inspector_detail(to_shared_string(build_inspector_text(*node)));
        }
        apply_subgraph_chrome(ui, controller, breadcrumb_model);
    });

    ui->on_add_node([&](auto type) {
        const auto id = controller.addNode(to_std_string(type));
        sync_full_ui(ui, controller, nodes_model, links_model, tree_model, palette_model, breadcrumb_model);
        ui->set_status_text(to_shared_string("Added node: " + id));
    });

    ui->on_delete_selected_node([&]() {
        if (controller.deleteSelectedNode()) {
            sync_full_ui(ui, controller, nodes_model, links_model, tree_model, palette_model, breadcrumb_model);
            ui->set_status_text("Selected node deleted");
        } else {
            ui->set_status_text("Select a node first");
        }
    });

    ui->on_set_input_default([&](auto node_id, int port_idx, auto value) {
        controller.setInputDefault(to_std_string(node_id), port_idx, to_std_string(value));
        GraphModel& g = controller.editingGraph();
        for (size_t i = 0; i < g.nodes.size(); ++i) {
            const auto& node = g.nodes[i];
            if (node.id == to_std_string(node_id)) {
                NodeData row;
                fill_node_row(row, node, g);
                nodes_model->set_row_data(i, row);
                break;
            }
        }
    });

    ui->on_commit_input_port_popup([&]() {
        const std::string nid = to_std_string(ui->get_input_popup_node_id());
        const int port = ui->get_input_popup_port();
        const std::string preset = to_std_string(ui->get_input_popup_preset());
        const std::string desc = to_std_string(ui->get_input_popup_desc());
        const bool wait = ui->get_input_popup_must_wait();
        const bool wired = ui->get_input_popup_connected();
        controller.setInputPortSettings(nid, port, preset, desc, wait, wired);
        ui->set_input_port_popup_visible(false);
        sync_full_ui(ui, controller, nodes_model, links_model, tree_model, palette_model, breadcrumb_model);
        const auto* node = find_node_ptr(controller.editingGraph(), nid);
        if (node) {
            ui->set_inspector_detail(to_shared_string(build_inspector_text(*node)));
        }
    });

    ui->on_cancel_input_port_popup([&]() {
        ui->set_input_port_popup_visible(false);
    });

    ui->on_node_title_context_menu([&](auto id, float mx, float my) {
        const std::string nid = to_std_string(id);
        controller.selectNode(nid);
        open_node_context_menu(ui, controller, ctx_menu_model, nid, mx, my);
        apply_subgraph_chrome(ui, controller, breadcrumb_model);
    });

    ui->on_ctx_menu_pick([&](auto action) {
        const std::string act = to_std_string(action);
        const std::string nid = to_std_string(ui->get_ctx_menu_node_id());
        ui->set_ctx_menu_visible(false);
        if (nid.empty()) {
            return;
        }
        if (act == "delete_node") {
            controller.deleteNodeById(nid);
        } else if (act == "toggle_pin") {
            controller.togglePinNode(nid);
        } else if (act == "toggle_disable") {
            controller.toggleDisableNode(nid);
        } else if (act == "edit_subgraph") {
            controller.selectNode(nid);
            if (!controller.enterSubGraphFromSelection()) {
                ui->set_status_text("无法进入子图");
                return;
            }
            ui->set_inspector_detail(to_shared_string("选中左侧树或画布中的节点查看说明。"));
            ui->set_status_text("已进入子图（右键标题「编辑子图」）");
            sync_full_ui(ui, controller, nodes_model, links_model, tree_model, palette_model, breadcrumb_model);
            return;
        } else if (act == "hint_print") {
            ui->set_status_text("Print：message 在执行时写入控制台日志。");
            return;
        } else {
            return;
        }
        sync_full_ui(ui, controller, nodes_model, links_model, tree_model, palette_model, breadcrumb_model);
        const auto* node = find_node_ptr(controller.editingGraph(), controller.selected.empty() ? nid : controller.selected);
        if (node) {
            ui->set_inspector_detail(to_shared_string(build_inspector_text(*node)));
        }
    });

    ui->on_dismiss_ctx_menu([&]() {
        ui->set_ctx_menu_visible(false);
    });

    ui->on_link_drag_start([&](auto from_id, int from_port, float start_wx, float start_wy) {
        link_drag.active = true;
        link_drag.from_id = to_std_string(from_id);
        link_drag.from_port = from_port;
        GraphModel& g = controller.editingGraph();
        const auto it = std::find_if(g.nodes.begin(), g.nodes.end(), [&](const auto& n) {
            return n.id == link_drag.from_id;
        });
        link_drag.from_kind = (it != g.nodes.end())
            ? outputPortKind(it->type, from_port)
            : PortKind::Flow;
        ui->set_graph_linking(true);
        ui->set_linking_from_id(slint::SharedString(link_drag.from_id));
        ui->set_preview_start_x(start_wx);
        ui->set_preview_start_y(start_wy);
        ui->set_preview_end_x(start_wx);
        ui->set_preview_end_y(start_wy);
        ui->set_hover_input_id(slint::SharedString());
        ui->set_hover_input_port(0);
        ui->set_snap_type_ok(false);
    });

    ui->on_link_drag_world([&](float wx, float wy, float zoom_ui) {
        if (!link_drag.active) {
            return;
        }
        const float z = zoom_ui > 0.01f ? zoom_ui : 1.0f;
        recomputeLinkDrag(controller.editingGraph(), wx, wy, z, 26.0f, link_drag.from_id, link_drag.from_port, link_drag.from_kind, link_snap);
        ui->set_preview_end_x(link_snap.end_x);
        ui->set_preview_end_y(link_snap.end_y);
        if (link_snap.near_port && !link_snap.hover_to_id.empty()) {
            ui->set_hover_input_id(slint::SharedString(link_snap.hover_to_id));
            ui->set_hover_input_port(link_snap.hover_to_port);
            ui->set_snap_type_ok(link_snap.type_ok);
        } else {
            ui->set_hover_input_id(slint::SharedString());
            ui->set_hover_input_port(0);
            ui->set_snap_type_ok(false);
        }
    });

    ui->on_link_drag_end([&]() {
        if (!link_drag.active) {
            ui->set_graph_linking(false);
            return;
        }
        link_drag.active = false;
        ui->set_graph_linking(false);
        ui->set_hover_input_id(slint::SharedString());
        ui->set_hover_input_port(0);
        ui->set_snap_type_ok(false);

        if (link_snap.near_port && link_snap.type_ok && !link_snap.hover_to_id.empty()) {
            if (controller.connectNodes(link_drag.from_id, link_snap.hover_to_id, link_drag.from_port, link_snap.hover_to_port)) {
                sync_full_ui(ui, controller, nodes_model, links_model, tree_model, palette_model, breadcrumb_model);
                ui->set_status_text("Link created");
            } else {
                ui->set_status_text("Could not create link");
            }
        } else if (link_snap.near_port && !link_snap.type_ok) {
            ui->set_status_text("Port types do not match");
        }
    });

    ui->on_create_link([&](auto from, auto to, int from_port, int to_port) {
        if (controller.connectNodes(to_std_string(from), to_std_string(to), from_port, to_port)) {
            sync_full_ui(ui, controller, nodes_model, links_model, tree_model, palette_model, breadcrumb_model);
            ui->set_status_text("Link created");
        } else {
            ui->set_status_text("Invalid or duplicate link");
        }
    });

    ui->on_save_graph([&]() {
        JsonHelper::save(controller.model);
        ui->set_status_text("Saved to graph.json");
    });

    ui->on_load_graph([&]() {
        controller.model = JsonHelper::load();
        controller.resetEditStack();
        controller.selected.clear();
        controller.pending_link_from.clear();
        ui->set_ctx_menu_visible(false);
        sync_full_ui(ui, controller, nodes_model, links_model, tree_model, palette_model, breadcrumb_model);
        ui->set_inspector_detail(to_shared_string("选中左侧树或画布中的节点查看说明。"));
        ui->set_status_text("Loaded from graph.json");
    });

    ui->on_enter_subgraph([&]() {
        if (!controller.enterSubGraphFromSelection()) {
            ui->set_status_text("请先在画布上选中一个 SubGraph 节点");
            return;
        }
        sync_full_ui(ui, controller, nodes_model, links_model, tree_model, palette_model, breadcrumb_model);
        ui->set_inspector_detail(to_shared_string("选中左侧树或画布中的节点查看说明。"));
        ui->set_status_text("已进入子图");
    });

    ui->on_leave_subgraph([&]() {
        if (!controller.leaveSubGraph()) {
            ui->set_status_text("当前已在根图");
            return;
        }
        sync_full_ui(ui, controller, nodes_model, links_model, tree_model, palette_model, breadcrumb_model);
        ui->set_inspector_detail(to_shared_string("选中左侧树或画布中的节点查看说明。"));
        ui->set_status_text("已返回上级图");
    });

    ui->on_breadcrumb_clicked([&](int segment_index) {
        controller.navigateToBreadcrumbIndex(segment_index);
        sync_full_ui(ui, controller, nodes_model, links_model, tree_model, palette_model, breadcrumb_model);
        ui->set_inspector_detail(to_shared_string("选中左侧树或画布中的节点查看说明。"));
        ui->set_status_text("已切换编辑层级");
    });

    ui->on_run_graph([&]() {
        JsonHelper::save(controller.model);
        ui->set_status_text("Running graph (flow-driven)...");

        GraphModel snapshot = controller.model;
        std::thread([ui, snapshot, http_client_ptr = &http_client]() {
            std::ostringstream log;
           // FlowExecutor::run(snapshot, http_client_ptr, log);
           FlowExecutor::runViaBytecodeVm(snapshot, http_client_ptr, log);
            const std::string summary = log.str();
            slint::invoke_from_event_loop([ui, summary]() {
                ui->set_status_text(to_shared_string(
                    std::string("执行结束。日志长度 ") + std::to_string(summary.size()) + " 字节（见控制台）"));
            });
            std::cout << summary << std::flush;
        }).detach();
    });

    ui->run();
    return 0;
}
