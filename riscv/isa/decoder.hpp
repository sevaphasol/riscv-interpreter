#pragma once

#include <utility>

#include "instruction/view.hpp"
#include "instruction/executor.hpp"
#include "opcode_table/table.hpp"

namespace riscv::isa {

class Decoder {
 public:
  explicit Decoder(OpcodeTable&& table)
      : opcode_table_(std::move(table)) {
  }

  InstructionExecutor* Decode(InstructionView view) const {
    return opcode_table_.GetBucket(view.Opcode()).Decode(view);
  }

 private:
  OpcodeTable opcode_table_;
};

}  // namespace riscv::isa
