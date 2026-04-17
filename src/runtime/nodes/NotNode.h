#pragma once
#include "../core/GraphNode.h"
#include "ParseLiteral.h"
#include <string>

class NotNode : public GraphNode {
public:
    std::string nodeTypeId() const override {
        return "Not";
    }

protected:
    void onExecute(FlowNodeContext& ctx) override {
        const bool a = parse_bool_str(ctx.in(1, "false"));
        const std::string out = (!a) ? "true" : "false";
        ctx.log_line(std::string("[Not] ") + out + "\n");
        ctx.set_out(0, "ok");
        ctx.set_out(1, out);
    }
};
