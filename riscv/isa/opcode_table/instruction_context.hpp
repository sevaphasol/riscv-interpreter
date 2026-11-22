#pragma once

#include "../instruction/executor.hpp"
#include "../instruction/matcher.hpp"

namespace riscv::isa {

struct InstructionContext {
  InstructionMatcher matcher;
  InstructionExecutor* executor;
};

}  // namespace riscv::isa