#pragma once

#include "../base.hpp"

namespace riscv::ext {

class ExtensionZbb final : public ExtensionBase {
 public:
  void Register(isa::OpcodeTable& table) const override;
};

}  // namespace riscv::ext
