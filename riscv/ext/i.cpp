#include "i.hpp"

#include <cstdint>
#include <functional>
#include <stdexcept>
#include <type_traits>

#include "../isa/instruction/executor.hpp"
#include "../isa/instruction/view.hpp"
#include "../isa/opcode_table/table.hpp"
#include "../vm/trap.hpp"
#include "../vm/vm.hpp"

namespace riscv::ext {

namespace {

template <auto Operation>
void RegReg(vm::Vm& vm, uint32_t bits) {
  const isa::InstructionView insn(bits);
  const auto lhs = vm.reg_file.Read(insn.Rs1());
  const auto rhs = vm.reg_file.Read(insn.Rs2());
  vm.reg_file.Write(insn.Rd(), Operation(lhs, rhs));
}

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

uint32_t Add(uint32_t lhs, uint32_t rhs) {
  return lhs + rhs;
}

uint32_t Sub(uint32_t lhs, uint32_t rhs) {
  return lhs - rhs;
}

uint32_t LessSigned(uint32_t lhs, uint32_t rhs) {
  return static_cast<uint32_t>(static_cast<int32_t>(lhs) <
                               static_cast<int32_t>(rhs));
}

uint32_t LessUnsigned(uint32_t lhs, uint32_t rhs) {
  return static_cast<uint32_t>(lhs < rhs);
}

uint32_t Xor(uint32_t lhs, uint32_t rhs) {
  return lhs ^ rhs;
}

uint32_t Or(uint32_t lhs, uint32_t rhs) {
  return lhs | rhs;
}

uint32_t And(uint32_t lhs, uint32_t rhs) {
  return lhs & rhs;
}

uint32_t ShiftLeft(uint32_t lhs, uint32_t rhs) {
  return lhs << (rhs & 31u);
}

uint32_t ShiftRight(uint32_t lhs, uint32_t rhs) {
  return lhs >> (rhs & 31u);
}

uint32_t ShiftRightSigned(uint32_t lhs, uint32_t rhs) {
  return static_cast<uint32_t>(static_cast<int32_t>(lhs) >> (rhs & 31u));
}

void Lui(vm::Vm& vm, uint32_t bits) {
  const isa::InstructionView insn(bits);
  vm.reg_file.Write(insn.Rd(), insn.Imm<isa::imm_types::U>());
}

void Auipc(vm::Vm& vm, uint32_t bits) {
  const isa::InstructionView insn(bits);
  vm.reg_file.Write(insn.Rd(), vm.pc + insn.Imm<isa::imm_types::U>());
}

void CheckTarget(uint32_t target) {
  if ((target & 3u) != 0) {
    throw std::runtime_error("Misaligned RV32I instruction address");
  }
}

template <typename Compare>
void Branch(vm::Vm& vm, uint32_t bits) {
  const isa::InstructionView insn(bits);
  const auto lhs = vm.reg_file.Read(insn.Rs1());
  const auto rhs = vm.reg_file.Read(insn.Rs2());
  if (!Compare{}(lhs, rhs)) {
    vm.pc += 4;
    return;
  }

  const auto target = vm.pc + insn.Imm<isa::imm_types::B>();
  CheckTarget(target);
  vm.pc = target;
}

void JumpAndLink(vm::Vm& vm, uint8_t rd, uint32_t target) {
  CheckTarget(target);
  vm.reg_file.Write(rd, vm.pc + 4);
  vm.pc = target;
}

void Jal(vm::Vm& vm, uint32_t bits) {
  const isa::InstructionView insn(bits);
  JumpAndLink(vm, insn.Rd(), vm.pc + insn.Imm<isa::imm_types::J>());
}

void Jalr(vm::Vm& vm, uint32_t bits) {
  const isa::InstructionView insn(bits);
  const auto base = vm.reg_file.Read(insn.Rs1());
  const auto target = (base + insn.Imm<isa::imm_types::I>()) & ~1u;
  JumpAndLink(vm, insn.Rd(), target);
}

template <unsigned Bytes, typename Order, bool SignExtend = false>
void Load(vm::Vm& vm, uint32_t bits) {
  const isa::InstructionView insn(bits);
  const uint32_t address =
      vm.reg_file.Read(insn.Rs1()) + insn.Imm<isa::imm_types::I>();

  auto value = vm.memory.Load<Bytes, Order>(address);
  if constexpr (SignExtend) {
    static_assert(Bytes == 1 || Bytes == 2);
    using SignedValue = std::conditional_t<Bytes == 1, int8_t, int16_t>;
    value = static_cast<uint32_t>(static_cast<SignedValue>(value));
  }
  vm.reg_file.Write(insn.Rd(), value);
}

template <unsigned Bytes, typename Order>
void Store(vm::Vm& vm, uint32_t bits) {
  const isa::InstructionView insn(bits);
  const uint32_t address =
      vm.reg_file.Read(insn.Rs1()) + insn.Imm<isa::imm_types::S>();
  vm.memory.Store<Bytes, Order>(address, vm.reg_file.Read(insn.Rs2()));
}

void Fence(vm::Vm&, uint32_t) {
}

void Ecall(vm::Vm&, uint32_t) {
  throw vm::Trap{vm::TrapCause::EnvironmentCall};
}

void Ebreak(vm::Vm&, uint32_t) {
  throw vm::Trap{vm::TrapCause::Breakpoint};
}

}  // namespace

template <typename Order>
void ExtensionI<Order>::Register(isa::OpcodeTable& table) const {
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

  table.Add(MATCH_BEQ,       MASK_BEQ,       Branch<std::equal_to<uint32_t>>);
  table.Add(MATCH_BNE,       MASK_BNE,       Branch<std::not_equal_to<uint32_t>>);
  table.Add(MATCH_BLT,       MASK_BLT,       Branch<std::less<int32_t>>);
  table.Add(MATCH_BGE,       MASK_BGE,       Branch<std::greater_equal<int32_t>>);
  table.Add(MATCH_BLTU,      MASK_BLTU,      Branch<std::less<uint32_t>>);
  table.Add(MATCH_BGEU,      MASK_BGEU,      Branch<std::greater_equal<uint32_t>>);
  table.Add(MATCH_JAL,       MASK_JAL,       Jal);
  table.Add(MATCH_JALR,      MASK_JALR,      Jalr);

  table.Add(MATCH_LB,        MASK_LB,        isa::Sequential<Load<1, Order, true>>);
  table.Add(MATCH_LBU,       MASK_LBU,       isa::Sequential<Load<1, Order>>);
  table.Add(MATCH_LH,        MASK_LH,        isa::Sequential<Load<2, Order, true>>);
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

template class ExtensionI<vm::mmu::LittleEndian>;
template class ExtensionI<vm::mmu::BigEndian>;

}  // namespace riscv::ext
