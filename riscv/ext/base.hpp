#pragma once

#include "../isa/opcode_table/bucket.hpp"

namespace riscv::ext {

class IExtension {
  virtual void AppendInstrs(isa::Bucket& bucket);
};

}  // namespace riscv::vm::ext