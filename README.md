# hpclang

hpclang is an LLVM-native SDK for the ARM-based HP graphing calculators. It uses one ARMv4T/AAPCS32 application ABI and one common runtime across six calculator profiles.

The implementation is organized into three platform families:

- `hp39`: HP 39g+, HP 39gs, HP 40gs;
- `hp48`: HP 48gII;
- `hp4950`: HP 49g+, HP 50g.

Applications are packaged as model-independent HPC1 images. Calculator-specific code handles the native package format, memory setup, stock-system launcher, and return path.

## Build your first application

Download the `verified-sdk` artifact from a successful main build, then follow the SDK guide to unpack it and build the external `hello` example for your calculator. The archive contains the runtime, headers, CMake files and examples. The build uses the Arm Toolchain for Embedded. [Main SDK builds](https://github.com/maxmixalex/hpclang/actions/workflows/atfe-runtime.yml?query=branch%3Amain+is%3Asuccess) · [Getting started](docs/sdk/getting-started.md)

Experimental Notebook downloads are available in successful **CI / Core runtime** runs. HP 39g+, HP 39gs and HP 40gs each have a four-file Aplet. The HP 48gII archive contains HOME and Port 0 launchers. On HP 49g+ and HP 50g Stock 2.15, use the download directly with an empty Port 1 or prepare its data file for a known occupied layout. See the [model-specific download and transfer instructions](examples/notebook/README.md).

## Validation

All six models have Direct runtime evidence. HP 39gs also passes the canonical runtime on real hardware.

HP 39g+ uses a verified real-machine D1.55 full-NOR fixture. All six models
pass canonical original-system USB launch and Direct runtime E2E. The separate
Storage and Font Gallery workflows also pass on the accepted integration head;
their Stock tests retain SD and UART/SD paths. See
[Validation](docs/development/validation.md) for the formal acceptance records.
USB transport implementation is complete;
repeated-run performance benchmarking is tracked independently in
[Stock USB transport](docs/development/stock-usb-transport.md).

The ALG/RPN setup and keyboard readiness fixes passed the Quality gates at
`fdcd38b7`. Main completed M7.3f at `d1dd4688`. For the current M8 status,
including native port services and application release qualification, see the
[development roadmap](docs/development/roadmap.md).

## Development documentation

The current documentation is an internal Development site built with Zensical:

- source: [`docs/`](docs/);
- configuration: [`zensical.toml`](zensical.toml);
- published site: <https://maxmixalex.github.io/hpclang/>;
- API progress/parity: [`docs/development/api-reference.md`](docs/development/api-reference.md), including HPGCC 1.0.3 / 1.1 / 2.0 SP2 / HPGCC3 comparison.

Historical HPGCC source is used as implementation evidence only. A normal hpclang build does not depend on GCC, historical HPGCC runtime objects, or a replacement calculator ROM.


## Development checks

Run `tools/lint.sh` for the repository lint gate: Ruff checks the Python 3.12 host tools and ShellCheck checks tracked shell scripts. C host/unit builds continue to use `-Wall -Wextra -Werror`.

Run `tools/format.sh` to format tracked C/C++ and Python sources with clang-format and Ruff. `tools/format.sh --check <files...>` checks selected files without rewriting them. Quality checks all owned C/C++ and Python sources against the committed format baseline. Third-party and generated font sources are excluded. Use clang-format from the pinned ATfE toolchain and Ruff from `tools/requirements-quality.txt`.

Run `ATFE=/path/to/atfe tools/analyze.sh` for Clang static analysis using the
four CMake compilation databases: host unit tests and ARM Runtime, Font Gallery,
and Object mutation builds.
See [Validation](docs/development/validation.md) for scope and CI responsibilities.
