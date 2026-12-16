#include <cstdlib>
#include <exception>
#include <iostream>
#include <string_view>
#include <utility>
#include <vector>

#include "ext/rv32f/rv32f.hpp"
#include "ext/rv32i/rv32i.hpp"
#include "ext/rv32m/rv32m.hpp"
#include "ext/rv32zbb/rv32zbb.hpp"
#include "isa/decoder.hpp"
#include "rt/runtime.hpp"
#include "vm/mmu/byte_order.hpp"

namespace {

riscv::isa::Decoder MakeDecoder(riscv::vm::mmu::ByteOrder order) {
  using riscv::vm::mmu::ByteOrder;

  riscv::isa::OpcodeTable table;

  {
    if (order == ByteOrder::LittleEndian) {
      riscv::ext::ExtensionI<ByteOrder::LittleEndian>().Register(table);
      riscv::ext::ExtensionF<ByteOrder::LittleEndian>().Register(table);
    } else {
      riscv::ext::ExtensionI<ByteOrder::BigEndian>().Register(table);
      riscv::ext::ExtensionF<ByteOrder::BigEndian>().Register(table);
    }

    riscv::ext::ExtensionM().Register(table);
    riscv::ext::ExtensionZbb().Register(table);
  }

  return riscv::isa::Decoder(std::move(table));
}

int Run(int argc, char* argv[]) {
  riscv::rt::Runtime rt;

  const std::vector<std::string_view> args(argv + 1, argv + argc);
  auto prepared = rt.Prepare(argv[1], args);

  const auto decoder = MakeDecoder(prepared.byte_order);

  return static_cast<int>(rt.Run(prepared.vm, decoder));
}

}  // namespace

int main(int argc, char* argv[]) {
  if (argc < 2) {
    std::cerr << "Usage: riscv-interpreter <elf> [args...]\n";
    return EXIT_FAILURE;
  }

  try {
    return Run(argc, argv);
  } catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return EXIT_FAILURE;
  }
}
