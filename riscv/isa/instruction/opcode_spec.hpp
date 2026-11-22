#pragma once

#include <cstdint>

namespace riscv::isa {

constexpr uint32_t kOpcodeCount = 1u << 7;          // 128
constexpr uint32_t kOpcodeMask = kOpcodeCount - 1;  // 0x7F

}  // namespace riscv::isa