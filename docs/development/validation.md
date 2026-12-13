# Validation

## Run the local checks

Set up the [development environment](https://github.com/maxmixalex/hpclang/blob/main/DEVELOPMENT.md)
and set `ATFE` to the extracted ARM toolchain. Run these tasks from the checkout.

```sh
poetry run poe check
poetry run poe package
```

`check` covers maintained sources, the host suite and the documentation.
`package` installs the SDK twice, compares the archives and builds external
clients. The [release checks](#verify-the-published-sdk-and-notebook-downloads)
also cover Aplet packaging, model-specific downloads and emulator runs.

## Quality and workflow responsibilities

| Workflow | Scope |
| --- | --- |
| Quality | Ruff, ShellCheck, strict mypy, format checks, clang-tidy and ATfE Clang analysis |
| Core runtime | C/C++ and Python unit tests, ARM build, installed SDK and model-specific packages |
| Runtime | Common ABI, keyboard, original-system USB launches, UI and application lifecycles |
| Objects | Catalog, mutation, composite objects and return-state checks |
| Storage | Filesystem fixtures, media handling and SD regressions |
| Font Gallery | Exhaustive font rendering and live Stock controls |
| Font assets and FatFs | Regeneration drift and third-party provenance |
| Documentation | Repository Markdown links, navigation, strict site build and publication |
| Maintenance | Retention of CI runs and evidence |

Run `poetry run poe format` to rewrite C, C++ and Python sources locally.
CI checks the committed result. The inventory covers tracked files and new
non-ignored files, excluding vendor trees, generated font assets and build
outputs. Ruff checks Python imports and code quality. ShellCheck reports
shell warnings. Strict mypy checks all maintained Python files together.
Use `poetry run mypy .` at the project root for the standalone type check.

`cpp-tidy` and `analyze` read CMake compilation databases for the host tests,
application examples and ARM test projects. Additional configurations include
the storage and keyboard fixtures, exit policies and recovery clients. The
launcher builder supplies its own source list and target options because
it invokes Clang directly. Both checks fail if a maintained C or C++ source
under `platform/`, `runtime/` or `examples/` has no compile command.

The analyzer uses ATfE's `clang-check`. The standalone clang-tidy driver obtains the target include
paths from the selected ATfE compiler, including its multilib selection.
Both tools use the actual project flags. Unrecognized flags retain the build
directory when compile commands are deduplicated.

Findings fail the check. The fixed-address heuristic is disabled for deliberate
MMIO and ROM accesses. The [clang-tidy configuration](https://github.com/maxmixalex/hpclang/blob/main/.clang-tidy)
also records the ABI and embedded C library constraints. Test lines that
exercise invalid inputs or documented moved-from states identify the specific
check locally. Assembly, generated assets and external x50ng builds have
separate build and execution tests.

Matching pull requests and main pushes run the relevant workflows. A local
pass, a submitted workflow and an accepted release are distinct results.
Use the tested revision and the matching run when reporting coverage.

## Continuous gates

All six models have Direct and Stock USB runtime tests. HP 39g+ uses the
verified D1.55 full-NOR fixture and the 51-key Direct transition test. The
Stock Gallery uses UART on the HP 39 family and USB on HP 48gII and HP 50g.
Storage uses SD. See [Stock USB transport](stock-usb-transport.md) and the
[firmware inventory](fixtures.md) for model-specific setup.

## M8 final acceptance

All 216 jobs across seven workflows passed on main [`663d7b11`](https://github.com/maxmixalex/hpclang/commit/663d7b1148ccad676c987d7647dc06cc872a83e8). The local build
and the downloaded SDK had the same SHA-256 digest
`e5a8cc2f08674473338562e80a59fe12be6e7351f6d12cd856cce59a7c1767ac`.

| Workflow | Results on the release commit |
| --- | --- |
| [Core](https://github.com/maxmixalex/hpclang/actions/runs/49032141672) | Installed SDK, host tests, six independent Notebook downloads and 22 native port jobs on HP49g+ and HP50g |
| [Runtime](https://github.com/maxmixalex/hpclang/actions/runs/49032141536) | 36 Direct family jobs and 102 Stock cases, including UI budgets and 17 Notebook cases |
| [Objects](https://github.com/maxmixalex/hpclang/actions/runs/49032141787) | 18 catalog, mutation and composite cases |
| [Storage](https://github.com/maxmixalex/hpclang/actions/runs/49032141715) and [Font Gallery](https://github.com/maxmixalex/hpclang/actions/runs/49032141587) | Direct and Stock storage, rendering and font checks |
| [Quality](https://github.com/maxmixalex/hpclang/actions/runs/49032141806) and [Documentation](https://github.com/maxmixalex/hpclang/actions/runs/49032141944) | Formatting, lint, Clang analysis and strict site build |

The [release verifier](#verify-the-published-sdk-and-notebook-downloads) passed
with `--final --native-ports`. The downloaded SDK and all 20 Notebook transfer
files matched the local build. Both Port 1 preparation scripts matched the SDK.
The [port tests](#m8-native-port-acceptance) cover space reclamation and
startup recovery with a matching enrolled library. Recovery completed before
later CONFIG programs and user STARTUP ran.

Local checks reproduced all 4,165 SDK manifest entries and 681 release outputs,
compiled 27 C and nine C++ headers, and passed 185 tests in each of the ordinary
and sanitized builds. Clang analyzed 434 sources.

Rebuilding the five examples below from the downloaded SDK reproduced 90 local
transfer files, including the HP39 Aplet companions, and 30 launch budgets.
The comparison used universal builds for Counter and Tone on HP49g+ and HP50g,
and model-specific builds for the other 26 combinations.

Checklist, Counter, Devices, Window and Tone each ran twice on all six original
ROMs in emulation with both universal and model-specific builds. On HP48gII,
Devices needed 116 KiB of launch space in addition to its stored program and
native allocation overhead. With about 110 KiB available, it returned before
displaying the UI. Configuring with `-DHPCLANG_BUILD_MODEL=hp48gii` reduced the
file from 51,944 to 46,364 bytes and the required pool to 108 KiB. The same
Stock state then passed both launches with the existing data intact.

These results cover the [documented launch paths](../sdk/getting-started.md).
The Tone checks measured emulator timers. One HP50g sample lasted 108 ms for
a 100 ms request. Four repeats from the same state measured 100.06–100.43 ms.
Physical audio, Flash timing and endurance, and whole-system memory bounds
remain outside this evidence.

Earlier checkpoints on this page describe the revisions they tested. See the
[roadmap](roadmap.md) for current milestone status.

## Verify the published SDK and Notebook downloads

The SDK and its Notebook input manifests are available for seven days on main
and one day on pull requests. Run the release check within that window.
Use Python 3.11 or later and an authenticated GitHub CLI with Actions read access.
For final qualification, check out the commit from a successful **CI / Core runtime**
push on main. With ATFE configured and the HP39 Aplet tools prepared, build both
inputs from that checkout. Choose a new directory for the Notebook manifests.

```sh
python3 tests/sdk/check.py --aplet-tool /path/to/hp2aplet \
  --aplet-assets /path/to/prepared-hpgcc39/data \
  --output-archive build/release/hpclang-sdk.zip \
  --independent-notebooks build/release/notebook-inputs
```

Use the Core run ID and the hash of the archive you just built. For M8,
check both the six Notebook downloads and the [native port jobs](#m8-native-port-acceptance).
Use the commit that produced the artifacts, even if main has since changed.

```sh
sdk_hash=$(sha256sum build/release/hpclang-sdk.zip) || exit 1
python3 tests/sdk/verify-release.py RUN_ID --final --native-ports --commit "$(git rev-parse HEAD)" \
  --sdk-sha256 "${sdk_hash%% *}" --local-notebooks build/release/notebook-inputs
```

Add `--output-dir hpclang-release` to keep the verified downloads. The new directory
contains `hpclang-sdk.zip` and one Notebook folder per model. The HP49g+ and HP50g
folders include the matching Port 1 preparation script.

The check requires six successful original-ROM jobs, fetches the eight artifacts
by immutable ID, checks their archive digests and compares every public Notebook
transfer with that run's input manifest. Both Port 1 preparation scripts must
match the copy in the downloaded SDK. Final qualification also checks the
**E2E / Runtime** main push for the same commit. Its Stock Notebook and entry
jobs must pass on all six models, backup on HP48gII, HP49g+ and HP50g, and SD
export on HP49g+ and HP50g. To check a PR before integration, omit
`--final` and supply its head SHA. The output identifies the event, branch and commit.

To repeat the original-ROM tests locally, download `x50ng-universal` from
**E2E / Runtime** for the revision under test. Extract its
`x50ng-universal.tar.gz` and pass the resulting `dist` directory to the
Notebook runner with `--dist`. Put `dist/tools` on `PATH` and
`dist/runtime-lib` on `LD_LIBRARY_PATH`. The HP48gII restore test uses the
emulator's `seek-focus` action. The HP49g+/HP50g tests validate its native
heap observations during Save and reopen.

## Installed SDK release reproducibility

`tests/sdk/check.py` installs and relocates the SDK, then builds its external
C/C++ clients in two distinct source and build directories. With identical
toolchain and configuration, it requires byte-identical generated font C/header
resources, HPC1 images, six-model raw/wrapped launchers and memory reports.
When the Aplet tool/assets are supplied, it also compares the three HP39 Aplet
envelopes, companion files and host-side footprint reports. The SDK gate checks
each Aplet report against the actual file sizes and regenerates a deleted report
through the normal CMake build. A missing output or any byte difference
fails the gate. Both builds use the installed package, not checkout headers.

This checks the maintained SDK examples under `MinSizeRel`. It does not claim
identical output across compiler versions, platforms, debug configurations or
arbitrary application sources (for example, sources embedding build timestamps
or absolute paths). ELF/debug metadata and CMake dependency/cache files are
outside this release-artifact comparison. Existing execution and Stock-return
gates independently validate runtime behavior.

## M8 native port acceptance

The [release check](#verify-the-published-sdk-and-notebook-downloads)
uses `--native-ports` to verify Stock jobs in Core, Runtime and Objects.
All three workflows must have passed on the same branch, event and commit.
The check includes both the Port 1 installer and library startup steps. A
skipped step fails verification even when its parent job passed. Use `--final`
as well for main qualification.

Compare the actual model and launcher with the
[supported operations](api-reference.md#native-port-operations).
`hpclang_port_query` reports both implementation and current availability.
Each test starts with a disposable copy of the original ROM in emulation.

| Service | Stock evidence | Required result |
| --- | --- | --- |
| Port discovery and ownership | Objects on all six models, Runtime `port-library` on HP48gII, HP49g+ and HP50g | The HP39 family has no classic ports. HP48gII exposes Port 0. HP49g+ and HP50g expose all three. Owned snapshots outlive the source record. |
| Port 0 | Objects `object-mutation`, Runtime `port-library` and `notebook-backup` | Create, replace and remove a backup across launches. Protect active libraries and preserve unrelated HOME data. On HP49g+ and HP50g, move an inactive data library while resizing an older backup. |
| Port 1 | Runtime `port-library`, `code-relocation` and `notebook`, Core independent Notebook | Preserve existing records and the caller across registration, first attachment, detachment and removal. Check the suspended PrRUN caller before moving records. Keep the ARM allocation separate. A resident launcher can read its port but cannot edit it. |
| Port 2 | Runtime `port-flash`, `port-flash-backup`, `port-flash-replace` and `port-flash-remove` | Check native records, inactive library edits, logical deletion, media limits and persistence after return. |
| Recovery | Core `Stock ports` on HP49g+ and HP50g, including `application` from the installed SDK | Match the registered library, validate reservation ownership, reject conflicts, recover across power cuts and RAM loss, reclaim deleted space, reuse a closed log and retire the service. Compare Flash, catalog, later CONFIG and user STARTUP against uninterrupted controls. |

The [Stock tests](e2e.md) cover the public operations and refusal paths.
The host suite also checks failed writes, snapshot lifetimes, reference scans,
allocation errors and interruption points. A program must handle refusals for
unknown execution state, active references and insufficient memory. Physical
Flash endurance and timing remain unverified.

## Stock setup contracts

Focused classic Stock applications may provide `stock-setup.json` with exactly
`version: 1` and a nonempty `commands` array. Build packaging copies it to
`e2e.stock-setup.json`. The Kermit harness evaluates the commands after file
transfer and before releasing the launcher gate. Commands must be printable,
comma-free ASCII because C-Kermit uses commas to separate host-side commands;
invalid contracts fail before transfer. Application assertions must verify the
prepared values: a transport acknowledgement alone does not prove RPL success.
The object-mutation suite uses this mechanism for Port 0 backup/read acceptance.

## M7 final acceptance

M7 completed its approved scope at `2988e1de`. The [M7 archive](../history/validation.md#m7-final-acceptance)
records the accepted jobs, services and later integration checks.

<a id="m75-display-runtime-local-acceptance"></a>
<a id="m73f-final-implementation-batch"></a>
<a id="m73h-j-local-completion"></a>
<a id="m74-formal-acceptance"></a>

Earlier results include [display and runtime](../history/validation.md#m75-display-runtime-local-acceptance),
[native objects](../history/validation.md#m73f-final-implementation-batch),
[Aplet data](../history/validation.md#m73h-j-local-completion) and
[system services](../history/validation.md#m74-formal-acceptance).

## Runtime PASS contract

The pre-integration USB baseline passes all six Direct and original-Stock USB
Runtime targets. Storage and Quality pass on the same functional head, and the
subsequent Gallery budget-only commit passes all Gallery jobs. Gallery Stock
still runs over UART/SD, while Storage explicitly uses SD.

Formal evidence: [Runtime #459](https://github.com/zyf722/hpclang/actions/runs/36286455537),
[Storage #208](https://github.com/zyf722/hpclang/actions/runs/36286455562),
[Quality #107](https://github.com/zyf722/hpclang/actions/runs/36286455548),
and [Gallery #151](https://github.com/zyf722/hpclang/actions/runs/36300460055).
The final commit changes only the Gallery job-time budget and documentation;
these are not four runs of one identical commit.

The canonical runtime test validates:

- initialized globals and zeroed BSS;
- static TLS and constructors;
- ARMv4T-safe integer and soft-float helpers;
- libc memory/string/formatting behavior;
- heap allocation;
- public display/font rendering used by visible result and keyboard screens;
- the complete 51-key physical keyboard/event path;
- hp4950 stream-storage behavior where supported;
- read-only calculator-object capability discovery: unsupported families/direct launchers reject the Stock-only stack view cleanly, while Stock HP48/HP4950 can observe depth and owned level-1 snapshots without changing stack depth;
- machine-readable `0x50415353` plus visible runtime evidence.

The Direct emulator gate also verifies that temporary mappings and the SWI vector are restored before the stock calculator resumes. Stable S3C2410 LCD-controller state is compared before harness cleanup so display-state damage cannot be hidden by host-side restoration.

## PASS, control-flow return, and visible return

These are separate claims and must remain separately observable:

1. **HPC1 PASS** proves the payload completed its assertions.
2. **Control-flow/state return** proves temporary hpclang mappings/state were removed and execution returned to the stock environment.
3. **Visible Stock return** proves the stock OS can process a normal UI action and redraw the LCD after return.

A nonblank `return.pgm` that still contains hpclang's last frame is insufficient for item 3. The harness must not manufacture success by copying the pre-launch framebuffer back. HP39 real-hardware validation uses **APLET** as the harmless post-return stock action.

## Native-font validation and provenance

Calculator-native font bitmaps are borrowed stock assets and are never redistributed by hpclang. The common API deliberately hides two different platform mechanisms.

### HP48gII / HP49g+ / HP50g

Historical HPGCC calculator-native helpers resolve the minifont and bigfont through `sat_map_s2a()` and the live logical Saturn `Read[]` mapping. hpclang therefore keeps HP48/49/50 native lookup on the launch-preserved `SAT_CPU->Read[]` view. HPGCC3 explicitly defines bigfont as an eight-row raster with nominal advance 6; hpclang treats it as a concrete HP48/49/50 stock font, not a generic “large text” role.

### HP39gs / HP40gs

HP39/40 is a separate stock-ROM path. Historical HPGCC HP39 support binds stock `Put3x5` / `Put5x7` ROM entries, while independent ROM analysis establishes the raster tables themselves: mini-font physical Saturn base `0x07E695` and main-font base `0x07C651`. The HP39 UI reverse-engineering workspace independently establishes a third fixed 6×10 EditLine table at legacy base `0x07D3EA`, with 20 Saturn nibbles per character. This is a distinct ROM font, not the HP48/49/50 HPGCC bigfont.

The first physical-NOR implementation borrowed an apparently empty high L1 section descriptor. Diagnostics proved that descriptor storage could overlap the active LCD framebuffer and be overwritten by ordinary drawing. Production code therefore maps only physical NOR pages `0x0007e000` and `0x0007f000` as uncached 4 KiB small pages in the private prefix of hpclang's own code coarse table. The private virtual window is `0x01200000..0x01201FFF`; public HPC1 code still starts at `0x01220000`. The launch ABI keeps `platform_cookie` opaque to applications; current HP39 runtime code decodes a tagged private platform context whose validated `font_window_base` points at that window.

HP39g+ uses a separate physical layout, established below; it never borrows the gs offsets.

### HP39g+ native-font follow-up

The D1.55 physical full-NOR fixture places main, mini and EditLine at nibble
addresses `0x0DC096`, `0x0DE0DA` and `0x0DCE2F`. ASCII-run matching locates
main/EditLine; comparison of the complete tables confirms exact equality
with the reviewed HP39gs 2.22 full-NOR atlas, including the 155-record mini
atlas and its extended-character map. The launcher maps only pages
`0x0006e000` and `0x0006f000` into the existing private window.

The runtime now exposes all three concrete fonts on HP39g+. The oracle checks known
ASCII A/P/5/1 shapes and the previously established EditLine fingerprint
before comparing rendered pixels. This distinguishes genuine font identity
from agreement with an arbitrary ROM region. Local Direct shard 0 and compact
Stock USB Gallery pass all three native-font pixel oracles on HP39g+, HP39gs
and HP40gs. All three Stock runs reach application PASS and settled return;
the runtime, Stock and Gallery post-run assertions pass. The 54 host test
targets include ROM-identity/shifted-table rejection and three-model invalid
font-window checks. Clang analysis, formatting, workflow syntax and docs build
also pass.
The Stock Gallery now reuses the canonical USB install/launch harness and a
shared Gallery interaction suffix, adding HP39g+ to the CI matrix. Formal CI
acceptance is complete at `8f79c156`:
[Gallery](https://github.com/zyf722/hpclang/actions/runs/37739454659),
[Runtime](https://github.com/zyf722/hpclang/actions/runs/37739454651),
[Objects](https://github.com/zyf722/hpclang/actions/runs/37739454599),
[Storage](https://github.com/zyf722/hpclang/actions/runs/37739454593),
[Core](https://github.com/zyf722/hpclang/actions/runs/37739454634),
[Quality](https://github.com/zyf722/hpclang/actions/runs/37739454598) and
[FatFs vendor](https://github.com/zyf722/hpclang/actions/runs/37739454618) pass.
Storage's first attempt passed both HP49/50 application checks but failed to
upload evidence with a TLS error; the failed job passed on rerun. Exhaustive
generated-font coverage retains the existing 20-shard gate. HP39g+ composite
transfer also exceeded the unchanged 1200-second ceiling in local validation;
USB receive-notification/throughput reliability remains open despite this CI pass.

## Native ROM-font API contract

Native access is intentionally a small census of concrete stock fonts, not a semantic role layer. `hpclang_font_default()` remains a convenience selection. `hpclang_font_mini()` exposes the stock minifont. `hpclang_font_big()` is reserved for the historical HP48gII/49g+/50g bigfont and must be unavailable on the HP39 family rather than aliasing the 5×8 main raster. `hpclang_font_editline()` exposes the independently established HP39g+/39gs/40gs 6×10 EditLine tables and is unavailable on the HP48/49/50 family. HP39g+ uses its own D1.55 raster; its extension has a separate acceptance gate above.

The 2.22 HP39gs/40gs EditLine relocation is independently gated against stock NOR data rather than accepted from address arithmetic alone. HP39gs physical nibble `0x0FD882` and HP40gs `0x0FDA35` both match the legacy EditLine-table SHA-256 `f106efa599a5bb8a783f29cbc2dfa3afbace750975e783c223f53864a2945f53`; the Direct and Stock Gallery paths also pass the independent ROM-derived 6×10 pixel oracle.

Gallery **#103** on commit `0821c822` is the pre-change baseline, #111 is the first fully-green post-EditLine gate, and Gallery **#112** (`35298949457`) is the final M7.1 head gate after documentation consistency cleanup. HP39gs/40gs carry the additional concrete EditLine ROM font while HP48/49/50 retain their two-font native census.

## Final font validation closure

The current canonical source bundle is bitmap-only. The generated catalog is **245 faces / 1,639,485 glyph mappings / 3,472 assembly sources** with **245/245** source→generated parity. Font Assets **#24** regenerates the package without drift and reports zero exact duplicates, overflow, glyph-collapse, blank-heavy, or Powerline regressions.

The exhaustive Gallery is now family-dependent. HP39gs/40gs contain **248 entries: 245 generated + mini + main/default + EditLine**, rendering **496 captures**. HP48gII/49g+/50g contain **247 entries: 245 generated + minifont + bigfont/default**, rendering **494 captures**.

Formal production `E2E / Font Gallery` run **35298949457 / #112** is fully green:

- Build Font Gallery;
- universal x50ng;
- `Gallery / hp39`;
- `Gallery / hp48`;
- `Gallery / hp4950`;
- `Stock / hp48`;
- `Stock / hp4950`.

The Stock evidence was visually checked from the run artifacts. HP39gs/40gs now use four panels: calculator minifont, calculator main font, calculator EditLine font, then the generated control; both models pass the EditLine fingerprint and 6×10 pixel oracle. HP48gII/HP50g retain three panels: minifont, bigfont/default, generated control, and both reach settled PASS.

The Gallery also validates the production HP39 private two-page mapping, generated aliases/arbitrary face selection, arbitrary metrics/spacing, strengthened repertoire-sensitive specimens, and deterministic pagination. Earlier 242-face / 244-entry / 488-capture runs remain historical evidence but are no longer the production closure numbers.

## HP39 real-hardware gate

Open a successful [CI / Core runtime run](https://github.com/maxmixalex/hpclang/actions/workflows/atfe-runtime.yml).
The **HP39 package** job publishes three artifacts. Download the one matching your calculator:

| Calculator | Artifact |
| --- | --- |
| HP39g+ | `hpclang-hp39gplus-hardware-validation` |
| HP39gs | `hpclang-hp39gs-hardware-validation` |
| HP40gs | `hpclang-hp40gs-hardware-validation` |

Extract the archive and follow its `TESTING.txt`. Keep the original transfer
filenames, including the directory files `HP39DIR.000` and `HP39DIR.CUR`.
Install library 275 (`LIB275L.000`) once. Transfer the test Aplet
(`HPGCC000.000`) and its reset object (`HPCRESET.000`) with Conn3x.

Launch `HPCLANG HPC1 TEST` and look for `RUNTIME PASS`. After return, press
**APLET** and check that the normal Aplet library opens and redraws. The last
test pixels can remain visible until this redraw. If the keyboard freezes,
the calculator resets, or it displays `ADDRESS ERROR`, record the failure
with the commit and workflow run from `BUILD_INFO.txt`.

The real HP39gs run has passed the complete canonical runtime and returned cleanly to the stock OS. HP39g+ now has its own verified model-1 full-NOR fixture; emulator E2E against that fixture, not the earlier hardware package or sibling ROMs, is the authority for model-1 runtime validation.

<a id="hp39gs40gs-stock-emulator-gate"></a>

## Test Aplet launch and return on HP 39g+, 39gs and 40gs

`Stock / hp39` boots the verified HP39g+ D1.55 full-NOR fixture or the official HP39gs/40gs 2.22 ROM, transfers `HP39DIR.CUR`, `HP39DIR.000`, `HPGCC000.000`, and `LIB275L.000` through the original USB path, launches the installed aplet through ARMToolbox39, and requires the canonical HPC1 PASS result. The gs/40gs UART serial-disk path remains an explicit override.

Closed-loop `KBRD -> KACK(n)` key synchronization is implemented for Stock as well as Direct. Runtime #135 first froze the exact 52-frame schedule: frame 0 is the initial state and frames 1..51 are emitted only after the preceding DOWN→UP cycle is acknowledged and the payload has accepted the key. Missing any frame fails the family; the final post-cleanup Runtime #357 repeats the fully-green Direct/Stock regression contract.

## HP48gII Direct and Stock gates

Direct boots the verified 2 MiB full-NOR image with 256 KiB RAM and a 131×64 display and validates the same target-independent HPC1 image.

When resuming a saved image, the Stock harness records `initial_pclk_hz`
before the ROM runs. The independent HP48gII tests compare it with the
frequency calculated from the saved PLL, slow mode and bus dividers. A clean
boot snapshot uses 6 MHz and the Notebook resume snapshot uses 24 MHz.
The earlier emulator kept 18.75 MHz on reload. In a local comparison this
changed a 100 ms Tone request to 128 ms. Applying the saved divider restored
the expected duration with the same launcher and state.

Stock uses the verified NOR fixture, switches the factory-default Algebraic mode to RPN, selects USB wire I/O by default (UART remains an explicit fallback), starts the stock Kermit server, receives library 275 plus `HPCLANG.HP`, and launches through ARMToolbox48 / `PrRUN`.

HP48 Stock now reaches HPC1 PASS, control-flow restoration, temporary-stage teardown, and a genuinely stock-owned settled repaint. Runtime #122 is the first strict settled-return witness; Runtime #357 is the historical fully-green cross-family regression witness after M7.3a-e cleanup, and Gallery #130 independently retains the settled HP48 return around the live native-font path. The harness still retains `return-unsettled` as a failure label so future regressions cannot be silently reclassified.

<a id="hp49g50g-stream-storage-and-stock-gate"></a>

## Test SD storage on HP 49g+ and HP 50g

M7.2 keeps standard byte-stream I/O in picolibc, but the production filesystem backend is now hpclang-owned FatFs rather than Stock KOS file calls. The first storage operation acquires a whole-process SD namespace lease; from then until shutdown, stdio, metadata, capacity, rename/mkdir/rmdir and directory traversal all use the same direct S3C2410 SDI + FatFs stack.

KOS remains only at the Stock ownership boundary. The original implementation cached insertion and write-protect state before takeover because repeated `CHECKINSERT` is not return-safe on the HP49g+ path. The media-discovery follow-up replaces that cache with read-only GPIO sampling before controller acquisition: GPF3 reports insertion and GPD3 reports active-low protection. Unsupported pin configurations fail with `ENOTSUP` without changing Stock's configuration. On shutdown hpclang closes direct descriptors, unmounts FatFs, releases the controller, invokes KOS syscall 19 (`ResetSD`), and returns to Stock. Ordinary file data and namespace operations never alternate between KOS and FatFs within the process.

The follow-up has 55 passing host tests, including register-state transitions,
ownership guards and a real FatFs namespace retry after an absent-card failure.
Local six-model Direct Storage and HP49g+/HP50g SD Stock Storage pass,
including file operations and settled return. These runs validate integration;
insertion/protection transitions are simulated by host tests, not physical
hot-plug evidence. Formal CI acceptance is complete on `256e8496`: [Storage](https://github.com/zyf722/hpclang/actions/runs/37626827017), [Runtime](https://github.com/zyf722/hpclang/actions/runs/37626826775), [Objects](https://github.com/zyf722/hpclang/actions/runs/37626826929), [Core](https://github.com/zyf722/hpclang/actions/runs/37626827015) and [Quality](https://github.com/zyf722/hpclang/actions/runs/37626827014) all pass. Replacing an already mounted
card, rejecting stale handles and recovering ownership remain open M7 goals.

The focused Storage payload covers:

- missing-file `ENOENT`;
- create/truncate, read/write/flush, seek/tell, reopen and append;
- path size/type/portable FAT attributes and fixed last-modified civil time;
- free bytes and direct block-device total capacity;
- rename, mkdir and rmdir;
- UTF-8 long filename enumeration with preserved stored case;
- case-insensitive FAT lookup;
- two simultaneously live independent directory iterators;
- ordinary `fopen()` while an iterator is live;
- final stream access before runtime teardown;
- deterministic `ENOSYS` for HP39/40 and HP48 byte-stream operations.

Storage #22 (`35378151818`) remains the historical M7.2b evidence for the earlier KOS-backed metadata/stream bridge. Storage #23 independently established the Stock `ResetSD` reinitialization half. The later M7.2c runs, culminating in Storage #30, established the direct SDIO/FatFs backend, owned iterators, namespace mutation, capacity and process-wide lease. Final M7.2 closure is **Storage #53 (`35428824540`)** on `c4b827fe`: Build, Direct hp39/hp48/hp4950 and Stock hp4950 all pass after ordinary KOS file I/O is removed, mounted-volume capacity replaces whole-card capacity, the HPGCC filesystem adapter flow is exercised, and POSIX `ftruncate()` extension is zero-filled. **Core #254 (`35428824495`)** also passes on the same head.

The original timestamp fixture pins `HPCLANG.TST` to `2024-01-02 03:04:06`.
The accepted metadata extension also exposes validity-gated stored FAT creation
time and access date, with persistence and unsupported-case coverage. It does
not add timestamp setters or automatic access-date maintenance.

## Evidence retention

Machine-readable assertions remain the gate. Images are review/debug evidence rather than substitutes for assertions.

Canonical summaries are published to `ci-evidence` and standard Actions artifacts retain per-run evidence. Keyboard progression and Font Gallery contact sheets/summaries use separate paths. Runtime and Gallery use globally serialized publisher jobs, and cancelled runs do not enter that publisher queue; standard Actions artifacts remain the per-run fallback.
