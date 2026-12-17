set(SOFTFLOAT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/3rd_party/berkeley-softfloat-3")
set(SOFTFLOAT_PLATFORM "${SOFTFLOAT_DIR}/build/Linux-x86_64-GCC")
set(SOFTFLOAT_BUILD "${CMAKE_CURRENT_BINARY_DIR}/softfloat")

configure_file("${SOFTFLOAT_PLATFORM}/platform.h" "${SOFTFLOAT_BUILD}/platform.h" COPYONLY)
set(SOFTFLOAT_MAKE "${GNU_MAKE}")
if(CMAKE_GENERATOR STREQUAL "Unix Makefiles")
    set(SOFTFLOAT_MAKE "$(MAKE)")
endif()

add_custom_target(build_softfloat
    COMMAND "${SOFTFLOAT_MAKE}" -s -C "${SOFTFLOAT_BUILD}" -f "${SOFTFLOAT_PLATFORM}/Makefile"
            "SOURCE_DIR=${SOFTFLOAT_DIR}/source" SPECIALIZE_TYPE=RISCV
            "SOFTFLOAT_OPTS=-DTHREAD_LOCAL=_Thread_local -DINLINE_LEVEL=5 -DSOFTFLOAT_FAST_DIV64TO32"
    BYPRODUCTS "${SOFTFLOAT_BUILD}/softfloat.a"
    VERBATIM
)

add_library(softfloat STATIC IMPORTED)
set_target_properties(softfloat PROPERTIES
    IMPORTED_LOCATION "${SOFTFLOAT_BUILD}/softfloat.a"
    INTERFACE_INCLUDE_DIRECTORIES "${SOFTFLOAT_DIR}/source/include"
)
add_dependencies(softfloat build_softfloat)
