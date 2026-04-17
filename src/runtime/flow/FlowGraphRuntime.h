#pragma once

#include "editor/GraphModel.h"
#include "runtime/core/DataValue.h"

#include <iosfwd>
#include <queue>
#include <string>
#include <unordered_map>
#include <unordered_set>

class HttpClient;
class ExecutionContext;

/// 与 FlowExecutor 相同的图执行逻辑，拆成可单步推进，供字节码 VM 的 CallNative 逐步调用。
class FlowGraphStepper {
public:
    [[nodiscard]] bool init(const GraphModel& model);

    /// 执行「队列中下一个可运行节点」；若无则返回 false。语义与 FlowExecutor 内层 while 单次成功推进一致。
    [[nodiscard]] bool step(ExecutionContext& ectx, HttpClient* http, std::ostream& log);

    [[nodiscard]] bool is_done(const std::string& node_id) const;

private:
    const GraphModel* model_ = nullptr;
    std::unordered_map<std::string, std::unordered_set<std::string>> data_preds_;
    std::unordered_map<std::string, bool> done_;
    std::unordered_map<std::string, bool> exec_latched_;
    std::unordered_map<std::string, std::unordered_map<int, DataValue>> wire_to_port_;
    std::queue<std::string> q_;
};

/// 原有整图执行（子图递归），供 FlowExecutor 与 run_node(SubGraph) 使用。
void flow_graph_run(const GraphModel& model, ExecutionContext& ectx, HttpClient* http, std::ostream& log);
