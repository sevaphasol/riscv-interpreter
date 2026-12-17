set(TASK_DIR "${CMAKE_CURRENT_SOURCE_DIR}/riscv-interpreter-task")
file(GLOB TASK_SOURCES CONFIGURE_DEPENDS RELATIVE "${TASK_DIR}" "${TASK_DIR}/*/*.c")

if(NOT TASK_SOURCES)
    message(FATAL_ERROR "Missing test sources. Run git submodule update --init --recursive")
endif()

set(TASK_MAKE "${GNU_MAKE}")
if(CMAKE_GENERATOR STREQUAL "Unix Makefiles")
    set(TASK_MAKE "$(MAKE)")
endif()

function(add_task_suite endian flag)
    set(bin_dir "${CMAKE_CURRENT_BINARY_DIR}/${endian}/bin")
    set(obj_dir "${CMAKE_CURRENT_BINARY_DIR}/${endian}/obj")

    add_custom_target(task-${endian} ALL
        COMMAND "${TASK_MAKE}" -C "${TASK_DIR}" all
                "CC=riscv64-unknown-elf-gcc ${flag}"
                "AS=riscv64-unknown-elf-as ${flag}"
                "OBJ_DIR=${obj_dir}" "BIN_DIR=${bin_dir}"
        VERBATIM
    )

    foreach(source IN LISTS TASK_SOURCES)
        get_filename_component(group "${source}" DIRECTORY)
        get_filename_component(program "${source}" NAME_WLE)
        set(name "${group}/${program}/${endian}")
        set(directory "${bin_dir}/${group}")

        if(EXISTS "${TASK_DIR}/${group}/runner.sh")
            add_test(NAME "${name}"
                COMMAND ./runner.sh "$<TARGET_FILE:riscv-interpreter>"
                WORKING_DIRECTORY "${directory}"
            )
        else()
            add_test(NAME "${name}" COMMAND riscv-interpreter "${directory}/${program}")
        endif()
    endforeach()
endfunction()

add_task_suite(le -mlittle-endian)
add_task_suite(be -mbig-endian)
