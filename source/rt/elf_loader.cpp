#include "elf_loader.hpp"

#include <cstddef>
#include <cstdint>
#include <elfio/elf_types.hpp>
#include <optional>
#include <span>
#include <stdexcept>

#include "memory_check.hpp"

namespace riscv::rt {

namespace {

void ValidateElf(const ELFIO::elfio& elf) {
  if (elf.get_type() != ELFIO::ET_EXEC) {
    throw std::runtime_error("Type of ELF is not ET_EXEC");
  }

  if (elf.get_class() != ELFIO::ELFCLASS32) {
    throw std::runtime_error("Type of ELF class is not ELFCLASS32");
  }

  if (elf.get_machine() != ELFIO::EM_RISCV) {
    throw std::runtime_error("Type of ELF machine is not EM_RISCV");
  }
}

void ValidateSegmentType(ELFIO::Elf_Word type) {
  if (type == ELFIO::PT_INTERP) {
    throw std::runtime_error("ELF requiers an external dynamic linker");
  }

  if (type == ELFIO::PT_DYNAMIC) {
    throw std::runtime_error("Dynamic ELF executables are unsupported");
  }
}

vm::mmu::ByteOrder GetByteOrder(const ELFIO::elfio& elf) {
  switch (elf.get_encoding()) {
    case ELFIO::ELFDATA2LSB:
      return vm::mmu::ByteOrder::LittleEndian;
    case ELFIO::ELFDATA2MSB:
      return vm::mmu::ByteOrder::BigEndian;
    default:
      throw std::runtime_error("Unsupported ELF byte order");
  }
}

vm::mmu::RegionPermissions LoadPermissions(ELFIO::Elf_Word flags) {
  auto permissions = vm::mmu::RegionPermissions::None;

  if ((flags & ELFIO::PF_R) != 0) {
    permissions = permissions | vm::mmu::RegionPermissions::Read;
  }

  if ((flags & ELFIO::PF_W) != 0) {
    permissions = permissions | vm::mmu::RegionPermissions::Write;
  }

  if ((flags & ELFIO::PF_X) != 0) {
    permissions = permissions | vm::mmu::RegionPermissions::Execute;
  }

  return permissions;
}

std::span<const uint8_t> SegmentBytes(const ELFIO::segment& segment) {
  const auto size = static_cast<std::size_t>(segment.get_file_size());
  if (size == 0) {
    return {};
  }

  const auto* bytes = reinterpret_cast<const uint8_t*>(segment.get_data());
  if (bytes == nullptr) {
    throw std::runtime_error("Cannot read ELF load segment");
  }

  return {bytes, size};
}

vm::mmu::AddressSpace LoadSegments(const ELFIO::elfio& elf) {
  vm::mmu::AddressSpace memory;

  for (const auto& segment : elf.segments) {
    const auto type = segment->get_type();

    ValidateSegmentType(type);

    if (type != ELFIO::PT_LOAD) {
      continue;
    }

    const auto start = segment->get_virtual_address();
    const auto size = segment->get_memory_size();

    if (size == 0 && segment->get_file_size() == 0) {
      continue;
    }

    const auto permissions = LoadPermissions(segment->get_flags());

    CheckMemory(
        memory.MapRegion(start, size, permissions, SegmentBytes(*segment)));
  }

  return memory;
}

std::optional<uint32_t> GetGlobalPointer(const ELFIO::elfio& elf,
                                         ELFIO::section* section) {
  const ELFIO::const_symbol_section_accessor symbols(elf, section);

  ELFIO::Elf64_Addr value = 0;
  ELFIO::Elf_Xword size = 0;
  ELFIO::Elf_Half index = 0;
  unsigned char bind = 0;
  unsigned char type = 0;
  unsigned char other = 0;

  bool got_symbol = symbols.get_symbol("__global_pointer$", value, size, bind,
                                       type, index, other);

  if (got_symbol && index != ELFIO::SHN_UNDEF) {
    return static_cast<uint32_t>(value);
  }

  return std::nullopt;
}

std::optional<uint32_t> FindGlobalPointer(const ELFIO::elfio& elf) {
  for (const auto& section : elf.sections) {
    if (section->get_type() != ELFIO::SHT_SYMTAB) {
      continue;
    }

    if (auto gp = GetGlobalPointer(elf, section.get()); gp.has_value()) {
      return gp;
    }
  }

  return std::nullopt;
}

}  // namespace

ParsedElf ElfLoader::Load(const std::string& path) {
  if (!elf_.load(path)) {
    throw std::runtime_error("Cannot load ELF: " + path);
  }

  ValidateElf(elf_);

  return {.memory = LoadSegments(elf_),
          .entry = static_cast<uint32_t>(elf_.get_entry()),
          .global_pointer = FindGlobalPointer(elf_),
          .byte_order = GetByteOrder(elf_)};
}

}  // namespace riscv::rt
