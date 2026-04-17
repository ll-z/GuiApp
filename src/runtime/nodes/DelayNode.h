#pragma once
#include "../core/GraphNode.h"
#include <chrono>
#include <string>
#include <thread>

class DelayNode : public GraphNode {
public:
    std::string nodeTypeId() const override {
        return "Delay";
    }

protected:
    void onExecute(FlowNodeContext& ctx) override {
        int ms = 1000;
        try {
            ms = std::stoi(ctx.param("ms", "1000"));
        } catch (...) {
        }
        ctx.log_line(std::string("[Delay] ") + std::to_string(ms) + "ms\n");
        std::this_thread::sleep_for(std::chrono::milliseconds(ms));
        ctx.set_out(0, "ok");
    }
};
