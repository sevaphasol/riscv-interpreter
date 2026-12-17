#pragma once

#include <cstdint>

namespace riscv::ext::rv32i::details {

constexpr uint32_t Add(uint32_t lhs, uint32_t rhs) {
  return lhs + rhs;
}

constexpr uint32_t Sub(uint32_t lhs, uint32_t rhs) {
  return lhs - rhs;
}

constexpr uint32_t LessSigned(uint32_t lhs, uint32_t rhs) {
  return static_cast<uint32_t>(static_cast<int32_t>(lhs) <
                               static_cast<int32_t>(rhs));
}

constexpr uint32_t LessUnsigned(uint32_t lhs, uint32_t rhs) {
  return static_cast<uint32_t>(lhs < rhs);
}

constexpr uint32_t Xor(uint32_t lhs, uint32_t rhs) {
  return lhs ^ rhs;
}

constexpr uint32_t Or(uint32_t lhs, uint32_t rhs) {
  return lhs | rhs;
}

constexpr uint32_t And(uint32_t lhs, uint32_t rhs) {
  return lhs & rhs;
}

constexpr uint32_t ShiftLeft(uint32_t lhs, uint32_t rhs) {
  return lhs << (rhs & 31u);
}

constexpr uint32_t ShiftRight(uint32_t lhs, uint32_t rhs) {
  return lhs >> (rhs & 31u);
}

constexpr uint32_t ShiftRightSigned(uint32_t lhs, uint32_t rhs) {
  return static_cast<uint32_t>(static_cast<int32_t>(lhs) >> (rhs & 31u));
}

}  // namespace riscv::ext::rv32i::details
