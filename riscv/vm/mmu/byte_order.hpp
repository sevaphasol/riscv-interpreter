#pragma once

namespace riscv::vm::mmu {

struct LittleEndian {};

struct BigEndian {};

template <unsigned Bytes, LittleEndian Order>
constexpr unsigned ByteShift(unsigned index) {
  return 8 * index;
}

template <unsigned Bytes, BigEndian Order>
constexpr unsigned ByteShift(unsigned index) {
  return 8 * (Bytes - 1 - index);
}

}  // namespace riscv::vm::mmu
