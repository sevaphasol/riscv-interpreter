#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "byte_order.hpp"
#include "error.hpp"
#include "region/mapped_region.hpp"
#include "region/permissions.hpp"

namespace riscv::vm::mmu {

template <unsigned Bytes>
concept AccessSize = Bytes == 1 || Bytes == 2 || Bytes == 4;

class AddressSpace {
 public:
  AddressSpace() = default;
  AddressSpace(AddressSpace&&) noexcept = default;
  AddressSpace& operator=(AddressSpace&&) noexcept = default;

  bool CanAccess(uint32_t address, std::size_t size,
                 RegionPermissions permissions) const;
  bool IsRangeFree(uint32_t base, std::size_t size) const;

  [[nodiscard]] Result<> MapRegion(
      uint32_t base, std::size_t size,
      RegionPermissions permissions = RegionPermissions::Read |
                                      RegionPermissions::Write,
      std::span<const uint8_t> initial = {});

  [[nodiscard]] Result<> ReadBytes(uint32_t address,
                                   std::span<uint8_t> output) const;
  [[nodiscard]] Result<> FetchBytes(uint32_t address,
                                    std::span<uint8_t> output) const;
  [[nodiscard]] Result<> WriteBytes(uint32_t address,
                                    std::span<const uint8_t> input);

  template <unsigned Bytes, ByteOrder Order = ByteOrder::LittleEndian>
    requires AccessSize<Bytes>
  [[nodiscard]] Result<uint32_t> Load(uint32_t address) const;

  template <unsigned Bytes, ByteOrder Order = ByteOrder::LittleEndian>
    requires AccessSize<Bytes>
  [[nodiscard]] Result<> Store(uint32_t address, uint32_t value);

 private:
  [[nodiscard]] Result<> ReadBytes(uint32_t address, std::span<uint8_t> output,
                                   RegionPermissions permission) const;

  std::vector<MappedRegion> regions_;
};

}  // namespace riscv::vm::mmu
