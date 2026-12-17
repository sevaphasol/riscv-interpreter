#pragma once

#include "../isa/instruction/view.hpp"
#include "fp/state.hpp"
#include "mmu/address_space.hpp"
#include "regs.hpp"
#include "trap.hpp"

namespace riscv::vm {

struct Vm {
  static constexpr uint32_t kInstructionSize = 4;

  RegFile reg_file;
  FpState fp;
  mmu::AddressSpace memory;
  uint32_t pc = 0;

  [[nodiscard]] static Result<> CheckTarget(uint32_t target);
  [[nodiscard]] Result<isa::InstructionView> Fetch() const;

  template <unsigned Bytes, mmu::ByteOrder Order = mmu::ByteOrder::LittleEndian>
    requires mmu::AccessSize<Bytes>
  [[nodiscard]] Result<uint32_t> Load(uint32_t address) const {
    return memory.Load<Bytes, Order>(address).transform_error(
        [](mmu::MemoryError error) {
          return Trap{TrapCause::LoadAccessFault, error.address};
        });
  }

  template <unsigned Bytes, mmu::ByteOrder Order = mmu::ByteOrder::LittleEndian>
    requires mmu::AccessSize<Bytes>
  [[nodiscard]] Result<> Store(uint32_t address, uint32_t value) {
    return memory.Store<Bytes, Order>(address, value)
        .transform_error([](mmu::MemoryError error) {
          return Trap{TrapCause::StoreAccessFault, error.address};
        });
  }
};

}  // namespace riscv::vm
