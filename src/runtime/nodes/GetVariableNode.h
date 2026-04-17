#pragma once
#include "../core/DataValue.h"
#include "../core/ExecutionContext.h"
#include "../core/GraphNode.h"
#include <string>

/// 读写 ExecutionContext；仅依赖核心 FlowNodeContext / DataValue。
class GetVariableNode : public GraphNode {
public:
    std::string nodeTypeId() const override {
        return "GetVariable";
    }

protected:
    void onExecute(FlowNodeContext& ctx) override {
        const std::string name = ctx.param("var", "");
        std::string out;
        if (ctx.exec && !name.empty()) {
            out = ctx.exec->get(name).to_wire_string();
        }
        ctx.set_out(0, out);
    }
};
