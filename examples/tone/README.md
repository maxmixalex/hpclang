# Play a tone

[main.c](main.c) plays an 880 Hz square wave for 100 milliseconds and
returns to the calculator OS. The program draws no text or graphics. All six models
support the tone API, including HP 39g+, 39gs and 40gs.

## Build and run

Copy `share/hpclang/examples/tone` from the installed SDK. Run these commands
from the copy with the Arm Toolchain for Embedded `bin` directory on `PATH`.
Set `SDK` to the directory that contains `share/hpclang`.

```sh
SDK=/path/to/sdk
cmake -S . -B build -DCMAKE_BUILD_TYPE=MinSizeRel \
  -DCMAKE_PREFIX_PATH="$SDK" \
  -DCMAKE_TOOLCHAIN_FILE="$SDK/share/hpclang/cmake/toolchains/hpclang-armv4t.cmake"
cmake --build build
```

- On HP 39g+, 39gs or 40gs, [prepare the Aplet assets](https://maxmixalex.github.io/hpclang/sdk/getting-started/#play-a-calculator-tone)
  and add `-DHP39_APLET_ASSETS=/path/to/data` during configuration. Transfer
  the files from `build/tone-aplet/<model>/` except `footprint.json`, then
  open **Tone** in the Aplet library.
- On HP 48gII, 49g+ or 50g, [set up ARMToolbox](https://maxmixalex.github.io/hpclang/sdk/getting-started/#transfer-and-launch-on-hp48gii-hp49g-or-hp50g)
  and transfer the matching `build/tone-launchers/<model>.hp`.

## Try another sound

Change the first two arguments to `hpclang_sound_play` from `880, 100` to
`440, 200`. Rebuild with `cmake --build build`. The tone is one octave lower
and lasts twice as long. The call waits for playback to finish and restores
the timer and output pin before returning.
