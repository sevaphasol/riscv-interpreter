#pragma once

#include "mmu.hpp"
#include "regs.hpp"

namespace riscv::vm {

struct Vm {
  RegFile reg_file;
  MMU mmu;
  uint32_t pc = 0;
};

}  // namespace riscv::vm
