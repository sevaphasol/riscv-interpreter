#pragma once

namespace riscv::isa {

class OpcodeTable;

}  // namespace riscv::isa

namespace riscv::ext {

class ExtensionBase {
 public:
  virtual ~ExtensionBase() = default;
  virtual void Register(isa::OpcodeTable& table) const = 0;
};

}  // namespace riscv::ext
