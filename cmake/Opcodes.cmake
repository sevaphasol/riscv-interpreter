find_package(Python3 3.9 REQUIRED COMPONENTS Interpreter)

set(OPCODES_DIR "${CMAKE_CURRENT_SOURCE_DIR}/3rd_party/riscv-opcodes")
set(EXTENSIONS rv_i rv32_i rv_m rv_zbb rv32_zbb rv_f)

file(GLOB OPCODE_INPUTS CONFIGURE_DEPENDS
    "${OPCODES_DIR}/src/riscv_opcodes/*.py"
    "${OPCODES_DIR}/extensions/rv*"
    "${OPCODES_DIR}/*.csv"
)
add_custom_command(
    OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/encoding.out.h"
    BYPRODUCTS "${CMAKE_CURRENT_BINARY_DIR}/instr_dict.json"
    COMMAND "${CMAKE_COMMAND}" -E env "PYTHONPATH=${OPCODES_DIR}/src"
            "GIT_DIR=${OPCODES_DIR}/.git"
            "${Python3_EXECUTABLE}" -m riscv_opcodes -c ${EXTENSIONS}
    DEPENDS ${OPCODE_INPUTS} "${OPCODES_DIR}/encoding.h" "${CMAKE_CURRENT_LIST_FILE}"
    VERBATIM
)
