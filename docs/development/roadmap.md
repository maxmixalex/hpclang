# hpclang roadmap

Current checkpoint: 2026-11-30. **M8.1 through M8.5 are accepted complete. M8.0 and M8.6 remain open.**

Main `d2b15d92` includes Port 1 [removal #79](https://github.com/maxmixalex/hpclang/pull/79) and [guarded replacement #81](https://github.com/maxmixalex/hpclang/pull/81), plus Port 2 planning and explicit replay. [Port 1 message-library relocation #93](https://github.com/maxmixalex/hpclang/pull/93) passed all five CI workflows and merged. Its merge tree (`b2ae9d7e`) passed 180 host tests and three Stock launches each on HP49g+ and HP50g.
The verified SDK [#82](https://github.com/maxmixalex/hpclang/pull/82) and HP39 startup fix [#88](https://github.com/maxmixalex/hpclang/pull/88) are also on main.

- **M8.0 native ports.** Port 1 removal, replacement, catalog registration and message-library relocation
  passed local tests on HP49g+ and HP50g ([#79](https://github.com/maxmixalex/hpclang/pull/79), [#81](https://github.com/maxmixalex/hpclang/pull/81), [#90](https://github.com/maxmixalex/hpclang/pull/90), [#93](https://github.com/maxmixalex/hpclang/pull/93)). Public library management and execution-root handling remain open.
  Port 1 registration and HOME message wrappers at `796020ae` use the ERAM selector from the identified ROM profile. The Port branch and integration each passed 180 host tests. HP49g+ and HP50g original ROMs each passed user-library, message, attachment and Port 0 control cases. The follow-up was pushed to #90.
  Port 2 [planning #84](https://github.com/maxmixalex/hpclang/pull/84) and [explicit replay #86](https://github.com/maxmixalex/hpclang/pull/86) each passed all five CI workflows and merged. The main tree `30f6802a` passed 180 host tests and the full installation suite on HP49g+ and HP50g original ROMs. Each replay used six Flash operations. [Explicit SDK recovery #92](https://github.com/maxmixalex/hpclang/pull/92) passed on both original ROMs with #80 included (tree `9e8892f9`). A second recovery preserved Flash, 180 host tests passed, and an external C application linked the installed recovery API. #92 passed all five workflows and merged with that exact tree. [Native staging #95](https://github.com/maxmixalex/hpclang/pull/95) passed five workflows and merged as `e6e43e04`.
  [#97](https://github.com/maxmixalex/hpclang/pull/97) recovered one sector on reset. At `f142d71e`, explicit replay under continuous ownership recovered a three-sector suffix using one 4,124-byte buffer. On HP49g+ and HP50g, staging used 51 Flash operations, replay used six, and retry used zero. Both full installation suites and all 180 host tests on branch and integration passed locally. #97 passed five workflows and merged as `a300866d`.
  [#98](https://github.com/maxmixalex/hpclang/pull/98) wrote 84 KiB on both ROMs and a full-bank record on the recovered images in host tests. On the #91 mainline, candidate `9bc570de` passed 180 host tests and built both model-specific Flash backup suites.
  Automatic initiation, multi-sector recovery on calculator startup and startup ordering remain open.
- **M8.1–M8.5** are accepted. [#94](https://github.com/maxmixalex/hpclang/pull/94) at `48f8663d` reproduced the same 4,134-file SDK ZIP from independent LF and CRLF Git checkouts (SHA-256 `4746fab3598d513d9642260e08b555e379be50c9ef236172e1d5b272bdb2222a`). All 613 external build outputs matched byte for byte, including the six model-specific Notebook builds. Five CI workflows passed. The HP49g+ Stock port-flash launcher timed out in the runtime workflow; the isolated retry could not download the one-day suite artifact. A full workflow rerun was submitted to rebuild it.
- **M8.6 applications and release.** The [#80 Core CI run](https://github.com/maxmixalex/hpclang/actions/runs/46181600945) passed the installed Notebook on all six original ROMs. HP39/40 preserved the original when editing a copy, including a 191-byte HP40gs copy. HP48gII preserved the user stack with both launchers. HP49g+/50g resumed an unsaved edit after moving GC and saved the next input. Local runs from the downloaded SDK reproduced both ten-case reports byte for byte. [#80](https://github.com/maxmixalex/hpclang/pull/80) passed all five workflows and merged. The #80 merge tree matches the candidate (`17e8281f`) that passed 180 host tests.
  Notebook rebuilt from the #94 SDK passed all six original-ROM regressions locally, including the 191-byte HP40gs copy and both ten-case HP49g+/50g suites. [Repeated backups #85](https://github.com/maxmixalex/hpclang/pull/85) preserved Flash after a repeat backup. With #80 included, candidate `67cac27c` passed 180 host tests and three Stock launches each on HP48gII, HP49g+ and HP50g. The [#96](https://github.com/maxmixalex/hpclang/pull/96) candidate on `85d66c25` (`ac95c6ff`) passed 180 host tests. On HP49g+ and HP50g, two Stock launches each preserved both exports and the original card file after ENOSPC. Independent FAT reads confirmed zero free bytes on both cards. All seven #96 storage checks passed and the verified tree merged as `02979621`.
  The family assessment merged in #91. On that mainline, #85 candidate `97df6d94` passed 180 host tests and rebuilt the Notebook backup suite for HP48gII, HP49g+ and HP50g. Existing launchers remain the supported defaults. See the [six-model packaging comparison](sdk-design.md#notebook-assessment-on-original-roms) and [release criteria](roadmap-history.md#m86-application-and-release-acceptance).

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

Advance native ports and release qualification in parallel. Keep the installed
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
