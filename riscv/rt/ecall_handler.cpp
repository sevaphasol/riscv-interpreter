#include "ecall_handler.hpp"

#include <unistd.h>

#include <algorithm>
#include <array>
#include <cerrno>
#include <span>

#include "../vm/vm.hpp"

namespace riscv::rt {

namespace {

using vm::mmu::RegionPermissions;

constexpr uint32_t kRead = 63;
constexpr uint32_t kWrite = 64;
constexpr uint32_t kExit = 93;
constexpr uint32_t kBufferSize = 64 * 1024;

struct IoArguments {
  uint32_t fd;
  uint32_t address;
  uint32_t count;
};

IoArguments GetIoArguments(const vm::RegFile& regs) {
  return {regs.Read(10), regs.Read(11), std::min(regs.Read(12), kBufferSize)};
}

uint32_t HandleRead(vm::Vm& vm) {
  const auto [fd, address, count] = GetIoArguments(vm.reg_file);

  if (fd != STDIN_FILENO) {
    return -EBADF;
  }

  if (!vm.memory.CanAccess(address, count, RegionPermissions::Write)) {
    return -EFAULT;
  }

  std::array<uint8_t, kBufferSize> buffer;
  const auto result = ::read(STDIN_FILENO, buffer.data(), count);

  if (result < 0) {
    return -errno;
  }

  vm.memory.WriteBytes(address, std::span(buffer).first(result));
  return static_cast<uint32_t>(result);
}

uint32_t HandleWrite(const vm::Vm& vm) {
  const auto [fd, address, count] = GetIoArguments(vm.reg_file);

  if (fd != STDOUT_FILENO) {
    return -EBADF;
  }

  if (!vm.memory.CanAccess(address, count, RegionPermissions::Read)) {
    return -EFAULT;
  }

  std::array<uint8_t, kBufferSize> buffer;
  vm.memory.ReadBytes(address, std::span(buffer).first(count));

  const auto result = ::write(STDOUT_FILENO, buffer.data(), count);
  if (result < 0) {
    return -errno;
  }

  return static_cast<uint32_t>(result);
}

}  // namespace

std::optional<uint32_t> EcallHandler::Handle(vm::Vm& vm) const {
  switch (vm.reg_file.Read(17)) {
    case kRead:
      vm.reg_file.Write(10, HandleRead(vm));
      break;
    case kWrite:
      vm.reg_file.Write(10, HandleWrite(vm));
      break;
    case kExit:
      return vm.reg_file.Read(10);
    default:
      vm.reg_file.Write(10, -ENOSYS);
      break;
  }

  return std::nullopt;
}

}  // namespace riscv::rt
