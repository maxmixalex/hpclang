# Tone playback

Play a short beep on any of the six calculators. It lasts 100 milliseconds and the
app returns without drawing anything. To change the pitch, [edit the two numbers](#change-the-tone).

```c
#include <hpclang/sound.h>
#include <stddef.h>

int main(void) {
  return hpclang_sound_play(880, 100, NULL, NULL) == 0 ? 0 : 1;
}
```

## Build and run

Use the shell from [Build Hello](getting-started.md#build-hello).

```sh
cmake -E copy_directory "$SDK/share/hpclang/examples/tone" tone
cmake -S tone -B build/tone -DCMAKE_BUILD_TYPE=MinSizeRel \
  -DCMAKE_TOOLCHAIN_FILE="$SDK/share/hpclang/cmake/toolchains/hpclang-armv4t.cmake" \
  -DCMAKE_PREFIX_PATH="$SDK"
cmake --build build/tone
```

**HP 48gII, 49g+, 50g** — [send the matching file](armtoolbox.md) from
`build/tone/tone-launchers/` and choose **PrRUN**.

**HP 39g+, 39gs, 40gs** — after [preparing the Aplet files](aplet.md),
run these two lines. Transfer your model's folder from `build/tone/tone-aplet/`
and open **Tone**.

```sh
cmake -S tone -B build/tone -DHP39_APLET_ASSETS="$PWD/prepared/data"
cmake --build build/tone
```

## Change the tone

In `tone/main.c`, change `880, 100` to `440, 200`. Rebuild and transfer.
You should hear a tone one octave lower that lasts twice as long.

`hpclang_sound_play` waits until the tone ends, then restores the timer and output pin.
For a program that keeps responding to keys, start the tone with
`hpclang_sound_start` and collect the result with `hpclang_sound_status`.
The API generates square waves. Sampled audio such as PCM or WAV would need
a separate player.
