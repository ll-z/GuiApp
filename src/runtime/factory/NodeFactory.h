#pragma once
#include "../core/GraphNode.h"
#include <functional>
#include <memory>
#include <string>

/// 由 type_id 创建节点实例；内置类型在首次 create 时注册。插件可向 registry 追加 Creator。
class NodeFactory {
public:
    using Creator = std::function<std::shared_ptr<GraphNode>()>;

    static std::shared_ptr<GraphNode> create(const std::string& type_id);
    static bool registerType(const std::string& type_id, Creator fn);

private:
    static void ensureBuiltinsRegistered();
};
