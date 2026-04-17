#pragma once
#include "../core/GraphNode.h"
#include "ParseLiteral.h"
#include <string>

/// 算术：a + b（逻辑自包含在本头文件）
class AddNode : public GraphNode {
public:
    std::string nodeTypeId() const override {
        return "Add";
    }

protected:
    void onExecute(FlowNodeContext& ctx) override {
        const float a = parse_float(ctx.in(1, "0"));
        const float b = parse_float(ctx.in(2, "0"));
        const std::string out = std::to_string(a + b);
        ctx.log_line(std::string("[Add] ") + std::to_string(a) + "," + std::to_string(b) + " => " + out + "\n");
        ctx.set_out(0, "ok");
        ctx.set_out(1, out);
    }
};
