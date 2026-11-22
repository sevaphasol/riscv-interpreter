#pragma once

#include "instruction/view.hpp"
#include "instruction/executor.hpp"
#include "opcode_table/table.hpp"

namespace riscv::isa {

class Decoder {
 public:
  InstructionExecutor* Decode(InstructionView view) {
    const Bucket& bucket = opcode_table_.GetBucket(view.Opcode());

    for (const InstructionContext& instr_ctx : bucket) {
      if (instr_ctx.matcher.Match(view)) {
        return instr_ctx.executor;
      }
    }

    return &InvalidInstructionExecutor;
  }

 private:
  OpcodeTable opcode_table_;
};

}  // namespace riscv::isa