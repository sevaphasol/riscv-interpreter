#include "m.hpp"

#include <cstdint>
#include <limits>
#include <type_traits>

#include "../isa/instruction/executor.hpp"
#include "../isa/opcode_table/table.hpp"

namespace riscv::ext {

namespace {

uint32_t Mul(uint32_t lhs, uint32_t rhs) {
  return static_cast<uint32_t>(uint64_t{lhs} * rhs);
}

uint32_t HighWord(uint64_t product) {
  return static_cast<uint32_t>(product >> 32);
}

uint32_t Mulh(uint32_t lhs, uint32_t rhs) {
  const auto product =
      int64_t{static_cast<int32_t>(lhs)} * int64_t{static_cast<int32_t>(rhs)};
  return HighWord(static_cast<uint64_t>(product));
}

uint32_t Mulhsu(uint32_t lhs, uint32_t rhs) {
  const auto product = int64_t{static_cast<int32_t>(lhs)} * int64_t{rhs};
  return HighWord(static_cast<uint64_t>(product));
}

uint32_t Mulhu(uint32_t lhs, uint32_t rhs) {
  return HighWord(uint64_t{lhs} * rhs);
}

enum class DivisionResult { Quotient, Remainder };

template <typename Operand, DivisionResult Result>
uint32_t DivRem(uint32_t lhs, uint32_t rhs) {
  constexpr bool kQuotient = Result == DivisionResult::Quotient;
  if (rhs == 0) {
    return kQuotient ? UINT32_MAX : lhs;
  }

  const auto dividend = static_cast<Operand>(lhs);
  const auto divisor = static_cast<Operand>(rhs);
  if constexpr (std::is_signed_v<Operand>) {
    if (dividend == std::numeric_limits<Operand>::min() && divisor == -1) {
      return kQuotient ? lhs : 0u;
    }
  }

  if constexpr (kQuotient) {
    return static_cast<uint32_t>(dividend / divisor);
  } else {
    return static_cast<uint32_t>(dividend % divisor);
  }
}

}  // namespace

void ExtensionM::Register(isa::OpcodeTable& table) const {
  // clang-format off
  table.Add(MATCH_MUL,    MASK_MUL,    isa::Sequential<isa::RegReg<Mul>>);
  table.Add(MATCH_MULH,   MASK_MULH,   isa::Sequential<isa::RegReg<Mulh>>);
  table.Add(MATCH_MULHSU, MASK_MULHSU, isa::Sequential<isa::RegReg<Mulhsu>>);
  table.Add(MATCH_MULHU,  MASK_MULHU,  isa::Sequential<isa::RegReg<Mulhu>>);

  table.Add(MATCH_DIV,    MASK_DIV,    isa::Sequential<isa::RegReg<DivRem<int32_t,  DivisionResult::Quotient>>>);
  table.Add(MATCH_DIVU,   MASK_DIVU,   isa::Sequential<isa::RegReg<DivRem<uint32_t, DivisionResult::Quotient>>>);
  table.Add(MATCH_REM,    MASK_REM,    isa::Sequential<isa::RegReg<DivRem<int32_t,  DivisionResult::Remainder>>>);
  table.Add(MATCH_REMU,   MASK_REMU,   isa::Sequential<isa::RegReg<DivRem<uint32_t, DivisionResult::Remainder>>>);
  // clang-format on
}

}  // namespace riscv::ext
