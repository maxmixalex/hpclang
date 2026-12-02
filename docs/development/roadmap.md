# hpclang roadmap

**3 December 2026 · M8.1–M8.5 accepted. M8.0 and M8.6 remain open.**

| Stage | Verified on main | Next acceptance gate |
| --- | --- | --- |
| M8.0 native ports | Main `200b8eb3` supports native RAM library registration and removal from the catalog, Port 1 directory backups, checks for references in HOME, TEMP and Port 0 backups, and explicit multi-sector Port 2 recovery. [#119](https://github.com/maxmixalex/hpclang/pull/119) added checks for executable bank-switch addresses in the catalog and HOME caches after all five workflows passed. [#120](https://github.com/maxmixalex/hpclang/pull/120) passed all five workflows and merged. Identical Port 1 saves avoid writes, and changed records referenced by TEMP or HOME return EBUSY. [Earlier accepted changes](https://github.com/maxmixalex/hpclang/blob/43fcf4d02e4166d809450671ada150088097a592/docs/development/roadmap.md) | Finish public library management and Port 1 edits. Port 2 still needs trusted installation, automatic reclamation and multi-sector startup recovery. |
| M8.1–M8.5 | SDK, declarative UI, components, HPGCC adapters and modern C++ accepted. | Keep the installed SDK and application regressions passing. |
| M8.6 applications and release | Main `200b8eb3` rebuilt the same 4,134-file SDK (SHA-256 `330a1831e5c56fb8e0d8c24b47e0931e978d1f641d96a9e5293310d7df65ef5c`) used by the [six passing original-ROM Notebook jobs on #120](https://github.com/maxmixalex/hpclang/actions/runs/46896552561). | Verify the SDK and six-model application suite at the final integrated revision before release. |

Local integration `f9cf75de` covers #119–#123, #125 and the catalog checks from #126 (`e0a9ab88`). All 180 host tests and all six installed-SDK Notebook suites passed locally on original ROMs in emulation. HP39g+/39gs/40gs preserved originals across copy edits and reset. HP48gII passed HOME and Port 0 launches with and without preserving the user stack. HP49g+/50g passed save, reload, low-memory return and live editing. Two installations produced identical 4,134-file SDK archives (SHA-256 `72a64f3a9c59393161f3c07cc7aaa184893cc17eff9d7b9f96c8fa4e032c524c`), and 613 release outputs matched byte for byte. The [#120 CI SDK](https://github.com/maxmixalex/hpclang/actions/runs/46896552561) separately passed the six ROM checks. Final mainline release acceptance remains open.

**Awaiting integration**

- [#121](https://github.com/maxmixalex/hpclang/pull/121) (`bd386e3b`) resumes interrupted journal closure. Both complete Stock installation suites passed locally and recovered the uninterrupted 2 MiB Flash image. [#123](https://github.com/maxmixalex/hpclang/pull/123) (`4d361580`) plans and checks all donor slots with one sector-record buffer before writing. All 180 host tests and both HP49g+/HP50g Stock batch interruption tests passed locally. The [#121 CI SDK](https://github.com/maxmixalex/hpclang/actions/runs/46901328224) passed all six original-ROM checks. The downloaded archive matched its producer and a local rebuild, including all 4,134 manifest entries. Full PR acceptance remains pending. Boot-time ownership discovery remains open.
- [#125](https://github.com/maxmixalex/hpclang/pull/125) (`915e4847`) adds public Port 2 library removal on HP49g+ and HP50g. All 180 host tests passed locally, including a six-bank comparison showing only the target status byte changed. Both Stock ROM suites confirmed registered-library protection and removal across relaunch. CI submitted.
- [#122](https://github.com/maxmixalex/hpclang/pull/122) checks Port 0 backups before Port 1 edits. [#126](https://github.com/maxmixalex/hpclang/pull/126) (`95e69c12`) also checks the Stock catalog, HOME attachments and the user stack. Public replace and remove calls returned EBUSY before writing for both direct and nested stack references, even after an unresolved stack item. All 180 host tests and both HP49g+/HP50g Stock object-mutation suites passed locally on the updated head. Remote acceptance is pending.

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

Advance native ports and release qualification in parallel. Keep the installed SDK,
declarative UI, HPGCC and C++ regression suites running. The HP39gs/HP40gs USB
stalls and HP49g+ PWM IRQ failure remain historical observations with unknown causes.

The [development board](https://github.com/maxmixalex/hpclang/issues/1) tracks
open deliveries. Detailed per-frame measurements, earlier CI failures and
historical release checks remain in the
[November checkpoint](https://github.com/maxmixalex/hpclang/blob/119a779dd712d5f9937d4204cf7a837206a8e17e/docs/development/roadmap.md#current-work-balanced-m8-delivery)
and [M8 validation history](m8-validation-history.md).

## Delivery and evidence policy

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
