#pragma once
#include "../core/DataValue.h"
#include "../core/ExecutionContext.h"
#include "../core/GraphNode.h"
#include <string>

class SetVariableNode : public GraphNode {
public:
    std::string nodeTypeId() const override {
        return "SetVariable";
    }

protected:
    void onExecute(FlowNodeContext& ctx) override {
        const std::string name = ctx.param("var", "");
        const std::string val = ctx.in(1, "");
        if (ctx.exec && !name.empty()) {
            ctx.exec->set_local(name, DataValue::from_wire_string(val));
        }
        ctx.set_out(0, "ok");
    }
};
