cmake_minimum_required(VERSION 3.20)
project(riscv-interpreter LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
find_program(GNU_MAKE NAMES gmake make REQUIRED)

include(cmake/Opcodes.cmake)
include(cmake/SoftFloat.cmake)

add_executable(riscv-interpreter
    source/main.cpp
    source/ext/rv32f/details/arithmetic.cpp
    source/ext/rv32f/rv32f.cpp
    source/ext/rv32i/rv32i.cpp
    source/ext/rv32m/rv32m.cpp
    source/ext/rv32zbb/rv32zbb.cpp
    source/rt/ecall_handler.cpp
    source/rt/elf_loader.cpp
    source/rt/runtime.cpp
    source/rt/stack_builder.cpp
    source/vm/mmu/address_space.cpp
    source/vm/mmu/region/mapped_region.cpp
    source/vm/vm.cpp
    "${CMAKE_CURRENT_BINARY_DIR}/encoding.out.h"
)

target_compile_features(riscv-interpreter PRIVATE cxx_std_23)
set_target_properties(riscv-interpreter PROPERTIES CXX_EXTENSIONS OFF)
target_compile_options(riscv-interpreter PRIVATE -Wall -Wextra)
target_include_directories(riscv-interpreter PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
target_include_directories(riscv-interpreter SYSTEM PRIVATE 3rd_party/ELFIO)
target_link_libraries(riscv-interpreter PRIVATE softfloat)

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(test)
endif()
