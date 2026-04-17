#include "ExecutionContext.h"

void ExecutionContext::set_local(const std::string& key, DataValue value) {
    if (scope_stack_.empty()) {
        push_scope();
    }
    scope_stack_.back()[key] = std::move(value);
}

DataValue ExecutionContext::get(const std::string& key) const {
    if (!scope_stack_.empty()) {
        const auto& top = scope_stack_.back();
        const auto it = top.find(key);
        if (it != top.end()) {
            return it->second;
        }
    }
    const auto g = global_.find(key);
    if (g != global_.end()) {
        return g->second;
    }
    return {};
}
