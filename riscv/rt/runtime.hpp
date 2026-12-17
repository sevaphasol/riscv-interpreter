#pragma once

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>

#include "../vm/mmu/byte_order.hpp"
#include "../vm/trap.hpp"
#include "../vm/vm.hpp"
#include "ecall_handler.hpp"
#include "elf_loader.hpp"
#include "stack_builder.hpp"

namespace riscv::isa {

class Decoder;

}  // namespace riscv::isa

namespace riscv::rt {

struct PreparedProgram {
  vm::Vm vm;
  vm::mmu::ByteOrder byte_order;
};

class Runtime {
 public:
  PreparedProgram Prepare(const std::string& path,
                          std::span<const std::string_view> arguments);
  [[nodiscard]] vm::Result<> Step(vm::Vm& vm,
                                  const isa::Decoder& decoder) const;
  uint32_t Run(vm::Vm& vm, const isa::Decoder& decoder) const;

 private:
  std::optional<uint32_t> HandleTrap(vm::Vm& vm, const vm::Trap& trap) const;

  ElfLoader elf_loader_;
  StackBuilder stack_builder_;
  EcallHandler ecall_handler_;
};

}  // namespace riscv::rt
