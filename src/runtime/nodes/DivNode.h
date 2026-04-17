#pragma once
#include "../core/GraphNode.h"
#include "ParseLiteral.h"
#include <string>

class DivNode : public GraphNode {
public:
    std::string nodeTypeId() const override {
        return "Div";
    }

protected:
    void onExecute(FlowNodeContext& ctx) override {
        const float a = parse_float(ctx.in(1, "0"));
        const float b = parse_float(ctx.in(2, "1"));
        const std::string out = b != 0.f ? std::to_string(a / b) : std::string("0");
        ctx.log_line(std::string("[Div] ") + out + "\n");
        ctx.set_out(0, "ok");
        ctx.set_out(1, out);
    }
};
