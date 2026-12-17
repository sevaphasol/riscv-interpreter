#include "rv32f.hpp"

#include <cstdint>

#include "../../isa/instruction/executor.hpp"
#include "../../isa/opcode_table/table.hpp"

#include "details/arithmetic.hpp"
#include "details/bits.hpp"

namespace riscv::ext {

namespace {

namespace details = rv32f::details;

using details::FpEnvironment;
using details::SignMode;

template <vm::mmu::ByteOrder Order>
vm::Result<> Flw(vm::Vm& vm, uint32_t bits) {
  const isa::InstructionView insn(bits);

  const auto imm = insn.Imm<isa::imm_types::I>();
  const uint32_t address = vm.reg_file.Read(insn.Rs1()) + imm;

  const auto value = vm.Load<4, Order>(address);
  if (!value) {
    return std::unexpected(value.error());
  }

  vm.fp.reg_file.Write(insn.Rd(), *value);
  return {};
}

template <vm::mmu::ByteOrder Order>
vm::Result<> Fsw(vm::Vm& vm, uint32_t bits) {
  const isa::InstructionView insn(bits);

  const auto imm = insn.Imm<isa::imm_types::S>();
  const uint32_t address = vm.reg_file.Read(insn.Rs1()) + imm;

  return vm.Store<4, Order>(address, vm.fp.reg_file.Read(insn.Rs2()));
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

template <auto Execute, bool Rounded = true>
vm::Result<> Floating(vm::Vm& vm, uint32_t bits) {
  const isa::InstructionView insn(bits);

  const auto mode =
      details::ResolveRoundingMode(Rounded ? insn.Rm() : 0, vm.fp.fcsr);
  if (!mode) {
    return std::unexpected(vm::Trap{vm::TrapCause::IllegalInstruction, bits});
  }

  const FpEnvironment env(vm.fp.fcsr, *mode);

  return isa::Sequential<Execute>(vm, bits);
}

template <auto Operation>
void Binary(vm::Vm& vm, uint32_t bits) {
  const isa::InstructionView insn(bits);

  auto& regs = vm.fp.reg_file;

  const auto result = Operation(float32_t{regs.Read(insn.Rs1())},
                                float32_t{regs.Read(insn.Rs2())});

  regs.Write(insn.Rd(), result.v);
}

void Fsqrt(vm::Vm& vm, uint32_t bits) {
  const isa::InstructionView insn(bits);

  auto& regs = vm.fp.reg_file;

  regs.Write(insn.Rd(), f32_sqrt({regs.Read(insn.Rs1())}).v);
}

template <uint32_t ProductSign, uint32_t AddendSign>
void Fused(vm::Vm& vm, uint32_t bits) {
  const isa::InstructionView insn(bits);

  auto& regs = vm.fp.reg_file;

  const auto lhs = regs.Read(insn.Rs1()) ^ ProductSign;
  const auto rhs = regs.Read(insn.Rs2());
  const auto addend = regs.Read(insn.Rs3()) ^ AddendSign;

  regs.Write(insn.Rd(), f32_mulAdd({lhs}, {rhs}, {addend}).v);
}

template <auto Operation>
void Compare(vm::Vm& vm, uint32_t bits) {
  const isa::InstructionView insn(bits);

  const auto& regs = vm.fp.reg_file;

  const bool result = Operation(float32_t{regs.Read(insn.Rs1())},
                                float32_t{regs.Read(insn.Rs2())});

  vm.reg_file.Write(insn.Rd(), result ? 1u : 0u);
}

template <auto Operation>
void ToInteger(vm::Vm& vm, uint32_t bits) {
  const isa::InstructionView insn(bits);

  const float32_t value{vm.fp.reg_file.Read(insn.Rs1())};
  const auto result = Operation(value, softfloat_roundingMode, true);

  vm.reg_file.Write(insn.Rd(), static_cast<uint32_t>(result));
}

template <auto Operation>
void FromInteger(vm::Vm& vm, uint32_t bits) {
  const isa::InstructionView insn(bits);

  const auto value = vm.reg_file.Read(insn.Rs1());
  const auto result = Operation(value).v;

  vm.fp.reg_file.Write(insn.Rd(), result);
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

  table.Add(MATCH_FADD_S,    MASK_FADD_S,    Floating<Binary<f32_add>>);
  table.Add(MATCH_FSUB_S,    MASK_FSUB_S,    Floating<Binary<f32_sub>>);
  table.Add(MATCH_FMUL_S,    MASK_FMUL_S,    Floating<Binary<f32_mul>>);
  table.Add(MATCH_FDIV_S,    MASK_FDIV_S,    Floating<Binary<f32_div>>);
  table.Add(MATCH_FSQRT_S,   MASK_FSQRT_S,   Floating<Fsqrt>);

  table.Add(MATCH_FMADD_S,   MASK_FMADD_S,   Floating<Fused<0, 0>>);
  table.Add(MATCH_FMSUB_S,   MASK_FMSUB_S,   Floating<Fused<0, details::kSign>>);
  table.Add(MATCH_FNMSUB_S,  MASK_FNMSUB_S,  Floating<Fused<details::kSign, 0>>);
  table.Add(MATCH_FNMADD_S,  MASK_FNMADD_S,  Floating<Fused<details::kSign, details::kSign>>);

  table.Add(MATCH_FEQ_S,     MASK_FEQ_S,     Floating<Compare<f32_eq>, false>);
  table.Add(MATCH_FLT_S,     MASK_FLT_S,     Floating<Compare<f32_lt>, false>);
  table.Add(MATCH_FLE_S,     MASK_FLE_S,     Floating<Compare<f32_le>, false>);

  table.Add(MATCH_FMIN_S,    MASK_FMIN_S,    Floating<Binary<details::Minimum>, false>);
  table.Add(MATCH_FMAX_S,    MASK_FMAX_S,    Floating<Binary<details::Maximum>, false>);

  table.Add(MATCH_FCVT_W_S,  MASK_FCVT_W_S,  Floating<ToInteger<f32_to_i32>>);
  table.Add(MATCH_FCVT_WU_S, MASK_FCVT_WU_S, Floating<ToInteger<f32_to_ui32>>);
  table.Add(MATCH_FCVT_S_W,  MASK_FCVT_S_W,  Floating<FromInteger<i32_to_f32>>);
  table.Add(MATCH_FCVT_S_WU, MASK_FCVT_S_WU, Floating<FromInteger<ui32_to_f32>>);
  // clang-format on
}

template class ExtensionF<vm::mmu::ByteOrder::LittleEndian>;
template class ExtensionF<vm::mmu::ByteOrder::BigEndian>;

}  // namespace riscv::ext
