#include <utility>

#include "ext/i.hpp"
#include "isa/decoder.hpp"

int main() {
  // Load ELF
  // Prepare VM

  riscv::isa::OpcodeTable table;
  const riscv::ext::ExtensionI<> extension_i;
  extension_i.Register(table);
  const riscv::isa::Decoder decoder(std::move(table));

  // Read-Execute Cycle
}
