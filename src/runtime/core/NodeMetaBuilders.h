#pragma once
#include "NodeMetadata.h"

/// 构造 PortMeta 的薄封装，供各节点 *.cpp 注册元数据时使用（避免重复手写结构体字段）。
namespace node_meta {

inline PortMeta in_num(const std::string& name, const std::string& desc) {
    return {name, desc, PortKind::Number};
}
inline PortMeta in_bool(const std::string& name, const std::string& desc) {
    return {name, desc, PortKind::Bool};
}
inline PortMeta in_str(const std::string& name, const std::string& desc) {
    return {name, desc, PortKind::String};
}
inline PortMeta in_flow(const std::string& name, const std::string& desc) {
    return {name, desc, PortKind::Flow};
}
inline PortMeta out_num(const std::string& name, const std::string& desc) {
    return {name, desc, PortKind::Number};
}
inline PortMeta out_bool(const std::string& name, const std::string& desc) {
    return {name, desc, PortKind::Bool};
}
inline PortMeta out_flow(const std::string& name, const std::string& desc) {
    return {name, desc, PortKind::Flow};
}
inline PortMeta out_str(const std::string& name, const std::string& desc) {
    return {name, desc, PortKind::String};
}

} // namespace node_meta
