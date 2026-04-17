#include "IgleStackVm.h"

#include <cmath>
#include <cstdlib>
#include <cstring>
#include <ostream>
namespace {

std::uint16_t read_le_u16(const std::uint8_t*& p) {
    std::uint16_t v = 0;
    std::memcpy(&v, p, sizeof v);
    p += sizeof v;
    return v;
}

std::int32_t read_le_i32(const std::uint8_t*& p) {
    std::int32_t v = 0;
    std::memcpy(&v, p, sizeof v);
    p += sizeof v;
    return v;
}

double to_number(const DataValue& v) {
    if (std::holds_alternative<std::monostate>(v.storage)) {
        return 0.0;
    }
    if (const auto* d = std::get_if<double>(&v.storage)) {
        return *d;
    }
    if (const auto* i = std::get_if<std::int64_t>(&v.storage)) {
        return static_cast<double>(*i);
    }
    if (const auto* b = std::get_if<bool>(&v.storage)) {
        return *b ? 1.0 : 0.0;
    }
    if (const auto* s = std::get_if<std::string>(&v.storage)) {
        char* end = nullptr;
        const double n = std::strtod(s->c_str(), &end);
        if (end == s->c_str() + s->size()) {
            return n;
        }
    }
    return 0.0;
}

bool is_truthy(const DataValue& v) {
    if (v.is_null()) {
        return false;
    }
    if (const auto* b = std::get_if<bool>(&v.storage)) {
        return *b;
    }
    if (const auto* i = std::get_if<std::int64_t>(&v.storage)) {
        return *i != 0;
    }
    if (const auto* d = std::get_if<double>(&v.storage)) {
        return *d != 0.0 && !std::isnan(*d);
    }
    if (const auto* s = std::get_if<std::string>(&v.storage)) {
        return !s->empty();
    }
    return true;
}

const std::string* const_string_at(const std::vector<DataValue>& pool, std::uint16_t idx) {
    if (idx >= pool.size()) {
        return nullptr;
    }
    return std::get_if<std::string>(&pool[idx].storage);
}

} // namespace

void IgleStackVm::reset_frames(std::size_t root_local_slots) {
    stack_.clear();
    frames_.clear();
    frames_.emplace_back(root_local_slots);
    frame_base_ = 0;
}

void IgleStackVm::push(DataValue v) {
    stack_.push_back(std::move(v));
}

DataValue IgleStackVm::pop() {
    if (stack_.empty()) {
        return {};
    }
    DataValue v = std::move(stack_.back());
    stack_.pop_back();
    return v;
}

DataValue& IgleStackVm::local(std::size_t slot) {
    return frames_.at(frame_base_).locals.at(slot);
}

const DataValue& IgleStackVm::local(std::size_t slot) const {
    return frames_.at(frame_base_).locals.at(slot);
}

