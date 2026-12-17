#include "stack_builder.hpp"

#include <stdexcept>

#include "memory_check.hpp"

namespace riscv::rt {

namespace {

using vm::mmu::AddressSpace;
using vm::mmu::ByteOrder;
using Arguments = std::span<const std::string_view>;

constexpr uint64_t kGuardRegionSize = 4096;
constexpr uint64_t kStackAlignment = 16;
constexpr uint64_t kWordSize = sizeof(uint32_t);

void ValidateRegion(const AddressSpace& memory, uint32_t base, uint64_t top) {
  if (base < kGuardRegionSize || base % kGuardRegionSize != 0 ||
      top % kGuardRegionSize != 0 || top <= base || top > (uint64_t{1} << 32)) {
    throw std::invalid_argument("Invalid RV32 stack bounds");
  }

  const auto guard = base - kGuardRegionSize;
  if (!memory.IsRangeFree(guard, top - guard)) {
    throw std::runtime_error("Stack or guard region overlaps mapped memory");
  }
}

uint64_t StringsSize(Arguments argv, uint64_t capacity) {
  uint64_t size = 0;

  for (auto arg : argv) {
    if (arg.size() >= capacity - size) {
      throw std::length_error("Arguments exceed stack size");
    }

    size += arg.size() + 1;
  }

  return size;
}

uint32_t StackPointer(uint32_t base, uint64_t strings_base, Arguments argv) {
  const auto words = (strings_base - base) / kWordSize;
  if (words < 2 || argv.size() > words - 2) {
    throw std::length_error("Argument table exceeds stack size");
  }

  const auto start = strings_base - (argv.size() + 2) * kWordSize;
  return static_cast<uint32_t>(start - start % kStackAlignment);
}

void WriteString(AddressSpace& memory, uint32_t address, std::string_view arg) {
  const auto* bytes = reinterpret_cast<const uint8_t*>(arg.data());

  CheckMemory(memory.WriteBytes(address, {bytes, arg.size()}));
  CheckMemory(memory.Store<1>(address + arg.size(), 0));
}

template <ByteOrder Order>
void WriteArguments(AddressSpace& memory, uint32_t sp, uint64_t strings_base,
                    Arguments argv) {
  CheckMemory(memory.Store<4, Order>(sp, static_cast<uint32_t>(argv.size())));

  auto slot = sp + kWordSize;

  for (auto arg : argv) {
    const auto address = static_cast<uint32_t>(strings_base);
    CheckMemory(memory.Store<4, Order>(slot, address));
    WriteString(memory, address, arg);

    strings_base += arg.size() + 1;
    slot += kWordSize;
  }

  CheckMemory(memory.Store<4, Order>(slot, 0));
}

}  // namespace

uint32_t StackBuilder::Build(AddressSpace& memory, uint32_t stack_base,
                             uint64_t stack_top, Arguments argv,
                             ByteOrder byte_order) const {
  ValidateRegion(memory, stack_base, stack_top);

  const auto size = stack_top - stack_base;
  const auto strings_base = stack_top - StringsSize(argv, size);
  const auto sp = StackPointer(stack_base, strings_base, argv);

  CheckMemory(memory.MapRegion(stack_base, size));

  if (byte_order == ByteOrder::LittleEndian) {
    WriteArguments<ByteOrder::LittleEndian>(memory, sp, strings_base, argv);
  } else {
    WriteArguments<ByteOrder::BigEndian>(memory, sp, strings_base, argv);
  }

  return sp;
}

}  // namespace riscv::rt
