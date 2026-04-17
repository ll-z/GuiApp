#pragma once
#include "GraphModel.h"
#include <string>
#include <vector>

class GraphController {
public:
    GraphController();

    GraphModel model;

    /// 当前正在编辑的图（根图或某一子图内容）。
    GraphModel& editingGraph();
    const GraphModel& editingGraph() const;

    void moveNode(const std::string& id, float x, float y);
    void selectNode(const std::string& id);
    std::string addNode(const std::string& type);
    bool deleteSelectedNode();
    bool deleteNodeById(const std::string& id);
    void togglePinNode(const std::string& id);
    void toggleDisableNode(const std::string& id);
    bool startLinkFromSelected();
    bool completeLinkToSelected();
    bool connectNodes(const std::string& from, const std::string& to, int from_port = 0, int to_port = 0);
    void setInputDefault(const std::string& node_id, int port_idx, const std::string& value);
    void setInputPortSettings(
        const std::string& node_id,
        int port_idx,
        const std::string& preset,
        const std::string& description,
        bool must_wait_wire,
        bool skip_preset_update = false
    );
    bool hasSelectedNode() const;

    /// 进入当前选中节点（须为 SubGraph）的内部图。
    bool enterSubGraphFromSelection();
    /// 返回上一级图。
    bool leaveSubGraph();
    [[nodiscard]] bool isAtRoot() const;
    [[nodiscard]] std::string breadcrumbText() const;
    /// 面包屑层级：0=根图，1=第一层子图…（与 subgraphPathIds 对齐）
    void navigateToBreadcrumbIndex(int index);
    [[nodiscard]] const std::vector<std::string>& subgraphPathIds() const { return subgraph_path_ids_; }

    /// 加载新图或重置时回到根图。
    void resetEditStack();

    /// 选中节点是否为 SubGraph（用于 UI「进入子图」按钮）。
    [[nodiscard]] bool selectedIsSubGraphNode() const;

    std::string selected;
    std::string pending_link_from;

private:
    int next_id_ = 1;
    std::vector<GraphModel*> graph_stack_;
    /// 与 graph_stack_[1..] 对应：打开该层子图的 SubGraph 节点 id。
    std::vector<std::string> subgraph_path_ids_;

    std::string generateNodeId();
    NodeModel* findNodeInEditing(const std::string& id);
    const NodeModel* findNodeInEditing(const std::string& id) const;
};