bool IgleStackVm::run(ExecutionContext& exec, std::ostream& log, IgleVmState* overlay) {
    if (code_.empty()) {
        log << "[IgleVm] empty code\n";
        return false;
    }

    const std::uint8_t* base = code_.data();
    const std::uint8_t* ip = base;
    const std::uint8_t* end = base + code_.size();

    IgleVmState native_state;
    native_state.vm = this;
    native_state.exec = &exec;
    native_state.log = &log;
    if (overlay) {
        native_state.http = overlay->http;
        native_state.graph_ctx = overlay->graph_ctx;
    }

    auto need = [&](std::size_t n) -> bool {
        if (static_cast<std::size_t>(end - ip) < n) {
            log << "[IgleVm] truncated instruction\n";
            return false;
        }
        return true;
    };

    while (ip < end) {
        const auto op = static_cast<IgleOp>(*ip++);
        switch (op) {
        case IgleOp::Halt:
            return true;

        case IgleOp::Nop:
            break;

        case IgleOp::PushConst: {
            if (!need(2)) {
                return false;
            }
            const auto idx = read_le_u16(ip);
            if (idx >= const_pool_.size()) {
                log << "[IgleVm] PushConst bad pool index\n";
                return false;
            }
            push(const_pool_[idx]);
            break;
        }

        case IgleOp::Pop:
            (void)pop();
            break;

        case IgleOp::Dup:
            if (stack_.empty()) {
                log << "[IgleVm] Dup underflow\n";
                return false;
            }
            push(stack_.back());
            break;

        case IgleOp::LoadLocal: {
            if (!need(2)) {
                return false;
            }
            const auto slot = read_le_u16(ip);
            if (slot >= frames_[frame_base_].locals.size()) {
                log << "[IgleVm] LoadLocal bad slot\n";
                return false;
            }
            push(frames_[frame_base_].locals[slot]);
            break;
        }

        case IgleOp::StoreLocal: {
            if (!need(2)) {
                return false;
            }
            const auto slot = read_le_u16(ip);
            if (slot >= frames_[frame_base_].locals.size()) {
                log << "[IgleVm] StoreLocal bad slot\n";
                return false;
            }
            frames_[frame_base_].locals[slot] = pop();
            break;
        }

        case IgleOp::LoadGlobal: {
            if (!need(2)) {
                return false;
            }
            const auto idx = read_le_u16(ip);
            const std::string* name = const_string_at(const_pool_, idx);
            if (!name) {
                log << "[IgleVm] LoadGlobal bad name\n";
                return false;
            }
            push(exec.get(*name));
            break;
        }

        case IgleOp::StoreGlobal: {
            if (!need(2)) {
                return false;
            }
            const auto idx = read_le_u16(ip);
            const std::string* name = const_string_at(const_pool_, idx);
            if (!name) {
                log << "[IgleVm] StoreGlobal bad name\n";
                return false;
            }
            exec.set_global(*name, pop());
            break;
        }

        case IgleOp::AddNum: {
            const DataValue r = pop();
            const DataValue l = pop();
            DataValue out;
            out.storage = to_number(l) + to_number(r);
            push(std::move(out));
            break;
        }
        case IgleOp::SubNum: {
            const DataValue r = pop();
            const DataValue l = pop();
            DataValue out;
            out.storage = to_number(l) - to_number(r);
            push(std::move(out));
            break;
        }
        case IgleOp::MulNum: {
            const DataValue r = pop();
            const DataValue l = pop();
            DataValue out;
            out.storage = to_number(l) * to_number(r);
            push(std::move(out));
            break;
        }

        case IgleOp::CallNative: {
            if (!need(2)) {
                return false;
            }
            const auto nidx = read_le_u16(ip);
            if (nidx >= natives_.size() || !natives_[nidx]) {
                log << "[IgleVm] CallNative bad index\n";
                return false;
            }
            natives_[nidx](native_state);
            break;
        }

        case IgleOp::Jmp: {
            if (!need(4)) {
                return false;
            }
            const auto delta = read_le_i32(ip);
            const auto cur = ip - base;
            const auto target = static_cast<std::ptrdiff_t>(cur) + delta;
            if (target < 0 || target > static_cast<std::ptrdiff_t>(code_.size())) {
                log << "[IgleVm] Jmp out of range\n";
                return false;
            }
            ip = base + target;
            break;
        }

        case IgleOp::JmpIfFalse: {
            if (!need(4)) {
                return false;
            }
            const auto delta = read_le_i32(ip);
            const DataValue cond = pop();
            if (!is_truthy(cond)) {
                const auto cur = ip - base;
                const auto target = static_cast<std::ptrdiff_t>(cur) + delta;
                if (target < 0 || target > static_cast<std::ptrdiff_t>(code_.size())) {
                    log << "[IgleVm] JmpIfFalse out of range\n";
                    return false;
                }
                ip = base + target;
            }
            break;
        }

        default:
            log << "[IgleVm] unknown opcode\n";
            return false;
        }
    }

    log << "[IgleVm] fell off end of code\n";
    return false;
}
