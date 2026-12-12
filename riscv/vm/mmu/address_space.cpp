#include "address_space.hpp"

#include <algorithm>
#include <array>
#include <stdexcept>

namespace riscv::vm::mmu {

namespace {

constexpr uint64_t kAddressLimit = uint64_t{1} << 32;

std::size_t CheckedSize(uint32_t base, std::size_t size) {
  if (size == 0 || size > kAddressLimit - base) {
    throw std::invalid_argument("Invalid RV32 memory range");
  }

  return size;
}

}  // namespace

AddressSpace::AddressSpace(uint32_t base, std::size_t size)
    : base_(base),
      bytes_(CheckedSize(base, size)) {
}

std::size_t AddressSpace::CheckedOffset(uint32_t address,
                                        std::size_t size) const {
  if (address < base_) {
    throw std::out_of_range("RV32 memory access is outside the buffer");
  }

  const std::size_t offset = address - base_;

  if (offset > bytes_.size() || size > bytes_.size() - offset) {
    throw std::out_of_range("RV32 memory access is outside the buffer");
  }

  return offset;
}

void AddressSpace::ReadBytes(uint32_t address,
                             std::span<uint8_t> output) const {
  if (!output.empty()) {
    const auto offset = CheckedOffset(address, output.size());
    std::copy_n(bytes_.data() + offset, output.size(), output.begin());
  }
}

void AddressSpace::WriteBytes(uint32_t address,
                              std::span<const uint8_t> input) {
  if (!input.empty()) {
    const auto offset = CheckedOffset(address, input.size());
    std::copy(input.begin(), input.end(), bytes_.data() + offset);
  }
}

template <unsigned Bytes, typename Order>
  requires AccessSize<Bytes>
uint32_t AddressSpace::Load(uint32_t address) const {
  std::array<uint8_t, Bytes> data;
  ReadBytes(address, data);
  uint32_t value = 0;
  for (unsigned i = 0; i < Bytes; ++i) {
    value |= uint32_t{data[i]} << ByteShift<Bytes, Order{}>(i);
  }
  return value;
}

template <unsigned Bytes, typename Order>
  requires AccessSize<Bytes>
void AddressSpace::Store(uint32_t address, uint32_t value) {
  std::array<uint8_t, Bytes> data;
  for (unsigned i = 0; i < Bytes; ++i) {
    data[i] = static_cast<uint8_t>(value >> ByteShift<Bytes, Order{}>(i));
  }
  WriteBytes(address, data);
}

template uint32_t AddressSpace::Load<1, LittleEndian>(uint32_t) const;
template uint32_t AddressSpace::Load<2, LittleEndian>(uint32_t) const;
template uint32_t AddressSpace::Load<4, LittleEndian>(uint32_t) const;
template void AddressSpace::Store<1, LittleEndian>(uint32_t, uint32_t);
template void AddressSpace::Store<2, LittleEndian>(uint32_t, uint32_t);
template void AddressSpace::Store<4, LittleEndian>(uint32_t, uint32_t);

template uint32_t AddressSpace::Load<1, BigEndian>(uint32_t) const;
template uint32_t AddressSpace::Load<2, BigEndian>(uint32_t) const;
template uint32_t AddressSpace::Load<4, BigEndian>(uint32_t) const;
template void AddressSpace::Store<1, BigEndian>(uint32_t, uint32_t);
template void AddressSpace::Store<2, BigEndian>(uint32_t, uint32_t);
template void AddressSpace::Store<4, BigEndian>(uint32_t, uint32_t);

}  // namespace riscv::vm::mmu
