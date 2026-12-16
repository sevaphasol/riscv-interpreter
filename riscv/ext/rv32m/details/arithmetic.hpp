#pragma once

#include <cstdint>
#include <limits>
#include <type_traits>

namespace riscv::ext::rv32m::details {

constexpr uint32_t Mul(uint32_t lhs, uint32_t rhs) {
  return static_cast<uint32_t>(uint64_t{lhs} * rhs);
}

constexpr uint32_t HighWord(uint64_t product) {
  return static_cast<uint32_t>(product >> 32);
}

constexpr uint32_t Mulh(uint32_t lhs, uint32_t rhs) {
  const auto product =
      int64_t{static_cast<int32_t>(lhs)} * int64_t{static_cast<int32_t>(rhs)};

  return HighWord(static_cast<uint64_t>(product));
}

constexpr uint32_t Mulhsu(uint32_t lhs, uint32_t rhs) {
  const auto product = int64_t{static_cast<int32_t>(lhs)} * int64_t{rhs};

  return HighWord(static_cast<uint64_t>(product));
}

constexpr uint32_t Mulhu(uint32_t lhs, uint32_t rhs) {
  return HighWord(uint64_t{lhs} * rhs);
}

enum class DivisionResult { Quotient, Remainder };

template <typename Operand, DivisionResult Result>
constexpr uint32_t DivRem(uint32_t lhs, uint32_t rhs) {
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

}  // namespace riscv::ext::rv32m::details
