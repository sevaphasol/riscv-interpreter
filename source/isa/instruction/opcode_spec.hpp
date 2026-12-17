#pragma once

#include <cstdint>

#include "encoding.out.h"

namespace riscv::isa {

constexpr uint32_t kOpcodeMask = INSN_FIELD_OPCODE;
constexpr uint32_t kOpcodeCount = kOpcodeMask + 1;

}  // namespace riscv::isa
