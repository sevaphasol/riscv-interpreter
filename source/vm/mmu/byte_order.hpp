#pragma once

namespace riscv::vm::mmu {

enum class ByteOrder {
  LittleEndian,
  BigEndian,
};

template <unsigned Bytes, ByteOrder Order>
  requires(Order == ByteOrder::LittleEndian)
constexpr unsigned ByteShift(unsigned index) {
  return 8 * index;
}

template <unsigned Bytes, ByteOrder Order>
  requires(Order == ByteOrder::BigEndian)
constexpr unsigned ByteShift(unsigned index) {
  return 8 * (Bytes - 1 - index);
}

}  // namespace riscv::vm::mmu
