#pragma once

#include "../isa/opcode_table/table.hpp"

namespace riscv::ext {

class ExtensionI {
 public:
  static void Register(isa::OpcodeTable& table) {
    // clang-format off
    table.Add(MATCH_ADD,       MASK_ADD,       isa::Sequential<RegReg<Add>>);
    table.Add(MATCH_SUB,       MASK_SUB,       isa::Sequential<RegReg<Sub>>);
    table.Add(MATCH_SLT,       MASK_SLT,       isa::Sequential<RegReg<LessSigned>>);
    table.Add(MATCH_SLTU,      MASK_SLTU,      isa::Sequential<RegReg<LessUnsigned>>);
    table.Add(MATCH_XOR,       MASK_XOR,       isa::Sequential<RegReg<Xor>>);
    table.Add(MATCH_OR,        MASK_OR,        isa::Sequential<RegReg<Or>>);
    table.Add(MATCH_AND,       MASK_AND,       isa::Sequential<RegReg<And>>);
    table.Add(MATCH_SLL,       MASK_SLL,       isa::Sequential<RegReg<ShiftLeft>>);
    table.Add(MATCH_SRL,       MASK_SRL,       isa::Sequential<RegReg<ShiftRight>>);
    table.Add(MATCH_SRA,       MASK_SRA,       isa::Sequential<RegReg<ShiftRightSigned>>);

    table.Add(MATCH_ADDI,      MASK_ADDI,      isa::Sequential<RegImm<Add>>);
    table.Add(MATCH_SLTI,      MASK_SLTI,      isa::Sequential<RegImm<LessSigned>>);
    table.Add(MATCH_SLTIU,     MASK_SLTIU,     isa::Sequential<RegImm<LessUnsigned>>);
    table.Add(MATCH_XORI,      MASK_XORI,      isa::Sequential<RegImm<Xor>>);
    table.Add(MATCH_ORI,       MASK_ORI,       isa::Sequential<RegImm<Or>>);
    table.Add(MATCH_ANDI,      MASK_ANDI,      isa::Sequential<RegImm<And>>);
    table.Add(MATCH_SLLI_RV32, MASK_SLLI_RV32, isa::Sequential<ShiftImm<ShiftLeft>>);
    table.Add(MATCH_SRLI_RV32, MASK_SRLI_RV32, isa::Sequential<ShiftImm<ShiftRight>>);
    table.Add(MATCH_SRAI_RV32, MASK_SRAI_RV32, isa::Sequential<ShiftImm<ShiftRightSigned>>);

    table.Add(MATCH_LUI,       MASK_LUI,       isa::Sequential<Lui>);
    table.Add(MATCH_AUIPC,     MASK_AUIPC,     isa::Sequential<Auipc>);
    // clang-format on
  }

 private:
  template <auto Operation>
  static void RegReg(vm::Vm& vm, uint32_t bits) {
    const isa::InstructionView insn(bits);
    const auto lhs = vm.reg_file.Read(insn.Rs1());
    const auto rhs = vm.reg_file.Read(insn.Rs2());
    vm.reg_file.Write(insn.Rd(), Operation(lhs, rhs));
  }

  template <auto Operation>
  static void RegImm(vm::Vm& vm, uint32_t bits) {
    const isa::InstructionView insn(bits);
    const auto lhs = vm.reg_file.Read(insn.Rs1());
    const auto rhs = insn.Imm<isa::imm_types::I>();
    vm.reg_file.Write(insn.Rd(), Operation(lhs, rhs));
  }

  template <auto Operation>
  static void ShiftImm(vm::Vm& vm, uint32_t bits) {
    const isa::InstructionView insn(bits);
    const auto lhs = vm.reg_file.Read(insn.Rs1());
    const auto rhs = insn.Shamt();
    vm.reg_file.Write(insn.Rd(), Operation(lhs, rhs));
  }

  static uint32_t Add(uint32_t lhs, uint32_t rhs) {
    return lhs + rhs;
  }

  static uint32_t Sub(uint32_t lhs, uint32_t rhs) {
    return lhs - rhs;
  }

  static uint32_t LessSigned(uint32_t lhs, uint32_t rhs) {
    return static_cast<uint32_t>(static_cast<int32_t>(lhs) <
                                 static_cast<int32_t>(rhs));
  }

  static uint32_t LessUnsigned(uint32_t lhs, uint32_t rhs) {
    return static_cast<uint32_t>(lhs < rhs);
  }

  static uint32_t Xor(uint32_t lhs, uint32_t rhs) {
    return lhs ^ rhs;
  }

  static uint32_t Or(uint32_t lhs, uint32_t rhs) {
    return lhs | rhs;
  }

  static uint32_t And(uint32_t lhs, uint32_t rhs) {
    return lhs & rhs;
  }

  static uint32_t ShiftLeft(uint32_t lhs, uint32_t rhs) {
    return lhs << (rhs & 31u);
  }

  static uint32_t ShiftRight(uint32_t lhs, uint32_t rhs) {
    return lhs >> (rhs & 31u);
  }

  static uint32_t ShiftRightSigned(uint32_t lhs, uint32_t rhs) {
    return static_cast<uint32_t>(static_cast<int32_t>(lhs) >> (rhs & 31u));
  }

  static void Lui(vm::Vm& vm, uint32_t bits) {
    const isa::InstructionView insn(bits);
    vm.reg_file.Write(insn.Rd(), insn.Imm<isa::imm_types::U>());
  }

  static void Auipc(vm::Vm& vm, uint32_t bits) {
    const isa::InstructionView insn(bits);
    vm.reg_file.Write(insn.Rd(), vm.pc + insn.Imm<isa::imm_types::U>());
  }
};

}  // namespace riscv::ext
