# Set up your own project

Copy [Hello](getting-started.md) if you want a working template.
For an existing project, start with a `CMakeLists.txt` that names the
source files and the models you want to support.

## Configure CMake

```cmake
cmake_minimum_required(VERSION 3.20)
project(my_application LANGUAGES C CXX ASM)
find_package(hpclang CONFIG REQUIRED)
hpclang_add_application(my_application main.cpp)
target_compile_features(my_application PRIVATE cxx_std_23)
hpclang_target_launchers(my_application MODELS hp39gs hp49gplus hp50g)
```

`hpclang_add_application` supplies the startup, runtime library, linker script
and HPC1 packaging step. `hpclang_target_font` selects packaged font subsets.
The installed examples demonstrate `STATIC_AUTO` with `HPCLANG_UI_TEXT`.
The C++ profile has no exceptions or RTTI. Declare external dependencies in the
application rather than referring back to an hpclang checkout.

`hpclang_target_launchers` is optional. Omitting `MODELS` builds all six
launchers for a universal build, or just the selected model for a fixed-model
build. An explicit list limits the output. It uses the selected compiler's matching
LLVM linker and binary tools and shares its bootstrap builder with repository
E2E. Changing the payload or bootstrap sources, or removing an output file,
causes CMake to regenerate the launchers.

Use the [Hello build commands](getting-started.md#build-hello) with your own source and build directories.

## Build for one model

For a memory-constrained calculator, configure a separate build directory with
`-DHPCLANG_BUILD_MODEL=hp39gplus` (or `hp39gs`, `hp40gs`, `hp48gii`, `hp49gplus`,
`hp50g`). This enables whole-program optimization with a fixed device model,
allowing the linker to remove unreachable services while keeping the same source
and public APIs. The default is `universal`. Model-specific builds package only
the selected model's launcher. Requesting another launcher is a configuration
error. Runtime startup rejects a mismatched calculator before constructors or
application code run. Use separate build directories for different models.

## Understand the output

The common application format is HPC1. Transfer the model's packaged app.
A fixed-model image only works on that model.
Each launcher directory contains raw `.bin` images and wrapped `.hp` objects.
Launcher packaging compresses the embedded application when this reduces its
size, then the bootstrap expands it directly into the application's code pages.
This reduces the memory occupied by the installed object while the app runs.
The public `.hpc` file stays HPC1. `MinSizeRel` uses Clang's `-Oz` for C/C++.
Compression does not remove the need for enough free calculator RAM for code,
data, the application heap and stack.

For HP 48gII, 49g+ and 50g, [use the wrapped `.hp` object](armtoolbox.md).
HP 39g+, 39gs and 40gs need an [Aplet](aplet.md) around that object.

### Set a memory budget

To request a fixed read/write area, set both limits.

```cmake
hpclang_target_launchers(my_application MIN_RW_BYTES 36864 MAX_RW_BYTES 36864)
```

This requires 36 KiB of application RW. The complete launcher also needs code
and startup/workspace pages. Inspect the generated `memory.json` and follow
[Memory budgets and package sizes](memory.md) to choose a budget, understand
serialized sizes and validate allocation/return behavior on your targets.

## Name an Aplet

[Prepare the assets](aplet.md) first. Historical resources, including
library 275, retain their original redistribution terms. The SDK adds the
**Start** and **Reset** views and a companion Reset program.

Include your model in `MODELS` or omit `MODELS` in a universal build.
Add `APLET_NAME "My application"` to `hpclang_target_launchers(my_application ...)`. When `HP39_APLET_ASSETS`
is set, the build packages each selected HP39/40 model. Without the assets
you can still build the launchers.

For per-model settings, a custom author or a historical writer, omit
`APLET_NAME` and use the explicit helper once per model.

```cmake
hpclang_target_launchers(my_application MODELS hp39gs)
hpclang_target_aplet(my_application
    MODEL hp39gs NAME "My application" AUTHOR "My name"
    ASSETS "${HP39_APLET_ASSETS}")
```

The helper accepts a compiled historical writer via `TOOL`. The packaging
script takes `--tool`. Both `APLET_NAME` and `NAME` accept 1–48 printable
ASCII characters. `AUTHOR` defaults to `hpclang` and accepts 1–33.
The author bound prevents the historical splash renderer from drawing before
the screen's left edge.

The resulting `my_application-aplet/hp39gs/` contains `HPGCC000.000`,
`HPCRESET.000`, `LIB275L.000` and the Connectivity Kit directory files.
For an existing `.hp` launcher, such as the one built by the unmodified
Notebook example, the installed `tools/package-aplet.py` can create the same
bundle without changing CMake. The installed Notebook example also offers an
experimental `notebook_independent_aplet` target for the three HP39/40 models.
It builds a four-file transfer set using the prepared Stock assets and runs
without library 275. The installed Notebook README gives both build commands.

### Build a C++ counter

To try the C++ counter, copy `share/hpclang/examples/declarative-ui-cpp` out of
the SDK and run the following commands from the parent of the copy.

```sh
cmake -S declarative-ui-cpp -B build/counter -DCMAKE_BUILD_TYPE=MinSizeRel \
  -DCMAKE_TOOLCHAIN_FILE=/path/to/sdk/share/hpclang/cmake/toolchains/hpclang-armv4t.cmake \
  -DCMAKE_PREFIX_PATH=/path/to/sdk -DHPCLANG_BUILD_MODEL=hp39gs \
  -DHP39_APLET_ASSETS=/path/to/prepared-hpgcc39/data
cmake --build build/counter
```

Transfer `build/counter/declarative_ui_cpp-aplet/hp39gs/` and open **HP Counter**.
For HP39g+ or HP40gs, select `hp39gplus` or `hp40gs` in a fresh build directory.

| Example directory | Aplet name | Folder under the build directory |
| --- | --- | --- |
| `hello` | Hello C or Hello C++ | `hello_c-aplet/<model>/` or `hello_cpp-aplet/<model>/` |
| `checklist` | Checklist | `checklist-aplet/<model>/` |
| `declarative-ui` | HP Devices | `declarative_ui-aplet/<model>/` |
| `declarative-ui-cpp` | HP Counter | `declarative_ui_cpp-aplet/<model>/` |
| `hpgcc-window` | HP Window | `hpgcc_window-aplet/<model>/` |
| `tone` | Tone | `tone-aplet/<model>/` |

### Read the Aplet size report

Each Aplet folder contains a host-side `footprint.json` report. Its `files`
map and `bundle_file_bytes` sum describe the five transfer files, including the
library and directory listings. `aplet_file_bytes` counts `HPGCC000.000`.
`embedded_launcher_bytes` counts the launcher inside it, without the eight-byte
`HPHP49-C` transfer header. `aplet_non_launcher_bytes` is the remaining Aplet
envelope and support data. The input launcher, embedded launcher and Aplet are
nested. Count them only once. The report is not listed for
transfer and is excluded from the bundle total. These file sizes do not measure
calculator resident allocations, transport overhead or peak installation RAM.
