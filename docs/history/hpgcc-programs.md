---
search:
  exclude: true
---

# Original HPGCC application tests

These tests compare the source edits needed for historical programs with the
SDK available at the time. Each section identifies its inputs and what was
verified. For current support, see the [acceptance map](../development/hpgcc-compat.md#current-m84-acceptance-map).
For a new port, start with the [migration guide](../sdk/migration.md).

Source review, compilation and execution answer different questions. The
intermediate results below retain their original scope, including checks
that were still pending when recorded.

## Original HPGCC 2.0 filesystem programs

`tests/compat/check-fsystem-examples.py` extracts the pinned original
`sources/fsystem/examples/example2.c` (volume/directory enumeration) and
`example3.c` (directory creation, file write/append/modify/delete and rename)
from the caller's HPGCC 2.0 SP2 archive. It retains source hashes, complete
original/adapted files and migration diffs. Run against the same installed SDK:

```sh
ATFE=/path/to/atfe python3 tests/compat/check-fsystem-examples.py \
  /path/to/hpgcc-2.0-SP2-Linux.tar.bz2 \
  --sdk /path/to/installed-sdk --work /new/filesystem-evidence
```

There are three explicit migration rules:

- Replace the historical umbrella with `hpconio.h`, `hpkeyb49.h` and `string.h`.
- Use `_clear_screen` for the historical console clear operation.
- In example3, replace the out-of-bounds 17-byte read from `"Appended string"`
  with the literal's actual non-NUL length, used for both write and comparison.

The original explicit `FSShutdown` calls and success/error messages are retained.
All remaining application statements stay unchanged, including the four-volume
loop, interactive waits and original error handling. The rename operation needs
an existing `My own text document.txt` in the test directory; the native
gate supplies that fixture. These programs
are not robust error-recovery examples and must run on disposable test media.

The retained-shutdown versions compile/link and package all six targets against
a relocated SDK; compiler commands contain no repository or old-prefix paths.
Exact reversal of the three migration edits reproduces both pinned originals.
HP49g+/HP50g Direct and Stock runs pass both original shutdown calls, directory
pagination, writes/rename/deletion, console pixels and settled return. Independent
raw-card checks pass, and a corrupted shutdown-output frame is rejected.
This is local validation under `/work/nov06-sum/original-shutdown-fixed`, not
remote CI acceptance. Earlier ARM analysis and changed-source rejection evidence
is retained separately from this updated native run.
SD runtime support remains HP49g+/HP50g; six-model packaging does not imply
filesystem availability elsewhere. These emulator results do not establish
physical-card or broader historical-application coverage.

Add `--native` to build a combined `native-artifact` with the two original
entry points renamed and an external observer. This fixture deliberately uses
one disposable FAT volume (slot zero) and checks missing slots 1–3; it does not
establish multi-volume execution. It seeds directory entries and the rename
source, then calls both original programs. Wrapped blocking keyboard functions
schedule physical F1 press/release and still call the real blocking APIs.
The observer checks pagination, each write, reopened content after close,
modified bytes before deletion, the moved file and deleted entries. It captures
console frames. The Stock text layout now has an independent ROM-derived pixel
gate; Direct text uses the packaged fallback font and its own directory fixture.

Stock harness preparation uses the generated `e2e.stock-media.json`; after a
successful run, independently inspect the saved raw image:

```sh
python3 tests/compat/verify-fsystem-examples.py /path/to/hp50g-stock-media.img
```

Check the saved Stock console frames separately:

```sh
python3 tests/compat/verify-fsystem-console.py /path/to/stock-hp50g \
  --model hp50g --rom /path/to/full-nor.bin --report console.json
```

This gate targets the generated single-volume Stock fixture with `KEEP.TXT`,
six seed files and `Test Dir`. It locates a unique mini-font atlas in the
caller-provided packed ROM using reviewed ASCII shape anchors, then compares
all visible console cells in frames 2300–2304 to expected original-program
output. It checks directory pagination, counts/bytes, three successful opens,
rename and both exit screens. The capacity line must decode to sensible numeric
values; unused visible pixels must be blank. Capture padding is excluded.
No ROM bytes are redistributed or extracted from the observed screenshots.

HP49g+ and HP50g saved Stock frames pass locally; reports are
`/work/oct26-fsystem-console-hp49gplus.json` and
`/work/oct26-fsystem-console-hp50g.json`. Changed result pixels, substituted exit
screen, blank console, missing frame and wrong-ROM negatives are rejected in
`/work/oct26-fsystem-console-negatives.json`. This is local Stock screen evidence,
not multi-volume, physical-hardware or remote acceptance.


For the standard Direct directory-backed card fixture, use:

```sh
python3 tests/compat/verify-fsystem-console.py /path/to/direct-hp50g \
  --model hp50g --mode direct --report direct-console.json
```

Direct uses the checked-in `newrpl_font6_menus.S` glyphs, with an optional
`--font` override for a matching SDK source. The verifier checks six frames
2300–2305, including both pagination stops, ten files/82 bytes, file operations
and both exits. This fixture includes `HPCLANG.OUT`, `HPCLANG.TST` and `ZZHPDIR`
instead of Stock's `KEEP.TXT`; its full-width capacity line also produces an
extra wrap. The expected layouts are explicit for these fixtures, rather than
inferred from the screenshots. Reports fingerprint the font/ROM and every frame.

Both Direct models pass in `/work/oct26-fsystem-console-direct-hp49gplus.json`
and `/work/oct26-fsystem-console-direct-hp50g.json`. Corrupted counts, replaced
exit screen, missing page and incomplete-font controls reject in
`/work/oct26-fsystem-console-direct-negatives.json`; both Stock positive cases
and all five Stock negatives still pass. These checks reuse preserved native
captures and do not claim new hardware runs or general directory-layout coverage.


HP50g and HP49g+ Stock pass original statements, real blocking input, raw-card
output and settled return locally in `/work/oct26-fsystem-native-stock`.
The independent verifier additionally checks long-name rename, deletion,
intermediate modified contents and retained seed files. Corrupting either
content witness or resurrecting the deleted file is rejected. Queue 44357
completed with exit zero; independent raw-card checks pass for both models. Native ARM analysis and a canonical rebuild match the tested
artifact exactly; diagnostic code is excluded (`native-provenance.json`).

Before the repair below, HP50g Direct reached application PASS but failed the
return clock-state check; that run was **not accepted**. Explicit-shutdown diagnostic checkpoint 2381 records
CLKSLOW 0x30 → 0, TCFG0 0x2c16 → 0x2c8e, changed LCD clock bits and an unmasked
EINT3 after namespace shutdown. A diagnostic-only CLKSLOW restoration advances
to a timer-state failure, proving a one-register patch insufficient. Evidence
is retained in `/work/oct26-fsystem-{native-runs,clock-diagnostic,clock-control,state-diagnostic}`.
The runtime still invokes Stock ResetSD after releasing the direct controller;
its return-state contract and active-card path need further investigation.
That failure is superseded locally by the ResetSD boundary fix: the namespace
now uses `hpclang_kos_sync3` with the caller's IRQ/FIQ state saved and restored.
The stock SWI dispatcher enables interrupts; the protected boundary retains
pending sources for Stock instead of running its handlers in native mappings.
Both original applications now pass HP49g+/HP50g Direct and Stock, with settled
return and independent raw-card checks (`/work/oct26-fsystem-fixed-runs`).

The maintained Storage suite additionally leaves genuine F1 activity pending
and resets a mounted card while an economy clock profile is owned. Without the
key stimulus, an unsafe-call negative can pass; with it, forcing syscall 19
through the ordinary SWI bridge fails the CLKSLOW assertion with 0x464100f4.
The production fix does not write back clocks to conceal side effects. Three
storage sanitizer targets cover the protected call and both caller interrupt
states; changed runtime/observer ARM analyses pass. The strengthened Storage
Direct/Stock matrix passes all four cases in `/work/oct26-reset-storage-v2-runs`
(14959 exit zero), with independent result rechecks and ARM analysis; formal CI
acceptance, multi-volume original-app execution and independent console pixels
remain separate open work.


## Original HPGCC3 graphics documentation programs

`tests/compat/check-hpgcc3-graphics.py` extracts the three self-contained
programs from `libs_workspace/headers/hpgraphics.h` in the caller-supplied
HPGCC3 R004.revA archive. It pins the original header SHA-256 and records each
extracted/adapted source hash and migration diff. The only application-source
change replaces `hpgcc3.h` with `hpkeyb49.h`; all drawing statements, original
geometry and ON-key busy waits remain. These are original documentation
programs, not the earlier clean-service behavioral ports.

After [installing the SDK](../sdk/getting-started.md), run:

```sh
ATFE=/path/to/atfe python3 tests/compat/check-hpgcc3-graphics.py \
  /path/to/hpgcc3_R004.revA.tar.gz \
  --sdk /path/to/installed-sdk --work /new/evidence/path
```

The output `application` directory is a standalone CMake SDK project. The gate
builds the text, gray16 double-buffer and mixed-font/geometry programs, and
checks their HPC1 images and all six raw/wrapped launcher envelopes. One existing
SDK installation serves every program; the gate does not create SDK copies.

Local validation on 2026-10-25 passes using a relocated SDK, with no repository
source/include paths in the compiler commands. All three ARM source analyses
pass; a changed-header negative is rejected before building. Evidence is in
`/work/oct25-hpgcc3-graphics/report.json`, its source diffs and `analysis.log`.
Add `--native` to generate separate `hello-native-artifact`,
`gray-native-artifact` and `shapes-native-artifact` directories. External
instrumentation renames the entry point and wraps `keyb_isON`; drawing statements
remain unchanged. It captures frame 2200, injects the physical ON GPIO using
`HPCLANG_KEYBOARD_ON`, checks the real key reader, releases ON, and performs
external HPG cleanup before process return. A failed key check produces failure,
even though the wrapper lets the application exit its wait loop.

Run each artifact with `tests/e2e/harness/run-direct.sh`, or prepare assets with
`prepare-stock-assets.sh` and use `run-stock.sh`. Check the captured frame with:

```sh
python3 tests/compat/verify-hpgcc3-graphics.py /path/to/frame-2200.pgm shapes
```

For a complete serial matrix, use the maintained runner (Linux E2E prerequisites
and emulator setup are the same as for the ordinary harness):

```sh
python3 tests/compat/run-hpgcc3-graphics.py /path/to/native-build \
  --mode direct --work /new/direct-evidence
python3 tests/compat/run-hpgcc3-graphics.py /path/to/native-build \
  --mode stock --work /new/stock-evidence
```

The input is the work directory created by the build gate with `--native`.
`--models hp50g` selects a smaller diagnostic run; the default covers all six
models and all three programs. `--harness-root` selects an already prepared
checkout. Run only one native suite at a time per harness checkout because
its model state directories are shared. The runner requires a new output
directory, fingerprints input artifacts, prepares Stock assets once per program,
retains per-case logs/results/frames, and requires successful execution, settled
return and independent pixels before recording a pass. It rejects missing
results even when an older result exists in the build directory. A partial
report remains failed if execution stops. Replay controls in
`/work/oct25-hpgcc3-runner-check` cover both orchestration paths and reject
missing results, failed status, unsettled return, bad pixels and nonzero exit;
these controls are not additional native or Stock acceptance.

The final argument selects `hello`, `gray` or `shapes`. All 18 Direct cases
(three programs on six models) pass physical input checks, independent pixels
and settled return in `/work/oct25-hpgcc3-direct-v2`. Changed color/geometry
negatives for all three programs are rejected. Instrumented ARM analysis passes.
The initial Direct attempt used an incorrect ON scan code in the test wrapper;
its failure is retained separately and corrected using the public physical-key
constant. The Stock queue (82103) now exits zero with all 18 cases passing in
`/work/oct25-hpgcc3-stock`. Independent result and pixel rechecks of all 36
Direct/Stock cases pass; result/frame fingerprints are recorded in
`/work/oct26-hpgcc3-final-audit.json`. These are local results; remote CI
acceptance remains separate.

The pixel gate checks text presence/colors and original geometry, not exact
historical font glyph identity or every circle boundary pixel. The fourth
example needs an external `monalisa.xpm` asset and is not included. No source
application is silently resized for 64-line displays; offscreen geometry is
clipped. The original programs do not check allocation failures, and this gate
does not establish memory-exhaustion handling or whole-system resource bounds.


## Original window application gate

The representative original-source compilation requirement is satisfied by
this HPGCC 1.1 program and the two HPGCC 2.0 filesystem programs above. These
are extracted historical applications with recorded migration edits, rather
than new programs reproducing the same features. Both gates build through a
relocated SDK and package all six models; packaging does not imply filesystem
support on models without SD services or completion of every adapter group.

`win.h` supplies the historical control umbrella. Run
`ATFE=/path/to/atfe python3 tests/compat/check-win-simple.py /path/to/archives --work /new/output/path`
to extract HPGCC 1.1's `examples/win/simple.c`, remove its unused `hpgcc49.h`
include, and retain a migration diff and SHA256 report. No application logic is
rewritten. The original member SHA256 is
`db0b138ac6bc76abfea0d6b0eeac8cf5e141d3b32fdd3a1d8c6e6fcdfe260b23`.

The ASan/UBSan host harness runs the production event loop through A/B/CLEAR,
checkbox menu selection, all four slider orientations and EXIT. Its renderer
is stubbed and its external cleanup handles the original process-exit-only
ownership. Nested IDLE change notifications are ignored by the scripted input
driver, matching the progress control's documented default event. The gate also
installs and relocates the SDK, compiles the application for ARM and checks all
six launcher envelopes. `/work/oct24-simple-gate-final/report.json` records a
passing run; earlier harness reentrancy failures remain in adjacent logs.

The default gate preserves the original fourth slider at y=65, including its
64-line clipping. `--layout responsive` makes exactly three additional source
changes: the two vertical slider heights become display height minus 40, and
the bottom slider y becomes display height minus 15. This preserves the original
80-line geometry and fits 64-line displays. Both versions pass host interaction
and geometry checks at both heights, plus relocated SDK compilation/packaging.
The generated `application` directory is a standalone SDK CMake project; the
source, migration diff and SHA256 report remain in the requested output path.
This application is from 1.1 only; it is absent from the supplied 2.0 archive.

Add `--native` to also build `native-artifact` with the ordinary E2E artifact
layout. External instrumentation wraps the original event loop and adds GPIO
observations; the original application callbacks and control flow remain in
place. Thirty GPIO changes exercise A/B/CLEAR, focus navigation, the checkbox
menu, all four slider directions and EXIT. The final EXIT release occurs after
the event loop stops (29 edges observed in that loop). External teardown cleans
the original process-exit-only widget ownership before returning to Stock.

All six Direct models pass 15 application-frame captures, independent initial/
final slider geometry and fill checks, checkbox pixels and settled return.
Native font glyphs are excluded from exact pixel comparisons; label/menu ink
presence is checked and HP39g+/HP50g screenshots were visually inspected. The
unmigrated original app runs successfully but is rejected by the 64-line pixel
gate at (21,43), proving that the layout check detects the old geometry.
Both instrumented ARM translation units pass analysis. Evidence is retained in
`/work/oct24-simple-{original-both,responsive,original-native}` and
`/work/oct24-simple-{direct,stock}-*`. All six Stock models also pass
(2266 exit 0). Broader M8 application/release and CI acceptance remain open.

## Current window validation follow-up

Box dimension guard `b57503fd` makes the nonempty grid allocation invariant
explicit. Three sanitizer tests and both 48,816-line original-source comparisons
pass; the full 373-source analysis now passes. The preceding box implementation
also completes all 153 sanitizer tests in 1408.86 seconds. These are local gates.

The monolithic window payload exhausted HP39g+ Stock heap when requesting
16-level double buffering. A diagnostic run records `ENOMEM` (12), mailbox
`0x4641782c`, 36 KiB boot RW, and frames 100..122 before failure. The failed
request preserves the preceding single-buffer mode, so correct content pixels
alone did not prove double buffering. Logs and snapshots are preserved in
`/work/oct24-mode-diag-*`; this is distinct from the earlier final errno check.

The maintained native fixture now checks the actual surface levels and whether
`hpg_flip()` exchanges the back page after every mode request. CI splits the
same checks into two universal applications: `hpgcc-window` covers keyboard,
progress, text, image, menu and checkbox; `hpgcc-window-dialogs` covers chooser
and nested box/grouping. Both retain final event/timer rendering and settled
return checks. Both run on all six models in Direct and Stock contexts. CMake
group 0 retains the monolithic diagnostic build (`verify.py --suite all`).

Payloads are 63,648 and 65,488 bytes (16 code pages each), compared with the
72,048-byte monolith. The build rejects either fixture above 16 code pages;
this is a fixture budget, not a general application memory guarantee. All six
Direct models pass for both groups. HPC files and all six raw launchers match
the maintained builds byte-for-byte. Eight planning tests, both ARM analysis
configurations, verifier dispatch and missing-frame rejection pass. Both Stock
processes 51945/76541 exit 0 with all six models passing for each group.
Integrated SDK validation also passes (517 byte-identical outputs), including
the C widget client using `win.h` and `wincore.h`. These local results were
subsequently accepted through #11/#12 and merged into main as `69c2b831` and
`67b8e26d`. The merged window delivery does not complete the other M8 stages.

The earlier component snapshots below retain their original validation stage.

Box acceptance follow-up compares all seven public APIs and the original
preferred-size helper from both unchanged 1.1/2.0 releases: 144 dense,
positive-weight grid/alignment/padding cases across surplus/deficit sizes match
48,816 trace lines (SHA256
`5b9a06f2d72d31a27c0cee044026699e31d69bc76b57c0213289fac6d19f57f7`).
The original zero-weight/NULL-child/lifecycle defects are excluded from parity
and covered by independent repair tests. Wrong padding is rejected. Eleven
related sanitizer targets pass, including production HPG nested layout and
group removal pixels in both buffers. Six Direct models pass 40 added GPIO
edges/model, nested focus/menu controls, dynamic membership, modal removal,
full-frame pattern/text layout/removal and settled return. Missing label pixels
are rejected. Process 74185 continues Stock; full 153-test regression 37870 and
whole analysis 18338 run. Logs `/work/oct24-box-*`; CI acceptance remains open.

Local box adapter follow-up supplies all seven `winbox.h` functions, explicit
grid layout and nested grouping. Children are borrowed with one parent; cycles
and bound-child destruction are rejected. Group installation is iterative and
rolls back on failure, removal uses reverse order, and destroying a detached
box releases bindings without destroying children. Dynamic membership changes
on installed boxes take effect immediately. Layout validates all geometry before
publication, preserving existing positions on failure. Placeholder entries have
no lifecycle, fixing the original infinite loop. Ten related sanitizer targets,
ARM compile/analysis and the full relocated SDK pass (69480 exit 0, 517 outputs).
Historical source-equivalence and native group/pixel acceptance remain open.

Box follow-up source review (2026-10-24): the original grid layout divides by
the remaining weight even when it is zero and fails to advance past NULL
placeholder children. The local internal axis helper handles zero weights,
padding deficits, checked coordinate arithmetic and allocation rollback; its
four alignment modes retain historical behavior. Negative-space distribution
retains the original `(share + 0.5)` truncation, including a possible one-pixel
overhang. Focused sanitizer tests and ARM compile/analysis pass. Container
ownership, grouped lifecycle, public APIs and native acceptance remain pending.
