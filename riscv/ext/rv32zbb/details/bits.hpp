#pragma once

#include <algorithm>
#include <bit>
#include <cstdint>

namespace riscv::ext::rv32zbb::details {

constexpr uint32_t Andn(uint32_t lhs, uint32_t rhs) {
  return lhs & ~rhs;
}

constexpr uint32_t Orn(uint32_t lhs, uint32_t rhs) {
  return lhs | ~rhs;
}

constexpr uint32_t Xnor(uint32_t lhs, uint32_t rhs) {
  return ~(lhs ^ rhs);
}

template <typename Operand>
constexpr uint32_t Min(uint32_t lhs, uint32_t rhs) {
  return static_cast<uint32_t>(
      std::min(static_cast<Operand>(lhs), static_cast<Operand>(rhs)));
}

template <typename Operand>
constexpr uint32_t Max(uint32_t lhs, uint32_t rhs) {
  return static_cast<uint32_t>(
      std::max(static_cast<Operand>(lhs), static_cast<Operand>(rhs)));
}

template <typename Narrow>
constexpr uint32_t SignExtend(uint32_t source) {
  return static_cast<uint32_t>(static_cast<Narrow>(source));
}

constexpr uint32_t ZeroExtendHalfword(uint32_t source) {
  return static_cast<uint16_t>(source);
}

constexpr uint32_t Rol(uint32_t source, uint32_t amount) {
  return std::rotl(source, static_cast<int>(amount & 31u));
}

constexpr uint32_t Ror(uint32_t source, uint32_t amount) {
  return std::rotr(source, static_cast<int>(amount & 31u));
}

constexpr uint32_t OrcB(uint32_t source) {
  uint32_t result = 0;

  for (unsigned shift = 0; shift < 32; shift += 8) {
    const auto mask = 0xffu << shift;

    if ((source & mask) != 0) {
      result |= mask;
    }
  }

  return result;
}

constexpr uint32_t Rev8(uint32_t source) {
  uint32_t result = 0;

  for (unsigned byte = 0; byte < 4; ++byte) {
    result = (result << 8) | (source & 0xffu);
    source >>= 8;
  }

  return result;
}

}  // namespace riscv::ext::rv32zbb::details
