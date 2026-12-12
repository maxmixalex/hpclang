function(_hpclang_recovery_image target)
    set(CORE "${HPCLANG_ROOT}/runtime/core")
    target_include_directories(${target} PRIVATE "${CORE}" "${HPCLANG_ROOT}/include")
    target_compile_features(${target} PRIVATE c_std_11)
    target_compile_options(${target} PRIVATE -fno-lto -Oz -ffreestanding -fno-builtin -fpie
        -fvisibility=hidden -ffunction-sections -fdata-sections
        "$<$<COMPILE_LANGUAGE:C>:-Werror=array-bounds>")
    target_link_options(${target} PRIVATE -nostdlib -Wl,--gc-sections -Wl,--emit-relocs
        -Wl,--pic-veneer -Wl,--orphan-handling=error "-Wl,-T,${HPCLANG_ROOT}/runtime/recovery/link.ld")
    execute_process(
        COMMAND "${CMAKE_C_COMPILER}" --target=arm-none-eabi -march=armv4t -mthumb
            -print-libgcc-file-name
        OUTPUT_VARIABLE BUILTINS OUTPUT_STRIP_TRAILING_WHITESPACE
        COMMAND_ERROR_IS_FATAL ANY)
    if(NOT EXISTS "${BUILTINS}")
        message(FATAL_ERROR "The ARMv4T compiler runtime is unavailable: ${BUILTINS}")
    endif()
    target_link_libraries(${target} PRIVATE "${BUILTINS}")
    set_target_properties(${target} PROPERTIES SUFFIX ".elf"
        LINK_DEPENDS "${HPCLANG_ROOT}/runtime/recovery/link.ld")
endfunction()

# Opt in per application. One sealed library can serve any number of
# applications built with the same recovery image and library number.
function(hpclang_target_flash_recovery target model number)
    if(NOT model MATCHES "^(hp49gplus|hp50g)$" OR
       NOT number MATCHES "^[1-9][0-9]*$" OR number LESS 769 OR number GREATER 1791)
        message(FATAL_ERROR "Choose hp49gplus or hp50g and an unused library number in 769..1791")
    endif()
    if(NOT HPCLANG_BUILD_MODEL STREQUAL "universal" AND NOT model STREQUAL HPCLANG_BUILD_MODEL)
        message(FATAL_ERROR "Recovery model ${model} does not match HPCLANG_BUILD_MODEL=${HPCLANG_BUILD_MODEL}")
    endif()
    get_filename_component(bin "${CMAKE_C_COMPILER}" DIRECTORY)
    foreach(tool IN ITEMS nm readelf objcopy)
        find_program(HPCLANG_RECOVERY_${tool} llvm-${tool} HINTS "${bin}" REQUIRED)
    endforeach()
    set(core "${HPCLANG_ROOT}/runtime/core")
    set(boot "${HPCLANG_ROOT}/runtime/recovery")
    set(image "${target}_flash_boot")
    add_executable(${image} "${boot}/admission-entry.S" "${boot}/boot.c"
        "${boot}/memory.c" "${boot}/predicate-tls.S" "${core}/flash-mapping.S"
        "${core}/armv4t-eabi-div.S"
        "${HPCLANG_ROOT}/runtime/bootstrap/sync.S")
    foreach(module IN ITEMS rpl-flash-record rpl-flash-write rpl-flash-replay rpl-flash-service
            rpl-recovery-identity rpl-recovery-installation rpl-backup rpl-port rpl-object-span
            time time-math rtc rtc-decode datetime sst-flash)
        target_sources(${image} PRIVATE "${core}/${module}.c")
    endforeach()
    _hpclang_recovery_image(${image})
    target_link_options(${image} PRIVATE -Wl,--icf=safe)
    target_compile_definitions(${image} PRIVATE HPCLANG_PREDICATE_STACK_BYTES=4096
        HPCLANG_RECOVERY_BOOT=1)
    set(dir "${CMAKE_CURRENT_BINARY_DIR}/${target}-recovery")
    set(library "${CMAKE_CURRENT_BINARY_DIR}/${target}-recovery.hp")
    set(binding "${dir}/hpclang-recovery-binding.h")
    set(pack "${HPCLANG_ROOT}/tools/package-recovery.py")
    add_custom_command(OUTPUT "${library}" "${binding}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${dir}"
        COMMAND "${Python3_EXECUTABLE}" "${pack}" --model "${model}" --elf --flash-copy
            --library-id "${number}" --service-header "${binding}"
            --nm "${HPCLANG_RECOVERY_nm}" --readelf "${HPCLANG_RECOVERY_readelf}"
            --objcopy "${HPCLANG_RECOVERY_objcopy}" "$<TARGET_FILE:${image}>" "${library}"
        DEPENDS ${image} "${pack}"
        VERBATIM)
    add_custom_target(${target}_recovery DEPENDS "${library}" "${binding}")
    add_dependencies(${target} ${target}_recovery)
    target_compile_definitions(${target} PRIVATE HPCLANG_FLASH_RECOVERY=1)
    target_include_directories(${target} PRIVATE "${dir}")
    target_sources(${target} PRIVATE "${core}/stock-flash.c" "${core}/rpl-shift-ports.c")
endfunction()
