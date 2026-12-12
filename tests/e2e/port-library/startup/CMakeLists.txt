cmake_minimum_required(VERSION 3.20)
project(hpclang_library_startup LANGUAGES C ASM)
find_package(hpclang CONFIG REQUIRED)

hpclang_add_application(library_startup main.c)
target_compile_features(library_startup PRIVATE c_std_11)
target_include_directories(library_startup PRIVATE
    "${CMAKE_CURRENT_LIST_DIR}/../../../../examples/port1-install")
hpclang_target_launchers(library_startup)
