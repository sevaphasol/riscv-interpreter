#include "rv32zbb.hpp"

#include <bit>
#include <cstdint>

#include "../../isa/instruction/executor.hpp"
#include "../../isa/instruction/view.hpp"
#include "../../isa/opcode_table/table.hpp"

#include "details/bits.hpp"

namespace riscv::ext {

namespace {

namespace details = rv32zbb::details;

template <auto Operation>
void RegUnary(vm::Vm& vm, uint32_t bits) {
  const isa::InstructionView insn(bits);

  const auto source = vm.reg_file.Read(insn.Rs1());

  vm.reg_file.Write(insn.Rd(), static_cast<uint32_t>(Operation(source)));
}

void Rori(vm::Vm& vm, uint32_t bits) {
  const isa::InstructionView insn(bits);

  const auto source = vm.reg_file.Read(insn.Rs1());

  vm.reg_file.Write(insn.Rd(), details::Ror(source, insn.Shamt()));
}

}  // namespace

void ExtensionZbb::Register(isa::OpcodeTable& table) const {
  // clang-format off
  table.Add(MATCH_ANDN,        MASK_ANDN,        isa::Sequential<isa::RegReg<details::Andn>>);
  table.Add(MATCH_ORN,         MASK_ORN,         isa::Sequential<isa::RegReg<details::Orn>>);
  table.Add(MATCH_XNOR,        MASK_XNOR,        isa::Sequential<isa::RegReg<details::Xnor>>);

  table.Add(MATCH_CLZ,         MASK_CLZ,         isa::Sequential<RegUnary<std::countl_zero<uint32_t>>>);
  table.Add(MATCH_CTZ,         MASK_CTZ,         isa::Sequential<RegUnary<std::countr_zero<uint32_t>>>);
  table.Add(MATCH_CPOP,        MASK_CPOP,        isa::Sequential<RegUnary<std::popcount<uint32_t>>>);

  table.Add(MATCH_MIN,         MASK_MIN,         isa::Sequential<isa::RegReg<details::Min<int32_t>>>);
  table.Add(MATCH_MINU,        MASK_MINU,        isa::Sequential<isa::RegReg<details::Min<uint32_t>>>);
  table.Add(MATCH_MAX,         MASK_MAX,         isa::Sequential<isa::RegReg<details::Max<int32_t>>>);
  table.Add(MATCH_MAXU,        MASK_MAXU,        isa::Sequential<isa::RegReg<details::Max<uint32_t>>>);

  table.Add(MATCH_SEXT_B,      MASK_SEXT_B,      isa::Sequential<RegUnary<details::SignExtend<int8_t>>>);
  table.Add(MATCH_SEXT_H,      MASK_SEXT_H,      isa::Sequential<RegUnary<details::SignExtend<int16_t>>>);
  table.Add(MATCH_ZEXT_H_RV32, MASK_ZEXT_H_RV32, isa::Sequential<RegUnary<details::ZeroExtendHalfword>>);

  table.Add(MATCH_ROL,         MASK_ROL,         isa::Sequential<isa::RegReg<details::Rol>>);
  table.Add(MATCH_ROR,         MASK_ROR,         isa::Sequential<isa::RegReg<details::Ror>>);
  table.Add(MATCH_RORI_RV32,   MASK_RORI_RV32,   isa::Sequential<Rori>);

  table.Add(MATCH_ORC_B,       MASK_ORC_B,       isa::Sequential<RegUnary<details::OrcB>>);
  table.Add(MATCH_REV8_RV32,   MASK_REV8_RV32,   isa::Sequential<RegUnary<details::Rev8>>);
  // clang-format on
}

}  // namespace riscv::ext
