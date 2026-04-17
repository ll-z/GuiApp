#pragma once

#include "editor/GraphModel.h"
#include "runtime/core/DataValue.h"
#include "runtime/core/ExecutionContext.h"

#include <iosfwd>
#include <string>
#include <vector>

/// 纯 Add 数据流树 → PushConst / AddNum 字节码（与 UE 蓝图字节码无关，IGLE 自有格式）。
struct IgleCompiledChunk {
    std::vector<std::uint8_t> code;
    std::vector<DataValue> const_pool;
};

/// 当图中**仅含 Add 节点**且数据边形成**一棵表达式树**（单根、无共享子表达式）时可编译。
/// 输入口 1/2：未连线则从 in_default_1 / in_default_2 取数；连线必须来自另一 Add 的 sum 口（端口 1）。
[[nodiscard]] bool igle_try_compile_add_expression_tree(const GraphModel& model, IgleCompiledChunk& out, std::string& error);

/// 在 IgleStackVm 上执行编译结果；栈顶应为标量结果。
[[nodiscard]] bool igle_run_compiled_add(
    const IgleCompiledChunk& chunk,
    ExecutionContext& ectx,
    std::ostream& log,
    double& out_result
);

/// Debug：构造 2+3 与 (2+3)+10 图并跑通编译+执行。
void igle_add_chain_compiler_self_test(std::ostream& log);
