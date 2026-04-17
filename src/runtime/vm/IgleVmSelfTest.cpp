#include "IgleVmSelfTest.h"
#include "IgleBytecodeEmit.h"
#include "IgleStackVm.h"

#include <ostream>

namespace {

void native_print_stack_top(IgleVmState& s) {
    if (!s.vm || !s.log) {
        return;
    }
    const DataValue v = s.vm->pop();
    *s.log << "[IgleVm native_print] " << v.to_wire_string() << "\n";
}

} // namespace

void igle_vm_self_test(std::ostream& log) {
    std::vector<DataValue> pool;
    DataValue a;
    a.storage = 3.0;
    pool.push_back(std::move(a));
    DataValue b;
    b.storage = 4.0;
    pool.push_back(std::move(b));

    IgleBytecodeEmit e;
    e.push_const(0);
    e.push_const(1);
    e.add_num();
    e.call_native(0);
    e.halt();

    std::vector<IgleNativeFn> natives = {native_print_stack_top};

    IgleStackVm vm;
    vm.set_constants(std::move(pool));
    vm.set_code(e.take());
    vm.set_natives(std::move(natives));
    vm.reset_frames(2);

    ExecutionContext exec;
    if (!vm.run(exec, log)) {
        log << "[IgleVm self_test] FAILED\n";
        return;
    }
    log << "[IgleVm self_test] OK\n";
}
