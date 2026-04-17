#pragma once
#include "GraphNode.h"
#include "NodeMetadata.h"
#include "../factory/NodeFactory.h"
#include <memory>
#include <type_traits>
#include <utility>

/// 插件节点一键注册：同时写入元数据表与对象工厂（与侧栏、FlowExecutor、portCounts 一致）
inline bool registerPluginNode(NodeTypeMetadata meta, NodeFactory::Creator creator) {
    if (!creator || meta.type_id.empty()) {
        return false;
    }
    const std::string tid = meta.type_id;
    if (!NodeMetadataRegistry::registerNodeType(std::move(meta))) {
        return false;
    }
    return NodeFactory::registerType(tid, std::move(creator));
}

/// 从具体 GraphNode 派生类注册：自动使用 std::make_shared<T>；并校验 T::nodeTypeId() 与 meta.type_id 一致
template<typename T>
inline bool registerPluginNode(NodeTypeMetadata meta) {
    static_assert(std::is_base_of_v<GraphNode, T>, "T must derive from GraphNode");
    const std::string tid = meta.type_id;
    if (tid.empty()) {
        return false;
    }
    T sample;
    if (sample.nodeTypeId() != tid) {
        return false;
    }
    return registerPluginNode(std::move(meta), [] { return std::make_shared<T>(); });
}
