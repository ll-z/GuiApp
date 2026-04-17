#pragma once
#include "../core/GraphNode.h"
#include <string>

class LoopNode : public GraphNode {
public:
    std::string nodeTypeId() const override {
        return "Loop";
    }

protected:
    void onExecute(FlowNodeContext& ctx) override {
        ctx.log_line("[Loop] stub (flow routing not simulated)\n");
        ctx.set_out(0, "ok");
        ctx.set_out(1, "ok");
    }
};
