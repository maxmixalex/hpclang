# hpclang

Build C and C++ applications for six HP graphing calculators. The SDK combines
an LLVM toolchain, a shared runtime and launchers for the original calculator OS.

## Start building

1. [Install the SDK and build Hello](sdk/getting-started.md). The first project includes both C and C++.
2. Choose the [Aplet transfer procedure](sdk/getting-started.md#package-an-hp39-aplet) or [ARMToolbox launcher](sdk/getting-started.md#transfer-and-launch-on-hp48gii-hp49g-or-hp50g) for your model.
3. Try a [tone](sdk/getting-started.md#play-a-calculator-tone), a [checklist](sdk/declarative-ui.md#a-checklist-with-stable-keys) or the [Notebook application](sdk/getting-started.md#run-notebook-without-library-275).

## Choose a guide

| I want to… | Read |
| --- | --- |
| Build a keyboard-driven interface | [Declarative UI](sdk/declarative-ui.md) |
| Handle errors and release resources | [Results and ownership](sdk/api-conventions.md) |
| Fit an application into available RAM | [Memory budgets](sdk/memory.md) |
| Save backups or work with installed libraries | [Native storage](sdk/ports.md) |
| Bring over an existing program | [Migration guide](sdk/migration.md) and [HPGCC compatibility](development/hpgcc-compat.md) |
| Check a model or service | [Platforms](development/platforms.md) and [API reference](development/api-reference.md) |

## Calculator support

| Models | Family | Standard launch path |
| --- | --- | --- |
| HP 39g+, 39gs, 40gs | `hp39` | Aplet and ARMToolbox39 |
| HP 48gII | `hp48` | ARMToolbox48 and PrRUN |
| HP 49g+, 50g | `hp4950` | ARMToolbox and PrRUN |

All six models have passed Direct execution and original-OS launch and return
over USB in emulation. HP 39gs has also passed a physical runtime and return
check. The [service matrix](sdk/getting-started.md#choose-services-at-runtime)
depends on both the device and launch path. Port 2 space reclamation requires
a paired recovery library on HP 49g+ or 50g. Flash timing and endurance remain
unverified on hardware.

## Work on the SDK

Start with the [development guide](https://github.com/maxmixalex/hpclang/blob/main/DEVELOPMENT.md)
or [简体中文开发指南](https://github.com/maxmixalex/hpclang/blob/main/DEVELOPMENT.zh-CN.md).
The [architecture](development/architecture.md) and [application ABI](development/abi.md)
describe how a program starts and returns. For details, read
[launcher measurements](development/launchers.md), the
[Port 2 recovery design](development/recovery.md) or
[catalog relocation](development/relocation.md).
See the [roadmap](development/roadmap.md)
for accepted scope and [validation](development/validation.md) for release
criteria and test commands.
