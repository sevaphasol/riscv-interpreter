#pragma once

#include <cstdint>

#include "../../../vm/fp/fcsr.hpp"

extern "C" {
#define THREAD_LOCAL thread_local
#include <softfloat.h>
#undef THREAD_LOCAL
}

namespace riscv::ext::rv32f::details {

class FpEnvironment {
 public:
  explicit FpEnvironment(vm::Fcsr& fcsr, uint8_t rm = 0);
  ~FpEnvironment();

  FpEnvironment(const FpEnvironment&) = delete;
  FpEnvironment& operator=(const FpEnvironment&) = delete;

 private:
  vm::Fcsr& fcsr_;
};

float32_t Minimum(float32_t lhs, float32_t rhs);
float32_t Maximum(float32_t lhs, float32_t rhs);

}  // namespace riscv::ext::rv32f::details
