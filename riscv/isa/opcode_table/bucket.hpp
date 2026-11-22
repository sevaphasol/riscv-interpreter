#pragma once

#include <vector>

#include "instruction_context.hpp"

namespace riscv::isa {

// TODO: Implement Bucket with clear interface
using Bucket = std::vector<InstructionContext>;

}  // namespace riscv::isa