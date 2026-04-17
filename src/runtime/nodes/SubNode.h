#pragma once
#include "../core/GraphNode.h"
#include "ParseLiteral.h"
#include <string>

class SubNode : public GraphNode {
public:
    std::string nodeTypeId() const override {
        return "Sub";
    }

protected:
    void onExecute(FlowNodeContext& ctx) override {
        const float a = parse_float(ctx.in(1, "0"));
        const float b = parse_float(ctx.in(2, "0"));
        const std::string out = std::to_string(a - b);
        ctx.log_line(std::string("[Sub] ") + out + "\n");
        ctx.set_out(0, "ok");
        ctx.set_out(1, out);
    }
};
