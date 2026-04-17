#pragma once
#include "../core/GraphNode.h"
#include "ParseLiteral.h"
#include <string>

class AndNode : public GraphNode {
public:
    std::string nodeTypeId() const override {
        return "And";
    }

protected:
    void onExecute(FlowNodeContext& ctx) override {
        const bool a = parse_bool_str(ctx.in(1, "false"));
        const bool b = parse_bool_str(ctx.in(2, "false"));
        const std::string out = (a && b) ? "true" : "false";
        ctx.log_line(std::string("[And] ") + out + "\n");
        ctx.set_out(0, "ok");
        ctx.set_out(1, out);
    }
};
