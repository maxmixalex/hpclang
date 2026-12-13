cmake_minimum_required(VERSION 3.20)
project(hpclang_system_services_e2e LANGUAGES C CXX ASM)

if(NOT DEFINED HPCLANG_ROOT)
    get_filename_component(HPCLANG_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
endif()
include("${HPCLANG_ROOT}/cmake/profiles/hpclang-v1.cmake")
include("${HPCLANG_ROOT}/cmake/fonts.cmake")

add_executable(hpclang_system_services_e2e
    ${HPCLANG_RUNTIME_START}
    ${HPCLANG_RUNTIME}
    ${HPCLANG_RUNTIME_EABI_SHIMS}
    ${HPCLANG_RUNTIME_SOFTFLOAT}
    ${HPCLANG_LIBC}
    main.c
    checks.c
    timer.cpp
    timer-example.cpp
    "${HPCLANG_ROOT}/examples/timer-cpp/main.cpp"
    irq.c
    irq.S
    watchdog-irq.c
    watchdog-irq.S
    sound-async.c
    kos-sound.c
    power.c
    console.c)

# The observer explicitly binds stdout. Keep the example's optional legacy
# console constructor from changing the suite's independent unbound-stdio tests.
set_source_files_properties("${HPCLANG_ROOT}/examples/timer-cpp/main.cpp" PROPERTIES
    COMPILE_DEFINITIONS "main=hpclang_timer_example_main;HPCLANG_HPCONIO_NO_AUTOINIT=1")

target_include_directories(
    hpclang_system_services_e2e PRIVATE "${HPCLANG_ROOT}/include" "${HPCLANG_ROOT}/runtime/core")
target_compile_features(hpclang_system_services_e2e PRIVATE c_std_11 cxx_std_17)
target_compile_options(hpclang_system_services_e2e PRIVATE
    "$<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions;-fno-rtti>")
set(HPCLANG_E2E_SOUND_EXIT "blocking" CACHE STRING "Sound exit fixture: blocking, exit, _Exit")
if(NOT HPCLANG_E2E_SOUND_EXIT STREQUAL "blocking")
    if(NOT HPCLANG_E2E_SOUND_EXIT MATCHES "^(exit|_Exit)$")
        message(FATAL_ERROR "Invalid HPCLANG_E2E_SOUND_EXIT")
    endif()
    target_sources(hpclang_system_services_e2e PRIVATE sound-exit.c)
    set_property(SOURCE main.c sound-exit.c APPEND PROPERTY COMPILE_DEFINITIONS
        HPCLANG_E2E_ASYNC_EXIT=${HPCLANG_E2E_SOUND_EXIT})
    target_link_options(hpclang_system_services_e2e PRIVATE -Wl,--wrap=hpclang_sound_restore)
endif()
target_compile_options(hpclang_system_services_e2e PRIVATE
    -fno-stack-protector -fno-unwind-tables -fno-asynchronous-unwind-tables
    -fno-pic -fno-pie -ffunction-sections -fdata-sections)
target_link_options(hpclang_system_services_e2e PRIVATE
    -nostartfiles -Wl,--gc-sections "-Wl,-T,${HPCLANG_LINKER_SCRIPT}")
set_target_properties(
    hpclang_system_services_e2e
    PROPERTIES OUTPUT_NAME hpclang-system-services-e2e SUFFIX ".elf")

hpclang_target_font(hpclang_system_services_e2e
    NAME hpclang_system_font FONT @mini MODE STATIC_AUTO FALLBACK NONE)
