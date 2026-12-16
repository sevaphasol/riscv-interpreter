#include "arithmetic.hpp"

#include <array>
#include <stdexcept>

#include "bits.hpp"

namespace riscv::ext::rv32f::details {

namespace {

static_assert(vm::Fcsr::kInvalidOperation == softfloat_flag_invalid);
static_assert(vm::Fcsr::kDivideByZero == softfloat_flag_infinite);
static_assert(vm::Fcsr::kOverflow == softfloat_flag_overflow);
static_assert(vm::Fcsr::kUnderflow == softfloat_flag_underflow);
static_assert(vm::Fcsr::kInexact == softfloat_flag_inexact);

uint_fast8_t ResolveRoundingMode(uint8_t rm, const vm::Fcsr& fcsr) {
  constexpr uint8_t kDynamic = 7;
  constexpr std::array<uint_fast8_t, 5> kModes = {
      softfloat_round_near_even, softfloat_round_minMag, softfloat_round_min,
      softfloat_round_max, softfloat_round_near_maxMag};

  const auto mode = rm == kDynamic ? fcsr.RoundingMode() : rm;
  if (mode >= kModes.size()) {
    throw std::runtime_error("Reserved RISC-V rounding mode");
  }

  return kModes[mode];
}

enum class Extremum { Min, Max };

float32_t Select(float32_t lhs, float32_t rhs, Extremum op) {
  if (f32_isSignalingNaN(lhs) || f32_isSignalingNaN(rhs)) {
    softfloat_raiseFlags(softfloat_flag_invalid);
  }

  const bool lhs_nan = (lhs.v & ~kSign) > kExponent;
  const bool rhs_nan = (rhs.v & ~kSign) > kExponent;

  if (lhs_nan && rhs_nan) {
    return {kCanonicalNaN};
  }

  if (lhs_nan || rhs_nan) {
    return lhs_nan ? rhs : lhs;
  }

  if (((lhs.v | rhs.v) & ~kSign) == 0) {
    return {op == Extremum::Min ? lhs.v | rhs.v : lhs.v & rhs.v};
  }

  if (op == Extremum::Min) {
    return f32_lt(lhs, rhs) ? lhs : rhs;
  }

  return f32_lt(lhs, rhs) ? rhs : lhs;
}

}  // namespace

FpEnvironment::FpEnvironment(vm::Fcsr& fcsr, uint8_t rm)
    : fcsr_(fcsr) {
  softfloat_roundingMode = ResolveRoundingMode(rm, fcsr);
  softfloat_exceptionFlags = 0;
}

FpEnvironment::~FpEnvironment() {
  fcsr_.RaiseFlags(softfloat_exceptionFlags);
}

float32_t Minimum(float32_t lhs, float32_t rhs) {
  return Select(lhs, rhs, Extremum::Min);
}

float32_t Maximum(float32_t lhs, float32_t rhs) {
  return Select(lhs, rhs, Extremum::Max);
}

}  // namespace riscv::ext::rv32f::details
