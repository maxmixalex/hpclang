# hpclang roadmap

**M8.1–M8.5 are accepted. M8.0 and M8.6 remain open.**

| Stage | Accepted on main | What remains |
| --- | --- | --- |
| M8.0 · RAM ports | Port 0 supports inactive data-library edits. The SDK inspects RAM registrations, attaches and detaches Port 0 libraries, and attaches and detaches Port 1 libraries with cached tables. The runtime can create and reclaim table caches and resolves paired Port 1 tables at cache object boundaries. Relocation planning checks the live return stack and space for the cache and HOME attachment. Port 1 edits detect references in live Port 2 backups, including saved directories. | Qualify live execution and opaque-object references for public registration, cold attachment and general Port 1 edits. |
| M8.0 · Flash (Port 2) | Inactive data-library edits, explicit single-sector recovery, interrupted append recovery during enumeration, authenticated template staging and consecutive-sector planning. Internal replay now reuses verified journal state across restart. | Establish trusted recovery installation and authority lifecycle. Finish automatic reclamation and multi-sector startup recovery. |
| M8.1–M8.5 | Installable SDK, declarative C UI, components and renderers, HPGCC adapters and modern C++ migration. | Maintain regression coverage. The installed tone example (b944de32 in #152) builds for all six models. HP39g+, HP39gs and HP40gs passed the Stock tone tests in #151. |
| M8.6 · Applications and release | All six Notebook ROM jobs passed and all 20 downloads matched their manifests in [#153, merged at cbf0acad](https://github.com/maxmixalex/hpclang/pull/153). HP49g+ and HP50g downloads support occupied Port 1 installation, Save and reopen. Port 0 restore and draft preservation remain covered. | Repeat six-model application and release qualification on the final integrated revision. |

**Pending integration**

- [#157](https://github.com/maxmixalex/hpclang/pull/157) targets #156 and is submitted for CI. Runtime revision 954b58b0 reads each halfword once during sequential Port 2 recovery preflight. The clean fixture needed 392,462 bus reads (previously 1,569,816). Reusing the erased-tail check kept the HP50g Notebook payload at 90,048 bytes within its 22-page limit. All 180 host tests, four Stock launches per model on HP49g+ and HP50g, and six reproducible installed Notebook builds passed. All six changed transfers passed local Stock qualification. The HP48gII HOME and Port 0 programs matched the exercised artifacts byte for byte, including Port 0 restore. The HP49g+ and HP50g downloads installed on occupied Port 1 and reopened the saved note.
- [#154](https://github.com/maxmixalex/hpclang/pull/154) targets main. Local Stock tests on HP49g+ and HP50g covered Port 1 references after an unsupported Flash backup and three-sector replay after interruption. Verified journal retirement reduced reads from 14,400 to 8,226 on the two-sector fixture. The HP49g+ publication CI passed interrupted staging, middle erase and journal close on three sectors. Repeating completion performed zero additional Flash operations. In separate configured recovery tests, both Stock ROMs reclaimed a 40-byte deleted tail allocation, stored a 60,000-byte library or backup, then rebooted and recalled the exact object. General automatic reclamation remains open. All 180 host tests and two sanitizer suites passed locally. On HP48gII the restore driver located the focused control on a fresh original-ROM launch and three failed-state replays. The [CI-built SDK](https://github.com/maxmixalex/hpclang/actions/runs/48623897044) matched the locally qualified archive byte for byte at SHA-256 `66f57b48b7bede2d672f191b6b3ae79d52d7b3c0f6b969a05c9b02ce15fc4e59`. Of 20 transfer hashes, only USER.HP and DATA.HP changed on HP49g+ and HP50g compared with #153. Their occupied-Port-1 Save and reopen passed locally. All six Notebook ROM jobs passed. All 20 files in the six downloads matched the SDK manifests, and both Port 1 helpers matched the SDK. The separate hardware-test Aplets matched their model launchers, file sizes and result addresses. Full PR checks are pending.
- [#155](https://github.com/maxmixalex/hpclang/pull/155) targets #154. On both HP49g+ and HP50g Stock ROMs, a live Flash library configuration referencing a Port 1 record prevented replacement and removal and preserved its value. All 180 host tests and four Stock launches per model passed locally. The installed SDK rebuilt all six Notebook releases reproducibly. Both affected models passed installation on occupied Port 1, Save and reopen locally. The CI-built SDK matched the locally tested archive byte for byte. HP39g+ and HP40gs passed their remote Notebook relaunch jobs and all eight downloaded files matched the manifests. Full PR checks are pending.
- [#156](https://github.com/maxmixalex/hpclang/pull/156) targets #155 and is submitted for CI. The Notebook PC tool accepts backup names and Stock BYTES readings. The installed SDK rebuilt all six releases reproducibly (archive SHA-256 `84643c249a0e6943e4d95bec9f92a783fd12fdfbf66ef94793e73a01cc9eca9d`). Using the published #153 calculator objects and the new helper, HP49g+ and HP50g Stock passed occupied-port installation, Save and reopen. Their measured offsets were 9044 and 9061 nibbles for readings of 4505 and 4513.5 bytes. Compared with #155, the CI SDK changed only the Notebook guide and PC preparation script. All 20 calculator transfer hashes match across the two CI input manifests. Download CI exercises the bundled script with the Stock readings.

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
