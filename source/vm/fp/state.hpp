#pragma once

#include "fcsr.hpp"
#include "regs.hpp"

namespace riscv::vm {

struct FpState {
  FpRegFile reg_file;
  Fcsr fcsr;
};

}  // namespace riscv::vm
