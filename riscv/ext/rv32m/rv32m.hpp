#pragma once

#include "../base.hpp"

namespace riscv::ext {

class ExtensionM final : public ExtensionBase {
 public:
  void Register(isa::OpcodeTable& table) const override;
};

}  // namespace riscv::ext
