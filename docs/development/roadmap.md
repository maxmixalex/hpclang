# hpclang roadmap

**M8.1–M8.5 accepted. M8.0 and M8.6 remain open.**

| Stage | On main | Remaining acceptance |
| --- | --- | --- |
| M8.0 native ports | Port 0/1 exact library reinstalls, library export, Port 1 backup reference checks and resumable Port 2 journal staging merged in #139. Port 0/2 support inactive data-library edits. #140 adds library title reads and single-sector reclamation for named backups under an installed guard. | Finish public library management and Port 1 edits, trusted Port 2 installation, automatic reclamation and multi-sector startup recovery. |
| M8.1–M8.5 | SDK, declarative UI, components, HPGCC adapters and modern C++ accepted. | Maintain installed-SDK and application regressions. |
| M8.6 applications and release | Notebook preserves the draft when a Port 1 backup operation fails (#136). #140 verifies restoring a Port 0 backup through the HP49g+/HP50g editor and saving it to HOME. #141 reduced the HP50g relocation report to nine files, verified in CI. | Repeat six-model qualification on the final integrated revision. |

**Notebook downloads (M8.6).** [#145](https://github.com/maxmixalex/hpclang/pull/145) packages the HP48gII HOME and Port 0 launchers. The [HP48gII download](https://github.com/maxmixalex/hpclang/actions/runs/47231837875/artifacts/15790278151) passed its Stock ROM job. Both downloaded launchers matched independent builds from the same CI SDK byte for byte. HP39g+, HP39gs and HP40gs each have a four-file Aplet matching its passing ROM inputs. On HP49g+ and HP50g Stock 2.15 with empty Port 1, each three-file SDK package passed local install, save, exit and reopen. Both preserved the user stack and released all 40,980 allocated bytes. Remote download verification for these five models is pending.

**Notebook qualification.** CI at `3bcb3e90` rejected the oversized Port 1 image. Fix `81f4145b` keeps HP49g+/HP50g at 89,960/89,952 bytes within 90,112. The full SDK gate passed locally: six model builds, 613 identical release outputs, library-file consumer linkage and identical 4,134-file archives (SHA-256 `80c4beab6e18e76c72e8a5b5b2fb9b6bd268ac9cfd41856043cda7615946ed82`). Submitted for CI in #142. Original-ROM coverage at earlier revisions includes copied notes on HP39g+/39gs/40gs and HP48gII HOME/Port 0 restore at `3d872d52`, and occupied Port 1 offsets 9044/9061 on HP49g+/HP50g at `83fdcfac`. At `3958ad71` both latter models saved and reopened 20 with a customized 13,536-byte static-data editor, preserved the user stack and released all 49,172 allocated bytes. Both ARM launchers built at `18af85a6`. Single-block and fragmented allocation tests passed locally with a simulated allocator. The change is submitted for CI in #142. Final release qualification follows native-port integration.

**Native-port integration.** [#140](https://github.com/maxmixalex/hpclang/pull/140) and [#141](https://github.com/maxmixalex/hpclang/pull/141) merged at `58e4468a` and `b04f1e1b` respectively, each after 194 successful checks (two skipped). [#142](https://github.com/maxmixalex/hpclang/pull/142) targets main with Port 1 append offsets, ownership checks and HPHP49-C library file import/export. All 180 host tests passed locally, including exact reinstalls with zero writable space. Library 275 round-tripped all 2,404 bytes. HP49g+ and HP50g each passed four original-ROM launches covering Port 0 import, reinstall and export. Commit `27e687b6` (submitted in #142) checks the current RAM library and catalog binding before resolving HOME attachment tables. All 180 host tests passed, and both original ROMs returned to Stock and resolved a message from the attached Port 1 library. Public registration/attachment, general Port 1 edits and trusted Port 2 startup remain open.

**Port 2.** On HP49g+ and HP50g with the recovery guard installed, single-sector reclamation freed 40 bytes and allowed a 60,000-byte allocation to survive restart for both library 123 and backup NB in [#140 CI](https://github.com/maxmixalex/hpclang/actions/runs/47163110899). Commit `dac00845` reuses byte-identical live backups and inactive libraries. All 180 host tests passed, including full-port zero-write replacements and recovery for changed values. The library lifecycle passed four original-ROM emulator launches on each model. Submitted for remote CI in [#142](https://github.com/maxmixalex/hpclang/pull/142). Changes `859968b9` and `038d294f`, submitted for CI in #142, run recovery once per directory snapshot. All 180 host tests passed. HP49g+ and HP50g original-ROM runs confirmed that enumeration hides an interrupted append and lists the subsequent committed backup. Trusted guard installation and general automatic reclamation remain open.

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
