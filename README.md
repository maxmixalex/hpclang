# hpclang

hpclang is an LLVM-native SDK for the ARM-based HP graphing calculators. It uses one ARMv4T/AAPCS32 application ABI and one common runtime across six calculator profiles.

The same C or C++ application can target HP39g+, HP39gs, HP40gs, HP48gII,
HP49g+ and HP50g. The default build produces a shared HPC1 image and a
launcher for each model. A model-specific build can reduce memory use.

## Build your first application

Download `verified-sdk` from a [successful main build](https://github.com/maxmixalex/hpclang/actions/workflows/atfe-runtime.yml?query=branch%3Amain+is%3Asuccess).
The [SDK guide](docs/sdk/getting-started.md) lists the Arm Toolchain for Embedded requirements and explains how to unpack the SDK and build Hello in C and C++.
Each example displays its greeting for about two seconds and returns to the calculator OS.

| Try next | What to look for |
| --- | --- |
| [Tone](docs/sdk/getting-started.md#play-a-calculator-tone) | Change the frequency and duration of a beep. The guide shows how to build it for HP39gs. |
| [Checklist in C](examples/checklist/README.md) | Check a row with Enter, then reverse the list with **2**. [Stable keys](docs/sdk/declarative-ui.md#a-checklist-with-stable-keys) keep the focus on the same item. |
| [C device manager](examples/declarative-ui/README.md) | Connect a simulated device, retry a scan and change the waveform. |
| [C++ counter](examples/declarative-ui-cpp/README.md) | Add, reset and quit using the keyboard. |
| [HPGCC window](examples/hpgcc-window/README.md) | Press a digit to move the animated rectangle. ON exits early. |
| [Notebook](examples/notebook/README.md) | Download an experimental app for your model from a successful **CI / Core runtime** run. Check the storage requirements before transferring it. |

For HP39g+, HP39gs or HP40gs, [prepare the Aplet resources](docs/sdk/getting-started.md#package-an-hp39-aplet) separately.
Hello, Checklist, the other UI examples, the HPGCC window and Tone use `HP39_APLET_ASSETS` for regular Aplets. Open the model folder in your transfer client and keep `footprint.json` on the computer.
For HP48gII, HP49g+ and HP50g, follow the [launcher setup](docs/sdk/getting-started.md#transfer-and-launch-on-hp48gii-hp49g-or-hp50g).

The independent [Notebook download](examples/notebook/README.md#install-on-the-calculator)
uses four files on HP39/40 and offers HOME and Port 0 launchers on HP48gII.
On HP49g+ and HP50g with Stock 2.15, check Port 1 first. The default download
assumes an empty port. Follow the preparation instructions for an occupied port.

## Validation

All six models have Direct and original-ROM USB launch and return tests in emulation.
HP39gs also has a physical runtime and return check.
Native storage capabilities vary by model and launcher. [Automatic Port 2 recovery](docs/sdk/getting-started.md#experimental-automatic-space-recovery)
is opt-in on HP49g+ and HP50g. Flash timing and endurance on physical devices remain unverified.

See the [roadmap](docs/development/roadmap.md) for milestone status and
[validation](docs/development/validation.md) for the release checks.

## Development documentation

The [documentation site](https://maxmixalex.github.io/hpclang/) includes
[API and HPGCC coverage](docs/development/api-reference.md) for HPGCC 1.0.3,
1.1, 2.0 SP2 and HPGCC3. Zensical builds the site from [docs/](docs/) and
[zensical.toml](zensical.toml).

Historical HPGCC source is used as implementation evidence only. A normal hpclang build does not depend on GCC, historical HPGCC runtime objects, or a replacement calculator ROM.


## Development checks

Run `tools/lint.sh` for the repository lint gate: Ruff checks the Python 3.12 host tools and ShellCheck checks tracked shell scripts. C host/unit builds continue to use `-Wall -Wextra -Werror`.

Run `tools/format.sh` to format tracked C/C++ and Python sources with clang-format and Ruff. `tools/format.sh --check <files...>` checks selected files without rewriting them. Quality checks all owned C/C++ and Python sources against the committed format baseline. Third-party and generated font sources are excluded. Use clang-format from the pinned ATfE toolchain and Ruff from `tools/requirements-quality.txt`.

Run `ATFE=/path/to/atfe tools/analyze.sh` for Clang static analysis using the
four CMake compilation databases: host unit tests and ARM Runtime, Font Gallery,
and Object mutation builds.
See [Validation](docs/development/validation.md) for scope and CI responsibilities.
