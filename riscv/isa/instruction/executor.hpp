#pragma once

#include <cstdint>
#include <stdexcept>

// TODO: think about removing vm-dependency
#include "../../vm/vm.hpp"

#include "view.hpp"

namespace riscv::isa {

using InstructionExecutor = void(vm::Vm& vm, uint32_t bits);

inline void InvalidInstructionExecutor(vm::Vm&, uint32_t) {
  throw std::runtime_error("Illegal RISC-V instruction");
}

template <auto Operation>
void RegReg(vm::Vm& vm, uint32_t bits) {
  const InstructionView insn(bits);

  const auto lhs = vm.reg_file.Read(insn.Rs1());
  const auto rhs = vm.reg_file.Read(insn.Rs2());

  vm.reg_file.Write(insn.Rd(), Operation(lhs, rhs));
}

template <InstructionExecutor* Execute>
void Sequential(vm::Vm& vm, uint32_t bits) {
  Execute(vm, bits);
  vm.pc += 4;
}

}  // namespace riscv::isa
