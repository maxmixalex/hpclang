# hpclang roadmap

**M8 is complete for the documented models and launch paths.**

| Stage | Accepted scope | Coverage |
| --- | --- | --- |
| M8.0 · RAM | Port 0 on HP48gII, HP49g+ and HP50g. Port 1 on HP49g+ and HP50g. The HP39 family uses Aplet storage. | Backup and library edits, registration where supported, active library protection and return to the caller. |
| M8.0 · Flash | Port 2 on HP49g+ and HP50g. A matching enrolled library supports automatic startup recovery and space reclamation. | Full-media saves, recovery before later CONFIG programs and user STARTUP, and log reuse and retirement. Reclamation covers deleted tails and gaps before a final backup. Scattered gaps can still give `ENOSPC`. |
| M8.1–M8.5 | Relocatable SDK, declarative C UI, components and rendering backends, HPGCC adapters, C++ and migration tools. | External builds, UI input and memory budgets, historical clients, lifetime checks and explicit opt-in for legacy numeric formatting. |
| M8.6 | Six Notebook downloads with model-specific save and launch paths. | All 17 Stock Notebook jobs passed. Final verification matched the SDK, 20 transfer files and two Port 1 preparation scripts. |

Main [`663d7b11`](https://github.com/maxmixalex/hpclang/commit/663d7b1148ccad676c987d7647dc06cc872a83e8) passed [Core](https://github.com/maxmixalex/hpclang/actions/runs/49032141672), [Runtime](https://github.com/maxmixalex/hpclang/actions/runs/49032141536) and [Objects](https://github.com/maxmixalex/hpclang/actions/runs/49032141787). SDK `e5a8cc2f0867` passed `--final --native-ports`. Tests used original ROMs in emulation. Physical Flash timing and endurance remain unverified. See the [SDK quick start](https://github.com/maxmixalex/hpclang/blob/663d7b1148ccad676c987d7647dc06cc872a83e8/docs/sdk/getting-started.md) for installation and examples.

## Scope and retained requirements

M8 aims for practical HPGCC application parity and extends it with one
LLVM-native SDK and ABI, owned services, modern C++, declarative C UI and
cross-family validation. M0–M7 remain the accepted foundation.

The [frozen roadmap and board](roadmap-history.md) preserve the original
requirements and evidence. All requirements remain in force with the
approved resource deferral below.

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

| Stage | Accepted scope | Regression coverage |
| --- | --- | --- |
| M8.0 Native ports | [Operations by model](api-reference.md#native-port-operations) | [Port 0/1/2 tests](validation.md#m8-native-port-acceptance), startup recovery and space reclamation |
| M8.1 Installable SDK | [C and C++ builds](../sdk/getting-started.md#build-the-c-and-c-examples) | External clients, relocation and [reproducible packaging](validation.md#installed-sdk-release-reproducibility) |
| M8.2 Declarative C UI | [Stable keys](../sdk/declarative-ui.md#a-checklist-with-stable-keys), layout, focus, controlled input and effects | Input, rollback, cleanup and [resource budgets](../sdk/declarative-ui.md#memory-and-update-costs) |
| M8.3 Components and renderers | [Rendering](../sdk/declarative-ui.md#surfacefont-renderer), themes and revision-driven canvas | Six-model rendering, low-memory recovery and clean return |
| M8.4 HPGCC source adapters | [Compatibility map](hpgcc-compat.md#current-m84-acceptance-map) | Original clients, explicit migrations, tone and clock ownership |
| M8.5 C++ and migration | [Owned objects](../sdk/getting-started.md#own-calculator-objects-in-c) and [migration tools](../sdk/migration.md) | Lifetimes, errors, external clients and deterministic resources |
| M8.6 Applications and release | [Notebook on six models](../sdk/getting-started.md#run-notebook-without-library-275) | [Download verification](validation.md#m8-final-acceptance), persistence, backups and SD export |

The [M8 stage contracts](roadmap-history.md#m8-stages) retain the original
declarative C design. The view is a function of the model. Nested C declarations
use stable keys, controlled inputs and explicit asynchronous state. A canvas
redraws when its revision changes.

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

<a id="current-work-balanced-m8-delivery"></a>

## M8 validation history

The [native port work in #177](https://github.com/maxmixalex/hpclang/pull/177)
completed the last M8 requirement on main
[`15c2b3a2`](https://github.com/maxmixalex/hpclang/commit/15c2b3a2406a50c8e1ec714e3601140e0cf96ebe).
[Core](https://github.com/maxmixalex/hpclang/actions/runs/48993916625) and
[Runtime](https://github.com/maxmixalex/hpclang/actions/runs/48993918880) passed,
and the release verifier confirmed the SDK, all six Notebook packages and the
native port jobs.

See the [final acceptance results](validation.md#m8-final-acceptance) and the
[development board](https://github.com/maxmixalex/hpclang/issues/1) for the
qualified build. The [November checkpoint](https://github.com/maxmixalex/hpclang/blob/119a779dd712d5f9937d4204cf7a837206a8e17e/docs/development/roadmap.md#current-work-balanced-m8-delivery)
and [validation history](m8-validation-history.md) retain earlier results.

The earlier HP39gs and HP40gs USB stalls and the HP49g+ PWM interrupt failure
remain unexplained. A local HP49g+ Notebook run stopped before transfer and
passed on a cold restart. In [#178](https://github.com/maxmixalex/hpclang/pull/178),
one HP39gs run stalled before library 275 arrived. Local replay and the
[targeted rerun](https://github.com/maxmixalex/hpclang/actions/runs/48999293453/job/150765465235)
passed with unchanged inputs.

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
