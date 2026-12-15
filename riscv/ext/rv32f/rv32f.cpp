#include "rv32f.hpp"

#include <cstdint>

#include "../../isa/instruction/executor.hpp"
#include "../../isa/opcode_table/table.hpp"

#include "details/bits.hpp"

namespace riscv::ext {

namespace {

namespace details = rv32f::details;

using details::SignMode;

template <vm::mmu::ByteOrder Order>
void Flw(vm::Vm& vm, uint32_t bits) {
  const isa::InstructionView insn(bits);

  const auto imm = insn.Imm<isa::imm_types::I>();
  const uint32_t address = vm.reg_file.Read(insn.Rs1()) + imm;

  vm.fp.reg_file.Write(insn.Rd(), vm.memory.Load<4, Order>(address));
}

template <vm::mmu::ByteOrder Order>
void Fsw(vm::Vm& vm, uint32_t bits) {
  const isa::InstructionView insn(bits);

  const auto imm = insn.Imm<isa::imm_types::S>();
  const uint32_t address = vm.reg_file.Read(insn.Rs1()) + imm;

  vm.memory.Store<4, Order>(address, vm.fp.reg_file.Read(insn.Rs2()));
}

void FmvXW(vm::Vm& vm, uint32_t bits) {
  const isa::InstructionView insn(bits);

  vm.reg_file.Write(insn.Rd(), vm.fp.reg_file.Read(insn.Rs1()));
}

void FmvWX(vm::Vm& vm, uint32_t bits) {
  const isa::InstructionView insn(bits);

  vm.fp.reg_file.Write(insn.Rd(), vm.reg_file.Read(insn.Rs1()));
}

template <SignMode Mode>
void InjectSign(vm::Vm& vm, uint32_t bits) {
  const isa::InstructionView insn(bits);

  auto& regs = vm.fp.reg_file;

  const auto lhs = regs.Read(insn.Rs1());
  const auto rhs = regs.Read(insn.Rs2());

  regs.Write(insn.Rd(), details::WithSign(lhs, rhs, Mode));
}

void Fclass(vm::Vm& vm, uint32_t bits) {
  const isa::InstructionView insn(bits);

  const auto value = vm.fp.reg_file.Read(insn.Rs1());

  vm.reg_file.Write(insn.Rd(), details::Classify(value));
}

}  // namespace

template <vm::mmu::ByteOrder Order>
void ExtensionF<Order>::Register(isa::OpcodeTable& table) const {
  // clang-format off
  table.Add(MATCH_FLW,       MASK_FLW,       isa::Sequential<Flw<Order>>);
  table.Add(MATCH_FSW,       MASK_FSW,       isa::Sequential<Fsw<Order>>);

  table.Add(MATCH_FMV_X_W,   MASK_FMV_X_W,   isa::Sequential<FmvXW>);
  table.Add(MATCH_FMV_W_X,   MASK_FMV_W_X,   isa::Sequential<FmvWX>);

  table.Add(MATCH_FSGNJ_S,   MASK_FSGNJ_S,   isa::Sequential<InjectSign<SignMode::Copy>>);
  table.Add(MATCH_FSGNJN_S,  MASK_FSGNJN_S,  isa::Sequential<InjectSign<SignMode::Invert>>);
  table.Add(MATCH_FSGNJX_S,  MASK_FSGNJX_S,  isa::Sequential<InjectSign<SignMode::Xor>>);

  table.Add(MATCH_FCLASS_S,  MASK_FCLASS_S,  isa::Sequential<Fclass>);
  // clang-format on
}

template class ExtensionF<vm::mmu::ByteOrder::LittleEndian>;
template class ExtensionF<vm::mmu::ByteOrder::BigEndian>;

}  // namespace riscv::ext
