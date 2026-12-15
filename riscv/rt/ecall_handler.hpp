#pragma once

#include <cstdint>
#include <optional>

namespace riscv::vm {

struct Vm;

}  // namespace riscv::vm

namespace riscv::rt {

class EcallHandler {
 public:
  std::optional<uint32_t> Handle(vm::Vm& vm) const;
};

}  // namespace riscv::rt
