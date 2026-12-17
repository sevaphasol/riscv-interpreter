#include "runtime.hpp"

#include <cstdlib>
#include <format>
#include <iostream>
#include <utility>

#include "../isa/decoder.hpp"

namespace riscv::rt {

namespace {

constexpr uint64_t kStackTop = uint64_t{1} << 32;
constexpr uint32_t kStackSize = 1024 * 1024;
constexpr uint32_t kStackBase = kStackTop - kStackSize;

std::string_view TrapName(vm::TrapCause cause) {
  using enum vm::TrapCause;

  switch (cause) {
    case EnvironmentCall:
      return "EnvironmentCall";
    case Breakpoint:
      return "Breakpoint";
    case IllegalInstruction:
      return "IllegalInstruction";
    case InstructionAddressMisaligned:
      return "InstructionAddressMisaligned";
    case InstructionAccessFault:
      return "InstructionAccessFault";
    case LoadAccessFault:
      return "LoadAccessFault";
    case StoreAccessFault:
      return "StoreAccessFault";
  }

  return "UnknownTrap";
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

vm::Result<> Runtime::Step(vm::Vm& vm, const isa::Decoder& decoder) const {
  const auto insn = vm.Fetch();
  if (!insn) {
    return std::unexpected(insn.error());
  }

  const auto executor = decoder.Decode(*insn);
  return executor(vm, insn->Bits());
}

std::optional<uint32_t> Runtime::HandleTrap(vm::Vm& vm,
                                            const vm::Trap& trap) const {
  if (trap.cause != vm::TrapCause::EnvironmentCall) {
    std::cerr << std::format("{} at pc={:#010x}, value={:#010x}\n",
                             TrapName(trap.cause), vm.pc, trap.value);
    return EXIT_FAILURE;
  }

  if (auto code = ecall_handler_.Handle(vm)) {
    return code;
  }

  vm.pc += vm::Vm::kInstructionSize;
  return std::nullopt;
}

uint32_t Runtime::Run(vm::Vm& vm, const isa::Decoder& decoder) const {
  for (;;) {
    if (auto result = Step(vm, decoder); !result) {
      if (auto code = HandleTrap(vm, result.error())) {
        return *code;
      }
    }
  }
}

}  // namespace riscv::rt
