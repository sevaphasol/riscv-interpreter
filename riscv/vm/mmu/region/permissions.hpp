#pragma once

#include <cstdint>

namespace riscv::vm::mmu {

enum class RegionPermissions : uint8_t {
  None = 0,
  Read = 1 << 0,
  Write = 1 << 1,
  Execute = 1 << 2,
};

constexpr RegionPermissions operator|(RegionPermissions lhs,
                                      RegionPermissions rhs) noexcept {
  return static_cast<RegionPermissions>(static_cast<uint8_t>(lhs) |
                                        static_cast<uint8_t>(rhs));
}

constexpr bool HasPermissions(RegionPermissions permissions,
                              RegionPermissions required) noexcept {
  const auto required_bits = static_cast<uint8_t>(required);
  return (static_cast<uint8_t>(permissions) & required_bits) == required_bits;
}

}  // namespace riscv::vm::mmu
