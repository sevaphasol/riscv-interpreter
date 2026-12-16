#pragma once

#include "opcode_spec.hpp"
#include "field.hpp"

namespace riscv::isa {

namespace imm_types {

struct I {};
struct S {};
struct B {};
struct U {};
struct J {};

}  // namespace imm_types

namespace detail {

template <unsigned Width>
constexpr uint32_t SignExtendImm(uint32_t value) {
  constexpr uint32_t kSign = uint32_t{1} << (Width - 1);
  return (value ^ kSign) - kSign;
}

}  // namespace detail

template <typename ImmType>
constexpr uint32_t ImmGen(uint32_t bits) = delete;

// bits:  31:20     | 19:15 | 14:12  | 11:7 | 6:0
// field: imm[11:0] | rs1   | funct3 | rd   | opcode
template <>
constexpr uint32_t ImmGen<imm_types::I>(uint32_t bits) {
  const auto imm = detail::Field<INSN_FIELD_IMM12>(bits);
  return detail::SignExtendImm<12>(imm);
}

// bits:  31:25     | 24:20 | 19:15 | 14:12  | 11:7     | 6:0
// field: imm[11:5] | rs2   | rs1   | funct3 | imm[4:0] | opcode
template <>
constexpr uint32_t ImmGen<imm_types::S>(uint32_t bits) {
  const auto hi = detail::Field<INSN_FIELD_IMM12HI>(bits);
  const auto lo = detail::Field<INSN_FIELD_IMM12LO>(bits);

  const auto imm_11_5 = hi << 5;
  const auto imm_4_0 = lo;

  const auto imm = imm_11_5 | imm_4_0;
  return detail::SignExtendImm<12>(imm);
}

// clang-format off
// bits:  31      | 30:25     | 24:20 | 19:15 | 14:12  | 11:8     | 7       | 6:0
// field: imm[12] | imm[10:5] | rs2   | rs1   | funct3 | imm[4:1] | imm[11] | opcode
// imm[0] === 0
// clang-format on
template <>
constexpr uint32_t ImmGen<imm_types::B>(uint32_t bits) {
  const auto hi = detail::Field<INSN_FIELD_BIMM12HI>(bits);
  const auto lo = detail::Field<INSN_FIELD_BIMM12LO>(bits);

  const auto imm_12 = (hi >> 6) << 12;
  const auto imm_11 = ((lo & 1u) << 11);
  const auto imm_10_5 = ((hi & 0x3fu) << 5);
  const auto imm_4_1 = (lo & ~1u);
  const auto imm_0 = 0u;

  const auto imm = imm_12 | imm_11 | imm_10_5 | imm_4_1 | imm_0;
  return detail::SignExtendImm<13>(imm);
}

// bits:  31      | 30:21     | 20      | 19:12      | 11:7 | 6:0
// field: imm[20] | imm[10:1] | imm[11] | imm[19:12] | rd   | opcode
// imm[0] === 0
template <>
constexpr uint32_t ImmGen<imm_types::J>(uint32_t bits) {
  const auto full = detail::Field<INSN_FIELD_JIMM20>(bits);

  const auto imm_20 = (full >> 19) << 20;
  const auto imm_19_12 = (full & 0xffu) << 12;
  const auto imm_11 = ((full >> 8) & 1u) << 11;
  const auto imm_10_1 = ((full >> 9) & 0x3ffu) << 1;
  const auto imm_0 = 0u;

  const auto imm = imm_20 | imm_19_12 | imm_11 | imm_10_1 | imm_0;
  return detail::SignExtendImm<21>(imm);
}

// bits:  31:12      | 11:7 | 6:0
// field: imm[31:12] | rd   | opcode
// imm[11:0] === 0
template <>
constexpr uint32_t ImmGen<imm_types::U>(uint32_t bits) {
  const auto imm_31_12 = bits & INSN_FIELD_IMM20;
  const auto imm_11_0 = 0u;

  return imm_31_12 | imm_11_0;
}

}  // namespace riscv::isa
