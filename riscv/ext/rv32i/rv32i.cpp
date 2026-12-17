#include "rv32i.hpp"

#include <cstdint>
#include <functional>

#include "../../isa/instruction/executor.hpp"
#include "../../isa/instruction/view.hpp"
#include "../../isa/opcode_table/table.hpp"
#include "../../vm/trap.hpp"
#include "../../vm/vm.hpp"

#include "details/arithmetic.hpp"

namespace riscv::ext {

namespace {

namespace details = rv32i::details;

using isa::RegReg;

template <auto Operation>
void RegImm(vm::Vm& vm, uint32_t bits) {
  const isa::InstructionView insn(bits);

  const auto lhs = vm.reg_file.Read(insn.Rs1());
  const auto rhs = insn.Imm<isa::imm_types::I>();

  vm.reg_file.Write(insn.Rd(), Operation(lhs, rhs));
}

template <auto Operation>
void ShiftImm(vm::Vm& vm, uint32_t bits) {
  const isa::InstructionView insn(bits);

  const auto lhs = vm.reg_file.Read(insn.Rs1());
  const auto rhs = insn.Shamt();

  vm.reg_file.Write(insn.Rd(), Operation(lhs, rhs));
}

void Lui(vm::Vm& vm, uint32_t bits) {
  const isa::InstructionView insn(bits);

  vm.reg_file.Write(insn.Rd(), insn.Imm<isa::imm_types::U>());
}

void Auipc(vm::Vm& vm, uint32_t bits) {
  const isa::InstructionView insn(bits);

  vm.reg_file.Write(insn.Rd(), vm.pc + insn.Imm<isa::imm_types::U>());
}

template <typename Compare>
vm::Result<> Branch(vm::Vm& vm, uint32_t bits) {
  const isa::InstructionView insn(bits);

  const auto lhs = vm.reg_file.Read(insn.Rs1());
  const auto rhs = vm.reg_file.Read(insn.Rs2());

  if (!Compare{}(lhs, rhs)) {
    vm.pc += vm::Vm::kInstructionSize;
    return {};
  }

  const auto target = vm.pc + insn.Imm<isa::imm_types::B>();
  if (auto aligned = vm::Vm::CheckTarget(target); !aligned) {
    return aligned;
  }

  vm.pc = target;
  return {};
}

vm::Result<> JumpAndLink(vm::Vm& vm, uint8_t rd, uint32_t target) {
  if (auto aligned = vm::Vm::CheckTarget(target); !aligned) {
    return aligned;
  }

  vm.reg_file.Write(rd, vm.pc + vm::Vm::kInstructionSize);
  vm.pc = target;
  return {};
}

vm::Result<> Jal(vm::Vm& vm, uint32_t bits) {
  const isa::InstructionView insn(bits);

  return JumpAndLink(vm, insn.Rd(), vm.pc + insn.Imm<isa::imm_types::J>());
}

vm::Result<> Jalr(vm::Vm& vm, uint32_t bits) {
  const isa::InstructionView insn(bits);

  const auto base = vm.reg_file.Read(insn.Rs1());
  const auto target = (base + insn.Imm<isa::imm_types::I>()) & ~1u;

  return JumpAndLink(vm, insn.Rd(), target);
}

template <unsigned Bytes, vm::mmu::ByteOrder Order, typename Casted = uint32_t>
vm::Result<> Load(vm::Vm& vm, uint32_t bits) {
  const isa::InstructionView insn(bits);

  const auto imm = insn.Imm<isa::imm_types::I>();
  const uint32_t address = vm.reg_file.Read(insn.Rs1()) + imm;

  const auto value = vm.Load<Bytes, Order>(address);
  if (!value) {
    return std::unexpected(value.error());
  }

  auto casted = static_cast<uint32_t>(static_cast<Casted>(*value));

  vm.reg_file.Write(insn.Rd(), casted);
  return {};
}

template <unsigned Bytes, vm::mmu::ByteOrder Order>
vm::Result<> Store(vm::Vm& vm, uint32_t bits) {
  const isa::InstructionView insn(bits);

  const auto imm = insn.Imm<isa::imm_types::S>();
  const uint32_t address = vm.reg_file.Read(insn.Rs1()) + imm;

  return vm.Store<Bytes, Order>(address, vm.reg_file.Read(insn.Rs2()));
}

void Fence(vm::Vm&, uint32_t) {
}

vm::Result<> Ecall(vm::Vm&, uint32_t) {
  return std::unexpected(vm::Trap{vm::TrapCause::EnvironmentCall});
}

vm::Result<> Ebreak(vm::Vm&, uint32_t) {
  return std::unexpected(vm::Trap{vm::TrapCause::Breakpoint});
}

}  // namespace

template <vm::mmu::ByteOrder Order>
void ExtensionI<Order>::Register(isa::OpcodeTable& table) const {
  // clang-format off
  table.Add(MATCH_ADD,       MASK_ADD,       isa::Sequential<RegReg<details::Add>>);
  table.Add(MATCH_SUB,       MASK_SUB,       isa::Sequential<RegReg<details::Sub>>);
  table.Add(MATCH_SLT,       MASK_SLT,       isa::Sequential<RegReg<details::LessSigned>>);
  table.Add(MATCH_SLTU,      MASK_SLTU,      isa::Sequential<RegReg<details::LessUnsigned>>);
  table.Add(MATCH_XOR,       MASK_XOR,       isa::Sequential<RegReg<details::Xor>>);
  table.Add(MATCH_OR,        MASK_OR,        isa::Sequential<RegReg<details::Or>>);
  table.Add(MATCH_AND,       MASK_AND,       isa::Sequential<RegReg<details::And>>);
  table.Add(MATCH_SLL,       MASK_SLL,       isa::Sequential<RegReg<details::ShiftLeft>>);
  table.Add(MATCH_SRL,       MASK_SRL,       isa::Sequential<RegReg<details::ShiftRight>>);
  table.Add(MATCH_SRA,       MASK_SRA,       isa::Sequential<RegReg<details::ShiftRightSigned>>);

  table.Add(MATCH_ADDI,      MASK_ADDI,      isa::Sequential<RegImm<details::Add>>);
  table.Add(MATCH_SLTI,      MASK_SLTI,      isa::Sequential<RegImm<details::LessSigned>>);
  table.Add(MATCH_SLTIU,     MASK_SLTIU,     isa::Sequential<RegImm<details::LessUnsigned>>);
  table.Add(MATCH_XORI,      MASK_XORI,      isa::Sequential<RegImm<details::Xor>>);
  table.Add(MATCH_ORI,       MASK_ORI,       isa::Sequential<RegImm<details::Or>>);
  table.Add(MATCH_ANDI,      MASK_ANDI,      isa::Sequential<RegImm<details::And>>);
  table.Add(MATCH_SLLI_RV32, MASK_SLLI_RV32, isa::Sequential<ShiftImm<details::ShiftLeft>>);
  table.Add(MATCH_SRLI_RV32, MASK_SRLI_RV32, isa::Sequential<ShiftImm<details::ShiftRight>>);
  table.Add(MATCH_SRAI_RV32, MASK_SRAI_RV32, isa::Sequential<ShiftImm<details::ShiftRightSigned>>);

  table.Add(MATCH_LUI,       MASK_LUI,       isa::Sequential<Lui>);
  table.Add(MATCH_AUIPC,     MASK_AUIPC,     isa::Sequential<Auipc>);

  table.Add(MATCH_BEQ,       MASK_BEQ,       Branch<std::equal_to<uint32_t>>);
  table.Add(MATCH_BNE,       MASK_BNE,       Branch<std::not_equal_to<uint32_t>>);
  table.Add(MATCH_BLT,       MASK_BLT,       Branch<std::less<int32_t>>);
  table.Add(MATCH_BGE,       MASK_BGE,       Branch<std::greater_equal<int32_t>>);
  table.Add(MATCH_BLTU,      MASK_BLTU,      Branch<std::less<uint32_t>>);
  table.Add(MATCH_BGEU,      MASK_BGEU,      Branch<std::greater_equal<uint32_t>>);

  table.Add(MATCH_JAL,       MASK_JAL,       Jal);
  table.Add(MATCH_JALR,      MASK_JALR,      Jalr);

  table.Add(MATCH_LB,        MASK_LB,        isa::Sequential<Load<1, Order, int8_t>>);
  table.Add(MATCH_LBU,       MASK_LBU,       isa::Sequential<Load<1, Order>>);
  table.Add(MATCH_LH,        MASK_LH,        isa::Sequential<Load<2, Order, int16_t>>);
  table.Add(MATCH_LHU,       MASK_LHU,       isa::Sequential<Load<2, Order>>);
  table.Add(MATCH_LW,        MASK_LW,        isa::Sequential<Load<4, Order>>);

  table.Add(MATCH_SB,        MASK_SB,        isa::Sequential<Store<1, Order>>);
  table.Add(MATCH_SH,        MASK_SH,        isa::Sequential<Store<2, Order>>);
  table.Add(MATCH_SW,        MASK_SW,        isa::Sequential<Store<4, Order>>);

  table.Add(MATCH_FENCE,     MASK_FENCE,     isa::Sequential<Fence>);
  table.Add(MATCH_ECALL,     MASK_ECALL,     Ecall);
  table.Add(MATCH_EBREAK,    MASK_EBREAK,    Ebreak);
  // clang-format on
}

template class ExtensionI<vm::mmu::ByteOrder::LittleEndian>;
template class ExtensionI<vm::mmu::ByteOrder::BigEndian>;

}  // namespace riscv::ext
