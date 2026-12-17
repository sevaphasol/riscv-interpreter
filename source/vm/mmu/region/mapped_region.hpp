#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>

#include "permissions.hpp"

namespace riscv::vm::mmu {

class MappedRegion {
 public:
  static MappedRegion Allocate(uint32_t base, std::size_t size,
                               RegionPermissions permissions);

  MappedRegion(MappedRegion&&) noexcept = default;
  MappedRegion& operator=(MappedRegion&&) noexcept = default;

  uint32_t Base() const noexcept;
  uint64_t End() const noexcept;
  RegionPermissions Permissions() const noexcept;
  std::span<uint8_t> Bytes() noexcept;
  std::span<const uint8_t> Bytes() const noexcept;

 private:
  struct Unmap {
    std::size_t size;
    void operator()(uint8_t* data) const noexcept;
  };

  MappedRegion(uint32_t base, uint8_t* data, std::size_t size,
               RegionPermissions permissions) noexcept;

  uint32_t base_;
  std::unique_ptr<uint8_t, Unmap> data_;
  RegionPermissions permissions_;
};

}  // namespace riscv::vm::mmu
