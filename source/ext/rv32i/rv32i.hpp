#pragma once

#include "../base.hpp"
#include "../../vm/mmu/byte_order.hpp"

namespace riscv::ext {

template <vm::mmu::ByteOrder Order = vm::mmu::ByteOrder::LittleEndian>
class ExtensionI final : public ExtensionBase {
 public:
  void Register(isa::OpcodeTable& table) const override;
};

}  // namespace riscv::ext
