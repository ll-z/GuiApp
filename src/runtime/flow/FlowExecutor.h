#pragma once
#include "editor/GraphModel.h"
#include <iosfwd>

class HttpClient;

/// 流程驱动执行：流程引脚（Flow）链控制「何时启动」；数据边只参与数据就绪 DAG。上游节点完成后沿 Flow 边放开下游 exec。
class FlowExecutor {
public:
    /// 直接 C++ 调度（flow_graph_run）。
    static void run(const GraphModel& model, HttpClient* http, std::ostream& log);

    /// 编译为 CallNative 序列 + IgleStackVm 解释执行；语义与 run 一致，便于调试 VM/后续接真·字节码编译。
    static void runViaBytecodeVm(const GraphModel& model, HttpClient* http, std::ostream& log);
};
