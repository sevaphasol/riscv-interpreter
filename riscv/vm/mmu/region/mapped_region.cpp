#include "mapped_region.hpp"

#include <cerrno>
#include <system_error>

#include <sys/mman.h>

namespace riscv::vm::mmu {

MappedRegion::MappedRegion(uint32_t base, uint8_t* data, std::size_t size,
                           RegionPermissions permissions) noexcept
    : base_(base),
      data_(data, Unmap{size}),
      permissions_(permissions) {
}

MappedRegion MappedRegion::Allocate(uint32_t base, std::size_t size,
                                    RegionPermissions permissions) {
  void* data = ::mmap(nullptr, size, PROT_READ | PROT_WRITE,
                      MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);

  if (data == MAP_FAILED) {
    throw std::system_error(errno, std::generic_category(),
                            "Cannot map RV32 memory region");
  }

  return MappedRegion(base, static_cast<uint8_t*>(data), size, permissions);
}

uint32_t MappedRegion::Base() const noexcept {
  return base_;
}

uint64_t MappedRegion::End() const noexcept {
  return uint64_t{base_} + Bytes().size();
}

RegionPermissions MappedRegion::Permissions() const noexcept {
  return permissions_;
}

std::span<uint8_t> MappedRegion::Bytes() noexcept {
  return {data_.get(), data_ ? data_.get_deleter().size : 0};
}

std::span<const uint8_t> MappedRegion::Bytes() const noexcept {
  return {data_.get(), data_ ? data_.get_deleter().size : 0};
}

void MappedRegion::Unmap::operator()(uint8_t* data) const noexcept {
  ::munmap(data, size);
}

}  // namespace riscv::vm::mmu
