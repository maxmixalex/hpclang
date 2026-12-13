# Hello in C and C++

The two programs draw a greeting near the top left, wait two seconds and
return to the calculator OS. Build both to compare [main.c](main.c) and
[main.cpp](main.cpp). They share the display surface and the `@mini` font.
The C++ version uses `hpclang::surface_ref` and `std::chrono::seconds`.

## Build and run

Copy `share/hpclang/examples/hello` from the installed SDK. Open a shell
in the copy and put the Arm Toolchain for Embedded `bin` directory on
`PATH`. Set `SDK` to the directory that contains `share/hpclang`.

```sh
SDK=/path/to/sdk
cmake -S . -B build -DCMAKE_BUILD_TYPE=MinSizeRel \
  -DCMAKE_PREFIX_PATH="$SDK" \
  -DCMAKE_TOOLCHAIN_FILE="$SDK/share/hpclang/cmake/toolchains/hpclang-armv4t.cmake"
cmake --build build
```

- On HP 39g+, 39gs or 40gs, [prepare the Aplet assets](https://maxmixalex.github.io/hpclang/sdk/getting-started/#package-an-hp39-aplet)
  and add `-DHP39_APLET_ASSETS=/path/to/data` during configuration. Transfer
  the contents of `build/hello_c-aplet/<model>/` or `build/hello_cpp-aplet/<model>/`,
  leaving `footprint.json` on the computer.
- On HP 48gII, 49g+ or 50g, [set up ARMToolbox](https://maxmixalex.github.io/hpclang/sdk/getting-started/#transfer-and-launch-on-hp48gii-hp49g-or-hp50g)
  and transfer the matching `<model>.hp` from `build/hello_c-launchers/`
  or `build/hello_cpp-launchers/`.

## Change the greeting

Replace `"Hello C"` with `"Hello HP"` inside `HPCLANG_UI_TEXT` in [main.c](main.c).
Run `cmake --build build` again. The [CMake project](CMakeLists.txt) uses
`STATIC_AUTO` to include the glyphs needed by the marked strings. Change
the two coordinates in `hpclang_surface_draw_text` to move the text.
