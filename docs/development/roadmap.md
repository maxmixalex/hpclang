# hpclang roadmap

**M8.1–M8.5 are accepted. M8.0 and M8.6 remain open.**

| Stage | Accepted on main | What remains |
| --- | --- | --- |
| M8.0 · RAM ports | Port 0 supports inactive data-library edits. The SDK inspects RAM registrations, attaches and detaches Port 0 libraries, and attaches and detaches Port 1 libraries with cached tables. The runtime can create and reclaim table caches. Relocation planning checks the live return stack. Port 1 edits detect references in live Port 2 backups, including saved directories, and in Flash library configurations. Scanning continues past unsupported backup values to find later references. Port 1 edits also check references from other RAM libraries (#158). | Qualify live execution and opaque-object references for public registration, cold attachment and general Port 1 edits. #160 resolves paired tables at cache object boundaries. #161 checks the HOME move before allocating missing table caches. #161 also checks TEMP space before planning relocation. Two wrappers attached with exactly 35 free nibbles and were refused at 34 with no writes. Public Port 1 replace/remove detect references in lists exported by Port 0 libraries in the #161 batch (7ef4cbe1, 180 host tests passed locally). |
| M8.0 · Flash (Port 2) | Inactive data-library edits, explicit single-sector recovery, interrupted append recovery during enumeration, authenticated template staging and consecutive-sector planning. With recovery preinstalled, Stock warmstart resumed interrupted Flash operations on HP49g+ and HP50g. A second warmstart left Flash unchanged. Three-sector replay passed interruption during staging, erase and journal retirement. Both classic ROMs passed warmstart qualification in #159. Fresh recovery placement reuses the Flash scan (#158). Clean-scan reads fell from 1,569,816 to 392,462 on the reference fixture in [#157](https://github.com/maxmixalex/hpclang/pull/157). | Establish trusted recovery installation and authority lifecycle. Finish automatic reclamation and multi-sector startup recovery. In #160 the ARM writer reused three recovered sectors on both classic ROMs. Stock recalled all 130,808 bytes after restart. #161 (65bb4dfb) also verifies that STARTUP reports success after reuse on both ROMs, with zero Flash writes. |
| M8.1–M8.5 | Installable SDK, declarative C UI, components and renderers, HPGCC adapters and modern C++ migration. | Maintain regression coverage. HP39g+, HP39gs and HP40gs passed Stock tone tests in #151. The Tone example builds for all six models on main (#159). The #161 SDK gate also verifies each HP39/40 Aplet’s model-specific launcher. All six mismatched Tone pairs were rejected. The #161 batch passed 180 host tests locally and reproduced 645 SDK outputs (f830b8ca). All 20 Notebook transfers matched the #159 downloads. |
| M8.6 · Applications and release | Notebook preserves existing NBLSE backups on main (c540e3be, [#158](https://github.com/maxmixalex/hpclang/pull/158)). HP49g+/HP50g support occupied Port 1 preparation, and HP48gII Port 0 restore was verified on screen and after Save in HOME. Six original-ROM jobs passed and all 20 transfer files and both preparation scripts matched the verified SDK build. | The downloaded SDK from [main Core run 48698721856](https://github.com/maxmixalex/hpclang/actions/runs/48698721856) matches the local 18d97953 build (6987ebf9). Its six input manifests match all 20 local transfers. Five downloaded packages (16 transfers and both preparation scripts) also matched. The HP39gs download and successful Core and Runtime (48698721773) results are pending. #160 checks all 17 same-commit Stock Notebook jobs and #161 compares the downloads with local manifests. #161 preserves active main Runtime runs (CI pending). The #161 installer helper rejects duplicate Port 1 backup names. The SDK at 7ef4cbe1 reproduced 645 outputs locally (01992b52), including all six Notebook builds; CI pending. |

**Pending integration**

#159 merged into main at 18d97953 after all five workflows passed. #160 targets main and #161 builds on #160.

| PR | Change | Verified locally | Verified in CI or from its downloads |
| --- | --- | --- | --- |
| [#160](https://github.com/maxmixalex/hpclang/pull/160) | Resolve Port 1 cache tables, retry the original Port 2 write after recovery, and check same-commit Stock Notebook regressions | HP49g+ and HP50g passed attachment and message lookup. Both classic ROMs wrote the full recovered library in 22 Flash operations, rebooted with zero writes and recalled identical contents (4ec39cd6). All 180 host tests passed and 645 SDK outputs reproduced. The release check accepted main run 48588271126 and rejected an unfinished run. | All six independent Stock Notebook jobs passed in [run 48690899265](https://github.com/maxmixalex/hpclang/actions/runs/48690899265), including installation with occupied Port 1 on HP49g+ and HP50g. The downloaded SDK (ac56084b), all 20 transfer files and both preparation scripts matched the local build of d23548fc. All 28 Core jobs passed, including ten Stock port suites per classic ROM. The release verifier accepted the six downloadable Notebook packages. Objects, Quality and Documentation passed. All 17 Stock Notebook jobs also passed. Two code relocation jobs remain. |
| [#161](https://github.com/maxmixalex/hpclang/pull/161) | Check the HOME move before allocating Port 1 caches and save verified release downloads | All 180 host tests passed. HP49g+ and HP50g attached the library and read its message in Stock. The SDK reproduced 645 outputs. The release tool saved the SDK, 20 transfers and two matching preparation scripts from #158. Both classic ROM publication suites passed after the Port 2 reuse fix. Each restart replaced an invalidated success marker and wrote no Flash. At 7ef4cbe1 both classic ROMs passed Notebook save/reopen, Port 0 restore and SD export. Both installed the matching SDK transfers with occupied Port 1 and preserved the saved note. | Capacity and release comparison updates submitted for CI. |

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
