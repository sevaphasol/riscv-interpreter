#pragma once

#include <cstdint>
#include <expected>

namespace riscv::vm {

enum class TrapCause {
  EnvironmentCall,
  Breakpoint,
  IllegalInstruction,
  InstructionAddressMisaligned,
  InstructionAccessFault,
  LoadAccessFault,
  StoreAccessFault,
};

struct Trap {
  TrapCause cause;
  uint32_t value = 0;
};

template <typename T = void>
using Result = std::expected<T, Trap>;

}  // namespace riscv::vm
