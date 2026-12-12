cmake_minimum_required(VERSION 3.20)
project(hpclang_port_library_e2e LANGUAGES C ASM)

if(NOT DEFINED HPCLANG_ROOT)
    get_filename_component(HPCLANG_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
endif()
include("${HPCLANG_ROOT}/cmake/profiles/hpclang-v1.cmake")

add_executable(hpclang_port_library_e2e
    ${HPCLANG_RUNTIME_START}
    ${HPCLANG_RUNTIME}
    ${HPCLANG_RUNTIME_EABI_SHIMS}
    ${HPCLANG_RUNTIME_SOFTFLOAT}
    ${HPCLANG_LIBC}
    main.c)
target_include_directories(hpclang_port_library_e2e PRIVATE
    "${HPCLANG_ROOT}/include" "${HPCLANG_ROOT}/runtime/core")
target_compile_features(hpclang_port_library_e2e PRIVATE c_std_11)
# Keep the universal probe small enough to launch on HP48gII with the
# HP49g+/HP50g catalog checks linked into the same application.
target_compile_options(hpclang_port_library_e2e PRIVATE
    "$<$<COMPILE_LANGUAGE:C>:-flto>"
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables
    -fno-pic -fno-pie -ffunction-sections -fdata-sections)
target_link_options(hpclang_port_library_e2e PRIVATE -flto
    -nostartfiles -Wl,--gc-sections "-Wl,-T,${HPCLANG_LINKER_SCRIPT}")
set_target_properties(hpclang_port_library_e2e
    PROPERTIES OUTPUT_NAME hpclang-port-library-e2e SUFFIX ".elf")
