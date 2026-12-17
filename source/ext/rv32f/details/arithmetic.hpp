#pragma once

#include <cstdint>
#include <optional>

#include "../../../vm/fp/fcsr.hpp"

extern "C" {
#define THREAD_LOCAL thread_local
#include <softfloat.h>
#undef THREAD_LOCAL
}

namespace riscv::ext::rv32f::details {

std::optional<uint_fast8_t> ResolveRoundingMode(uint8_t rm,
                                                const vm::Fcsr& fcsr);

class FpEnvironment {
 public:
  explicit FpEnvironment(vm::Fcsr& fcsr, uint_fast8_t mode);
  ~FpEnvironment();

  FpEnvironment(const FpEnvironment&) = delete;
  FpEnvironment& operator=(const FpEnvironment&) = delete;

 private:
  vm::Fcsr& fcsr_;
};

float32_t Minimum(float32_t lhs, float32_t rhs);
float32_t Maximum(float32_t lhs, float32_t rhs);

}  // namespace riscv::ext::rv32f::details
