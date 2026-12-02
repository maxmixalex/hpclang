# hpclang roadmap

**2 December 2026 · M8.1–M8.5 accepted. M8.0 and M8.6 remain open.**

| Stage | Verified delivery | Remaining gate |
| --- | --- | --- |
| M8.0 native ports | Native RAM library registration and unregister ([#90](https://github.com/maxmixalex/hpclang/pull/90), [#99](https://github.com/maxmixalex/hpclang/pull/99)), SDK library ID lookup ([#106](https://github.com/maxmixalex/hpclang/pull/106)) and explicit multi-sector Port 2 replay and retirement ([#108](https://github.com/maxmixalex/hpclang/pull/108)) are on main. Port 1 catalog and HOME checks also merged ([#104](https://github.com/maxmixalex/hpclang/pull/104)). Both HP49g+/HP50g original ROMs passed the full installation regression locally. | Finish public library management, live-reference handling and native Port 1 edits ([#109](https://github.com/maxmixalex/hpclang/pull/109)). Port 2 still needs trusted recovery installation, automatic reclamation and multi-sector startup recovery. |
| M8.1–M8.5 SDK, UI, components, HPGCC and C++ | All five stages are accepted on main. Applications build against the installed SDK ([#82](https://github.com/maxmixalex/hpclang/pull/82)). | Keep regressions passing. LF/CRLF SDK reproducibility passed all six workflows and merged to main at `3c5b8b0b` ([#94](https://github.com/maxmixalex/hpclang/pull/94)). |
| M8.6 applications and release | SDK archive verification ([#105](https://github.com/maxmixalex/hpclang/pull/105)) and Notebook full-storage and export retry ([#100](https://github.com/maxmixalex/hpclang/pull/100)) merged after their PR workflows passed. The [main SDK producer](https://github.com/maxmixalex/hpclang/actions/runs/46791484088/job/143154797777) passed at `66f7c699`. Its downloaded ZIP matched SHA-256 `73f580971e110be470382da8287100a00562986658f033d7220f720e9fe79419`; all 4,134 installed files matched their manifest. External C and C++ hello builds each produced six launchers. | All six original-ROM Notebook regressions passed locally with artifacts from this main run. The three HP39/40 models preserved the original after editing a copy, all four HP48gII HOME/Port 0 launches passed, and HP49g+/HP50g each passed ten scenarios. The [main workflow](https://github.com/maxmixalex/hpclang/actions/runs/46791484088) passed all six remote jobs. Recheck the final release revision after the outstanding native port changes land. |

Port 1 saved-directory backups round-trip through public create/get on the [#109 branch](https://github.com/maxmixalex/hpclang/pull/109). All 180 host tests passed locally at `f49545b6`, including moving a directory and refusing a move when an enclosed pointer would dangle. The HP49g+ and HP50g original-ROM object-mutation suites passed with byte-identical launchers from this head. Remote CI is pending. The HP48gII ROM download on #99 passed on retry. [#110](https://github.com/maxmixalex/hpclang/pull/110) submitted bounded retries after a TLS reset; all four download commands recovered locally and verified the pinned ROM digest.

**Local release candidate** — The integrated runtime passed 180 host tests. At `c68b35e2`, LF and CRLF checkouts produced the same 4,134-file SDK ZIP (SHA-256 `87e7cb530f4abb4860e7ea27d69dfcd70bde834073e26da826bdaf1d4babb3bc`) and 613 identical external outputs. Its Notebook passed save/reset/copy isolation on HP39g+/HP39gs/HP40gs, four HOME/Port 0 launches on HP48gII, and ten cases each on HP49g+/HP50g including moving GC, low memory and raw SD export. The HP39/40 and HP49/50 runs used the [CI emulator bundle](https://github.com/maxmixalex/hpclang/actions/runs/46666673515). The earlier local emulator rejected a heap observation on both HP49/50 models. HP48gII passed on the local emulator and both user-stack launchers matched the installed SDK.

## Scope and retained requirements

Reach practical HPGCC application capability parity, then exceed it with one
LLVM-native SDK/ABI, owned services, modern C++, declarative C UI and cross-family
validation. M0–M7 provide the accepted foundation; they do not complete M8.

The previous roadmap and board snapshot are preserved in the
[frozen requirements/evidence archive](roadmap-history.md). **Requirements remain in force except for the user-approved deferral below.** This page shortens status reporting;
it does not remove requirements, reopen accepted M7 scope or replace full
acceptance with focused experiments.

## M0–M7 — Completed milestones

The completed stages remain part of the project roadmap. M0–M6 establish the
execution foundation; M7 establishes application-facing services within its
accepted scope. Detailed criteria, checklists and evidence remain in the linked
archive sections. M8 extends this foundation; it does not replace these stages.

### M0 — Unified application ABI

**Complete.** One HPC1 application contract: AAPCS32, Thumb-1/ARMv4T, soft float,
fixed virtual layout and stable model IDs 1–6.
[Criteria and evidence](roadmap-history.md#m0-unified-application-abi).

### M1 — Modern language/runtime stack

**Complete.** LLVM builtins, ARMv4T-safe arithmetic, picolibc, allocation, static
TLS, constructors and common C/C++ linkage, without legacy HPGCC runtime objects
as normal-build dependencies.
[Criteria and evidence](roadmap-history.md#m1-modern-languageruntime-stack).

### M2 — Common ARM bootstrap

**Complete for the validated platforms.** Install HPC1 mappings, enter the
application, restore temporary state and return to the calculator OS through
the common bootstrap. Includes HP39gs hardware and supported emulator gates.
[Criteria and evidence](roadmap-history.md#m2-common-arm-bootstrap).

### M3 — HP39 platform

**Direct runtime and original-Stock USB launch complete for HP39g+/39gs/40gs.**
Includes the HP39gs hardware runtime/return check, HP39g+ verified D1.55 ROM
fixture, model-specific packages and automated calculator-side launch/return.
[Criteria and evidence](roadmap-history.md#m3-hp39-platform).

### M4 — HP48 platform / HP 48gII

**Complete.** Model-4 hardware profile, genuine full-NOR fixture, 256 KiB RAM,
131×64 display and common HPC1 execution with responsive Stock return through
the ARMToolbox48 launch path.
[Criteria and evidence](roadmap-history.md#m4-hp48-platform-hp-48gii).

### M5 — hp4950 platform / HP 49g+ and HP 50g

**Complete.** Shared hp4950 platform and application ABI, model-specific boot
metadata, Direct execution and original-Stock File Manager/ARMToolbox launch
and return on both models.
[Criteria and evidence](roadmap-history.md#m5-hp4950-platform-hp-49g-and-hp-50g).

### M6 — Automated emulator E2E

**Direct runtime and original-Stock USB launch complete for all six models.**
Keep execution, control-flow return and settled Stock repaint as distinct gates.
UART/SD remain explicit secondary transports; optional repeated-run USB timing
and stability research remains recorded separately.
[Criteria and evidence](roadmap-history.md#m6-automated-emulator-e2e).

### M7 — Application-facing calculator services

**Complete within the individually approved scope.** Accepted functional head
`2988e1de`; [final acceptance](validation.md#m7-final-acceptance) records the gates.
The stage covers the API/compatibility inventory (M7.0), device/display/input/fonts
(M7.1), byte-stream files and stdio (M7.2), calculator objects/RPL/stack and native
catalog services (M7.3), common system services (M7.4), and display/runtime parity
(M7.5). Hardware and family capability boundaries remain explicit.

Native Port 0/1/2 implementation goals continue in M8. Whole-calculator reset
and reliable hardware serial-number discovery remain approved follow-ups;
M7 acceptance does not imply those capabilities are implemented.
[Criteria, substage checklists and evidence](roadmap-history.md#m7-application-facing-calculator-services).

## M8 — HPGCC source compatibility, SDK UX, and post-HPGCC extensions

| Stage | Current state | Remaining completion gate |
| --- | --- | --- |
| M8.0 Native Port 0/1/2 | Port 1 message-library relocation and explicit Port 2 recovery merged | Complete safe reference handling and movement, public library management and Port 1 edits; Port2 trusted recovery installation, authority lifecycle, safe startup and reclamation |
| M8.1 Installable SDK | **Accepted complete** | Keep external builds, relocation and reproducible packaging passing |
| M8.2 Declarative C UI core | **Accepted complete** under the approved resource scope | Preserve declarative identity/layout/input/effects and supported-flow resource regressions |
| M8.3 Components/renderers | **Accepted complete** under the approved resource scope | Preserve six-model rendering, low-memory recovery, budgets and clean return |
| M8.4 HPGCC source adapters | **Accepted complete** | Preserve original-source adapters, explicit migrations, tone/RTC ownership and supported-model regressions |
| M8.5 Modern C++/migration | **Accepted complete** | Preserve ownership/error/lifetime, migration tooling, installed C/C++ examples and deterministic resources |
| M8.6 Applications/release | Production Notebook release checks accepted | Accept the integrated application regressions and final release against the documented family assessment |

Detailed stage contracts are preserved under [M8 stages](roadmap-history.md#m8-stages).
UI must retain the user's declarative C design: nested ordinary C declarations,
stable keyed identity, controlled inputs, explicit asynchronous state and
revision-driven canvas. A superficially similar imperative API is not completion.

## Approved resource scope — 2026-11-14

The user approved deferring comprehensive Stock exception-stack capacity and
whole-system worst-case transient-memory research. These are follow-up research,
not blockers for M8.2/M8.3 or application/release acceptance. Acceptance still
requires budgets and isolation for supported hpclang launch/run/return flows,
allocation-failure handling, low-memory recovery and correction of observed
faults. Measurements remain bounded-workload evidence, not universal bounds.
Avoid expanding marginal cases while ordinary supported flows need work.
This decision does not defer Port2 recovery/reclamation or change other M8 goals.
The subsequent acceptance audit confirms M8.2/M8.3 complete on main 2a65079f:
29 UI source/header/example/test paths match accepted 236e792b; all six Direct
and six Stock UI cases pass in Runtime 43130132986. Identity/layout/input/effects,
renderer/theme/font/canvas behavior, 36 KiB RW admission, allocation pressure,
reconstruction, stack/heap and update budgets, and settled return are covered.
This uses existing accepted execution plus source-identity reconciliation; no
new hardware or universal-memory-bound claim. #43 follow-ups are accepted on main 38e9472a.

## Current work: balanced M8 delivery

Advance native ports and release qualification in parallel. The SDK library ID accessor ([#106](https://github.com/maxmixalex/hpclang/pull/106)) passed the host port test and both Stock launches on HP48gII, HP49g+ and HP50g locally. Remote CI was submitted at `afb288b2`. Port 1 edit checks cover catalog bindings, HOME attachments and unresolved indexed commands on the user stack. The local regression verifies refusal before writes on HP49g+ and HP50g. Public Port 1 edits still require the remaining live-reference checks. Keep the installed
SDK, declarative UI, HPGCC and C++ regression suites running. Port 2 automatic
recovery and space reclamation stay within M8. At the current checkpoint the
unexplained HP39gs/HP40gs USB stalls and HP49g+ PWM IRQ failure remain historical
observations. Their original causes are unknown.

The [development board](https://github.com/maxmixalex/hpclang/issues/1) tracks
open deliveries. Detailed per-frame measurements, earlier CI failures and
historical release checks remain in the
[November checkpoint](https://github.com/maxmixalex/hpclang/blob/119a779dd712d5f9937d4204cf7a837206a8e17e/docs/development/roadmap.md#current-work-balanced-m8-delivery)
and [M8 validation history](m8-validation-history.md).

## Delivery and evidence policy

The [PR #105 producer](https://github.com/maxmixalex/hpclang/actions/runs/46646464082/job/142638921919) passed. Its downloaded ZIP matched the logged SHA-256. A relocated installation built both external declarative UI examples (C and C++) with launchers for all six models.
The HP48gII and HP49g+/HP50g workflow checks rejected altered archives locally;
all six [downstream Notebook jobs](https://github.com/maxmixalex/hpclang/actions/runs/46646464082) passed remotely at `bb9c80e8`. The remaining workflow jobs are separate PR gates.

Before each push, inspect the preceding push's exact-head CI and investigate
failures. Do not poll newly pushed CI in the same turn or merge incomplete gates.
Private saved-state/ROM interpreter checks supplement full Stock tests; they do
not establish hardware behavior or complete milestone acceptance.

Keep M0–M7 summaries and their acceptance links on this page. Keep this page concise. Put reproducible checks in tests and link their reports
from the relevant PR. Preserve requirements and concise accepted conclusions in the
frozen archive; discard superseded reproducible build/test artifacts instead of
archiving them. Do not append per-turn experiment narration to the roadmap or board. Record only
current decisions, meaningful state changes, blockers and next acceptance gates.

## Deferred research — HP39gs / HP40gs ROM storage

Retain investigation of ROM-write capability inspired by
[HP39GS-Explorer](https://github.com/Yanye0xFF/HP39GS-Explorer), with user-provided
ROM dumps as research input. HP39g+ is excluded by its hardware limitation.
This is a deferred idea, not authorization to flash hardware now.

## Preserved approval boundaries

Port2 compromises may affect sequencing, but automatic recovery/reclamation stay
inside M8. The chosen HPGCC numeric-format behavior is explicit opt-in through
`HPCLANG_HPGCC_LEGACY_FORMAT=1`; standard C behavior remains the default.
Any actual scope reduction requires the user's agreement. No repeated approval
is needed for an already authorized implementation or a proven status update.
