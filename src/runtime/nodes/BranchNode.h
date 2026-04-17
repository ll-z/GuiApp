#pragma once
#include "../core/GraphNode.h"
#include "ParseLiteral.h"
#include <string>

class BranchNode : public GraphNode {
public:
    std::string nodeTypeId() const override {
        return "Branch";
    }

protected:
    void onExecute(FlowNodeContext& ctx) override {
        const bool c = parse_bool_str(ctx.in(1, "false"));
        ctx.log_line(std::string("[Branch] cond=") + (c ? "true" : "false") + "\n");
        if (c) {
            ctx.set_out(0, "ok");
        } else {
            ctx.set_out(1, "ok");
        }
    }
};
