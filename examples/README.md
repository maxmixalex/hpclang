# SDK examples

Start with [Hello in C](hello/main.c) or [Hello in C++](hello/main.cpp). Both
use the same [CMake project](hello/CMakeLists.txt). The other applications
each have their own project, so you can copy just the folder you need.

## Build one example

Follow the [SDK installation guide](https://maxmixalex.github.io/hpclang/sdk/getting-started/)
and put the ATfE `bin` directory on your `PATH`. Set `SDK` to the installed prefix
that contains `share/hpclang`. For example, build Checklist in a fresh directory.

```sh
SDK=/path/to/sdk
cmake -E copy_directory "$SDK/share/hpclang/examples/checklist" checklist
cmake -S checklist -B build/checklist -DCMAKE_BUILD_TYPE=MinSizeRel \
  -DCMAKE_TOOLCHAIN_FILE="$SDK/share/hpclang/cmake/toolchains/hpclang-armv4t.cmake" \
  -DCMAKE_PREFIX_PATH="$SDK"
cmake --build build/checklist
```

To build for one device, add `-DHPCLANG_BUILD_MODEL=hp39gs` or another model ID
when configuring. The HP 39/40 family also needs the [Aplet resources](https://maxmixalex.github.io/hpclang/sdk/getting-started/#package-an-hp39-aplet)
to create transfer folders.

## Find a starting point

| Directory | What you can learn |
| --- | --- |
| [hello](hello/README.md) | Draw a greeting, wait two seconds and return to the OS in C or C++. |
| [tone](tone/README.md) | Play an 880 Hz tone for 100 ms. |
| [checklist](checklist/README.md) | Keep keyboard focus on the same item when the order changes. |
| [declarative-ui](declarative-ui/README.md) | Combine a device list, controlled fields, background events and a canvas. |
| [declarative-ui-cpp](declarative-ui-cpp/README.md) | Use C++ scopes to build a counter with Add, Reset and Quit. |
| [timer-cpp](timer-cpp/README.md) | Poll a repeating timer and consume missed ticks. |
| [object-cpp](object-cpp/README.md) | Manage owned calculator objects and optional HOME snapshots. |
| [storage-cpp](storage-cpp/README.md) | Read `README.TXT` from a FAT SD card on HP 49g+ or 50g. |
| [hpgcc-console](hpgcc-console/README.md) | Mix console input, calculations and graphics in an existing HPGCC program. |
| [hpgcc-timer](hpgcc-timer/README.md) | Combine HPGCC timer calls with the current display API. |
| [hpgcc-window](hpgcc-window/README.md) | Drive an animated rectangle with keys and a timer. |
| [notebook](notebook/README.md) | Edit and save a note, restore backups or export to SD on supported models. |
| [port1-install](port1-install/README.md) | Install and remove sample library 1023 on HP 49g+ or 50g. |

## Before using storage

Read the example's model and storage requirements before transferring it.
The independent Notebook launchers and Port 1 installer can change the
calculator's stored objects. Back up important data and check the target port
first. For the default HP 49g+/50g Notebook transfer, Port 1 must be empty.
The [Notebook guide](notebook/README.md) covers an occupied port.
