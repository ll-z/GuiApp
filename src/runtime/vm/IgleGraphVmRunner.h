#pragma once

#include "editor/GraphModel.h"

#include <iosfwd>

class HttpClient;
class ExecutionContext;

/// 将图执行编译为「每节点一步」的 CallNative 序列，由 IgleStackVm 驱动；调度语义与 flow_graph_run 一致。
[[nodiscard]] bool igle_flow_graph_run_via_vm(
    const GraphModel& model,
    ExecutionContext& ectx,
    HttpClient* http,
    std::ostream& log
);
