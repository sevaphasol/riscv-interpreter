#pragma once

#include <cstdint>
#include <optional>
#include <string>

#include <elfio/elfio.hpp>

#include "../vm/mmu/address_space.hpp"
#include "../vm/mmu/byte_order.hpp"

namespace riscv::rt {

struct ParsedElf {
  vm::mmu::AddressSpace memory;
  uint32_t entry;
  std::optional<uint32_t> global_pointer;
  vm::mmu::ByteOrder byte_order;
};

class ElfLoader {
 public:
  ParsedElf Load(const std::string& path);

 private:
  ELFIO::elfio elf_;
};

}  // namespace riscv::rt
