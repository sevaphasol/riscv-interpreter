#pragma once

#include <cstdint>

namespace riscv::ext::rv32f::details {

constexpr uint32_t kSign = 1u << 31;
constexpr uint32_t kExponent = 0x7f800000u;
constexpr uint32_t kFraction = 0x007fffffu;
constexpr uint32_t kQuietBit = 1u << 22;
constexpr uint32_t kCanonicalNaN = kExponent | kQuietBit;

enum FloatClass : uint32_t {
  kNegativeInfinity = 1u << 0,
  kNegativeNormal = 1u << 1,
  kNegativeSubnormal = 1u << 2,
  kNegativeZero = 1u << 3,
  kPositiveZero = 1u << 4,
  kPositiveSubnormal = 1u << 5,
  kPositiveNormal = 1u << 6,
  kPositiveInfinity = 1u << 7,
  kSignalingNaN = 1u << 8,
  kQuietNaN = 1u << 9,
};

constexpr FloatClass Classify(uint32_t bits) {
  const bool negative = (bits & kSign) != 0;
  const auto exponent = bits & kExponent;
  const auto fraction = bits & kFraction;

  if (exponent == kExponent) {
    if (fraction == 0) {
      return negative ? kNegativeInfinity : kPositiveInfinity;
    }

    return (fraction & kQuietBit) != 0 ? kQuietNaN : kSignalingNaN;
  }

  if (exponent == 0) {
    if (fraction == 0) {
      return negative ? kNegativeZero : kPositiveZero;
    }

    return negative ? kNegativeSubnormal : kPositiveSubnormal;
  }

  return negative ? kNegativeNormal : kPositiveNormal;
}

enum class SignMode { Copy, Invert, Xor };

constexpr uint32_t WithSign(uint32_t lhs, uint32_t rhs, SignMode mode) {
  auto sign = rhs & kSign;

  if (mode == SignMode::Invert) {
    sign ^= kSign;
  } else if (mode == SignMode::Xor) {
    sign ^= lhs & kSign;
  }

  return (lhs & ~kSign) | sign;
}

}  // namespace riscv::ext::rv32f::details
