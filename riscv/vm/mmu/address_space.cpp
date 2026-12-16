#include "address_space.hpp"

#include <algorithm>
#include <array>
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
                  RegionPermissions permission)
    -> Result<decltype(regions.begin())> {
  if (!FitsAddressSpace(address, size)) {
    return std::unexpected(
        MemoryError{MemoryErrorCause::AddressOverflow, address});
  }

  const auto first = FirstCandidate(regions, address);
  const auto end = uint64_t{address} + size;
  uint64_t cursor = address;

  for (auto it = first; cursor < end; ++it) {
    if (it == regions.end() || it->Base() > cursor) {
      return std::unexpected(MemoryError{MemoryErrorCause::UnmappedRegion,
                                         static_cast<uint32_t>(cursor)});
    }

    if (!HasPermissions(it->Permissions(), permission)) {
      return std::unexpected(MemoryError{MemoryErrorCause::PermissionDenied,
                                         static_cast<uint32_t>(cursor)});
    }

    cursor = it->End();
  }

  return first;
}

template <typename Regions, typename Copy>
Result<> VisitChunks(Regions& regions, uint32_t address, std::size_t size,
                     RegionPermissions permission, Copy copy) {
  auto first = ResolveRange(regions, address, size, permission);
  if (!first) {
    return std::unexpected(first.error());
  }

  auto region = *first;
  uint64_t cursor = address;

  while (size != 0) {
    auto bytes = region->Bytes().subspan(cursor - region->Base());
    const auto count = std::min(size, bytes.size());

    copy(bytes.first(count));

    cursor += count;
    size -= count;
    ++region;
  }

  return {};
}

}  // namespace

bool AddressSpace::CanAccess(uint32_t address, std::size_t size,
                             RegionPermissions permissions) const {
  return ResolveRange(regions_, address, size, permissions).has_value();
}

bool AddressSpace::IsRangeFree(uint32_t base, std::size_t size) const {
  if (size == 0 || !FitsAddressSpace(base, size)) {
    return false;
  }

  const auto first = FirstCandidate(regions_, base);
  return first == regions_.end() || first->Base() >= uint64_t{base} + size;
}

Result<> AddressSpace::MapRegion(uint32_t base, std::size_t size,
                                 RegionPermissions permissions,
                                 std::span<const uint8_t> initial) {
  if (size == 0 || initial.size() > size) {
    return std::unexpected(MemoryError{MemoryErrorCause::InvalidRegion, base});
  }

  if (!FitsAddressSpace(base, size)) {
    return std::unexpected(
        MemoryError{MemoryErrorCause::AddressOverflow, base});
  }

  const auto pos = FirstCandidate(regions_, base);
  if (pos != regions_.end() && pos->Base() < uint64_t{base} + size) {
    return std::unexpected(MemoryError{MemoryErrorCause::OverlappingRegion,
                                       std::max(base, pos->Base())});
  }

  auto region = MappedRegion::Allocate(base, size, permissions);
  std::ranges::copy(initial, region.Bytes().begin());

  regions_.insert(pos, std::move(region));
  return {};
}

Result<> AddressSpace::ReadBytes(uint32_t address,
                                 std::span<uint8_t> output) const {
  return ReadBytes(address, output, RegionPermissions::Read);
}

Result<> AddressSpace::FetchBytes(uint32_t address,
                                  std::span<uint8_t> output) const {
  return ReadBytes(address, output, RegionPermissions::Execute);
}

Result<> AddressSpace::ReadBytes(uint32_t address, std::span<uint8_t> output,
                                 RegionPermissions permission) const {
  return VisitChunks(regions_, address, output.size(), permission,
                     [&](auto bytes) {
                       std::ranges::copy(bytes, output.begin());
                       output = output.subspan(bytes.size());
                     });
}

Result<> AddressSpace::WriteBytes(uint32_t address,
                                  std::span<const uint8_t> input) {
  return VisitChunks(regions_, address, input.size(), RegionPermissions::Write,
                     [&](auto bytes) {
                       std::ranges::copy(input.first(bytes.size()),
                                         bytes.begin());
                       input = input.subspan(bytes.size());
                     });
}

template <unsigned Bytes, ByteOrder Order>
  requires AccessSize<Bytes>
Result<uint32_t> AddressSpace::Load(uint32_t address) const {
  std::array<uint8_t, Bytes> data;
  if (auto result = ReadBytes(address, data); !result) {
    return std::unexpected(result.error());
  }

  uint32_t value = 0;
  for (unsigned i = 0; i < Bytes; ++i) {
    value |= uint32_t{data[i]} << ByteShift<Bytes, Order>(i);
  }

  return value;
}

template <unsigned Bytes, ByteOrder Order>
  requires AccessSize<Bytes>
Result<> AddressSpace::Store(uint32_t address, uint32_t value) {
  std::array<uint8_t, Bytes> data;

  for (unsigned i = 0; i < Bytes; ++i) {
    data[i] = static_cast<uint8_t>(value >> ByteShift<Bytes, Order>(i));
  }

  return WriteBytes(address, data);
}

template Result<uint32_t> AddressSpace::Load<1, ByteOrder::LittleEndian>(
    uint32_t) const;
template Result<uint32_t> AddressSpace::Load<2, ByteOrder::LittleEndian>(
    uint32_t) const;
template Result<uint32_t> AddressSpace::Load<4, ByteOrder::LittleEndian>(
    uint32_t) const;
template Result<> AddressSpace::Store<1, ByteOrder::LittleEndian>(uint32_t,
                                                                  uint32_t);
template Result<> AddressSpace::Store<2, ByteOrder::LittleEndian>(uint32_t,
                                                                  uint32_t);
template Result<> AddressSpace::Store<4, ByteOrder::LittleEndian>(uint32_t,
                                                                  uint32_t);

template Result<uint32_t> AddressSpace::Load<1, ByteOrder::BigEndian>(
    uint32_t) const;
template Result<uint32_t> AddressSpace::Load<2, ByteOrder::BigEndian>(
    uint32_t) const;
template Result<uint32_t> AddressSpace::Load<4, ByteOrder::BigEndian>(
    uint32_t) const;
template Result<> AddressSpace::Store<1, ByteOrder::BigEndian>(uint32_t,
                                                               uint32_t);
template Result<> AddressSpace::Store<2, ByteOrder::BigEndian>(uint32_t,
                                                               uint32_t);
template Result<> AddressSpace::Store<4, ByteOrder::BigEndian>(uint32_t,
                                                               uint32_t);

}  // namespace riscv::vm::mmu
