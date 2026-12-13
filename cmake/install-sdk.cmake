# Preserve relative source/font paths so the installed SDK can be relocated.
set(sdk_root "share/hpclang")
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/runtime/fonts/fonts.zip" font_source_header LIMIT 128)
if(font_source_header MATCHES "^version https://git-lfs.github.com/spec/")
    message(FATAL_ERROR "SDK installation requires the font source/license bundle: run git lfs pull")
endif()
# A checkout can also contain developer environments and in-tree example builds.
# Apply the same exclusions to every recursively installed source directory.
set(sdk_exclusions
    PATTERN ".cache" EXCLUDE
    PATTERN ".mypy_cache" EXCLUDE
    PATTERN ".ruff_cache" EXCLUDE
    PATTERN ".venv" EXCLUDE
    PATTERN "__pycache__" EXCLUDE
    PATTERN "*.pyc" EXCLUDE
    PATTERN "build" EXCLUDE
    PATTERN "dist" EXCLUDE
    PATTERN "site" EXCLUDE
    PATTERN "CMakeFiles" EXCLUDE
    PATTERN "CMakeCache.txt" EXCLUDE
    PATTERN "cmake_install.cmake" EXCLUDE)
install(DIRECTORY include runtime platform DESTINATION "${sdk_root}" ${sdk_exclusions})
install(DIRECTORY third_party/fatfs third_party/tinf DESTINATION "${sdk_root}/third_party" ${sdk_exclusions})
install(DIRECTORY cmake/profiles cmake/toolchains DESTINATION "${sdk_root}/cmake" ${sdk_exclusions})
install(FILES cmake/fonts.cmake cmake/ui-text.cmake cmake/hpclangConfig.cmake cmake/launchers.cmake
    cmake/flash-recovery.cmake
    DESTINATION "${sdk_root}/cmake")
install(PROGRAMS tools/hpclang-pack.py tools/build-launchers.py tools/armtoolbox-wrap.py
    tools/package-recovery.py tools/package-aplet.py tools/prepare-hp39-aplet.py tools/check-migration.py
    DESTINATION "${sdk_root}/tools")
# The experimental Notebook builder retains the layout used to find the SDK bootstrap.
install(FILES tests/e2e/independent-entry/build.py tests/e2e/independent-entry/build-hp39-aplet.py
    tests/e2e/independent-entry/entry.S tests/e2e/independent-entry/link.ld
    tests/e2e/independent-entry/probe.c DESTINATION "${sdk_root}/tools/experimental/independent-entry")
install(FILES tests/e2e/independent-pool/hp39-bitmap-probe.c
    DESTINATION "${sdk_root}/tools/experimental/independent-pool")
install(FILES tests/e2e/independent-hpc1/build_hpc1.py
    DESTINATION "${sdk_root}/tools/experimental/independent-hpc1" RENAME build.py)
install(FILES tests/e2e/independent-hpc1/app.c
    tests/e2e/independent-hpc1/loader.c tests/e2e/independent-hpc1/link.ld
    DESTINATION "${sdk_root}/tools/experimental/independent-hpc1")
install(FILES tests/e2e/independent-notebook/build_notebook.py
    DESTINATION "${sdk_root}/tools/experimental/independent-notebook" RENAME build.py)
install(FILES tests/e2e/independent-notebook/acquire.c
    tests/e2e/independent-notebook/loader.h DESTINATION "${sdk_root}/tools/experimental/independent-notebook")
install(FILES LICENSE DESTINATION "${sdk_root}")
install(DIRECTORY examples DESTINATION "${sdk_root}" ${sdk_exclusions})
install(FILES
    docs/sdk/api-conventions.md
    docs/sdk/aplet.md
    docs/sdk/armtoolbox.md
    docs/sdk/build-options.md
    docs/sdk/cpp.md
    docs/sdk/declarative-ui.md
    docs/sdk/examples.md
    docs/sdk/getting-started.md
    docs/sdk/installation.md
    docs/sdk/memory.md
    docs/sdk/migration.md
    docs/sdk/notebook.md
    docs/sdk/ports.md
    docs/sdk/quick-start-zh.md
    docs/sdk/services.md
    docs/sdk/tone.md
    docs/sdk/troubleshooting.md
    docs/development/licensing.md
    DESTINATION "${sdk_root}/docs")
install(FILES
    docs/sdk/screens/checklist-mark.png
    docs/sdk/screens/checklist-reverse.png
    DESTINATION "${sdk_root}/docs/screens")
