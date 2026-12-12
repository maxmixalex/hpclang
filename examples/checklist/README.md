# Checklist in C

Mark items with **Enter**. Use **Up** and **Down** to move the outline.
Press **2** to reverse the three rows. The focus and checkmarks follow the
items. Press **ON** to exit. Opening the program again starts with an empty
checklist. It keeps state in memory and writes no user files or backups.

## Build

Copy this directory from `share/hpclang/examples/checklist` in an installed SDK.
Put the Arm Toolchain for Embedded `bin` directory on `PATH`, then run these
commands from the copy.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=MinSizeRel \
  -DCMAKE_PREFIX_PATH=/path/to/sdk \
  -DCMAKE_TOOLCHAIN_FILE=/path/to/sdk/share/hpclang/cmake/toolchains/hpclang-armv4t.cmake
cmake --build build
```

On HP39g+, HP39gs and HP40gs, prepare the historical Aplet assets as described
in the SDK guide. Add `-DHP39_APLET_ASSETS=/path/to/prepared-hpgcc39/data` to
the configure command. Open `build/checklist-aplet/<model>/` in the transfer
client and start **Checklist** from the Aplet library. Leave `footprint.json`
on the computer. On HP48gII, HP49g+ or HP50g, transfer the matching
`build/checklist-launchers/<model>.hp` and launch with **ARMTo → PrRUN**.

## Change the list

Edit the three labels in `main.c`. Use printable ASCII for the bundled font.
The labels share a 64-byte budget, including all three terminating NUL bytes.
Keep each ID distinct even when two labels are equal.

`view.h` is the reusable part. Each row owns a toggle with local key 1.
The component key and the event argument both come from the item's ID.
`main.c` applies each proposed change to the matching item before declaring
the next frame. The header and key hints are drawn on the display page
after copying the list from the renderer.
