#pragma once

#include <cstdint>

namespace riscv::vm {

class Fcsr {
 public:
  static constexpr uint32_t kInexact = 1u << 0;
  static constexpr uint32_t kUnderflow = 1u << 1;
  static constexpr uint32_t kOverflow = 1u << 2;
  static constexpr uint32_t kDivideByZero = 1u << 3;
  static constexpr uint32_t kInvalidOperation = 1u << 4;

  uint32_t Read() const {
    return value_;
  }

  void Write(uint32_t value) {
    value_ = value & (kFlagsMask | kRoundingModeMask);
  }

  uint32_t Flags() const {
    return value_ & kFlagsMask;
  }

  void SetFlags(uint32_t flags) {
    value_ = (value_ & ~kFlagsMask) | (flags & kFlagsMask);
  }

  void RaiseFlags(uint32_t flags) {
    value_ |= flags & kFlagsMask;
  }

  uint32_t RoundingMode() const {
    return (value_ & kRoundingModeMask) >> kRoundingModeShift;
  }

  void SetRoundingMode(uint32_t mode) {
    value_ = Flags() | ((mode << kRoundingModeShift) & kRoundingModeMask);
  }

 private:
  static constexpr uint32_t kFlagsMask = 0x1f;
  static constexpr unsigned kRoundingModeShift = 5;
  static constexpr uint32_t kRoundingModeMask = 0x7u << kRoundingModeShift;

  uint32_t value_ = 0;
};

}  // namespace riscv::vm
