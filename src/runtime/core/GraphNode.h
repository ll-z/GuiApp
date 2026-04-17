#pragma once
#include "FlowNodeContext.h"
#include <map>
#include <memory>
#include <string>
#include <utility>

struct NodeTypeMetadata;

/// 画布节点基类 —— 约定（子类必须遵守）：
/// 1. 仅实现 `nodeTypeId()` 与 `onExecute()`；禁止重写 `executeFlow`（由基类 final 封装）。
/// 2. `onExecute` 内完成本节点全部业务逻辑；异常由基类 `executeFlow` 统一捕获并写日志，一般无需再套 try-catch。
/// 3. 端口数量、元数据、侧栏展示以 NodeMetadataRegistry 为准（内置类型在 NodeMetadata.cpp 注册表；插件用 registerPluginNode）。
/// 4. 除 FlowNodeContext 已提供的服务外，尽量不依赖其他模块；数值解析等可仅用 `nodes/ParseLiteral.h` 这类无状态工具头。
/// 5. flow_prev / flow_next 仅用于线性链式辅助；DAG 调度以编辑器连线为准。
class GraphNode : public std::enable_shared_from_this<GraphNode> {
public:
    virtual ~GraphNode() = default;

    virtual std::string nodeTypeId() const = 0;

    std::string instance_id;
    std::map<std::string, std::string> attributes;
    std::weak_ptr<GraphNode> flow_prev;
    std::shared_ptr<GraphNode> flow_next;

    /// 由 FlowExecutor / Engine 调用：统一异常边界后转调 onExecute。
    virtual void executeFlow(FlowNodeContext& ctx) final;

    virtual std::pair<int, int> ioPortCounts() const;
    virtual bool inputPresettable(int port_index) const;
    const NodeTypeMetadata* typeMetadata() const;

protected:
    /// 子类只实现本方法；不在此之外声明 executeFlow。
    virtual void onExecute(FlowNodeContext& ctx) = 0;
};
