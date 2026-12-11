#pragma once

#include <array>
#include <cassert>

#include "bucket.hpp"

namespace riscv::isa {

class OpcodeTable {
 public:
  void Add(uint32_t match, uint32_t mask, InstructionExecutor* execute) {
    GetBucket(match & kOpcodeMask)
        .push_back({InstructionMatcher(mask, match), execute});
  }

  const Bucket& GetBucket(uint8_t opc) const {
    assert(opc < kOpcodeCount);
    return buckets_[opc];
  }

 private:
  Bucket& GetBucket(uint8_t opc) {
    assert(opc < kOpcodeCount);
    return buckets_[opc];
  }

 private:
  std::array<Bucket, kOpcodeCount> buckets_;
};

}  // namespace riscv::isa
