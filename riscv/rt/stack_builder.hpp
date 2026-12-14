#pragma once

#include <cstdint>
#include <span>
#include <string_view>

#include "../vm/mmu/address_space.hpp"
#include "../vm/mmu/byte_order.hpp"

namespace riscv::rt {

class StackBuilder {
 public:
  uint32_t Build(vm::mmu::AddressSpace& memory, uint32_t stack_base,
                 uint64_t stack_top, std::span<const std::string_view> argv,
                 vm::mmu::ByteOrder byte_order) const;
};

}  // namespace riscv::rt
