#include "zbb.hpp"

#include <algorithm>
#include <bit>
#include <cstdint>

#include "../isa/instruction/executor.hpp"
#include "../isa/instruction/view.hpp"
#include "../isa/opcode_table/table.hpp"

namespace riscv::ext {

namespace {

template <auto Operation>
void RegUnary(vm::Vm& vm, uint32_t bits) {
  const isa::InstructionView insn(bits);
  const auto source = vm.reg_file.Read(insn.Rs1());
  vm.reg_file.Write(insn.Rd(), static_cast<uint32_t>(Operation(source)));
}

uint32_t Andn(uint32_t lhs, uint32_t rhs) {
  return lhs & ~rhs;
}

uint32_t Orn(uint32_t lhs, uint32_t rhs) {
  return lhs | ~rhs;
}

uint32_t Xnor(uint32_t lhs, uint32_t rhs) {
  return ~(lhs ^ rhs);
}

template <typename Operand>
uint32_t Min(uint32_t lhs, uint32_t rhs) {
  return static_cast<uint32_t>(
      std::min(static_cast<Operand>(lhs), static_cast<Operand>(rhs)));
}

template <typename Operand>
uint32_t Max(uint32_t lhs, uint32_t rhs) {
  return static_cast<uint32_t>(
      std::max(static_cast<Operand>(lhs), static_cast<Operand>(rhs)));
}

template <typename Narrow>
uint32_t SignExtend(uint32_t source) {
  return static_cast<uint32_t>(static_cast<Narrow>(source));
}

uint32_t ZeroExtendHalfword(uint32_t source) {
  return static_cast<uint16_t>(source);
}

uint32_t Rol(uint32_t source, uint32_t amount) {
  return std::rotl(source, static_cast<int>(amount & 31u));
}

uint32_t Ror(uint32_t source, uint32_t amount) {
  return std::rotr(source, static_cast<int>(amount & 31u));
}

void Rori(vm::Vm& vm, uint32_t bits) {
  const isa::InstructionView insn(bits);
  const auto source = vm.reg_file.Read(insn.Rs1());
  vm.reg_file.Write(insn.Rd(), Ror(source, insn.Shamt()));
}

uint32_t OrcB(uint32_t source) {
  uint32_t result = 0;
  for (unsigned shift = 0; shift < 32; shift += 8) {
    const auto mask = 0xffu << shift;
    if ((source & mask) != 0) {
      result |= mask;
    }
  }
  return result;
}

uint32_t Rev8(uint32_t source) {
  uint32_t result = 0;
  for (unsigned byte = 0; byte < 4; ++byte) {
    result = (result << 8) | (source & 0xffu);
    source >>= 8;
  }
  return result;
}

}  // namespace

void ExtensionZbb::Register(isa::OpcodeTable& table) const {
  // clang-format off
  table.Add(MATCH_ANDN,        MASK_ANDN,        isa::Sequential<isa::RegReg<Andn>>);
  table.Add(MATCH_ORN,         MASK_ORN,         isa::Sequential<isa::RegReg<Orn>>);
  table.Add(MATCH_XNOR,        MASK_XNOR,        isa::Sequential<isa::RegReg<Xnor>>);

  table.Add(MATCH_CLZ,         MASK_CLZ,         isa::Sequential<RegUnary<std::countl_zero<uint32_t>>>);
  table.Add(MATCH_CTZ,         MASK_CTZ,         isa::Sequential<RegUnary<std::countr_zero<uint32_t>>>);
  table.Add(MATCH_CPOP,        MASK_CPOP,        isa::Sequential<RegUnary<std::popcount<uint32_t>>>);

  table.Add(MATCH_MIN,         MASK_MIN,         isa::Sequential<isa::RegReg<Min<int32_t>>>);
  table.Add(MATCH_MINU,        MASK_MINU,        isa::Sequential<isa::RegReg<Min<uint32_t>>>);
  table.Add(MATCH_MAX,         MASK_MAX,         isa::Sequential<isa::RegReg<Max<int32_t>>>);
  table.Add(MATCH_MAXU,        MASK_MAXU,        isa::Sequential<isa::RegReg<Max<uint32_t>>>);

  table.Add(MATCH_SEXT_B,      MASK_SEXT_B,      isa::Sequential<RegUnary<SignExtend<int8_t>>>);
  table.Add(MATCH_SEXT_H,      MASK_SEXT_H,      isa::Sequential<RegUnary<SignExtend<int16_t>>>);
  table.Add(MATCH_ZEXT_H_RV32, MASK_ZEXT_H_RV32, isa::Sequential<RegUnary<ZeroExtendHalfword>>);

  table.Add(MATCH_ROL,         MASK_ROL,         isa::Sequential<isa::RegReg<Rol>>);
  table.Add(MATCH_ROR,         MASK_ROR,         isa::Sequential<isa::RegReg<Ror>>);
  table.Add(MATCH_RORI_RV32,   MASK_RORI_RV32,   isa::Sequential<Rori>);

  table.Add(MATCH_ORC_B,       MASK_ORC_B,       isa::Sequential<RegUnary<OrcB>>);
  table.Add(MATCH_REV8_RV32,   MASK_REV8_RV32,   isa::Sequential<RegUnary<Rev8>>);
  // clang-format on
}

}  // namespace riscv::ext
