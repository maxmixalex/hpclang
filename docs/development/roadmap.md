# hpclang roadmap

**M8.1–M8.5 accepted. M8.0 and M8.6 remain open.**

| Stage | On main | Remaining acceptance |
| --- | --- | --- |
| M8.0 native ports | Port 0/2 support inactive data-library edits. The SDK can inspect RAM registrations and attach/detach a Port 0 library. The runtime can create and reclaim Port 1 table caches. | Finish public RAM library management and general Port 1 edits, trusted Port 2 installation, automatic reclamation and multi-sector startup recovery. |
| M8.1–M8.5 | SDK, declarative UI, components, HPGCC adapters and modern C++ accepted. | Maintain installed-SDK and application regressions. |
| M8.6 applications and release | Notebook supports occupied Port 1 layouts (#142), preserves a draft when backup fails and restores a Port 0 backup to HOME. | Repeat six-model qualification on the final integrated revision. |

**Notebook downloads (M8.6).** All six [model jobs at 5f492147](https://github.com/maxmixalex/hpclang/actions/runs/47261595710) passed their Stock ROM tests and verified the files after downloading their own archives. All 20 [user downloads](https://github.com/maxmixalex/hpclang/pull/145) were independently matched: 12 HP39/40 Aplet files to qualified inputs, both HP48gII programs to initial and resumed ROM report hashes, and six HP49g+/HP50g files to rebuilds from that run's SDK. Final mainline release qualification remains open.

**Notebook qualification.** Combined candidate 053de023 is submitted in #145 and contains #146 at c6eb67af. Repackaging reproduced the SDK hash of locally qualified 4bf9041b; only the roadmap and occupied-port regression differ. Its 4,134-file SDK archives matched across Linux and Windows checkouts (SHA-256 59aa686d93ce34ecf012d4b62b4ad031b13b965136d361377a1e717b183b063e), with 613 byte-identical release outputs and reproducible builds for all six models. All 18 HP39/40 binary inputs matched the earlier passing ROM tests. On HP48gII Stock ROM the two downloadable programs matched the tested HOME and Port 0 launchers and preserved the user stack across relaunch. On HP49g+/HP50g Stock 2.15 the three download files per model passed empty-Port-1 save and reopen. On this same integration, both models passed all 11 occupied-Port-1 scenarios, including low memory, Port 0 restore, SD export and saving a draft after garbage collection. The submitted regression 9f8f1616 compared the existing records before installation, after installation and after removal: all 9,044 HP49g+ and 9,061 HP50g nibbles were preserved. Final mainline acceptance remains open.

**Native-port integration.** [#144](https://github.com/maxmixalex/hpclang/pull/144) merged at d615ea06 with 194 passing checks and two skipped publication jobs. [#146](https://github.com/maxmixalex/hpclang/pull/146) targets main. Batch c6eb67af was pushed for CI after local validation. It supports public Port 1 attach/detach with cached wrappers and internal cold attachment with caller-supplied repairs. Commit 3a4ccdec adds guarded HOME/TEMP traversal, exercised by Port 1 registration, attachment, lookup and removal on HP49g+/HP50g. Commit 3de51983 checks opaque binary objects at the stack root as well as inside lists. Its regression reproduced before the fix, all 180 host tests passed afterwards, and both models passed the Stock ROM object-mutation suite on initial launch and two relaunches. Both HOME/TEMP baselines still contain seven native code objects, three opaque binary objects and three execution references. Public cold attachment still requires handling these and other live reference sources. Public registration and general Port 1 edits remain open.

**Port 2.** With the installed recovery guard, #140 reclaimed a single sector on HP49g+/HP50g. #142 reuses byte-identical backups and inactive libraries even in a full port and recovers once per directory snapshot. Original-ROM tests confirmed that enumeration hides an interrupted append and lists a subsequent committed backup. Trusted guard installation, automatic reclamation and multi-sector startup recovery remain open.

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
