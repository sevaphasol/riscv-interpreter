#pragma once

#include <cstdint>
#include <cassert>

// TODO: think about removing vm-dependency
#include "../../vm/vm.hpp"

namespace riscv::isa {

using InstructionExecutor = void(vm::Vm& vm, uint32_t bits);

InstructionExecutor InvalidInstructionExecutor;

}  // namespace riscv::isa