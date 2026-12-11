// Registers storage
// TODO: Think about composition of general purpose registers with F-registers,
// V-restisters and other registers which will be provided by extentions

#pragma once

#include <array>
#include <cstdint>

namespace riscv::vm {

class RegFile {
 public:
  uint32_t Read(uint8_t index) const {
    return x_.at(index);
  }

  void Write(uint8_t index, uint32_t value) {
    if (index != 0) {
      x_.at(index) = value;
    }
  }

 private:
  std::array<uint32_t, 32> x_{};
};

}  // namespace riscv::vm
