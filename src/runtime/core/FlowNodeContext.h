#pragma once
#include <map>
#include <ostream>
#include <string>
#include <unordered_map>

class HttpClient;
class ExecutionContext;

/// 单次图节点执行上下文（与 UI / 图模型解耦，仅传递数据与服务）
struct FlowNodeContext {
    const std::map<std::string, std::string>* attrs = nullptr;
    const std::unordered_map<int, std::string>* inputs = nullptr;
    std::unordered_map<int, std::string>* outputs = nullptr;
    HttpClient* http = nullptr;
    std::ostream* log = nullptr;

    /// 蓝图变量表（GetVariable / SetVariable / 子图边界注入）；可为空以保持旧节点行为不变。
    ExecutionContext* exec = nullptr;

    std::string param(const std::string& key, const std::string& def = "") const {
        if (!attrs) {
            return def;
        }
        const auto it = attrs->find(key);
        return it != attrs->end() ? it->second : def;
    }

    /// 解析后的端口输入（含预设或连线值）
    std::string in(int port, const std::string& def = "") const {
        if (!inputs) {
            return def;
        }
        const auto it = inputs->find(port);
        return it != inputs->end() ? it->second : def;
    }

    void set_out(int port, std::string value) {
        if (outputs) {
            (*outputs)[port] = std::move(value);
        }
    }

    void log_line(const std::string& s) {
        if (log) {
            *log << s;
        }
    }
};
