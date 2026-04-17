#pragma once
#include <string>

/// 无状态字面量解析，仅供节点实现使用；不依赖项目其他头文件。
inline float parse_float(const std::string& s, float def = 0.f) {
    try {
        return std::stof(s);
    } catch (...) {
        return def;
    }
}

inline bool parse_bool_str(const std::string& s) {
    return s == "true" || s == "1";
}
