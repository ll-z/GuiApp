#pragma once
#include "../core/GraphNode.h"
#include <string>

class PrintNode : public GraphNode {
public:
    std::string nodeTypeId() const override {
        return "Print";
    }

protected:
    void onExecute(FlowNodeContext& ctx) override {
        const std::string msg = ctx.in(1, ctx.param("message", "Print"));
        ctx.log_line(std::string("[Print] ") + msg + "\n");
        ctx.set_out(0, "ok");
    }
};
