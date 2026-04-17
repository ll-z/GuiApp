#include "NodeMetadata.h"

#include <algorithm>

static std::vector<NodeTypeMetadata> g_registered;
static bool g_merged_dirty = true;
static std::vector<std::string> g_group_display_order;

const std::vector<NodeTypeMetadata>& NodeMetadataRegistry::builtin_table() {
    static const std::vector<NodeTypeMetadata> k_empty;
    return k_empty;
}

const std::vector<NodeTypeMetadata>& NodeMetadataRegistry::all() {
    static bool builtins_once = false;
    if (!builtins_once) {
        registerAllBuiltinMetadata();
        builtins_once = true;
    }
    static std::vector<NodeTypeMetadata> merged;
    if (g_merged_dirty) {
        merged = builtin_table();
        merged.insert(merged.end(), g_registered.begin(), g_registered.end());
        g_merged_dirty = false;
    }
    return merged;
}

const NodeTypeMetadata* NodeMetadataRegistry::find(const std::string& type_id) {
    for (const auto& m : all()) {
        if (m.type_id == type_id) {
            return &m;
        }
    }
    return nullptr;
}

std::pair<int, int> NodeMetadataRegistry::portCounts(const std::string& type_id) {
    if (const auto* m = find(type_id)) {
        return {static_cast<int>(m->inputs.size()), static_cast<int>(m->outputs.size())};
    }
    return nodePortCounts(type_id);
}

void NodeMetadataRegistry::setGroupDisplayOrder(std::vector<std::string> ordered_group_names) {
    g_group_display_order = std::move(ordered_group_names);
}

int NodeMetadataRegistry::paletteGroupRank(const std::string& group_name) {
    const std::string gg = group_name.empty() ? "其他" : group_name;
    if (!g_group_display_order.empty()) {
        for (size_t i = 0; i < g_group_display_order.size(); ++i) {
            if (g_group_display_order[i] == gg) {
                return static_cast<int>(i);
            }
        }
        return 3000;
    }
    static const char* k_default[] = {
        "流程", "流程控制", "网络", "算术", "逻辑", "控制", "子图", "变量", "插件", "其他"};
    for (size_t i = 0; i < sizeof(k_default) / sizeof(k_default[0]); ++i) {
        if (gg == k_default[i]) {
            return static_cast<int>(i);
        }
    }
    return 2000;
}

bool NodeMetadataRegistry::registerNodeType(NodeTypeMetadata meta) {
    if (meta.type_id.empty()) {
        return false;
    }
    for (const auto& b : builtin_table()) {
        if (b.type_id == meta.type_id) {
            return false;
        }
    }
    for (const auto& r : g_registered) {
        if (r.type_id == meta.type_id) {
            return false;
        }
    }
    g_registered.push_back(std::move(meta));
    g_merged_dirty = true;
    return true;
}
