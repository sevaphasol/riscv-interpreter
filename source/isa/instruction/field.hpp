#pragma once

#include <cstdint>
#include <bit>

namespace riscv::isa::detail {

template <uint32_t Mask>
constexpr uint32_t Field(uint32_t bits) {
  return (bits & Mask) >> std::countr_zero(Mask);
}

}  // namespace riscv::isa::detail