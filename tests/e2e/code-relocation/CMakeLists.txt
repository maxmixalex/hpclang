cmake_minimum_required(VERSION 3.20)
project(hpclang_code_relocation_e2e LANGUAGES C ASM)

if(NOT DEFINED HPCLANG_ROOT)
    get_filename_component(HPCLANG_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
endif()
include("${HPCLANG_ROOT}/cmake/profiles/hpclang-v1.cmake")

find_package(Python3 REQUIRED COMPONENTS Interpreter)
# The compile database must be usable immediately after configuration, including
# by static analysis. This small deterministic header needs no compiled tools.
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/fixtures.py")
execute_process(COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/fixtures.py"
    "${CMAKE_CURRENT_BINARY_DIR}/cases.h"
    COMMAND_ERROR_IS_FATAL ANY)

add_executable(hpclang_code_relocation_e2e
    ${HPCLANG_RUNTIME_START}
    ${HPCLANG_RUNTIME}
    ${HPCLANG_RUNTIME_EABI_SHIMS}
    ${HPCLANG_RUNTIME_SOFTFLOAT}
    ${HPCLANG_LIBC}
    main.c call-roots.c rom-banks.c "${HPCLANG_ROOT}/platform/armtoolbox/stage-stack.c"
    "${CMAKE_CURRENT_BINARY_DIR}/cases.h")
target_include_directories(hpclang_code_relocation_e2e PRIVATE
    "${HPCLANG_ROOT}/include" "${HPCLANG_ROOT}/runtime/core" "${CMAKE_CURRENT_BINARY_DIR}"
    "${HPCLANG_ROOT}/platform/armtoolbox")
target_compile_features(hpclang_code_relocation_e2e PRIVATE c_std_11)

# Keep the dispatch frame below one quarter of the 8 KiB ABI stack reserve.
# Branch-only tables must not consume the native probe and allocator's stack.
set_source_files_properties(main.c PROPERTIES COMPILE_OPTIONS
    "-Wframe-larger-than=2048;-Werror=frame-larger-than")
target_compile_options(hpclang_code_relocation_e2e PRIVATE
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables
    -fno-pic -fno-pie -ffunction-sections -fdata-sections)
# The universal probe runs inside the same constrained Stock heap as its
# relocation plans. Eliminate unused cross-file code before packaging it.
target_compile_options(hpclang_code_relocation_e2e PRIVATE "$<$<COMPILE_LANGUAGE:C>:-flto>")
target_link_options(hpclang_code_relocation_e2e PRIVATE -flto
    -nostartfiles -Wl,--gc-sections "-Wl,-T,${HPCLANG_LINKER_SCRIPT}")
set_target_properties(hpclang_code_relocation_e2e
    PROPERTIES OUTPUT_NAME hpclang-code-relocation-e2e SUFFIX ".elf")
