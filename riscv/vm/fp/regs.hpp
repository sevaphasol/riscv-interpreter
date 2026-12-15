#pragma once

#include <array>
#include <cstdint>

namespace riscv::vm {

class FpRegFile {
 public:
  uint32_t Read(uint8_t index) const {
    return f_.at(index);
  }

  void Write(uint8_t index, uint32_t bits) {
    f_.at(index) = bits;
  }

 private:
  std::array<uint32_t, 32> f_{};
};

}  // namespace riscv::vm
