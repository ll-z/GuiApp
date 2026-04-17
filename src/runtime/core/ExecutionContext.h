#pragma once
#include "DataValue.h"
#include <string>
#include <unordered_map>
#include <vector>

/// 运行时变量表：Global 全图可见；Local 仅当前作用域（栈顶一层），子图 push 后看不到外层局部变量（类 UE 蓝图）。
class ExecutionContext {
public:
    void push_scope() {
        scope_stack_.emplace_back();
    }

    void pop_scope() {
        if (!scope_stack_.empty()) {
            scope_stack_.pop_back();
        }
    }

    void set_global(const std::string& key, DataValue value) {
        global_[key] = std::move(value);
    }

    /// 写入当前局部帧（栈空时自动 push 一层，便于根图使用）
    void set_local(const std::string& key, DataValue value);

    /// 只读当前栈顶局部 + Global；不向上穿透更外层局部帧。
    [[nodiscard]] DataValue get(const std::string& key) const;

private:
    std::unordered_map<std::string, DataValue> global_;
    std::vector<std::unordered_map<std::string, DataValue>> scope_stack_;
};
