#pragma once

#include <cstdint>
#include <expected>

namespace riscv::vm::mmu {

enum class MemoryErrorCause {
  AddressOverflow,
  UnmappedRegion,
  PermissionDenied,
  InvalidRegion,
  OverlappingRegion,
};

struct MemoryError {
  MemoryErrorCause cause;
  uint32_t address;
};

template <typename T = void>
using Result = std::expected<T, MemoryError>;

}  // namespace riscv::vm::mmu
