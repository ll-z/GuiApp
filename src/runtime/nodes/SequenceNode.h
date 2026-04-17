#pragma once
#include "../core/GraphNode.h"
#include <string>

/// 流程控制：仅 Flow 引脚，一进多出；运行时一次执行后各出口均置为可触发下游（DAG 仍按拓扑调度）。
class SequenceNode : public GraphNode {
public:
    std::string nodeTypeId() const override {
        return "Sequence";
    }

protected:
    void onExecute(FlowNodeContext& ctx) override {
        ctx.log_line("[Sequence] flow -> Then0/Then1/Then2 (topology orders downstream)\n");
        ctx.set_out(0, "ok");
        ctx.set_out(1, "ok");
        ctx.set_out(2, "ok");
    }
};
