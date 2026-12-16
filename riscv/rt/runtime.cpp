#include "runtime.hpp"

#include <array>
#include <stdexcept>
#include <utility>

#include "../isa/decoder.hpp"
#include "../isa/instruction/view.hpp"

namespace riscv::rt {

namespace {

constexpr uint64_t kStackTop = uint64_t{1} << 32;
constexpr uint32_t kStackSize = 1024 * 1024;
constexpr uint32_t kStackBase = kStackTop - kStackSize;

constexpr uint32_t kInstructionSize = 4;

isa::InstructionView Fetch(const vm::Vm& vm) {
  if (vm.pc % kInstructionSize != 0) {
    throw std::runtime_error("Misaligned instruction address");
  }

  std::array<uint8_t, kInstructionSize> bytes;
  vm.memory.FetchBytes(vm.pc, bytes).value();

  uint32_t bits = 0;
  for (unsigned i = 0; i < kInstructionSize; ++i) {
    bits |= uint32_t{bytes[i]} << (8 * i);
  }

  return isa::InstructionView(bits);
}

}  // namespace

PreparedProgram Runtime::Prepare(const std::string& path,
                                 std::span<const std::string_view> arguments) {
  vm::Vm vm;

  ParsedElf parsed_elf = elf_loader_.Load(path);

  vm.memory = std::move(parsed_elf.memory);

  const auto sp = stack_builder_.Build(vm.memory, kStackBase, kStackTop,
                                       arguments, parsed_elf.byte_order);
  vm.reg_file.Write(2, sp);

  vm.pc = parsed_elf.entry;

  if (auto gp = parsed_elf.global_pointer; gp.has_value()) {
    vm.reg_file.Write(3, *gp);
  }

  return PreparedProgram{.vm = std::move(vm),
                         .byte_order = parsed_elf.byte_order};
}

std::optional<uint32_t> Runtime::HandleTrap(vm::Vm& vm,
                                            vm::TrapCause cause) const {
  switch (cause) {
    case vm::TrapCause::EnvironmentCall:
      if (auto code = ecall_handler_.Handle(vm)) {
        return code;
      }

      vm.pc += kInstructionSize;
      return std::nullopt;

    case vm::TrapCause::Breakpoint:
      throw std::runtime_error("Breakpoint");
  }

  throw std::runtime_error("Unknown trap");
}

uint32_t Runtime::Run(vm::Vm& vm, const isa::Decoder& decoder) const {
  for (;;) {
    const auto insn = Fetch(vm);
    const auto executor = decoder.Decode(insn);

    try {
      executor(vm, insn.Bits());
    } catch (const vm::Trap& trap) {
      if (auto code = HandleTrap(vm, trap.cause)) {
        return *code;
      }
    }
  }
}

}  // namespace riscv::rt
