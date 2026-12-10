# hpclang roadmap

**M8.1–M8.5 are accepted. M8.0 and M8.6 remain open.**

| Stage | Accepted on main | What remains |
| --- | --- | --- |
| M8.0 · RAM ports | Port 0 supports inactive data-library edits. The SDK inspects RAM registrations, attaches and detaches Port 0 libraries, and attaches and detaches Port 1 libraries with cached tables. The runtime can create and reclaim table caches and resolves paired Port 1 tables at cache object boundaries. Relocation planning uses the live return-stack bound and checks space for both the cache and HOME attachment. | Qualify live execution and opaque-object references for public registration, cold attachment and general Port 1 edits. |
| M8.0 · Flash (Port 2) | Inactive data-library edits, explicit single-sector recovery, interrupted append recovery during enumeration, authenticated template staging and consecutive-sector planning. Internal replay now reuses verified journal state across restart. | Establish trusted recovery installation and authority lifecycle. Finish automatic reclamation and multi-sector startup recovery. |
| M8.1–M8.5 | Installable SDK, declarative C UI, components and renderers, HPGCC adapters and modern C++ migration. | Maintain regression coverage. The installed tone example (b944de32 in #152) builds for all six models. HP39g+, HP39gs and HP40gs passed the Stock tone tests in #151. |
| M8.6 · Applications and release | Six Notebook ROM jobs passed and all 20 downloaded files matched the SDK manifests for [#152, merged at 16e726ab](https://github.com/maxmixalex/hpclang/pull/152). Occupied Port 1 layouts, draft preservation after backup failure and restoration from Port 0 to HOME are covered. | Repeat six-model application and release qualification on the final integrated revision. |

**Pending integration**

- At c510ac18 the Port 1 guard recognizes a target held by a live Flash library configuration program. All 180 host tests passed. On HP49g+ and HP50g Stock ROMs, replacement and removal returned EBUSY, the value remained intact and all four launches passed on each model. The installed SDK rebuilt all six Notebook releases reproducibly. Compared with #153, 16 of 20 transfer files matched. The changed USER.HP and DATA.HP passed occupied-Port-1 installation, Save and reopen on both affected models.
- [PR #154](https://github.com/maxmixalex/hpclang/pull/154) targets #153. Remote CI is pending. The HP48gII restore driver now locates the focused button after scrolling before pressing Enter. A fresh original-ROM launch and three replays from the previously failing state passed both the LCD and final HOME checks with the exact #153 Port 0 download. The old failure still fails both checks.
- Submitted in [#153](https://github.com/maxmixalex/hpclang/pull/153) targeting main, Port 1 edits detect references in live Port 2 backups, including saved directories. Both HP49g+ and HP50g Stock refused replacement and removal of the referenced record. Local follow-up f5c41aa3 passed all 180 host tests. On both HP49g+ and HP50g Stock ROMs, an unsupported Flash backup followed immediately by a backup referencing Port 1 still produced EBUSY on replace and remove, preserved the original value, and passed all four launches.
- At 4a00e479, clean Port 2 recovery used 1,569,816 halfword reads on the one-record fixture (previously 4,709,418). Local batch retirement now avoids rereading verified sectors. The two-sector interrupted fixture used 8,226 halfword reads instead of 14,400; all 180 host tests, two sanitizer suites and three-sector interruption/restart on HP49g+ and HP50g passed. The follow-up branch includes this change.
- M8.6 at d42ae113 ([#153 CI](https://github.com/maxmixalex/hpclang/actions/runs/48602525940)): all six Notebook ROM jobs passed. The 20 downloaded transfer files matched the manifests, both Port 1 preparation scripts matched the SDK, and the CI-built SDK matched the locally qualified archive. Full PR checks remain pending.
- Local candidate 8f2bb3e5: LF and CRLF checkouts produced identical SDK ZIPs (SHA-256 `66f57b48b7bede2d672f191b6b3ae79d52d7b3c0f6b969a05c9b02ce15fc4e59`). The 16 transfer files unchanged from #153 retain their ROM results. HP49g+ and HP50g each changed USER.HP and DATA.HP; installation on occupied Port 1, Save, exit and reopen passed on both Stock ROMs using the newly built downloads. The follow-up branch includes this candidate.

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
