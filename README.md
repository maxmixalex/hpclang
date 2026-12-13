# hpclang

[简体中文](README.zh-CN.md) · [SDK guide](docs/sdk/getting-started.md) · [Examples](examples/README.md) · [Development](DEVELOPMENT.md)

Write C and C++ applications for six ARM-based HP graphing calculators.
hpclang uses LLVM and CMake to build a shared application image and a launcher
for each model. You can also target a single calculator to save memory.

- Draw text and graphics, play tones, read keys and handle timers.
- Build a [declarative UI in C](docs/sdk/declarative-ui.md) with focus, scrolling, controlled input and a custom canvas.
- Use [C++ resource handles](docs/sdk/getting-started.md#own-calculator-objects-in-c) or [port an HPGCC application](docs/sdk/migration.md).
- Store notes and calculator objects using the [services available on the running device](docs/sdk/getting-started.md#choose-services-at-runtime).

## Build Hello

Download **verified-sdk** from a [successful Core build on main](https://github.com/maxmixalex/hpclang/actions/workflows/atfe-runtime.yml?query=branch%3Amain+is%3Asuccess).
Unpack the browser download to get `hpclang-sdk.zip`. The [installation guide](docs/sdk/getting-started.md#distribute-or-unpack-the-sdk)
covers checksum verification and building the SDK from source.

Use CMake 3.20 or newer, Make or Ninja, Python 3 (tested with 3.12) and Arm Toolchain for Embedded
(ATfE, tested with 22.1.0). In an empty working directory containing the ZIP,
set `ATFE` to your extracted toolchain and run these commands in a POSIX shell.

```sh
export ATFE=/path/to/atfe
export PATH="$ATFE/bin:$PATH"
SDK="$PWD/sdk"
cmake -E make_directory "$SDK"
cmake -E chdir "$SDK" cmake -E tar xf "$PWD/hpclang-sdk.zip"
cmake -E copy_directory "$SDK/share/hpclang/examples/hello" hello
cmake -S hello -B build/hello -DCMAKE_BUILD_TYPE=MinSizeRel \
  -DCMAKE_TOOLCHAIN_FILE="$SDK/share/hpclang/cmake/toolchains/hpclang-armv4t.cmake" \
  -DCMAKE_PREFIX_PATH="$SDK"
cmake --build build/hello
```

Edit [main.c](examples/hello/main.c) or [main.cpp](examples/hello/main.cpp) in
your `hello` copy to [change the greeting](examples/hello/README.md#change-the-greeting).
Run the last command again. Both programs display the greeting for about
two seconds, then return to the calculator OS.

## Run it on your calculator

| Models | What to transfer |
| --- | --- |
| HP 39g+, 39gs, 40gs | [Prepare the Aplet assets](docs/sdk/getting-started.md#package-an-hp39-aplet) and reconfigure with `-DHP39_APLET_ASSETS=/path/to/data`. Rebuild and transfer the selected model's Aplet folder. Keep `footprint.json` on the computer. |
| HP 48gII, 49g+, 50g | [Set up ARMToolbox](docs/sdk/getting-started.md#transfer-and-launch-on-hp48gii-hp49g-or-hp50g) and send the matching `.hp` object from `build/hello/hello_c-launchers/` or `build/hello/hello_cpp-launchers/`. |

The `.hpc` file is the application image embedded by the launcher. Standard
builds use the calculator's original OS. Obtain the model-specific Aplet
resources or ARMToolbox library separately.

## Try an application

| Example | Try this |
| --- | --- |
| [Tone](examples/tone/README.md) | Change the pitch and duration of a beep. |
| [Checklist](examples/checklist/README.md) | Toggle a row with Enter. Press **2** to reverse the list and follow the focus. |
| [Device manager](examples/declarative-ui/README.md) | Retry a simulated scan and change the waveform. |
| [C++ counter](examples/declarative-ui-cpp/README.md) | Add, reset and quit from the keyboard. |
| [Notebook](examples/notebook/README.md) | Edit and save a note. Read the model-specific installation and backup instructions first. |

Notebook has experimental [standalone downloads](examples/notebook/README.md#install-on-the-calculator).
On HP 49g+ and 50g with Stock 2.15, the default download assumes an empty Port 1.
Check existing contents before transfer. [Automatic Port 2 recovery](docs/sdk/getting-started.md#experimental-automatic-space-recovery)
requires a matching, explicitly enrolled library. Physical Flash timing and endurance remain unverified.

## Project and license

All six models have launch and return tests in emulation, including USB transfers
to the original OS. HP 39gs also has a physical runtime and return check.
See the [documentation](https://maxmixalex.github.io/hpclang/),
[validation results](docs/development/validation.md) and [roadmap](docs/development/roadmap.md).
The [development guide](DEVELOPMENT.md) covers repository layout, Python tasks and CI.

hpclang is distributed under the [MIT license](LICENSE). Fonts, historical tools
and third-party components have [separate terms and credits](docs/development/licensing.md).
