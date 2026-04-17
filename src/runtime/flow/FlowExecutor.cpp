#include "FlowExecutor.h"

#include "runtime/core/DataValue.h"
#include "runtime/core/ExecutionContext.h"
#include "runtime/flow/FlowGraphRuntime.h"
#include "runtime/vm/IgleGraphVmRunner.h"

#include "network/HttpClient.h"

static void run_with_globals(const GraphModel& model, HttpClient* http, std::ostream& log, bool use_vm) {
    ExecutionContext ectx;
    for (const auto& [k, v] : model.global_variables) {
        ectx.set_global(k, DataValue::from_wire_string(v));
    }
    ectx.push_scope();
    if (use_vm) {
        (void)igle_flow_graph_run_via_vm(model, ectx, http, log);
    } else {
        flow_graph_run(model, ectx, http, log);
    }
    ectx.pop_scope();
}

void FlowExecutor::run(const GraphModel& model, HttpClient* http, std::ostream& log) {
    if (model.nodes.empty()) {
        log << "(empty graph)\n";
        return;
    }
    run_with_globals(model, http, log, false);
}

void FlowExecutor::runViaBytecodeVm(const GraphModel& model, HttpClient* http, std::ostream& log) {
    if (model.nodes.empty()) {
        log << "(empty graph)\n";
        return;
    }
    run_with_globals(model, http, log, true);
}
