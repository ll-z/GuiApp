#pragma once
#include "FlowNodeContext.h"
#include "GraphNode.h"
#include <iostream>
#include <memory>
#include <unordered_map>

class HttpClient;

/// 线性链执行：沿 flow_next 前进；DAG 请使用 FlowExecutor
class Engine {
public:
    void run(std::shared_ptr<GraphNode> node, HttpClient* http = nullptr) {
        FlowNodeContext ctx;
        std::unordered_map<int, std::string> dummy_in;
        std::unordered_map<int, std::string> dummy_out;
        ctx.inputs = &dummy_in;
        ctx.outputs = &dummy_out;
        ctx.http = http;
        ctx.log = &std::cout;

        int safety_steps = 0;
        while (node) {
            ctx.attrs = &node->attributes;
            node->executeFlow(ctx);
            node = node->flow_next;
            if (++safety_steps > 10000) {
                break;
            }
        }
    }
};
