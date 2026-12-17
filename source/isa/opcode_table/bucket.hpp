#pragma once

#include <cstdint>
#include <vector>

#include "instruction_context.hpp"

namespace riscv::isa {

class Bucket {
 public:
  void Add(uint32_t match, uint32_t mask, InstructionExecutor* executor) {
    insns_.push_back({InstructionMatcher(mask, match), executor});
  }

  InstructionExecutor* Decode(InstructionView view) const {
    for (const InstructionContext& insn : insns_) {
      if (insn.matcher.Match(view)) {
        return insn.executor;
      }
    }

    return &InvalidInstructionExecutor;
  }

 private:
  std::vector<InstructionContext> insns_;
};

}  // namespace riscv::isa
