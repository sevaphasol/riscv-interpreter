#pragma once

#include <cstdint>

#include "opcode_spec.hpp"

namespace riscv::isa {

class InstructionView {
 public:
  explicit InstructionView(uint64_t bits)
      : bits_(bits) {
  }

  uint64_t Bits() {
    return bits_;
  }

  uint8_t Opcode() {
    return bits_ & kOpcodeMask;
  }

 private:
  uint64_t bits_;
};

}  // namespace riscv::isa