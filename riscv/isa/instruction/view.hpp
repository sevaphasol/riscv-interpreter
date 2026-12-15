#pragma once

#include <cstdint>

#include "immediate_generator.hpp"
#include "opcode_spec.hpp"
#include "field.hpp"

namespace riscv::isa {

class InstructionView {
 public:
  explicit constexpr InstructionView(uint64_t bits)
      : bits_(bits) {
  }

  constexpr uint32_t Bits() const {
    return bits_;
  }

  constexpr uint8_t Opcode() const {
    return bits_ & kOpcodeMask;
  }

  constexpr uint8_t Rs1() const {
    return detail::Field<INSN_FIELD_RS1>(bits_);
  }

  constexpr uint8_t Rs2() const {
    return detail::Field<INSN_FIELD_RS2>(bits_);
  }

  constexpr uint8_t Rs3() const {
    return detail::Field<INSN_FIELD_RS3>(bits_);
  }

  constexpr uint8_t Rm() const {
    return detail::Field<INSN_FIELD_RM>(bits_);
  }

  constexpr uint8_t Rd() const {
    return detail::Field<INSN_FIELD_RD>(bits_);
  }

  constexpr uint8_t Shamt() const {
    return detail::Field<INSN_FIELD_SHAMTW>(bits_);
  }

  template <typename ImmType>
  constexpr uint32_t Imm() const {
    return ImmGen<ImmType>(bits_);
  }

 private:
  uint32_t bits_;
};

}  // namespace riscv::isa
