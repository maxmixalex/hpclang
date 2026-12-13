cmake_minimum_required(VERSION 3.20)
project(port2_application LANGUAGES C ASM)
find_package(hpclang CONFIG REQUIRED)
hpclang_add_application(autosave main.c)
hpclang_target_port1_resident(autosave)
hpclang_target_flash_recovery(autosave "${HPCLANG_BUILD_MODEL}" 1701)
target_link_options(autosave PRIVATE "LINKER:--icf=safe")

# Exercise a regular Stock launch with writable Port 1 on the same build.
hpclang_add_application(ordinary main.c)
hpclang_target_flash_recovery(ordinary "${HPCLANG_BUILD_MODEL}" 1701)
hpclang_target_launchers(ordinary)
target_link_options(ordinary PRIVATE "LINKER:--icf=safe")

# Run from a Port 1 lease so HP49g+/HP50g use the public services without
# installing a second library or making any call through the recovery image.
get_filename_component(toolchain "${CMAKE_C_COMPILER}" DIRECTORY)
set(builder "${HPCLANG_ROOT}/tools/experimental/independent-notebook/build.py")
set(out "${CMAKE_CURRENT_BINARY_DIR}")
add_custom_command(OUTPUT "${out}/USER.HP" "${out}/DATA.HP" "${out}/COPY.HP"
    COMMAND "${Python3_EXECUTABLE}" "${builder}" --model "${HPCLANG_BUILD_MODEL}"
        --toolchain "${toolchain}" --notebook "${out}/autosave.hpc" --output "${out}"
    DEPENDS autosave_hpc "${out}/autosave.hpc" "${builder}"
    VERBATIM)
add_custom_target(transfer ALL DEPENDS "${out}/USER.HP" "${out}/DATA.HP" "${out}/COPY.HP")

# Use the installed example without a test-only entry point or alternate UI.
set(HPCLANG_NOTEBOOK_RECOVERY_ID 1701 CACHE STRING "Same recovery library as autosave")
add_subdirectory("${HPCLANG_ROOT}/examples/notebook" notebook)
add_dependencies(transfer notebook_launchers notebook_independent_program)

# Clang needs each application's real service binding before it can inspect
# stock-flash.c. Generating the headers does not require a Stock transfer.
add_custom_target(analysis_headers)
add_dependencies(analysis_headers autosave_recovery ordinary_recovery
    notebook_recovery notebook_port1_recovery)
