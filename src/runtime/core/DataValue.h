#pragma once
#include <cstdint>
#include <string>
#include <variant>

/// 蓝图数据槽：与连线兼容的弱类型；大对象扩展可新增 shared_ptr 分支。
struct DataValue {
    using Storage = std::variant<std::monostate, bool, std::int64_t, double, std::string>;
    Storage storage{};

    static DataValue from_wire_string(const std::string& s);
    [[nodiscard]] std::string to_wire_string() const;

    [[nodiscard]] bool is_null() const {
        return std::holds_alternative<std::monostate>(storage);
    }
};
