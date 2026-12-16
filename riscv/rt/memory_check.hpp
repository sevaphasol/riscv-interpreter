#pragma once

#include <format>
#include <stdexcept>
#include <string_view>

#include "../vm/mmu/error.hpp"

namespace riscv::rt {

inline std::string_view Describe(vm::mmu::MemoryErrorCause cause) {
  using enum vm::mmu::MemoryErrorCause;

  switch (cause) {
    case AddressOverflow:
      return "address overflow";
    case UnmappedRegion:
      return "unmapped region";
    case PermissionDenied:
      return "permission denied";
    case InvalidRegion:
      return "invalid region";
    case OverlappingRegion:
      return "overlapping region";
  }

  return "unknown memory error";
}

inline void CheckMemory(vm::mmu::Result<> result) {
  if (!result) {
    const auto& error = result.error();
    throw std::runtime_error(
        std::format("Cannot prepare memory at {:#010x}: {}", error.address,
                    Describe(error.cause)));
  }
}

}  // namespace riscv::rt
