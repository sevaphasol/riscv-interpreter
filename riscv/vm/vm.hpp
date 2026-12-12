#pragma once

#include "mmu/address_space.hpp"
#include "regs.hpp"

namespace riscv::vm {

struct Vm {
  RegFile reg_file;
  mmu::AddressSpace memory;
  uint32_t pc = 0;
};

}  // namespace riscv::vm
