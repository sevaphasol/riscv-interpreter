#pragma once

#include <cstdint>

#include "view.hpp"

namespace riscv::isa {

class InstructionMatcher {
 public:
  InstructionMatcher(uint64_t mask, uint64_t match)
      : mask_(mask),
        match_(match) {
  }

  bool Match(InstructionView view) const {
    return (view.Bits() & mask_) == match_;
  }

 private:
  uint64_t mask_;
  uint64_t match_;
};

}  // namespace riscv::isa