# Declarative device manager

This ordinary C application exercises `View = f(Model)` on calculator screens:

- Two instances of the same status-card component use identical local keys.
- Connect/disconnect chooses a different button from model state.
- A controlled UTF-8 filter edits the model and filters stable device IDs.
- The deterministic simulated scan fails once, succeeds on retry and supports cancellation.
- Insert and reverse preserve surviving device-control identities.
- A clipped waveform Canvas updates through a model revision.

The scan is a demonstration provider, not physical device discovery. ASCII labels
keep the packaged font small and work on all six models. The waveform uses
grayscale surface primitives; a keyboard button replaces the sketch's pointer
gesture. All content lives in a scrolling viewport.

## Build

Use an installed hpclang SDK and its toolchain, as described in the SDK getting
started guide. Set `ATFE` to Arm Toolchain for Embedded and put its `bin`
directory on `PATH`, then:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=MinSizeRel \
  -DCMAKE_PREFIX_PATH=/path/to/sdk \
  -DCMAKE_TOOLCHAIN_FILE=/path/to/sdk/share/hpclang/cmake/toolchains/hpclang-armv4t.cmake
cmake --build build
```

Configure with `-DHPCLANG_DEMO_INVERTED=ON` for the alternate palette and
`-DHPCLANG_DEMO_NATIVE_FONT=ON` to prefer the calculator's default ROM font.
When ROM glyphs are unavailable in the launch context, the explicit packaged
font remains the fallback. Both choices use the same application model,
declarations, layout engine and keyboard actions. The custom waveform keeps
its own palette. These options do not claim to reproduce the Stock interface.

For HP39g+, HP39gs and HP40gs, configure with
`-DHP39_APLET_ASSETS=/path/to/prepared-hpgcc39/data` using the resources
described in the SDK guide. Transfer `build/declarative_ui-aplet/<model>/`
and open **HP Devices**. Without those assets, the build still produces
the HPC1 image and launchers.

The example requires and caps its application read/write arena at 36 KiB through
`MIN_RW_BYTES` and `MAX_RW_BYTES`. This includes static data, heap and the reserved
8 KiB application stack. Launcher admission also accounts for application code
and startup workspace before entering the application. Inspect the generated
`declarative_ui-launchers/memory.json` for the linked image's pool requirements.
Stored objects and native allocator overhead are additional. The current LCD
DMA buffers use the application heap and are already inside its RW budget;
these settings do not reduce the Stock launcher's reservation.

## Operate

Press Up or Down to move focus and scroll the selected control into view.
Enter activates it. Try this sequence from a fresh launch.

1. Press Enter on **Connect**. Focus moves to the filter.
2. Press Down, then Enter on **Scan devices**. The first scan deliberately
   fails so you can try the error path.
3. Press Enter on **Retry** and wait for the device list. Focus moves to
   **Change wave**. Press Enter to update the plot.
4. Press Up to explore the list controls or Down and Enter to select **Exit**.
   ON also returns to Stock outside text editing.

Use the calculator's Alpha and Shift keys to type in the filter, Left and
Right to move the cursor, and Enter to accept. Try inserting a device or
reversing the order after changing an **Enabled** toggle.

The application owns a fixed 48-node/512-byte/one-task declaration configuration and
creates its renderer once. Its display session is explicitly acquired and
released. It retries display timeouts from the accepted image, reborrowing the
LCD back page each time. Startup/allocation failures return an error to the
launcher. The ARM declaration pool uses 13,692 bytes inside the 36 KiB
arena. The renderer and LCD pages also use space in that arena.

The six-model Direct and Stock tests check launcher admission, normal return,
alternate themes, and native and fallback fonts. Inspect the memory report
again after changing the component count, fonts or application code.
