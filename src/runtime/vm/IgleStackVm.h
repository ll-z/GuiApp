#pragma once

#include "runtime/core/DataValue.h"
#include "runtime/core/ExecutionContext.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <iosfwd>
#include <vector>

class HttpClient;
class FlowGraphStepper;

/// 与 FlowGraphStepper 配合：CallNative 单步推进图调度（见 IgleGraphVmRunner）。
struct IgleGraphVmContext {
    FlowGraphStepper* stepper = nullptr;
};

/// IGLE 栈式脚本 VM（设计参考「字节码 + 分发表」一类引擎；**非** Epic 源码移植）。
/// 用途：后续可把「图编译」为字节码，用统一解释循环替代逐节点 C++ 手写调度。
struct IgleVmState;

/// 与 UE GNatives 类似：通过索引调用的原生宿主函数（由你注册，而非拷贝引擎表）。
using IgleNativeFn = void (*)(IgleVmState&);

/// 操作码（布局自定，与 UE 字节码**不兼容**）。
enum class IgleOp : std::uint8_t {
    Halt = 0,
    Nop,
    /// 后跟 u16：常量池下标 → push
    PushConst,
    Pop,
    Dup,
    /// 后跟 u16：当前栈帧 locals[slot]
    LoadLocal,
    StoreLocal,
    /// 常量池中是 string → ExecutionContext::get → push
    LoadGlobal,
    /// pop → ExecutionContext::set_local（栈顶为值，其下为名字符串在常量池 idx，用下一条 u16？）
    /// 简化：StoreGlobal 后跟 u16 const_idx（变量名字符串）
    StoreGlobal,
    AddNum,
    SubNum,
    MulNum,
    /// 后跟 u16：natives_ 下标
    CallNative,
    /// 后跟 i32：相对当前 ip 的字节偏移（在读完立即数之后为基准）
    Jmp,
    /// 后跟 i32：弹出栈顶，若为假则跳转
    JmpIfFalse,
    _Count
};

struct IgleStackFrame {
    std::vector<DataValue> locals;

    explicit IgleStackFrame(std::size_t slot_count) : locals(slot_count) {}
};

/// 虚拟机实例：持有代码、常量池、native 表；单次 run 使用操作数栈与栈帧链表。
class IgleStackVm {
public:
    void set_code(std::vector<std::uint8_t> bytes) {
        code_ = std::move(bytes);
    }

    void set_constants(std::vector<DataValue> pool) {
        const_pool_ = std::move(pool);
    }

    void set_natives(std::vector<IgleNativeFn> table) {
        natives_ = std::move(table);
    }

    /// 准备一个根栈帧（slot_count 个局部槽，初始化为 null）。
    void reset_frames(std::size_t root_local_slots);

    /// 从 code_[0] 开始执行，直到 Halt 或错误；返回是否正常结束。
    /// overlay 可传入 HttpClient、IgleGraphVmContext 等供 CallNative 使用。
    [[nodiscard]] bool run(ExecutionContext& exec, std::ostream& log, IgleVmState* overlay = nullptr);

    // —— Native 与指令实现使用 —— //
    [[nodiscard]] std::vector<DataValue>& operand_stack() {
        return stack_;
    }

    [[nodiscard]] const std::vector<DataValue>& operand_stack() const {
        return stack_;
    }

    void push(DataValue v);
    [[nodiscard]] DataValue pop();

    /// 当前栈顶帧的局部槽（越界将触发 run 失败）。
    [[nodiscard]] DataValue& local(std::size_t slot);
    [[nodiscard]] const DataValue& local(std::size_t slot) const;

private:
    std::vector<std::uint8_t> code_;
    std::vector<DataValue> const_pool_;
    std::vector<IgleNativeFn> natives_;
    std::vector<DataValue> stack_;
    std::vector<IgleStackFrame> frames_;
    std::size_t frame_base_ = 0; // 当前帧在 frames_ 中的索引
};

/// 传入 native 的轻量状态（只含指针，便于扩展）。
struct IgleVmState {
    IgleStackVm* vm = nullptr;
    ExecutionContext* exec = nullptr;
    std::ostream* log = nullptr;
    HttpClient* http = nullptr;
    IgleGraphVmContext* graph_ctx = nullptr;
};
