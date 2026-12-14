#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "byte_order.hpp"
#include "region/mapped_region.hpp"
#include "region/permissions.hpp"

namespace riscv::vm::mmu {

template <unsigned Bytes>
concept AccessSize = Bytes == 1 || Bytes == 2 || Bytes == 4;

class AddressSpace {
 public:
  AddressSpace() = default;
  AddressSpace(uint32_t base, std::size_t size);
  AddressSpace(AddressSpace&&) noexcept = default;
  AddressSpace& operator=(AddressSpace&&) noexcept = default;

  bool CanAccess(uint32_t address, std::size_t size,
                 RegionPermissions permissions) const;
  bool IsRangeFree(uint32_t base, std::size_t size) const;

  void MapRegion(uint32_t base, std::size_t size,
                 RegionPermissions permissions = RegionPermissions::Read |
                                                 RegionPermissions::Write,
                 std::span<const uint8_t> initial = {});

  void ReadBytes(uint32_t address, std::span<uint8_t> output) const;
  void FetchBytes(uint32_t address, std::span<uint8_t> output) const;
  void WriteBytes(uint32_t address, std::span<const uint8_t> input);

  template <unsigned Bytes, ByteOrder Order = ByteOrder::LittleEndian>
    requires AccessSize<Bytes>
  uint32_t Load(uint32_t address) const;

  template <unsigned Bytes, ByteOrder Order = ByteOrder::LittleEndian>
    requires AccessSize<Bytes>
  void Store(uint32_t address, uint32_t value);

 private:
  void ReadBytes(uint32_t address, std::span<uint8_t> output,
                 RegionPermissions permission) const;

  std::vector<MappedRegion> regions_;
};

}  // namespace riscv::vm::mmu
