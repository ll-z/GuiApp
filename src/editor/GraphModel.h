#pragma once
#include <vector>
#include <string>
#include <map>
#include <memory>

struct GraphModel;

struct NodeModel {
    std::string id;
    std::string type;

    float x;
    float y;

    /// 钉住后画布上不可拖动。
    bool pinned = false;
    /// 禁用时跳过节点逻辑，仍透传流程/默认输出（见 FlowGraphRuntime）。
    bool disabled = false;

    std::map<std::string, std::string> params;

    /// 当 type == "SubGraph" 时有效：嵌套子图（独立局部作用域 + 独立调度）。
    std::shared_ptr<GraphModel> subgraph;
};

struct LinkModel {
    std::string from;
    std::string to;
    int from_port = 0;
    int to_port = 0;
};

struct GraphModel {
    std::vector<NodeModel> nodes;
    std::vector<LinkModel> links;

    /// 全局变量（全图与子图均可见，局部变量不能自动穿透到子图）。
    std::map<std::string, std::string> global_variables;
};