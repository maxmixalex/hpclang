# Calculator models

[Build Hello](../sdk/getting-started.md) once, then follow the instructions for
the model printed on your calculator. The paths below start in `build/hello/`.
For the C++ version, replace `hello_c-` with `hello_cpp-`.

## HP 39g+

[Package and send the Aplet](../sdk/aplet.md) in `hello_c-aplet/hp39gplus/`.
Open **Hello C → Start**. The display is 131 × 64 pixels.
For a [smaller build](../sdk/build-options.md#build-for-one-model), use `hp39gplus`.

## HP 39gs

[Transfer the Aplet](../sdk/aplet.md) in `hello_c-aplet/hp39gs/` and choose
**Hello C → Start**. The display is 131 × 64 pixels.
This model has also passed a runtime and return check on a physical calculator.

## HP 40gs

[Transfer the Aplet](../sdk/aplet.md) in `hello_c-aplet/hp40gs/`.
Choose **Hello C → Start**. Its 131 × 64 display matches the 39gs.
Use the `hp40gs` package even when the same source runs on both.

## HP 48gII

Send `hello_c-launchers/hp48gii.hp` and choose **ARMTo → PrRUN**.
[Install ARMToolbox48 in Port 0](../sdk/armtoolbox.md#hp-48gii) on first use.
The tested USB model has a 131 × 64 display and 256 KiB of RAM.

## HP 49g+

Send `hello_c-launchers/hp49gplus.hp` and choose **ARMTo → PrRUN**.
[Install ARMToolbox in Port 2](../sdk/armtoolbox.md#hp-49g-and-hp-50g) on first use.
The 131 × 80 display gives you 16 more rows of pixels than the HP 48gII.
[SD files](../sdk/cpp.md#close-a-file) are available on this model.

## HP 50g

Send `hello_c-launchers/hp50g.hp` and choose **ARMTo → PrRUN**.
[Install ARMToolbox in Port 2](../sdk/armtoolbox.md#hp-49g-and-hp-50g) on first use.
Try [Checklist](../sdk/examples.md#build-a-checklist) on the 131 × 80 display.
For storage, you can use [native ports](../sdk/ports.md) or [SD files](../sdk/cpp.md#close-a-file).

## Status matrix

All six models have launch and return checks in original-OS emulation. Physical checks are listed separately.

| Model | Model ID | Platform | Runtime validation | Stock launcher validation |
| --- | ---: | --- | --- | --- |
| HP 39g+ | 1 | `hp39` | verified D1.55 full-NOR emulator PASS | USB APLET/ARMToolbox39 PASS |
| HP 39gs | 2 | `hp39` | real hardware PASS; emulator PASS | real hardware return PASS; stock emulator PASS |
| HP 40gs | 3 | `hp39` | official-ROM emulator PASS | stock emulator PASS |
| HP 48gII | 4 | `hp48` | verified full-NOR emulator PASS | ARMToolbox48/PrRUN E2E PASS; payload, control-flow return, and settled Stock UI repaint are all witnessed |
| HP 49g+ | 5 | `hp4950` | native-bootloader emulator PASS | ARMToolbox/PrRUN E2E PASS |
| HP 50g | 6 | `hp4950` | native-bootloader emulator PASS | ARMToolbox/PrRUN E2E PASS |

See [test inputs](fixtures.md) and [validation](validation.md) for firmware versions and coverage.

### HP 39g+, HP 39gs, and HP 40gs

The `hp39` platform uses the HP39 aplet/container path and ARMToolbox39/library 275. Its launcher has a distinct Saturn-to-ARM mapping and does not need to expose later HP49/50 launcher features to applications.

The common runtime is validated on HP 39gs hardware and on official HP 39gs/40gs ROMs in the ARM emulator. The same historical HPGCC39 aplet/library boundary also produces a model-1 HP 39g+ hardware-validation package.

HP 39g+ now uses a verified 1 MiB D1.55 full-NOR dump from real hardware. Direct runtime and the original-Stock USB install/launch path pass against that fixture. Its native-font follow-up uses independently located D1.55 tables in NOR pages `0x6e`/`0x6f`, with a model-specific pixel oracle. See the [accepted font checks](validation.md#final-font-validation-closure).

The preferred HP39/40 stock fixture path uses the original ROM's own transfer/install logic. Direct SRAM or flash patching is only a fallback. The obsolete Conn3x GUI is not part of the emulator regression contract.

### HP 48gII launch tests

Historical HPGCC 1.x contains a dedicated ARMToolbox48 path. Important differences from HP49/50 include the 131×64 display, 256 KiB physical RAM in the validated second-generation USB model, a distinct firmware identity, and a launcher memory model without the normal HP49/50 Port1/ERAM scan.

The `hp48` platform feeds the same common bootstrap and HPC1 image on a genuine HP48gII full-NOR fixture. Direct runtime passes and returns cleanly.

The full Stock gate transfers ARMToolbox48 and `HPCLANG.HP` through Kermit, installs library 275 into Port 0, warmstarts, launches `ARMTo` / `PrRUN`, and reaches the same HPC1 PASS result. The current default is USB, and canonical six-model USB Stock Runtime passes; UART remains an explicit override. Historically, Runtime #122 first closed the full serial return path, and Runtime #135 (`35298949365`) repeated payload PASS, control-flow restoration, stage-window teardown, exact keyboard progression, and settled Stock repaint. Gallery #112 (`35298949457`) independently established the settled HP48 return around the live native-font path.

The architecture criterion is met: HP48gII executes the same HPC1 image and common bootstrap without a distinct application ABI. Payload correctness, control-flow restoration, and visible Stock UI restoration remain separate evidence dimensions, but all three now have passing automated witnesses.

### HP 49g+ and HP 50g

HP 49g+ and HP 50g share the standard ARMToolbox lineage, the `hp4950` platform implementation, the official 2.15 OS image, the stock File Manager/ARMToolbox sequences, and the HPC1 ABI.

Their established SD original-system path is shown below. USB is now the profile default and transfers SETUP/HPCLANG through Kermit before installing library 275 into Port 2; see [USB migration evidence](stock-usb-transport.md). Storage explicitly retains the SD/VVFAT path.

```text
model-specific ARM bootloader + shared official 2.15 OS
 -> install ARMToolbox/library 275 from SD
 -> materialize HPCLANG.HP
 -> ARMTo
 -> PrRUN
 -> HPC1 RUNTIME PASS
```

The same stock UI sequence passes on both models. The validated model-specific boot difference is the native ARM bootloader: `boot-49g+.bin` versus `boot-50g.bin`. That difference belongs in model fixture metadata, not in a separate runtime or application ABI.

## Hardware baseline

All native targets use an ARM9/ARM920T-class ARMv4T core. Their RAM, display, flash, bootloader, and calculator-side launch environments differ; those differences belong in platform or model metadata.

Saturn-only HP 39G/40G, classic HP 48, and HP 49G machines are outside the native hpclang runtime scope.
