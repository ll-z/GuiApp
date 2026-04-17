#pragma once

#include "IgleStackVm.h"

#include <cstdint>
#include <vector>

/// 小型字节码发射器（编译器前端可用它塞数据进 std::vector<uint8_t>）。
class IgleBytecodeEmit {
public:
    void emit_u8(std::uint8_t b) {
        code_.push_back(b);
    }

    void op(IgleOp o) {
        emit_u8(static_cast<std::uint8_t>(o));
    }

    void emit_u16(std::uint16_t v) {
        code_.push_back(static_cast<std::uint8_t>(v & 0xFF));
        code_.push_back(static_cast<std::uint8_t>((v >> 8) & 0xFF));
    }

    void emit_i32(std::int32_t v) {
        for (int i = 0; i < 4; ++i) {
            code_.push_back(static_cast<std::uint8_t>((static_cast<std::uint32_t>(v) >> (8 * i)) & 0xFF));
        }
    }

    void push_const(std::uint16_t pool_idx) {
        op(IgleOp::PushConst);
        emit_u16(pool_idx);
    }

    void load_local(std::uint16_t slot) {
        op(IgleOp::LoadLocal);
        emit_u16(slot);
    }

    void store_local(std::uint16_t slot) {
        op(IgleOp::StoreLocal);
        emit_u16(slot);
    }

    void load_global(std::uint16_t name_pool_idx) {
        op(IgleOp::LoadGlobal);
        emit_u16(name_pool_idx);
    }

    void store_global(std::uint16_t name_pool_idx) {
        op(IgleOp::StoreGlobal);
        emit_u16(name_pool_idx);
    }

    void add_num() {
        op(IgleOp::AddNum);
    }

    void call_native(std::uint16_t idx) {
        op(IgleOp::CallNative);
        emit_u16(idx);
    }

    void jmp_rel(std::int32_t delta_bytes_from_after_imm) {
        op(IgleOp::Jmp);
        emit_i32(delta_bytes_from_after_imm);
    }

    void jmp_false_rel(std::int32_t delta_bytes_from_after_imm) {
        op(IgleOp::JmpIfFalse);
        emit_i32(delta_bytes_from_after_imm);
    }

    void halt() {
        op(IgleOp::Halt);
    }

    [[nodiscard]] std::vector<std::uint8_t> take() {
        return std::move(code_);
    }

private:
    std::vector<std::uint8_t> code_;
};
