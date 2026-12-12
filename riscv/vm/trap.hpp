#pragma once

namespace riscv::vm {

enum class TrapCause {
  EnvironmentCall,
  Breakpoint,
};

struct Trap {
  TrapCause cause;
};

}  // namespace riscv::vm
