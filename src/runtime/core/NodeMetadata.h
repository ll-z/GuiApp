#pragma once
#include "editor/PortLayout.h"
#include <string>
#include <utility>
#include <vector>

/// 单个端口的 UI/文档描述（与插件元数据对应）
struct PortMeta {
    std::string name;
    std::string description;
    PortKind kind = PortKind::Flow;
};

/// 画布「标题栏右键」中按类型追加的项（action_id 由 C++ 解析）
struct ContextMenuItem {
    std::string action_id;
    std::string label;
};

/// 节点类型静态元数据（插件注册时按同一结构填充）
struct NodeTypeMetadata {
    std::string type_id;
    std::string display_name;
    /// 侧栏「节点库」分组，如 "流程"、"算术"、"逻辑"；插件可自定义字符串
    std::string group;
    /// 组内排序，数值越小越靠前
    int order_in_group = 0;
    std::string description;
    std::vector<PortMeta> inputs;
    std::vector<PortMeta> outputs;
    /// 类型专属右键项（如 SubGraph → 编辑子图）；通用项「删除/钉住/禁用」由 UI 追加。
    std::vector<ContextMenuItem> context_menu_items;
};

/// 内置 + 插件注册的元数据表
class NodeMetadataRegistry {
public:
    static const NodeTypeMetadata* find(const std::string& type_id);

    /// 端口数量以元数据为准（插件节点可仅依赖注册信息）
    static std::pair<int, int> portCounts(const std::string& type_id);

    /// 插件在加载动态库时调用，将类型并入注册表（内置 type_id 不可覆盖）
    static bool registerNodeType(NodeTypeMetadata meta);

    /// 覆盖侧栏「节点库」中分组标题的先后顺序；传空则恢复默认顺序
    static void setGroupDisplayOrder(std::vector<std::string> ordered_group_names);

    /// 用于 UI 排序：组名越小越靠前；未知组排在后面
    static int paletteGroupRank(const std::string& group_name);

    static const std::vector<NodeTypeMetadata>& all();

    /// 注册所有内置类型元数据（由各 nodes/*.cpp 提供 igle_register_*；由 NodeFactory 首次创建前调用）。
    static void registerAllBuiltinMetadata();

private:
    /// 保留为空：内置类型已全部迁入 g_registered（见 registerAllBuiltinMetadata）。
    static const std::vector<NodeTypeMetadata>& builtin_table();
};
