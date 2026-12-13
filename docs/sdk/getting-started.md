# Build your first app

Hello draws **Hello C** on the calculator for two seconds and returns to the OS.
You can build both the C and C++ versions before connecting a calculator.

## Get the tools

- Install CMake 3.20 or newer, Make or Ninja, and Python 3. We test with Python 3.12.
- Extract [Arm Toolchain for Embedded 22.1.0](https://github.com/arm/arm-toolchain/releases/tag/release-22.1.0-ATfE). Find the folder that contains `bin/clang`.
- Sign in to GitHub, open a [successful main build](https://github.com/maxmixalex/hpclang/actions/workflows/atfe-runtime.yml?query=branch%3Amain+is%3Asuccess) and download **verified-sdk** under **Artifacts**.
  Unzip it once. Keep the inner `hpclang-sdk.zip` intact.

[Download expired? Install from source.](installation.md#install-from-source)

## Build Hello

Put `hpclang-sdk.zip` in an empty folder. Open a shell there, such as Bash
on Linux or WSL. Replace `/path/to/atfe` with the toolchain folder.

```sh
export ATFE="/path/to/atfe"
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

Keep this shell open. Look in `build/hello/hello_c-launchers/` for the model files.
The C++ version is in `hello_cpp-launchers/`.

## Run it

- **[HP 39g+, 39gs, 40gs](aplet.md)** — make an Aplet folder with one extra build step.
- **[HP 48gII, 49g+, 50g](armtoolbox.md)** — send the `.hp` file for your model.

Leave `.hpc`, `.bin` and `.elf` files on the computer.

## Change the greeting

In `hello/main.c`, change `HPCLANG_UI_TEXT("Hello C")` to `HPCLANG_UI_TEXT("Hello HP")`.
Run `cmake --build build/hello` again and transfer the updated app.
The next time you open it, you should see **Hello HP**.

[Fix a build or transfer problem](troubleshooting.md) · [Try another example](examples.md) · [中文入门](quick-start-zh.md)
