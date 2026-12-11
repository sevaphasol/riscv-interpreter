#pragma once

#include <cstdint>
#include <stdexcept>

// TODO: think about removing vm-dependency
#include "../../vm/vm.hpp"

namespace riscv::isa {

using InstructionExecutor = void(vm::Vm& vm, uint32_t bits);

inline void InvalidInstructionExecutor(vm::Vm&, uint32_t) {
  throw std::runtime_error("Illegal RISC-V instruction");
}

template <InstructionExecutor* Execute>
void Sequential(vm::Vm& vm, uint32_t bits) {
  Execute(vm, bits);
  vm.pc += 4;
}

}  // namespace riscv::isa
