#include "IgleGraphVmRunner.h"

#include "IgleBytecodeEmit.h"
#include "IgleStackVm.h"
#include "network/HttpClient.h"
#include "runtime/core/ExecutionContext.h"
#include "runtime/flow/FlowGraphRuntime.h"

#include <ostream>
#include <vector>

namespace {

void native_flow_graph_step(IgleVmState& s) {
    if (!s.graph_ctx || !s.graph_ctx->stepper || !s.exec || !s.log) {
        return;
    }
    (void)s.graph_ctx->stepper->step(*s.exec, s.http, *s.log);
}

} // namespace

bool igle_flow_graph_run_via_vm(
    const GraphModel& model,
    ExecutionContext& ectx,
    HttpClient* http,
    std::ostream& log
) {
    if (model.nodes.empty()) {
        log << "(empty graph)\n";
        return true;
    }

    FlowGraphStepper stepper;
    if (!stepper.init(model)) {
        return false;
    }

    IgleBytecodeEmit emit;
    for (std::size_t i = 0; i < model.nodes.size(); ++i) {
        emit.call_native(0);
    }
    emit.halt();

    IgleGraphVmContext graph_ctx;
    graph_ctx.stepper = &stepper;

    IgleVmState overlay;
    overlay.http = http;
    overlay.graph_ctx = &graph_ctx;

    IgleStackVm vm;
    vm.set_code(emit.take());
    vm.set_natives({native_flow_graph_step});
    vm.reset_frames(0);

    if (!vm.run(ectx, log, &overlay)) {
        log << "[IgleVm] graph bytecode run failed\n";
        return false;
    }

    for (const auto& n : model.nodes) {
        if (!stepper.is_done(n.id)) {
            log << "[warn] node not executed: " << n.id << "\n";
        }
    }
    return true;
}
