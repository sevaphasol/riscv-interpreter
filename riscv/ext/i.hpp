#pragma once

#include "base.hpp"
#include "../vm/mmu/byte_order.hpp"

namespace riscv::ext {

template <typename Order = vm::mmu::LittleEndian>
class ExtensionI final : public ExtensionBase {
 public:
  void Register(isa::OpcodeTable& table) const override;
};

}  // namespace riscv::ext
