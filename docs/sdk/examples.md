# Checklist and other examples

All examples come with the [SDK](getting-started.md). Look in `share/hpclang/examples/`
for the source and a README for each app.

## Build a checklist

Press **Enter** to check **Keys**, then **2** to reverse the list. The checkmark
and the selection move with **Keys**. Press **ON** to exit without saving.
These screens show both steps on an emulated HP 50g.

![Keys selected in the first row after Enter](screens/checklist-mark.png)
![Keys still selected in the last row after pressing 2](screens/checklist-reverse.png)

Use the same shell and `SDK` as [Hello](getting-started.md#build-hello).
Run this next to your `hello` folder.

```sh
cmake -E copy_directory "$SDK/share/hpclang/examples/checklist" checklist
cmake -S checklist -B build/checklist -DCMAKE_BUILD_TYPE=MinSizeRel \
  -DCMAKE_TOOLCHAIN_FILE="$SDK/share/hpclang/cmake/toolchains/hpclang-armv4t.cmake" \
  -DCMAKE_PREFIX_PATH="$SDK"
cmake --build build/checklist
```

**HP 48gII, 49g+, 50g** — [send your model's `.hp`](armtoolbox.md) from
`build/checklist/checklist-launchers/`. Launch it with **PrRUN**.

**HP 39g+, 39gs, 40gs** — [prepare the Aplet files](aplet.md), then run
the two commands below. Transfer the model folder inside
`build/checklist/checklist-aplet/`. Open **Checklist**.

```sh
cmake -S checklist -B build/checklist -DHP39_APLET_ASSETS="$PWD/prepared/data"
cmake --build build/checklist
```

## Change the list

Edit the labels in `checklist/main.c`. Use short printable ASCII names,
up to 61 characters in total for the three labels. Keep each row's ID.
[How the view works](declarative-ui.md#a-checklist-with-stable-keys) explains why the checkmark follows the item.

## More small apps

- [Hello in C and C++](https://github.com/maxmixalex/hpclang/tree/main/examples/hello) — move the greeting on the screen.
- [Tone](tone.md) — change the pitch and duration of a beep.
- [Counter](https://github.com/maxmixalex/hpclang/tree/main/examples/declarative-ui-cpp) — handle Add, Reset and Quit in C++.
- [A repeating timer](https://github.com/maxmixalex/hpclang/tree/main/examples/timer-cpp) — count elapsed ticks.
- [Device manager](https://github.com/maxmixalex/hpclang/tree/main/examples/declarative-ui) — connect a simulated device, type a filter and redraw a graph.

## Storage and existing programs

- [Notebook](notebook.md) — write a note, save it and reopen it. Check the instructions for your model before installing.
- [C++ objects and files](cpp.md) — own a calculator object or read a text file on an SD card.
- [HPGCC examples](migration.md#try-a-small-hpgcc-program) — use a timer, window or text console in an existing project.

The [full catalog](https://github.com/maxmixalex/hpclang/tree/main/examples) also includes a Port 1 library installer. Back up your data before trying examples that change storage.
