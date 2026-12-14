#include "address_space.hpp"

#include <algorithm>
#include <array>
#include <stdexcept>
#include <utility>

namespace riscv::vm::mmu {

namespace {

constexpr uint64_t kAddressLimit = uint64_t{1} << 32;

bool FitsAddressSpace(uint32_t address, std::size_t size) {
  return size <= kAddressLimit - address;
}

template <typename Regions>
auto FirstCandidate(Regions& regions, uint32_t address) {
  return std::ranges::upper_bound(regions, address, {}, &MappedRegion::End);
}

template <typename Regions>
auto ResolveRange(Regions& regions, uint32_t address, std::size_t size,
                  RegionPermissions permission) {
  if (!FitsAddressSpace(address, size)) {
    throw std::out_of_range("RV32 memory access exceeds address space");
  }

  const auto first = FirstCandidate(regions, address);
  const auto end = uint64_t{address} + size;
  uint64_t cursor = address;

  for (auto it = first; cursor < end; ++it) {
    if (it == regions.end() || it->Base() > cursor) {
      throw std::out_of_range("Unmapped RV32 memory region");
    }

    if (!HasPermissions(it->Permissions(), permission)) {
      throw std::runtime_error(
          "RV32 memory access violates region permissions");
    }

    cursor = it->End();
  }

  return first;
}

template <typename Regions, typename Copy>
void VisitChunks(Regions& regions, uint32_t address, std::size_t size,
                 RegionPermissions permission, Copy copy) {
  auto region = ResolveRange(regions, address, size, permission);
  uint64_t cursor = address;

  while (size != 0) {
    auto bytes = region->Bytes().subspan(cursor - region->Base());
    const auto count = std::min(size, bytes.size());

    copy(bytes.first(count));

    cursor += count;
    size -= count;
    ++region;
  }
}

}  // namespace

AddressSpace::AddressSpace(uint32_t base, std::size_t size) {
  MapRegion(base, size);
}

bool AddressSpace::CanAccess(uint32_t address, std::size_t size,
                             RegionPermissions permissions) const {
  if (size == 0) {
    return true;
  }

  try {
    ResolveRange(regions_, address, size, permissions);
    return true;
  } catch (const std::out_of_range&) {
    return false;
  } catch (const std::runtime_error&) {
    return false;
  }
}

bool AddressSpace::IsRangeFree(uint32_t base, std::size_t size) const {
  if (size == 0 || !FitsAddressSpace(base, size)) {
    return false;
  }

  const auto first = FirstCandidate(regions_, base);
  return first == regions_.end() || first->Base() >= uint64_t{base} + size;
}

void AddressSpace::MapRegion(uint32_t base, std::size_t size,
                             RegionPermissions permissions,
                             std::span<const uint8_t> initial) {
  if (size == 0 || !FitsAddressSpace(base, size) || initial.size() > size) {
    throw std::invalid_argument("Invalid RV32 memory region");
  }

  const auto pos = FirstCandidate(regions_, base);
  if (pos != regions_.end() && pos->Base() < uint64_t{base} + size) {
    throw std::invalid_argument("Overlapping RV32 memory regions");
  }

  auto region = MappedRegion::Allocate(base, size, permissions);
  std::ranges::copy(initial, region.Bytes().begin());

  regions_.insert(pos, std::move(region));
}

void AddressSpace::ReadBytes(uint32_t address,
                             std::span<uint8_t> output) const {
  ReadBytes(address, output, RegionPermissions::Read);
}

void AddressSpace::FetchBytes(uint32_t address,
                              std::span<uint8_t> output) const {
  ReadBytes(address, output, RegionPermissions::Execute);
}

void AddressSpace::ReadBytes(uint32_t address, std::span<uint8_t> output,
                             RegionPermissions permission) const {
  VisitChunks(regions_, address, output.size(), permission, [&](auto bytes) {
    std::ranges::copy(bytes, output.begin());
    output = output.subspan(bytes.size());
  });
}

void AddressSpace::WriteBytes(uint32_t address,
                              std::span<const uint8_t> input) {
  VisitChunks(regions_, address, input.size(), RegionPermissions::Write,
              [&](auto bytes) {
                std::ranges::copy(input.first(bytes.size()), bytes.begin());
                input = input.subspan(bytes.size());
              });
}

template <unsigned Bytes, ByteOrder Order>
  requires AccessSize<Bytes>
uint32_t AddressSpace::Load(uint32_t address) const {
  std::array<uint8_t, Bytes> data;
  ReadBytes(address, data);

  uint32_t value = 0;
  for (unsigned i = 0; i < Bytes; ++i) {
    value |= uint32_t{data[i]} << ByteShift<Bytes, Order>(i);
  }

  return value;
}

template <unsigned Bytes, ByteOrder Order>
  requires AccessSize<Bytes>
void AddressSpace::Store(uint32_t address, uint32_t value) {
  std::array<uint8_t, Bytes> data;

  for (unsigned i = 0; i < Bytes; ++i) {
    data[i] = static_cast<uint8_t>(value >> ByteShift<Bytes, Order>(i));
  }

  WriteBytes(address, data);
}

template uint32_t AddressSpace::Load<1, ByteOrder::LittleEndian>(
    uint32_t) const;
template uint32_t AddressSpace::Load<2, ByteOrder::LittleEndian>(
    uint32_t) const;
template uint32_t AddressSpace::Load<4, ByteOrder::LittleEndian>(
    uint32_t) const;
template void AddressSpace::Store<1, ByteOrder::LittleEndian>(uint32_t,
                                                              uint32_t);
template void AddressSpace::Store<2, ByteOrder::LittleEndian>(uint32_t,
                                                              uint32_t);
template void AddressSpace::Store<4, ByteOrder::LittleEndian>(uint32_t,
                                                              uint32_t);

template uint32_t AddressSpace::Load<1, ByteOrder::BigEndian>(uint32_t) const;
template uint32_t AddressSpace::Load<2, ByteOrder::BigEndian>(uint32_t) const;
template uint32_t AddressSpace::Load<4, ByteOrder::BigEndian>(uint32_t) const;
template void AddressSpace::Store<1, ByteOrder::BigEndian>(uint32_t, uint32_t);
template void AddressSpace::Store<2, ByteOrder::BigEndian>(uint32_t, uint32_t);
template void AddressSpace::Store<4, ByteOrder::BigEndian>(uint32_t, uint32_t);

}  // namespace riscv::vm::mmu
