# Testing hpclang

Use the smallest test that demonstrates the change, then run the broader
checks in the [development guide](../DEVELOPMENT.md).

| Area | What it verifies | Starting point |
| --- | --- | --- |
| [Documentation](docs/) | Markdown link parsing, headings and site navigation | `poetry run poe docs` |
| [Host tests](unit/) | C and C++ behavior, allocation failures, API contracts and Python tools | `poetry run poe cpp-test` |
| [Compatibility](compat/) | Observable behavior of historical applications and migrated sources | [Compatibility inventory](../docs/development/hpgcc-compat.md) |
| [Installed SDK](sdk/) | Reproducible archives, public headers, moved installations, examples and release downloads | `poetry run poe package` |
| [Font CMake tests](font-cmake/) | Selection of fonts and text at configuration and build time | [Font guide](../runtime/fonts/README.md) |
| [Font assets](../runtime/fonts/README.md) | Reproducible generation, size limits and glyphs for every face | `poetry run poe fonts check` |
| [Port 2 recovery](../docs/development/recovery.md#independent-test-application) | Build the four independent test configurations from Core CI | `poetry run poe recovery-build` |
| [Calculator tests](e2e/) | Device behavior, transfer, launch, return, display and storage | `poetry run poe e2e runtime` |

## Host tests

Register native tests in [unit/CMakeLists.txt](unit/CMakeLists.txt). Python
files matching `unit/test_*.py` are discovered automatically. Run the Python
subset with `poetry run poe python-test`. To repeat one native test after a
build, use `ctest --test-dir build/unit -R '^rpl_port$' --output-on-failure`.

The Quality workflow runs `poetry run poe python-check`, including the native
font tests. If you skipped Git LFS downloads, fetch just the HP 39g+ fixture
before running the host tests.

```sh
git lfs pull --include="tests/e2e/fixtures/hp39gplus/flash.bin.xz"
```

Keep these tests independent of a running emulator and Stock UI navigation.
Use a small fixture for hardware-independent behavior. Some tests read
checked-in reference data and compile probes with the host compiler.

## Calculator tests

The runtime suite covers the common ABI, boot, clock, display, keyboard and
storage. Direct tests launch the application through the bootstrap. Stock
tests drive the original calculator OS, including transfer and the return to
an interactive screen. The build command only produces the payload. Execution
requires x50ng and the [matching firmware](../docs/development/fixtures.md).

Preview a CI matrix or build one application before starting x50ng.

```sh
poetry run poe e2e-matrix runtime
poetry run poe e2e-matrix objects
poetry run poe e2e runtime --family hp4950 --model hp50g --output build/test-50g
```

Check the generated `e2e.hpc`, `e2e.elf`, `e2e.result-address` and
`launchers/` in `build/test-50g`. Keep notes and other inputs outside that
directory. To compile a full matrix under `build/e2e`, append `--build`
to the corresponding matrix command. The runtime build also prepares the
HP 49g+ and 50g clients for the Port 1, library startup, window and UI tests.

To prepare Stock assets after building or downloading the payloads, use
the same matrix command with `--stock-assets`. The preparation step uses the
[HP39 Aplet resources](../docs/sdk/getting-started.md#package-an-hp39-aplet)
and ARMToolbox. It can download missing resources into `.cache/`. Install
`innoextract` for first-time setup. To work on a single suite, add `--suite`.

```sh
poetry run poe e2e-matrix objects --build
poetry run poe e2e-matrix objects --stock-assets --suite object-mutation
```

[Prepare the portable x50ng bundle](../docs/development/e2e.md#run-a-direct-test)
under `build/x50ng/dist` or pass `--dist /path/to/dist` to share a copy.
Choose a Direct suite from the [runtime registry](e2e/runtime-suites.json).
Run one family or select an individual calculator. The harness can download missing
firmware and replaces the selected models' state and screenshots under
`build/`. Save any state you need before starting it.

```sh
poetry run poe e2e runtime
poetry run poe e2e-direct runtime --family hp39 --model hp39gs
```

Pass `--input build/e2e/runtime` to run a matrix build. The command uses
the same keyboard and suite-specific checks as CI. For Stock and the
specialized suites, see [running calculator tests](../docs/development/e2e.md).

Keep `build/assets/` for generated transfer files. A Stock asset build
replaces the selected suite's files.

- [Target profiles](e2e/targets/) select model and family capabilities.
- [Runtime suites](e2e/runtime-suites.json) describe the CI build and execution combinations.
- [Sequences](e2e/sequences/) provide calculator UI input. [Specifications](e2e/specs/) record expected observations.
- [Harness](e2e/harness/) contains x50ng integration, transports and shared verifiers.
- [Font Gallery](e2e/font-gallery/README.md) and [object mutation](e2e/object-mutation/) have focused payloads. The storage build mode exercises SD and file lifecycles.

Keep shared runtime behavior in the canonical application. Add a focused
payload for a distinct lifecycle or visual test, and reuse the existing
profiles and harness. See the [launcher and relocation tests](../docs/development/relocation-tests.md)
for offline probes that need a specific original-OS snapshot.
See [running calculator tests](../docs/development/e2e.md) and the
[acceptance criteria](../docs/development/validation.md) for the required
evidence and the difference between emulator and hardware coverage.
