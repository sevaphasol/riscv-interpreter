#include "rv32m.hpp"

#include <cstdint>

#include "../../isa/instruction/executor.hpp"
#include "../../isa/opcode_table/table.hpp"

#include "details/arithmetic.hpp"

namespace riscv::ext {

void ExtensionM::Register(isa::OpcodeTable& table) const {
  using isa::RegReg;
  using rv32m::details::DivisionResult;
  using rv32m::details::DivRem;
  using rv32m::details::Mul;
  using rv32m::details::Mulh;
  using rv32m::details::Mulhsu;
  using rv32m::details::Mulhu;

  // clang-format off
  table.Add(MATCH_MUL,    MASK_MUL,    isa::Sequential<RegReg<Mul>>);
  table.Add(MATCH_MULH,   MASK_MULH,   isa::Sequential<RegReg<Mulh>>);
  table.Add(MATCH_MULHSU, MASK_MULHSU, isa::Sequential<RegReg<Mulhsu>>);
  table.Add(MATCH_MULHU,  MASK_MULHU,  isa::Sequential<RegReg<Mulhu>>);

  table.Add(MATCH_DIV,    MASK_DIV,    isa::Sequential<RegReg<DivRem<int32_t,  DivisionResult::Quotient>>>);
  table.Add(MATCH_DIVU,   MASK_DIVU,   isa::Sequential<RegReg<DivRem<uint32_t, DivisionResult::Quotient>>>);
  table.Add(MATCH_REM,    MASK_REM,    isa::Sequential<RegReg<DivRem<int32_t,  DivisionResult::Remainder>>>);
  table.Add(MATCH_REMU,   MASK_REMU,   isa::Sequential<RegReg<DivRem<uint32_t, DivisionResult::Remainder>>>);
  // clang-format on
}

}  // namespace riscv::ext
