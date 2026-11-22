#pragma once

#include <array>
#include <cassert>

#include "bucket.hpp"

namespace riscv::isa {

class OpcodeTable {
 public:
  Bucket& GetBucket(uint8_t opc) {
    assert(opc < kOpcodeCount);
    return buckets_[opc];
  }

  const Bucket& GetBucket(uint8_t opc) const {
    assert(opc < kOpcodeCount);
    return buckets_[opc];
  }

 private:
  std::array<Bucket, kOpcodeCount> buckets_;
};

}  // namespace riscv::isa