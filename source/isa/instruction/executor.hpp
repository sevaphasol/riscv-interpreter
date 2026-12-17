#pragma once

#include <cstdint>
#include <type_traits>

// TODO: think about removing vm-dependency
#include "../../vm/vm.hpp"

#include "view.hpp"

namespace riscv::isa {

using InstructionExecutor = vm::Result<>(vm::Vm& vm, uint32_t bits);

inline vm::Result<> InvalidInstructionExecutor(vm::Vm&, uint32_t bits) {
  return std::unexpected(vm::Trap{vm::TrapCause::IllegalInstruction, bits});
}

template <auto Operation>
void RegReg(vm::Vm& vm, uint32_t bits) {
  const InstructionView insn(bits);

  const auto lhs = vm.reg_file.Read(insn.Rs1());
  const auto rhs = vm.reg_file.Read(insn.Rs2());

  vm.reg_file.Write(insn.Rd(), Operation(lhs, rhs));
}

template <auto Execute>
vm::Result<> Sequential(vm::Vm& vm, uint32_t bits) {
  if constexpr (std::is_void_v<decltype(Execute(vm, bits))>) {
    Execute(vm, bits);
  } else if (auto result = Execute(vm, bits); !result) {
    return result;
  }

  vm.pc += vm::Vm::kInstructionSize;
  return {};
}

}  // namespace riscv::isa
