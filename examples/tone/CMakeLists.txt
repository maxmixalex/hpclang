cmake_minimum_required(VERSION 3.20)
project(hpclang_tone LANGUAGES C ASM)
find_package(hpclang CONFIG REQUIRED)

hpclang_add_application(tone main.c)
hpclang_target_launchers(tone APLET_NAME "Tone")
