#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "byte_order.hpp"

namespace riscv::vm::mmu {

template <unsigned Bytes>
concept AccessSize = Bytes == 1 || Bytes == 2 || Bytes == 4;

class AddressSpace {
 public:
  AddressSpace() = default;
  AddressSpace(uint32_t base, std::size_t size);
  AddressSpace(AddressSpace&&) noexcept = default;
  AddressSpace& operator=(AddressSpace&&) noexcept = default;

  void ReadBytes(uint32_t address, std::span<uint8_t> output) const;
  void WriteBytes(uint32_t address, std::span<const uint8_t> input);

  template <unsigned Bytes, typename Order = LittleEndian>
    requires AccessSize<Bytes>
  uint32_t Load(uint32_t address) const;

  template <unsigned Bytes, typename Order = LittleEndian>
    requires AccessSize<Bytes>
  void Store(uint32_t address, uint32_t value);

 private:
  std::size_t CheckedOffset(uint32_t address, std::size_t size) const;

  uint32_t base_ = 0;
  std::vector<uint8_t> bytes_;
};

}  // namespace riscv::vm::mmu
