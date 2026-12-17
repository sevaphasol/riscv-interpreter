#include "vm.hpp"

#include <array>

namespace riscv::vm {

Result<> Vm::CheckTarget(uint32_t target) {
  if (target % kInstructionSize != 0) {
    return std::unexpected(
        Trap{TrapCause::InstructionAddressMisaligned, target});
  }

  return {};
}

Result<isa::InstructionView> Vm::Fetch() const {
  if (auto aligned = CheckTarget(pc); !aligned) {
    return std::unexpected(aligned.error());
  }

  std::array<uint8_t, kInstructionSize> bytes;
  if (auto result = memory.FetchBytes(pc, bytes); !result) {
    return std::unexpected(
        Trap{TrapCause::InstructionAccessFault, result.error().address});
  }

  uint32_t bits = 0;
  for (unsigned i = 0; i < kInstructionSize; ++i) {
    bits |= uint32_t{bytes[i]} << (8 * i);
  }

  return isa::InstructionView(bits);
}

}  // namespace riscv::vm
