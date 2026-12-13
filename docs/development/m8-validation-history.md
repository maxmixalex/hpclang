---
search:
  exclude: true
---

# M8 validation history

These dated results record intermediate builds. For the accepted scope and final
release checks, see the [roadmap](roadmap.md) and [validation](validation.md#m8-final-acceptance).

## Independent allocation follow-up and CI — 2026-11-14

Local `6992505a` adds a paused main-RPL page borrow. HP50g original Stock
without library 275 yields 28 pages (112 KiB); page-end trial writes are restored,
RPL bounds stay unchanged, and independent saved-map/entry/return checks pass.
Ten corrupted snapshots are rejected. The default entry package is byte-identical
to its accepted native fixture; isolated build reproducibility passes. This is
not a combined KOS/RPL Notebook budget or native-service coexistence claim.
Report: `/work/nov14-independent-rpl-pool-live/verified.json`.

Submitted #46 head `437d45f7` fails Quality because two Python files were formatted
without the repository's 100-column configuration. Repository-configured checks
now pass locally. Objects jobs 132481639649 and 132481639748 fail on HP39gs before
application entry: directory transfer succeeds, then the payload has no acknowledged
progress for 90 seconds (send windows 36 and 3 respectively). The downloaded
Kermit gate/debug logs establish the transfer phase, not its root cause.
Runtime/platform/tools and both object fixtures are unchanged from accepted main.
Artifacts: `research/nov14-pr46-composite` and `research/nov14-pr46-catalog`.
These failures remain unresolved observations; they are not application test passes.


## M8.4 final acceptance — 2026-11-14

M8.4 is accepted complete on main `38e9472a` through #43. The five original
requirements are mapped in [the compatibility inventory](hpgcc-compat.md#current-m84-acceptance-map):
common graphics and maintained adapter groups with a four-generation ledger;
original applications with recorded edits; asynchronous KOS sound; owned RTC
ticks; and useful window adapters with explicit raw-hardware migration limits.
The accepted HPG, tone, RTC and window commits are main ancestors.

Accepted head `712e60c6` passes all seven workflows (201 jobs, three configured
skips). Runtime covers the configured Direct/Stock console, format, system,
window and dialog cases, plus normal/exit/immediate-exit system services.
Storage passes its three Direct families and HP49g+/HP50g Stock gates.
The actual KOS fixture checks modes, overlap/preemption, busy-loop autonomous
stop and foreign-owner rejection; RTC fixtures check selector/query, timing,
latch consumption and restoration. These are emulator results.

Original-source evidence remains `/work/nov14-combined-compat-source`;
filesystem native provenance checks 4,386 inputs, eight saved run reports and
two raw cards in `/work/nov14-fsystem-native-provenance.json`. The earlier source
check is not relabeled a current-head native run: its compatibility fixtures,
filesystem header and KOS/RTC adapters are unchanged, while launch/Port plumbing
and file-open stack reduction changed and have separate accepted integration CI.
The source gate records every filesystem edit, including fixing the original
string over-read; packaging for six models does not imply SD support on all six.
Physical SD remains the approved follow-up. No blanket binary ABI, arbitrary
raw KOS/MMU access or HPGCC3 C++ GUI compatibility is claimed. M8.0 and M8.6 remain open.



## M8.5 final acceptance — 2026-11-14

M8.5 is accepted complete on main `38e9472a` after #43. Its tree exactly
matches accepted head `712e60c6`: all seven workflows pass (201 successful
jobs, three configured skips). This reconciles the three original requirements;
it does not add a new native execution or complete other M8 stages.

| Original requirement | Implementation and accepted validation |
| --- | --- |
| Owned C++ wrappers and composable UI helpers, embedded profile, C interoperability and destruction/exit | Public object/directory/port/storage/surface/UI/timer helpers retain C errors and ownership boundaries. Host owner and actual C++ example lifecycle tests cover moves, failure preservation, scope cleanup and allocation failures. `tests/e2e/cpp.cpp` and `tests/e2e/main.c` check the global destructor and ordered C exit callbacks; ordinary automatic scope cleanup remains distinct from `exit`/`_Exit`. `tests/sdk/check.py` independently includes all nine public helper headers and rejects enabled exceptions/RTTI. |
| Actionable migration guidance and tooling | Installed `docs/migration.md` covers historical APIs, precision, ownership, capabilities, text/fonts and retired raw hardware access. The installed read-only checker and its tests cover actionable HP001–HP015 findings, legacy encoding and incomplete scans; the relocated SDK gate verifies findings and unchanged input. |
| Published examples, public contracts and deterministic resources | Installed C and C++ examples, `docs/api-conventions.md`, and generated font/HPC1/launcher assets are consumed by the relocated external-application gate. Core run 43589087998, job 132429790934, passes unit tests and installed SDK verification. Earlier full local SDK evidence covers 4,121 manifest files, nine headers, fourteen links, 613 identical outputs, six Notebook builds and three HP39 Aplet families. |

Source reconciliation and the requirement map are recorded in
`research/nov14-m85-final-acceptance.json`; prior full SDK/host reports are
`/work/nov14-final-integration-sdk.json` and
`/work/nov14-final-integration-host/result.json`. The source and checked
contracts are unchanged at the accepted main merge. These are emulator and SDK
results, not additional physical-device validation. Keep the frozen roadmap's
old unchecked boxes as historical checkpoints; the current roadmap records
this final acceptance. M8.0, M8.4 final audit and M8.6 remain open.

### 2026-11-14 — UI stack-observer schema integration repair

At `886a3fde`, Runtime job 132410119377 reaches HP49g+ application PASS and
Stock return, then fails the UI launcher-stack verifier's exact-field check.
The region observer now emits optional `low_sram` metadata for native SRAM;
the launcher verifier still accepts only the original fields. The repair
validates the optional subset and rejects unknown/malformed fields while
retaining the launcher stack geometry and 4 KiB limit. No runtime changes.
Eleven UI-memory tests pass, including null/populated subsets and invalid
metadata. All six Stock UI jobs subsequently fail at the same schema check.
Replaying their actual CI artifacts passes pixels, application SP, launcher SP
(3240/4096 bytes on each model), pool and allocation checks; the old verifier
rejects every artifact. This is report replay, not new native execution or
whole-system memory qualification. Ruff and formatting pass. Local report:
`/work/nov14-ui-ci-schema-replay.json` and model-suffixed variants; new-head CI
acceptance remains pending.

### 2026-11-14 — Independent HPC1 isolated-build dependency repair

Core CI job 132401987116 in run 43579804552 fails at head `00fb45ac`:
the isolated fixture copies `abi.h` but omits its new `image-capabilities.h`
dependency. The same HP49g+ command reproduces the missing-header failure locally.
Adding the header to the hashed/copied INPUTS manifest fixes both maintained
HP49g+ and HP50g checks: each compares seven outputs from two isolated source
copies byte-for-byte. No runtime or launcher implementation changes. This is
build reproducibility evidence, not new native execution.

### 2026-11-14 — M8.2/M8.3 accepted under approved resource scope

The user deferred comprehensive Stock stack-capacity and whole-system worst-case
memory research, retaining supported-flow budgets, isolation and failure handling.
The independent reconciliation confirms 29 UI core/header/C-example/test paths
unchanged between accepted UI head `236e792b` and current main `2a65079f`.
PR #33 is merged as `ddcdaa38`; its Runtime workflow
[43130132986](https://github.com/maxmixalex/hpclang/actions/runs/43130132986)
passes all three Direct family jobs (six models) and all six Stock UI jobs.
The actual job logs retain geometry/theme/font/canvas, stack/heap and update-cost
checks for all twelve cases. The maintained verifier requires unchanged pixels
under allocation pressure and after reconstruction, a 36 KiB RW budget, nine
frame samples and 34 input samples; the host suite covers identity, rejected
frames, controlled input, focus, scrolling, effects and cleanup.
The existing C sketch review maps all six original application patterns to the
shipped application and tests. Main preserves the accepted implementation.
M8.2 and M8.3 are therefore complete within this approved scope. This is an
audit of accepted execution and source identity, not new execution or hardware
qualification. #43's additional C++ owners and observers remain pending.
Audit summaries: `research/nov14-ui-main-reconciliation.json`,
`research/nov14-ui-direct-accepted-checks.json`, and
`research/nov14-ui-stock-accepted-checks.json`.

### 2026-11-14 — Combined native-port and SDK integration

Local merge 81412db5 combines #31's c662b236 with the combined M8 delivery and
the UI low-SRAM exclusion check. Only roadmap and validation-history conflicts
required resolution; both histories are retained. All 295 Python regressions
and strict docs pass. The full installed/relocated SDK also passes: 4,121
manifest-checked archived files, identical distribution archives, nine standalone
C++ headers, fourteen documentation links, installed migration/assembly checks,
613 byte-identical release outputs, all six Notebook model builds and all three
HP39 C/C++ Aplet package families. Sealed inputs remain unchanged; temporary SDK
builds are removed. Report: `/work/nov14-final-integration-sdk.json`.
All 180 host tests pass under ASan/UBSan (including the Python-tools target);
the temporary build is removed. Report: `/work/nov14-final-integration-host/result.json`.
The Stock Notebook backup regression passes all nine expected phases across
HP48gII, HP49g+ and HP50g, with settled return and independent audit.
Report: `/work/nov14-final-notebook-backup-native/independent-audit.json`. A driver-only postprocessing error
referenced a nonexistent suite-specific verifier; the retained lifecycle reports
were checked without restarting the completed emulator run. HP48gII artifact
hashes are recorded after that run, while original source/runner hashes remain
unchanged. HP49g+/HP50g pass with pre-execution artifact hashes. This suite
checks functional Port0 backup/restore/replace/remove and persistence, not fresh
pixel or resource-peak measurements. This integration is not submitted or CI accepted.

### 2026-11-14 — UI pool exclusion of the native vector/stack page

The Stock UI allocation verifier now rejects pool pages, allocation headers,
payloads and free-list links in `[0x08000000, 0x08001000)`. That page contains
native exception vectors and the five runtime mode-stack tops qualified by the
maintained ROM initializer decoder. Eleven UI-memory tests pass; the old
verifier accepts the forbidden page and fails the new regression.
Read-only replay of retained pool/allocation reports passes all six models,
with ROM hashes and decoded tops checked against the saved stack observations.
Report: `/work/nov14-ui-native-page-replay.json`. This strengthens the measured
pool's separation from native state; it is not new emulator execution, an
individual stack-capacity proof or complete transient-memory admission.

### 2026-11-14 — File-open stack reduction

The read-only create probe now calls FatFs `f_stat(path, NULL)`: it needs only
existence, and the bundled implementation explicitly accepts a null result.
This removes an unused long-filename result from the file-open stack frame.
ARMv4T Thumb soft-float `-Os` reports 344 bytes before and 56 after. The storage
metadata suite passes under ASan/UBSan, including opening an existing read-only
file with `O_RDONLY | O_CREAT` and rejecting exclusive creation of that file.
Report: `/work/nov14-open-stack-check/result.json`; temporary builds are removed.
Fresh HP49g+/HP50g Stock export/relaunch passes all four launches. Independent
source/artifact identity, raw-card contents, pixels and settled return checks
pass in `/work/nov14-open-stack-native/independent-audit.json`. Both models
retain 6656/8192 bytes on export; relaunch decreases from 3944 to 3712 bytes.
Heap remains 12412/245504 bytes. This is local native validation, not CI
acceptance or proof of complete whole-system transient-memory bounds.

### 2026-11-05 — Backup stack gate and export resource integration

Corrected maximum-length backup run 40278 terminates at the HP48gII resource
gate after all three Stock success/return phases and corrected viewport pixels.
The first report is `[1,48,8192,8192,8192,10396,27136,40960]`: the touched-stack
watermark exhausts the configured 8192-byte reservation. The next launch uses
5864 bytes. No budget was relaxed and no six-model acceptance is claimed.
Saved state and logs remain in `/work/nov05-notebook-backup-resources`.
Post-LTO disassembly lists 1108 bytes of explicit SP subtraction in write_backup
and 832 in hpclang_rpl_mutation_userob_shift_before; this is diagnostic evidence,
not yet a complete dynamic call-chain peak or a proven fix.

The separate notebook-export fixture now retains live UI/renderer/display
allocations, checks a 191-byte export across two launches, and shares the
existing runtime-cleanup stack/heap observer. Original UTF-8 export, refusal to
overwrite, saved-note persistence and raw-card retained-file checks remain.
The raw-card manifest additionally verifies MAXNOTE.TXT independently. Its new
verifier is registered in the existing two-model CI matrix. Three target-matrix
tests and Ruff pass. The first build stopped on a missing fonts.cmake include
(terminal 8132); that include is corrected and its log/input manifest retained
as failed-font-config files under `/work/nov05-notebook-export-resources`.
Corrected run 76765 is active; no export-resource runtime pass or push yet.

### 2026-11-05 — Maximum-length Notebook backup candidate

The local persistence fixture adds Port0 create, size-changing replacement,
restore and removal of a 191-byte note while UI/renderer allocations remain
live. HP48gII reaches all three success phases and settled returns, then the
unchanged pixel verifier rejects the first frame: activating the additional
backup controls leaves the scroll viewport below the title. Terminal run 88633
and its copied source, artifacts and logs are retained under
`/work/nov05-notebook-optional-resources`. The fixture now restores its previous
focus and top viewport before the existing pixel gate. Corrected six-model
validation is running under `/work/nov05-notebook-backup-resources` (40278).
The first candidate also attempted file export without a raw-card contract.
That path was not reached; export resource checks belong in the existing
HP49g+/HP50g notebook-export fixture with its SD contract. No export-resource
pass, full six-model pass or new remote acceptance is claimed.
### 2026-11-05 — Literal origins in the shared C tracker

`hpclang_rpl_code_origins_literal` now propagates caller-owned instruction-field
tokens through LC/LA and partial/full D0/D1 immediate loads. It retains unaffected
digits, handles P rotation even for full sixteen-digit loads, snapshots aliased
tokens, and rejects invalid descriptors without changing state. Tokens describe
bit sources; they do not classify numeric literals as pointers or grant relocation.
The existing literal decoder matrix checks 608 combinations with overlapping
source/destination tokens; additional invalid-input cases preserve the entire
state. The complete rpl_code unit executable passes GCC ASan/UBSan. ARMv4T
Thumb compilation and static analysis pass. The captured HP49g+/HP50g entry
traces now use this C operation and retain each immediate D0 field as the load
address source; report `/work/oct31-entry-snapshot/entry-literal-origins.json`.
This adds a shared runtime primitive; the stage collector and complete guarded
repair discovery still need integration.

### 2026-11-05 — Captured memory-source repairs through catalog movement

`research/nov05-entry-move.{c,py}` feeds the identified INTRPPTR and loaded
source cell into the existing catalog repair batch on both original entry
snapshots. The real C catalog-growth implementation merges the system-scan
and explicit INTRPPTR repair, advances it exactly 16 nibbles, and preserves
the ROM pointer value in the moved source cell. Resuming the original ROM
interpreter follows the expected shifted instruction sequence to `0x3130`.
Conflicting INTRPPTR edits and a stale source expected value each reject with
zero writes, unchanged memory and unchanged supplied execution roots.
Report: `/work/oct31-entry-snapshot/entry-move.json`. This bounded integration
uses caller-supplied execution roots and does not establish complete production
discovery, full Stock return or mutation permission for arbitrary applications.
The existing merge path suffices; no additional mutation-root table was added.

### 2026-11-05 — Captured entry memory-origin chain

`research/nov05-entry-origins.py` applies the existing C literal, assignment,
memory-transfer, address-adjustment and nibble-origin routines to the sealed
original-interpreter entry traces for HP49g+ and HP50g. Every modeled register
transition matches the retained trace. Both paths load INTRPPTR at `0x8076b`,
use it to read `0x88d67`, then consume that loaded A value as the indirect
pointer-field address `0x312b`, whose target is `0x3130`. The D0 source tokens
retain the INTRPPTR field and A retains the loaded memory field; overwritten
initial register values are not misidentified as the source. Artifact and code
hashes are recorded in `/work/oct31-entry-snapshot/entry-origins.json`.
This is bounded read-only provenance evidence using previously captured ROM
execution, not a new emulator run, production relocation integration, mapping
lifetime qualification, interrupt coverage or complete caller coverage. The
production stage collector still stops at `0x67d2`; repair integration remains.

This retained snapshot separates experiment history from current status. It does
not remove completion conditions or establish new acceptance. See the
[current roadmap](roadmap.md) and [original requirements](roadmap-history.md).

## Retained roadmap evidence — 2026-10-28

## Current work: M8.0

Port reads, several CRUD operations, Port2 append/replacement/logical deletion and
selected recovery/retirement flows already have evidence. Those do not complete
native port services. The active dependency is execution-reference coverage for
safe movement and library registration; sound compatibility is not its prerequisite.
Submitted guarded TEMP traversal records allocation boundaries/footer dependencies;
candidate sanitizers/analysis/docs pass and its 59,656-byte image and launchers
match both-model native cache round trips. Full opaque/banked
provenance and public registration remain open.

Submitted guarded dispatch decoding retains both caller-proven schemas' read dependencies without interpreting scalar type IDs as pointers. Sanitizer and ARM checks pass; retained two-model fixtures cover 42 entries and 332 observer interruptions. Prior Quality formatting failures were corrected without changing the Python AST. Current native CI failures and local fixes are tracked below. Complete handler identity, embedded-code provenance and execution-reference coverage remain open.

Port2 startup: supported-ID-769 HP49g+ passes guarded low-memory recovery, repeated restart, absent-reservation recovery and all 16 rejection cases, including independent saved-state checks. HP50g now also passes absent-reservation recovery after revalidating its guarded/restart checkpoints; its 16 rejection cases are running. Guarded cases retain 23,900 user elements. Earlier complete two-model results use ID1701. Fourteen configured Stock libraries precede ID769; complete startup safety remains open.

Local explicit-ID follow-up: primary `4c0f6044`, delivery `2dcb4aa5` (not pushed). The harness records the library ID, rejects unsupported IDs before fixture creation and rejects mismatched witness bindings. All 73 recovery Python tests and Ruff checks pass on both branches; ID769 witness packages match both retained native fixtures byte-for-byte. HP49g+ ran the preceding harness; HP50g missing phases use the explicit-ID helper. These are local results, not CI acceptance.

Submitted #24 `6ff8a1e9` passes local validation of all six Stock object-mutation lifecycles: three invocations per classic model and 15 per HP39 model, totaling 54 phases with settled return. The native wrapper reserves 240 bytes instead of 16 without weakening page fences. All three payloads/result addresses and six launchers remain identical after accepted-main integration. Ten fresh HP49g+/HP50g detach, reattach and cache cases also pass with the packed HOME snapshot; saved states, input hashes and every fixture package independently verify. Sanitizers, ARM analysis, envelope checks, formatting and strict docs pass. Last inspected #24 `6ff8a1e9`: 12 workflows (four successful, one running, seven queued); 53 jobs successful, eight running and 135 queued. This is a live CI snapshot, not acceptance.

Prior #24 `0e68b3b1` finished with 345 successful jobs, two skipped, eight failures and one cancelled publisher. All eight failure snapshots confirm two causes: Port0 needs 64 growth nibbles with only 13 available; the test HOME snapshot requests 246,907 bytes against 229,376 total RW bytes. The fixes reserve Stock growth space and pack the complete snapshot into 123,454 bytes. Publisher annotations confirm cancellation by a higher-priority waiting ci-evidence-publisher request. All preceding workflows/jobs were inspected before this delivery; that failed head is not accepted.

Current implementation and evidence:

- Draft [#24](https://github.com/maxmixalex/hpclang/pull/24), `6ff8a1e9`, submits
  guarded internal catalog insertion/removal, proven-reference/register repairs,
  physical mapping/alias checks, Port1 commit errors and native-page fences.
  Removal revalidates bindings, contracts metadata/TEMP/return-stack storage and
  publishes count last. Sanitizers cover no-write rejection and commit failures;
  ARM analysis and strict docs pass. The submitted follow-up rejects HOME-attached
  IDs and malformed/unreadable attachment prefixes before removal writes;
  sanitizer and ARM checks pass. The preceding 56,016-byte build matches four
  original Stock cases on HP49g+/HP50g, including BUSY/no-write rejection for
  genuinely attached library 275. Internal HOME detachment now moves its prefix
  while preserving directory-object addresses; sanitizer fault tests and ARM
  analysis pass. Both HP49g+/HP50g native detachment cases now return to Stock
  with the directory body and surviving attachments preserved; 372 binding,
  100 entry and 66 attachment corruption controls reject. The preceding 56,800-byte
  candidate and both launchers match those two tested detachment cases; candidate
  sanitizers and strict docs pass. Public unload/provenance and CI remain open.
- Submitted HOME attachment now appends caller-proven fields, repairs the moving
  prefix and publishes count last. Sanitizers cover empty/populated tables,
  attach/detach round trips, eight no-write rejection cases and every commit
  write boundary. ARM analysis/docs pass. Both HP49g+/HP50g native reattachment
  cases return to Stock with directory contents and all attachment fields intact;
  372 binding, 100 entry and 72 attachment corruption controls reject.
  The 57,680-byte candidate and both launchers match the tested reattachment
  artifacts; candidate sanitizers/docs pass. Submitted identity-checked hash/message
  resolution matches 24 original HOME records after real ROM bank switches;
  312 header corruptions reject, with sanitizers/ARM analysis/docs passing.
  Submitted DOACPTR cache insertion/removal now initializes 15-nibble objects before
  publishing geometry and rejects live references on removal. Sanitizers cover
  round trips, adjacent objects, exact field boundaries and every write cut; ARM
  analysis/docs pass. HP49g+/HP50g native cache round trips allocate and
  attach two wrappers, reject removal while attached, reclaim them and restore
  original fields/cache/roots before Stock return. Independent controls reject
  372 bindings, 100 entry records and 72 attachment fields. The delivery image
  and both launchers match the tested 59,280-byte build; candidate checks pass.
  Submitted ROM name lookup through new wrappers now matches unmodified Stock on
  both models; 62 corrupt program encodings reject. Removing HOME's hash pointer
  on HP50g yields an unresolved global name instead of the library command.
  Message compatibility also passes on both models with 108 corruption controls,
  but clearing/redirecting HOME's message field still returns the original message.
  This does not prove use of the new message wrapper. A new Port0 library now
  returns its unique message on both models only while its catalog record exists;
  all four registered/unregistered cases pass, with 476 source corruptions rejected.
  The submitted 59,352-byte image and launchers match those cases and also pass
  fresh command-name lookup on both models. Candidate analysis/lint/docs pass.
  Built-in message routing, lifetime/transaction integration, configuration,
  public registration/provenance and CI acceptance remain open.
- Original-ROM checks cover selected transfers, descriptors, MMU preparation
  and returns. Submitted PrRUN helper execution now runs real SVC allocation/free
  services to stage0: 32 two-model baseline/move cases, 16 legacy prefix cases
  and eight corrupt-input controls pass. The direct helper branch grows the
  pool from 78 to 98 pages. Submitted stage0 rejection now executes the original
  free service and real interpreter return: 48 invalid-pool cases, 32 baseline
  cases and two omitted-free controls pass. Submitted stage0-to-stage1 entry now
  passes 16 two-model/cursor cases and six copy/clear/ABI omission controls;
  every image/zero-tail byte must be written. Translation uses modeled physical
  page aliases. Normal application execution/exit and the helper MMU branch
  remain open; this entry check neither executes nor simulates a return.
  Candidate-local reruns pass; this private-state matrix is separate from CI,
  whose ordinary fixture is rejected by the pinned cache-layout check.
  Native-entry observations and original Stock returns provide separate evidence.
  See the [maintained checks](https://github.com/maxmixalex/hpclang/blob/0e68b3b1/docs/development/e2e.md#offline-original-rom-threaded-return-check)
  for exact preconditions, controls and remaining opaque/banked-reference gaps.
- Recovery retests retain guarded/repeated/absent recovery and 16 rejection
  cases per model, with measured admission/recovery bounds. Port1 append retains
  109 write-failure boundaries and two success cases. The submitted public adapter
  now stops on incomplete native publication rather than returning a normal error;
  ten publication cuts, two recoverable body faults and both exit regressions
  pass, with ARM build/analysis and docs. Public library registration, Port1
  replace/remove and Port2 startup/reclamation remain open.

- Submitted Port0 commit-failure handling passes four operation write-cut matrices, root-before-write and allocation/preflight controls, plus four public API terminal-path cases. Delivery sanitizers, ARM analysis and strict docs pass. The 62,088-byte image, both launchers and verifier inputs match four HP49g+/HP50g registered/unregistered message cases; 476 source corruptions reject. Included in #24 `0e68b3b1`; the current CI investigation is recorded above. Fresh delivery CI remains required; both parents are accepted.

Next actions, in order:

1. Complete launcher/opaque-object provenance and bank/register coverage for
   relocation plans before enabling public library management and Port1 edits.
2. PR #22 is accepted as `038b0f41`; M0–M7 summaries remain visible.
   PR #23 is accepted as `f806b299`: all ten exact-head workflows pass,
   with 373 successful jobs and one skipped. #24 integrates this accepted
   parent and passes the local follow-up checks above; fresh CI remains required.
   Earlier unrelated PWM/watchdog and transfer failures retain their documented
   limits; these fixes do not establish their causes.
3. Complete retained Port2 trusted recovery installation, authority lifecycle,
   safe startup and reclamation. Preserve the independent M8 stage requirements.
   During CI wait, UI pool/RW checks pass all six retained Stock CLI cases.
   Submitted #21 `00d5ddf1` adds UI budgets and watchdog diagnostics. Its fresh
   HP39g+ Stock immediate retest passes with settled return; the prior failure
   cause remains unproven. Full CI and total system peaks remain open.


## Retained development board — 2026-10-28

## hpclang development board

M8 is incomplete. Only M8.1 (SDK) is accepted complete. Accepted main: `f806b299` (physical span qualification #23, return-root coverage and M0–M7 overview #22, SD Reset #15 and opt-in legacy formatting #17 accepted). Docker/WSL is restored.

| Stage | State / next gate |
| --- | --- |
| M8.0 Native ports | Active: safe movement and reference coverage, public library management, Port1 edits, Port2 recovery/startup/reclamation |
| M8.1 SDK | Accepted complete; retain regressions |
| M8.2–M8.3 Declarative UI | During verified CI wait: local artifact-bound pool/RW budget checks pass six retained Stock snapshots and invalid-input controls. Whole-system peaks and stage acceptance remain open |
| M8.4 HPGCC adapters | SD Reset accepted; remaining historical coverage and pending CI remain |
| M8.5 C++/migration | Ownership/lifetime contracts, migration guidance and examples remain |
| M8.6 Apps/release | Integrated applications and release acceptance remain |

## Current work

Port2 startup: supported-ID-769 HP49g+ passes guarded low-memory recovery, repeated restart, absent-reservation recovery and all 16 rejection cases, including independent saved-state checks. HP50g now also passes absent-reservation recovery after revalidating its guarded/restart checkpoints; its 16 rejection cases are running. Guarded cases retain 23,900 user elements. Earlier complete two-model results use ID1701. Fourteen configured Stock libraries precede ID769; complete startup safety remains open.

Local explicit-ID follow-up: primary `4c0f6044`, delivery `2dcb4aa5` (not pushed). The harness records the library ID, rejects unsupported IDs before fixture creation and rejects mismatched witness bindings. All 73 recovery Python tests and Ruff checks pass on both branches; ID769 witness packages match both retained native fixtures byte-for-byte. HP49g+ ran the preceding harness; HP50g missing phases use the explicit-ID helper. These are local results, not CI acceptance.

Submitted #24 `6ff8a1e9` passes local validation of all six Stock object-mutation lifecycles: three invocations per classic model and 15 per HP39 model, totaling 54 phases with settled return. The native wrapper reserves 240 bytes instead of 16 without weakening page fences. All three payloads/result addresses and six launchers remain identical after accepted-main integration. Ten fresh HP49g+/HP50g detach, reattach and cache cases also pass with the packed HOME snapshot; saved states, input hashes and every fixture package independently verify. Sanitizers, ARM analysis, envelope checks, formatting and strict docs pass. Last inspected #24 `6ff8a1e9`: 12 workflows (four successful, one running, seven queued); 53 jobs successful, eight running and 135 queued. This is a live CI snapshot, not acceptance.

Prior #24 `0e68b3b1` finished with 345 successful jobs, two skipped, eight failures and one cancelled publisher. All eight failure snapshots confirm two causes: Port0 needs 64 growth nibbles with only 13 available; the test HOME snapshot requests 246,907 bytes against 229,376 total RW bytes. The fixes reserve Stock growth space and pack the complete snapshot into 123,454 bytes. Publisher annotations confirm cancellation by a higher-priority waiting ci-evidence-publisher request. All preceding workflows/jobs were inspected before this delivery; that failed head is not accepted.

Submitted guarded dispatch decoding retains both caller-proven schemas' read dependencies without interpreting scalar type IDs as pointers. Sanitizer and ARM checks pass; retained two-model fixtures cover 42 entries and 332 observer interruptions. Prior Quality formatting failures were corrected without changing the Python AST. Current native CI failures and local fixes are tracked below. Complete handler identity, embedded-code provenance and execution-reference coverage remain open.

1. Draft [#24](https://github.com/maxmixalex/hpclang/pull/24), `6ff8a1e9`, delivers guarded internal catalog insertion/removal, register/embedded repairs, physical mapping and alias checks, native-page fences and Port1 commit-failure handling. Removal validates bindings, contracts metadata/TEMP/return-stack storage and publishes count last. Candidate sanitizer fault tests, ARM analysis and strict docs pass. The submitted follow-up validates the entire HOME attachment prefix and rejects still-attached IDs before removal writes; seven no-write rejection cases, prefix read/encoding controls, sanitizers, ARM analysis and docs pass. The preceding 56,016-byte build passes all four HP49g+/HP50g original-return cases, including BUSY/zero-write checks against genuinely attached library 275; 750 binding and 200 entry corruption controls reject. Internal HOME detachment now preserves following directory-object addresses while moving and repairing the stack/HOME prefix; first/middle/last/sole cases, no-write rejection and every commit write boundary pass under sanitizers, with ARM analysis and docs. Both HP49g+/HP50g native detachment cases now pass with original Stock return, unchanged HOME directory body and preserved surviving attachments; independent checks reject 372 binding, 100 entry and 66 attachment corruptions. Detachment implementation/tests are submitted: the preceding 56,800-byte candidate image and both launchers match the two tested cases, and candidate sanitizers/docs pass; public unload, complete roots/provenance and CI acceptance remain open. Submitted PrRUN helper execution now follows real SVC allocation/free services to stage0: 32 two-model baseline/move cases, 16 legacy prefix cases and eight corrupt-input controls pass. It preserves 78 initial pages and appends 20. The direct-helper mode simulates payload return. Submitted stage0 rejection now executes real ROM free and the original interpreter return: 48 cases across two models, eight cursors and page counts 0/1/257 pass, alongside 32 baseline cases and two omitted-free controls. The pool table/vector and return-state invariants hold. Submitted stage0-to-stage1 entry now passes 16 two-model/cursor cases and six omitted-copy/clear or wrong-model controls, requiring actual writes across the complete image/zero tail. It models physical page aliases and stops before stage1 executes, without a real or simulated return. Normal application execution/exit, whole-heap leak freedom, complete launcher execution and the helper MMU branch remain open. Candidate-local reruns pass; the private-state matrix is explicitly separate from ordinary CI, whose standard fixture fails the pinned cache-layout check.
2. Submitted HOME attachment appends caller-proven fields, repairs the moving prefix and publishes count last. ASan/UBSan covers empty/populated tables, attach/detach round trips, eight no-write rejections and every commit write boundary; ARM analysis and strict docs pass. Both HP49g+/HP50g native reattachment cases return to Stock with unchanged directory contents and complete expected attachment records. Independent checks reject 372 binding, 100 entry and 72 attachment corruptions. The 57,680-byte candidate image, both launchers and verifier inputs match the tested reattachment artifacts; candidate sanitizers/docs pass. Submitted library-ID-checked hash/message resolution matches 24 original HOME records after real ROM bank switching; 312 header corruptions reject. Sanitizers, ARM analysis and docs pass. Banked HOME fields require separately owned DOACPTR wrappers, while direct fields retain their original table pointers. Submitted DOACPTR cache insertion/removal initializes complete 15-nibble objects before publishing geometry and rejects live references before removal. Sanitizers pass round trips, adjacent-object retention, exact field/register boundaries, no-write rejections and every write cut; ARM analysis and strict docs pass. Local HP49g+/HP50g native cache round trips allocate and attach two new wrappers, reject removal while attached, detach/reclaim them and restore original fields, cache extent, accounting and roots before Stock return. The delivery image, both launchers and verifier inputs match the tested 59,280-byte build; candidate sanitizer tests, ARM analysis and strict docs pass; independent controls reject 372 bindings, 100 entry records and 72 attachment fields. Local ROM command-name lookup through retained new wrappers matches the complete unmodified Stock program encoding on HP49g+/HP50g; 62 corrupt program nibbles reject. An HP50g control removing only HOME's hash pointer yields the unresolved global name PrRUN instead of ROMPTR 275/0. Local message compatibility matches original Stock on both models; 108 corrupt message-object nibbles reject. HP50g still returns the original message when HOME's message field is zero or redirected, so this does not prove use of the new message wrapper. Submitted lookup and message tests now include a new Port0 library that returns its unique message on HP49g+/HP50g only while its catalog record exists: four registered/unregistered cases pass locally, and 476 source corruptions reject. The submitted 59,352-byte image and launchers match those four cases and also pass fresh command-name lookup on both models; candidate ARM analysis, lint and strict docs pass. Built-in message routing, lifetime/transaction integration, library configuration, public registration/provenance and CI acceptance remain open. The current delivery and CI investigation are recorded above; earlier artifact-specific results remain retained.
3. Submitted guarded TEMP traversal protects allocation geometry/footer dependencies: candidate sanitizer fault tests, ARM analysis and strict docs pass. Its 59,656-byte image and launchers match both HP49g+/HP50g native cache round trips. Complete opaque/banked provenance, public library management, Port1 edits and Port2 trusted installation, authority lifecycle, startup and reclamation remain required. Recovery bounds and Port1 fault-injection evidence remain retained. The submitted public adapter now treats incomplete native publication as terminal: IRQ/FIQ are masked and ownership is retained without cleanup or Stock return. Ten publication cuts, two recoverable body faults and both exit regressions pass; ARM build/analysis and strict docs pass. Port1 replace/remove remain unavailable pending complete references. Port2 compromises affect sequencing, not M8 scope; sound compatibility is independent. Reproducible M8.0 details belong in tests, development docs and PR #24. The independent UI budget follow-up passes six exact workflow commands, archived-report selection and stale-report rejection. Submitted #21 `00d5ddf1` also retains existing watchdog diagnostics: prior Runtime job 121228920601 failed HP39g+ Stock system-services-immediate with 0x46417b8e; another same-head workflow passed. The fresh candidate retest passes with settled return; original cause remains unproven. Preceding-head workflows and jobs were inspected before push; new CI acceptance remains pending. This does not reduce Stock reservations or close M8.0/M8.2/M8.3.

Submitted Port0 commit-failure handling passes four operation write-cut matrices, root-before-write and allocation/preflight controls, plus four public API terminal-path cases. Delivery sanitizers, ARM analysis and strict docs pass. The 62,088-byte image, both launchers and verifier inputs match four HP49g+/HP50g registered/unregistered message cases; 476 source corruptions reject. Included in #24 `0e68b3b1`; see the current CI investigation above. Fresh delivery CI remains required; both parents are accepted.

## Pending delivery

| PR / head | Current acceptance state |
| --- | --- |
| #17 / `9e967d55` | Accepted and merged as `88aae022`: all 11 workflows pass, 379 successful checks and two skipped. Explicit opt-in legacy formatting and compact roadmap/archive delivered. |
| #18 / `439339b1` | HP49g+ Direct PWM IRQ failure `0x46417b03`; root cause unproven. |
| #20 / `41e35a36` | HP50g Direct system-services-exit PWM IRQ failure `0x46417b03`; root cause unproven. |
| #22 / `0c9db1cf` | Accepted and merged as `038b0f41`: all nine exact-head workflows pass, 354 successful jobs and two skipped. M0–M7 overview restored on main. |
| #23 / `7dadd8a0` | Accepted and merged as `f806b299`: all ten workflows pass, 373 successful jobs and one skipped. |
| #24 / `6ff8a1e9` | Accepted parents integrated. Growth reservation and packed HOME snapshot fixes pass 54 six-model lifecycle phases and ten native library cases locally. CI inspected: four workflows pass, one running and seven queued; not accepted. |

Earlier ID1701 recovery fixture retests pass on both models against the failed CI artifact: guarded/repeated/absent recovery and 16 rejection cases each. The measured free-space bounds remain valid. Earlier HP39 transfer stalls remain a separate acceptance gate. Submitted #24 includes native-page fence validation from `4c5546df`; later native-entry and continuation changes are test instrumentation. Native-entry observations are delivered in `c9dba0c2`, not CI-accepted.

## Scope and tracking

M0–M7 summaries are restored on main by accepted PR #22. Keep these summaries visible in the roadmap. All original milestone requirements remain in `docs/development/roadmap-history.md`. Keep current state here, reproducible details in tests/PRs, and history in the archive. Local passes, submitted CI, accepted delivery and milestone completion are distinct.

Before every push, inspect the preceding exact-head CI and investigate failures. Do not poll newly pushed CI in the same turn or merge unfinished gates. HP39gs/40gs ROM-write capability remains deferred research; no hardware flashing is authorized. Legacy formatting uses explicit `HPCLANG_HPGCC_LEGACY_FORMAT=1`.

## Container duplicate-cache cleanup — 2026-10-29

While #26 CI was running, removed six inactive, byte-identical HP39 Aplet tool
cache copies from old oct24 source snapshots: 487.48 MiB of duplicate contents.
Retained `/work/oct25-watchdog-src/.cache/hp39-aplet`, verified all 1,416 files
by size/SHA-256 before removal and rechecked the retained copy afterward.
Source snapshots, ROM/state evidence, reports and final artifacts remain.
The file manifest and deletion results are retained at
`/work/oct29-duplicate-cache-cleanup.json` and in local `research/`.

## PR18 failed-job inventory correction — 2026-10-29

Exact head `439339b1` has three failed jobs, not only the previously recorded
HP49g+ Direct system-services failure (job `121201126584`). Logs and artifacts
for HP40gs Stock UI (`121233146923`, artifact `12613417322`) and HP39g+ Stock
notebook (`121229660722`, artifact `12611744808`) show completed directory
transactions followed by 90 seconds without acknowledged payload progress.
HP40gs stops at send window 46 with three NAKs/four retries; HP39g+ stops at
window 40 with three NAKs/five retries. Both fail at the host transfer gate
before application entry, not in UI or resource-budget assertions. These are
observed symptoms, not proof of the underlying transport cause. Raw logs and
artifacts are retained under local `research/oct29-pr18-*`; all three failures
remain open. No timeout change or rerun is counted as a fix.

The follow-up packet audit reconstructs both directional byte streams from the
retained socat logs, checks every logged chunk length, and validates Kermit
CRC-16 against a captured NAK before evaluating frames. It checks 2,194 HP40gs
and 1,345 HP39g+ data/ACK/NAK frames without a length, sequence or CRC failure.
The final HP40gs Timeout frame has sequence byte `0x0e` and type `F`; HP39g+ has
sequence byte `0x88` and type `E`. Both lengths and CRCs are valid despite the
invalid sequence fields. This is observation at the PTY bridge, not proof that
all bytes reach the firmware unchanged or that a firmware/timing cause is known.
Raw-stream hashes, parsed final frames and the independent CRC audit are in
local `research/oct29-pr18-packet-audit.{py,json}`. No runtime fix is claimed.

### 2026-10-29 — Explicit native-root address fields (local)

Mutation IO now accepts optional whole-word/low-20-bit native-root masks.
Ordinary shifts preserve unrelated bits; duplicate cells move once and
conflicting masks fail before writes. Catalog capture guards the complete word
and coalesces matching register repairs. Default full-word semantics remain.
The controlled alternate-return fixture supplies its proven R0 through the new
root interface while retaining its original expected-word transaction guard.
This is not automatic register provenance or installed-SDK execution coverage.

- Four ASan/UBSan suites pass: stage_stack, rpl_code, rpl_reference,
  rpl_mutation; 43.16 s total, mutation 41.24 s.
- New unit cases cover ordinary growth/contraction, equal values in separate
  cells, duplicate cell identity, invalid/conflicting masks, default high-bit
  values and catalog preservation/rejection.
- `/work/oct29-native-mask/matrix/matrix.json`: 304 native return cases and
  480 pre-write rejections across HP49g+/HP50g, including 48 continuous cases.
- ARM compilation/static analysis and full tracked-source format/Ruff/shell
  checks pass. Follow-up is local, not CI accepted.
- Previous #26 head `8c2bb27f`: 96 successful, ten running and 248 queued jobs;
  no failures observed. No new push during this turn.

### 2026-10-29 — Versioned launcher root-mask plumbing (local)

RPL4 adds the optional native-root mask pointer after the RPL3 ERAM fence.
Production Stock mutation IO forwards masks only for RPL4. Exact-sized RPL2
and RPL3 allocations under ASan prove that absent fields are not accessed.
Port1 capabilities/fences accept both RPL3 and RPL4. The current launcher
initializes the field to NULL but still publishes RPL3 for whole-word roots,
preserving compatibility with old embedded runtimes. No new registers are
classified as pointers; adding partial-word roots requires proven semantics
and a paired RPL4-aware runtime.

- Six affected sanitizer suites passed in 17.07 s: device, object_store, port,
  object, rpl_stock_memory and port_memory. Added public stack/Port checks then
  passed in 13.41 s. The public stack test uses the host nibble-backend adapter
  and verifies a 13-nibble shift with high bits preserved only for RPL4.
- ARM code-relocation application rebuilt/linked; six raw launcher packages
  compiled/linked in `/work/oct29-root-mask-launch/launchers`.
  This packaging check used the retained payload and is not execution evidence
  for a newly packaged SDK application or whole-Stock E2E.
- Full-source formatting, Ruff and shell checks passed. ARM analysis of port.c
  passed. rpl-stock-memory.c initially reported three existing fixed MMU-address
  accesses; with only core.FixedAddressDereference disabled for that hardware
  backend, remaining analysis passed. No unqualified analyzer-clean claim.
- \#26 exact head 8c2bb27f: 105 successful, 12 running, 237 queued; no observed
  failures. Follow-up remains local; no new push this turn.

### 2026-10-29 — UI CI logs complete; fresh Stock integration underway

Exact #21 head 01e1d2cf has all 12 UI jobs successful across six models.
`research/oct29-ui-passed-job-audit.json` and its twelve per-job logs independently
confirm touched stack, heap, physical pool and required/reserved budget checks.
Newly verified job IDs: 122939054452 (HP40gs), 122939061833 (HP49g+),
122939062439 and 122938789507 (HP50g). HP50g reports stack 2432/8192,
heap 20076/22880 and pool required/reserved 122880/385024 bytes. The complete
head audit has 294 successful jobs, one intentional PR publisher skip and
push publisher 122976703588 queued. Branch not yet accepted; these sampled
resource checks do not establish whole-system transient peaks.

Fresh source at 6d786f55 was built into a new ARM application and six wrapped
launchers at `/work/oct29-native-launch-e2e/artifact`. The maintained
`call_roots.verify_calls` suite is running against both models with original
Stock states and actual USB transfer. Both first `native` cases passed;
remaining cases are live, not passed or failed. Resume the existing processes;
do not restart or overwrite their output because an observation wait expires.
Runner: `research/oct29-native-launch-e2e.py`; root output directory:
`/work/oct29-native-launch-e2e`. Final source/artifact hash manifests are written
only after all cases pass. Current source remains unchanged during execution.

\#26 head 8c2bb27f audit: 120 successful, nine running, 225 queued jobs,
no observed failures. No new push this turn.

### 2026-10-29 — Masked-root deletion guards and delivery dependencies

Added source-aware root enumeration checks for default, explicit full-word and
low-20-bit masks: aliases enumerate once, conflicting descriptions produce no
callbacks or writes. Catalog contraction now has regression coverage for every
nibble of a live 16-nibble deleted cell plus both adjacent addresses. All deleted
addresses return BUSY without RAM/native-root changes; the following address
moves with its high bits intact. Sanitized mutation suite passes in 41.08 s.
Only the test source changed; running Stock integration sources are unchanged.
Both existing Stock processes have passed native, native-new-message and
native-missing-message; the remaining cases are still live, not accepted.

\#21 is explicitly stacked on #20 (m8-resource-observer), not main. #20 exact
head 41e35a36 has 369 successful jobs, one failure, two skipped publishers and
two cancelled publishers across its runs. Job 121190803963 / run 40194091672
fails HP50g Direct/system-services-exit with 0x46417b03; HP49g+ passes. Its
artifact 12604497124 is retained in research/oct29-pr20-pwm. Exact-head
checks.c distinguishes PWM failure 3 from watchdog failures by adding 0x80
only for the latter. Thus the later watchdog waiting fix does not itself
resolve this failure. PWM failure 3 combines IRQ count/completion/error,
deadline, ownership and errno predicates. Saved JSON/images do not retain
those individual fields, so no single cause is established; targeted PWM
observations are required before treating it as a deadline-loop failure.

### 2026-10-29 — PWM IRQ failure observations (local #21 follow-up)

Commit 10e05bc0 on m8-ui-lifecycle-ci adds failure-only PWM snapshot tag 0x7b10
(22 words / 88 bytes), distinct from watchdog tag 0x7b00. It captures IRQ
count, completion/error, timing, alarm/tone ownership, errno and timer/interrupt
registers before foreground cleanup, then uses the existing memory-checkpoint
protocol. Existing CI uploads already retain these JSON records. Original
waiting behavior and failure predicates are unchanged; no historical fix claim.

Fresh system-services-exit builds pass Direct HP49g+ and HP50g execution and
settled return. A separate masked-IRQ build fails as expected with 0x46417b03
and emits the snapshot: hits=0, finished=0, error=0, alarm_owned=1,
tone_owned=1, errno=33, first_failure=3; last_time=5184259,
deadline=5284259, foreground_time=5376968 microseconds. This establishes
observation coverage for missing IRQ delivery, not the original CI root cause.
Artifacts, source snapshot, results and hashes are retained under
/work/oct29-pwm-diagnostic. After confirming processes had exited and no live
file/cwd references used the targets, removed temporary source and intermediate
build trees (313222274 logical bytes); retained ELF/HPC/launchers and evidence.
The follow-up is local/unpushed. #21 publisher 122976703588 remains queued.

Mainline Stock integration continues in the original two live processes;
each model has passed through native-cache-lookup (eight cases). No runtime
source was changed during that run. Remaining cases have not yet been accepted.

### 2026-10-29 — PWM diagnostics submitted in #21

Pushed m8-ui-lifecycle-ci / 10e05bc0064502ea0c44872eee31f1ae2a2b4afb and
updated #21's description to distinguish the new diagnostics from a bug fix.
Pre-push audit of 01e1d2cf rechecked all five exact-head workflows: four succeeded,
one awaited the push publisher; 294 jobs succeeded, one PR publisher was
intentionally skipped and one push publisher was queued. The parent remains
m8-resource-observer/#20. Verified the remote head after push, without querying
new CI. No merge or milestone acceptance. #26 audit separately reports
144 successful, 11 running and 199 queued jobs at 8c2bb27f, with no failures.
Fresh mainline Stock integration passed all nine library cases on both models;
GOSUB and RTNSXM cases also pass on both, while the three remaining
call-return cases per model continue in the original processes. A local draft of the mainline follow-up PR body is prepared, but
mainline code has not been pushed pending completion of that validation.

### 2026-10-29 — Fresh mainline Stock call/catalog integration complete

Both original processes completed successfully without restart: all 14 maintained
call_roots cases per model pass, 28 total. Independent post-run audit checks the
exact case sets, each original entry observation, all unchanged saved Flash
bytes, return flags and source/artifact manifest hashes. Eighteen library cases
retain original returns; ten call fixtures deliberately rewrite controlled
return code. Reports: /work/oct29-native-launch-e2e/{hp49gplus,hp50g}/result.json,
per-model inputs manifests and verified.json. Runner/auditor:
research/oct29-native-launch-e2e.py and oct29-native-launch-audit.py.
The compiled runtime/platform/include/code-relocation sources remain unchanged
from 6d786f55; later changes are unit regressions and tracking documentation.

This uses newly built ARM code and launchers through actual USB/Stock execution,
not the private host-mutation matrix. It covers default RPL3 launch roots;
explicit RPL4/low-field integration remains limited to host/controlled-fixture
checks. It does not establish arbitrary caller or exhausted-stack GC coverage,
public library management completion or hardware acceptance.

Before submitting the follow-up, audited #26 exact head 8c2bb27f: three workflows
successful, five queued; 167 successful jobs, 18 running and 169 queued, no
failures. Earlier incomplete CI is not accepted as passing. The planned push
includes guarded TEMP lookup, masked roots, versioned launch support and their
regressions, and requires new CI. No merge or milestone completion.

## 2026-10-29 — Suspended carry in launcher return discovery (local)

The launcher now supplies canonical SAT_CPU carry at offset 0x970 on supported
HP49g+/HP50g layouts; noncanonical values stay unknown. The existing entry point
retains unknown-carry behavior. Tests cover 144 combinations of stack cursor,
condition, incoming carry and conditional-return/forward/backward branch, plus
432 instruction-read faults, invalid carry, no stack mutation and no writes.
ASan/UBSan stage_stack passes (0.31 s); all six raw launchers build successfully.
This is bounded root discovery, not complete execution-reference coverage.
Original-interpreter integration for the changed launcher is pending; earlier
28-case Stock evidence applies to the previous source only.

Exact-head #26 fb261f17 CI observation: 12 workflows (six running, six queued),
13 successful jobs, seven running and 59 queued; no failures reported.
No CI acceptance or M8 milestone completion is claimed.

## 2026-10-29 — Original-interpreter incoming carry comparison

New maintained incoming_carry.py compiles the production stage-stack collector
and compares its root cells against original Saturn interpreter execution.
Both HP49g+ and HP50g pass 96 controlled cases each: eight stack cursors, two
carry values, two conditions, conditional return and forward/backward branches.
Exact dispatch trace, cursor and all eight post-return cells match; Flash stays
unchanged. Reports retain source, SRAM and Flash hashes under
/work/oct29-initial-carry/{hp49gplus,hp50g}/incoming-carry.json. Ruff passes.
This controlled test is not full launcher or public registration acceptance.
Fresh application and six launchers built at /work/oct29-carry-launch-e2e;
two-model full Stock call/catalog integration is running, not yet passed.
PR21 exact head 10e05bc0 has 17 successful, six running and 170 queued jobs
across seven unfinished workflows at observation; no failure reported.

## 2026-10-29 — Incoming-carry CI integration (local)

The Stock code-relocation job now prepares a dedicated Python virtual environment
with unicorn==2.1.4 and runs incoming_carry.py against its target snapshot.
Reports are included in the existing evidence upload. Other suites and Direct
jobs do not acquire this dependency. Workflow YAML/Stock-only placement and
ShellCheck pass. A fresh local venv reproduces all 192 two-model cases with only
the declared Python dependency. The workflow change is not yet submitted.
Full Stock integration sessions 85305 (HP49g+) and 76272 (HP50g) remain live;
both have reported native, native-new-message and native-missing-message passed,
not the complete suite.
Exact-head PR26 fb261f17 now has 21 successful, three running and 118 queued
jobs; 12 workflows remain unfinished. No failure or acceptance is reported.

Pre-delivery review corrected incoming_carry.py to the repository Ruff settings
(100 columns rather than the standalone formatter default). All tracked source
formatting, Python lint and shell checks pass after the correction. The 192
clean-venv interpreter cases were rerun successfully, refreshing driver hashes
in /work/oct29-initial-carry/ci-clean-{hp49gplus,hp50g}/incoming-carry.json.

## 2026-10-29 — PR21 captured PWM wait failures

Exact head 10e05bc0: jobs 123001306554 (HP40gs system-services) and
123001306568 (HP39gs system-services-immediate), run 40739395357, fail
with 0x46417b03. Downloaded artifacts 12839963078 and 12839622538 contain
the new 0x7b10 diagnostic: one IRQ, unfinished, no IRQ error, both resources
still owned, errno 33. Foreground time is deadline+96 us and deadline-1131 us
respectively. The fixed 20-million-iteration wait does not guarantee the
100 ms playback interval or interrupt delivery margin. Exact decoded data
and artifact hashes: research/oct29-pr21-pwm-failures.json.
A local irq.c change samples elapsed time between bounded busy batches; only
IRQ dispatch advances playback. All completion/ownership/errno assertions
remain. Six-model Direct and masked-IRQ negative checks are running in
session 50816 under /work/oct29-pwm-elapsed; no fix acceptance yet. This is
independent work during live M8.0 integration sessions 85305 and 76272.
PR26 fb261f17 has 24 successful/135 queued jobs, two passed/ten queued
workflows at observation; no failure reported.

## 2026-10-29 — Elapsed PWM wait fix submitted

PR21 969ade88 replaces the fixed instruction-count wait with masked-clock
sampling between busy batches, allowing one second past the playback deadline.
Only IRQ dispatch advances playback; all completion/ownership/errno checks
remain. Fresh six-model normal Direct and HP39gs/HP40gs immediate runs pass
with settled Stock return. Masked-IRQ HP39gs/HP50g controls still fail 7b03,
with zero IRQs, no completion, retained ownership/errno and observed time at
least one second beyond the deadline. Source formatting and artifact audit pass.
Evidence: /work/oct29-pwm-elapsed, including artifact-hashes.json; temporary
source/objects were removed after process checks (315892726 logical bytes).
Previous exact head 10e05bc0 was checked before push: 63 successful, nine
running, 244 queued and the two diagnosed PWM failures. New CI is unobserved.
This local fix does not retrospectively prove the cause of parent #20 or
PR18 historical failures, which lacked these captures. No branch acceptance
or M8 completion is claimed.

Current incoming-carry source reproduction: rebuilding with the retained HPC1
payload matches stage1.bin, memory.json and all six .bin/.hp launchers byte
for byte. /work/oct29-carry-launch-e2e/launcher-reproduction.json binds the
current stage-stack.c/.h and stage1.c hashes to those bytes; temporary rebuild
files were removed automatically. Full Stock sessions 85305 and 76272 remain
live, each having passed 11 of 14 cases through gosub-rtnsxm. No complete-suite
claim is made yet. PR26 exact-head audit: 30 successful, seven running and
219 queued jobs, no reported failures; no push this turn.

## 2026-10-29 — Incoming-carry batch local integration complete

Both Stock processes finished successfully: 14 cases/model, 28 total, including
18 original library returns and ten controlled rewritten call returns. Independent
audit checks exact case sets, pre-rewrite entry observations, all 36 saved Flash
images unchanged, input hashes and current-source byte-identical launcher
reproduction. Reports: /work/oct29-carry-launch-e2e/{verified.json,launcher-reproduction.json}.
The new interpreter CI gate also passes 192 cases against these fresh Stock
snapshots, in addition to the retained fixture and clean-venv checks.
Pre-push fb261f17 audit: 57 successful, 15 running, 316 queued jobs; three
passed and nine unfinished workflows, no reported failures. These are not
accepted gates. Bounded root discovery and controlled internal library tests
do not establish full opaque/banked coverage, public management or M8.0 completion.

## 2026-10-29 — PC exchange semantics (local follow-up)

APCEX/CPCEX inspection returns a jump target from the old low 20 register bits
and a NEXT_PC capture assignment for instruction+4. The existing origin engine
propagates the caller-proven capture tokens. It neither qualifies incoming
register pointers nor authorizes relocation. Next-PC wrap and failures preserve
output. Host tests exhaust all 65,536 four-nibble encodings, validate read faults,
truncation, address boundaries and preservation of unrelated origin cells.
ASan/UBSan rpl_code passes (1.88 s); current-source ARM static analysis passes.
Maintained pc_exchange.py compares 96 cases/model with original execution: three
addresses, A/C, all P values, both carries and all stack cursors represented.
Both models pass, preserving upper register bits, flags and machine-stack state.
Reports: /work/oct29-pc-exchange/{hp49gplus,hp50g}/pc-exchange.json. The next
Stock CI gate includes this test in its existing isolated environment. Formatting,
Ruff, workflow YAML and ShellCheck pass. This follow-up is local, not submitted.
Observed CI: #26 f66b3b97 has 14 queued/two running jobs; #21 969ade88 has
eight queued/three running; no failures reported and no completed acceptance.

PC-exchange movement follow-up: pc_exchange_move.py invokes the production
exchange descriptor and catalog-grow register-repair transaction, then resumes
original interpreter execution. Both A/C and movement before/after the exchange
pass on both models (eight positive paths). Omitting the selected register or
suspended-PC repair produces an exact stale dispatch address in all 16 negative
controls; no timeout is used as the negative oracle. Positive paths preserve
all unrelated CPU fields, upper register bits, flags and return-stack state.
Flash is unchanged. Reports and source/input hashes are under
/work/oct29-pc-exchange-move/{hp49gplus,hp50g}/pc-exchange-move.json.
The pinned caller snapshot supplies provenance; code bytes are patched inside
known caller locations. This does not establish automatic caller discovery,
complete opaque-root coverage, public catalog registration or Stock return.
Ruff/format checks pass; reproduction is documented in sdk-design.md.
PR26 f66b3b97 audit: ten successful/eight running/16 queued jobs; all 12
workflows unfinished, no failures reported. This follow-up remains local.

PC-exchange commit dependencies: both four-nibble instructions now enter the
production guarded catalog transaction. All changed/invalid nibble injections
reject with zero RAM/register writes (64/model, 128 total), while all eight
positive and 16 stale-address paths remain verified. Reports:
/work/oct29-pc-exchange-guarded/{hp49gplus,hp50g}/pc-exchange-move.json.
Fresh ARM application/six-launcher build and full tracked-source format/Ruff/
ShellCheck pass. The new binaries differ from the previous Stock-tested batch,
so fresh full Stock integration is running at /work/oct29-pc-exchange using
app/ artifacts; sessions 68139 (HP49g+) and 74211 (HP50g). The initial wrapper
path typo failed before execution and was corrected before these live runs.
PR26 f66b3b97 observation: 35 successful/eight running/232 queued jobs,
12 unfinished workflows, no failures reported. No follow-up push or acceptance.

The complete PC-exchange application was independently rebuilt in a disposable
directory: HPC1, result address, stage1, launcher memory metadata and all six
raw/wrapped launchers reproduce byte for byte (16 artifacts). Tracked-source
hashes remained stable throughout rebuilding; temporary build files were removed.
ELF debug paths are not compared across build directories. Evidence:
`/work/oct29-pc-exchange/reproduction.json` and `reproduction.log`.
This proves artifact reproduction, not completed Stock integration: both live
matrices have passed their first four native cases and continue on the original
sessions. No follow-up push or milestone acceptance is claimed.

Both PC-exchange Stock matrices completed successfully: 28/28 cases, 18 original
library returns and ten deliberately rewritten call returns. The independent
audit validates exact case sets, pre-rewrite entry observations, all 36 saved
Flash images, current input hashes and the independently reproduced artifacts.
Evidence: `/work/oct29-pc-exchange/verified.json`, `reproduction.json` and each
model's `result.json`/input manifest. Sessions 68139 and 74211 are terminal success.
This completes local integration for this batch, not automatic register-root
discovery, complete execution safety, public management or M8.0 acceptance.
Pre-push f66b3b97 audit: four workflows pass/eight unfinished; 85 successful,
ten running, 197 queued jobs and one intentional skip, no failures reported.
The follow-up is submitted without observing its new CI in the push turn.

## 2026-10-29 — Bounded launcher register roots (local, not submitted)

The shared launcher walk now follows PC=A/C, A/C=PC and APCEX/CPCEX along with
the earlier return/call paths. Only consumed initial register values become
low-20-bit roots; captures kill old origins. The launcher conditionally publishes
RPL4 and retains prior descriptors for all-word roots. The old collector API
retains its existing behavior. Discovery remains bounded and incomplete.

The Port1 mutation entry incorrectly rejected RPL4 despite compatible fence
support elsewhere. A regression fails on the preceding source and passes after
accepting RPL3/RPL4: 48 model/version/fence combinations, with nibble-preserving
I/O and unchanged outputs on rejection. Five maintained ASan/UBSan suites pass
(1.85 s); register paths include 240 use/overwrite cases, 24 read faults and four
capture-wrap rejections. Maintained register_roots.py agrees with ROM execution
in 576 cases. pc_exchange_move.py now requires automatic selected-root/mask
discovery; eight positive, 16 stale-address and 128 guard rejection cases pass.
Evidence: /work/oct29-stage-register/current and /movement, plus unit CTest logs.

Full format/Ruff/ShellCheck and ARM static analysis pass. Fixed-address analysis
is excluded only for the stock hardware mapping backend. Initial launcher link
exposed an unavailable __aeabi_memclr4 from partial array initialization; explicit
initialization of the two fixed masks fixes it. The application and all six
raw/wrapped launchers now build. Fresh Stock integration uses
/work/oct29-stage-register/app: sessions 38127 (HP49g+) and 51605 (HP50g).
These are running, not accepted; the preceding PC-exchange 28-case audit does
not validate this changed launcher. No new-head CI is polled in this push turn.

Linked-ARM collector validation: register_roots.py now optionally executes the
actual hpclang_stage_execution_roots symbol from the built stage1 ELF. A bounded
read callback supplies controlled instruction bytes; the test checks returned
cell identities/masks, untouched output slots, stack balance and unchanged
caller inputs. All 576 two-model cases agree with the host collector and ROM
execution. Reports include ELF and adapter hashes under
/work/oct29-stage-register/arm/{hp49gplus,hp50g}/register-roots.json.
This isolates the linked collector; full stage1/MMU publication and Stock return
are not inferred from it. The pending CI change retains the code-relocation ELF
and runs the ARM comparison in the existing isolated environment. Ruff/format
and workflow YAML checks pass. PR26 1dc590b1 currently has ten queued workflows
and 16 queued jobs, no completed results. Live full Stock runs continue unchanged.

The register-root application and six launchers independently reproduce all 16
compared artifacts byte for byte, including the HPC1 payload, result address,
stage1, memory metadata and raw/wrapped launchers. Temporary rebuilding storage
was removed. Evidence: /work/oct29-stage-register/reproduction.json and its log;
ELF debug-path differences are excluded, as for the preceding batch.
Host ASan/UBSan and linked-ARM tests now cover all ten roots (A/C plus eight
machine-stack cells) for every cursor, preserving masks/order/input and the output
boundary. The host suite passes in 0.02 s; the maintained ROM/ARM gate still
passes 288 cases/model and records eight additional mixed-capacity paths/model
at /work/oct29-stage-register/arm-capacity. Ruff/format checks pass.
PR21 969ade88 observation: four workflows pass/three unfinished, 211 successful,
16 running and 91 queued jobs, no failures reported. Both full Stock matrices
remain live on their original sessions, each past seven cases; no new push or
acceptance. The register-root audit is prepared for their eventual completion.

## 2026-10-29 — Clear simulated return-stack cells after consumption

The first register-root build completed all 28 Stock cases, with 18 original
returns, 36 unchanged Flash snapshots and reproduced artifacts independently
audited at /work/oct29-stage-register/verified.json. Sessions 38127/51605 are
terminal success. That bounded suite missed an exhausted-stack classification
defect, so it does not establish the corrected build's acceptance.

A nine-pop path reproduces the defect on both models/all eight cursors: ROM
clears the consumed cell and dispatches zero; the collector reused its old
conditional branch with changed carry and falsely reported A as a ninth root.
Evidence: /work/oct29-stage-register/underflow-before.json (16 cases). A host
regression fails against the preceding source and passes when private pops clear
their slot. Suspended input is never changed. Existing stack/register sanitizer
suites pass (0.32 s). Maintained return_underflow.py verifies all 16 paths against
ROM and the corrected linked ARM collector, without the false A root.

The corrected build also passes 576 host/ROM/linked-ARM register cases, full
mixed-root capacity, eight positive/16 stale-address catalog cases and 128 guard
rejections. Full format/Ruff/ShellCheck, workflow YAML and ARM analysis pass;
the hardware backend retains its documented fixed-address checker exclusion.
Application/six-launcher builds pass; independent rebuilding reproduces all 16
artifacts and removes temporary storage. Evidence: /work/oct29-stage-underflow
(model reports, movement reports and reproduction.json). New full Stock runs
use its app/ artifacts: sessions 33856 (HP49g+) and 94548 (HP50g), still running.
PR26 1dc590b1 observation: ten unfinished workflows; seven successful, five
running and 44 queued jobs, no failures. This fix remains local, not submitted.

## 2026-10-29 — Port1 public-edit dependency review

Source review confirms internal rpl-port-mutation.c replacement/removal exists,
but port-write.c still rejects public Port1 edits. The required port1_guard
must prove no live banked reference targets the changed suffix; the unit fixture
only supplies a synthetic verdict. Production banked-reference qualification
remains an implementation dependency, not an accepted gate. Once commit begins,
backend failures are INCOMPLETE and retain ownership; there is no rollback.
Current Stock sessions 33856/94548 remain live; no restart or acceptance claim.
PR21 969ade88 has four successful workflows and three unfinished, with 254
successful, 13 running and 51 queued jobs; no failures at this observation.

## 2026-10-29 — Native bank switch mappings and geometry

Maintained bank_switch_maps.py compares bank_lookup/rom_bank_layout with actual
ROM interpreter execution for all 17 switches on each HP49g+/HP50g fixture.
All 34 cases pass. Populated banks match every read-map cell, ERAM selects
physical 0x08020000, and mappings outside the window plus Flash stay unchanged.
Unused indices 14/15 still resolve to switch routines but install one repeated
dummy page; geometry correctly returns absent and preserves output. The first
bank's 96 KiB bound remains required despite its 128 KiB mapped window.
Reports: /work/oct29-bank-switch-maps/{hp49gplus,hp50g}/bank-switch-maps.json,
with source and input hashes. Ruff/format, workflow YAML and diff checks pass.
The test is wired into the existing code-relocation CI/evidence path locally;
it is not submitted or CI-accepted. This proves mapping behavior on these
fixtures, not firmware discovery, complete banked roots or public Port1 edits.
Full Stock sessions 33856/94548 remain live, each through seven successful cases.

## 2026-10-29 — PR26 HP39g+ pre-entry transfer failure

Exact-head 1dc590b1 audit finds job 123048995027 in run 40751033469 failed:
Stock object-mutation/hp39gplus. Directory transfer completed; payload stalled
at send-window 46 with repeated NAK/resends, followed by device Timeout and the
90-second no-progress watchdog. Stock JSON has object_store_phase=0, no pass or
return. This is pre-entry transfer failure, not evidence of object-mutation
execution failure. Source cause remains unproven. All 949 audited data/ACK/NAK
frames have valid lengths, sequence fields and CRCs at the socat boundary. The
device's final Timeout frame has a high-bit sequence byte but valid CRC.
Logs, RAM and application artifacts are retained under
research/oct29-pr26-object-mutation-failure; packet audit is
research/oct29-pr26-packet-audit.json. Exact application/assets/emulator from the
failed run are being replayed in /work/oct29-pr26-object-ci (session 14864).
Shell and sequence CRLF setup failures occurred before a scheduled test and
were corrected separately; their logs remain, not counted as reproductions.
Application/assets/emulator hashes are checked. Other observation counts:
62 successful, 15 running and 197 queued jobs; two workflows successful and
eight unfinished. No new push or CI acceptance is claimed.

Delivery checks after d84f3062 pass full tracked-file formatting, Ruff and
ShellCheck (session 24666 terminal), plus strict Zensical build. Temporary
normalized sources and generated site are removed; logs retained at
/work/oct28-pr25-format-fix and /work/oct29-current-docs-check.log.
Stock sessions 33856/94548 have each completed eleven cases and remain live;
exact CI-artifact HP39g+ reproduction session 14864 also remains live.

## 2026-10-29 — Corrected register-root integration and prior-CI replay

Sessions 33856/94548 are terminal success. Independent
oct29-stage-underflow-stock-audit.py verifies all 28 cases, 18 original library
returns, 36 unchanged Flash states, stable source/artifact hashes and agreement
with the independently reproduced 16 artifacts. Report:
/work/oct29-stage-underflow/verified.json. These full Stock paths exercise RPL3;
explicit masked RPL4 remains covered by controlled fixtures, not arbitrary callers.

Session 14864 is terminal success: exact failed-CI HP39g+ payload, transfer assets
and emulator complete all lifecycle runs and settled return. Independent audit
verifies input hashes and unchanged 2 MiB Flash at
/work/oct29-pr26-object-ci/verified.json. The historical pre-entry transfer
failure is not reproduced; its cause remains unproven, not fixed by this pass.
Pre-push 1dc590b1 audit: 79 successful, 13 running, 182 queued and one failed job;
two successful workflows/eight unfinished. PR21: 277 successful, three running,
39 queued jobs; five workflows pass/two unfinished. No branch acceptance.

Register-root follow-up submitted as bc6596e6ecc0a185b24c29b8eb644314c5693505; new-head CI not polled in the push turn. Prior-head transfer failure remains unresolved; no merge or milestone acceptance.

## 2026-10-29 — Submitted CI observation and finished-build cleanup

First post-push bc6596e6 audit finds 12 unfinished workflows (five queued,
two pending, five running); jobs: two successful, ten running, ten queued,
no failures observed. Prior-head Kermit failure remains unexplained. Corrected
the PR21 summary to two unfinished workflows, matching its five successful
workflows and recorded 277 successful/three running/39 queued jobs.

After confirming no process uses either finished register/underflow build,
removed only /work/oct29-stage-register/app/cmake and
/work/oct29-stage-underflow/app/cmake. Freed 5,159,204 logical bytes; all 2,051
remaining files retain their hashes, including tested artifacts, saved states,
reproduction reports and audits. Report: /work/oct29-cmake-cleanup.json.
No source or hardware data changed; CMake directories can be regenerated.

## 2026-10-29 — Reconcile already-accepted tone compatibility gates

M8.4 status audit finds hpgcc-compat.md still described async/KOS tone gates as
local/unsubmitted despite accepted PR25 head 752b8999. Both Runtime runs
40709124150/40709112604 contain all 27 required jobs each: normal/exit/_Exit
across three Direct families and six Stock models. All 54 pass. Reviewed
source proves async/KOS checks precede PASS and exit cleanup is observed before
launcher restoration. All 36 selected runtime/header/test blobs match accepted
main and current M8.0 branch. Six original HP39-family Direct/HP40gs Stock logs
also confirm actual target execution. Audit report:
research/oct29-sound-acceptance-audit.json; retained logs:
research/oct29-sound-accepted-logs. This records existing acceptance, not new
runtime behavior. It covers all six models including 39/40 tone/beep playback,
not PCM/WAV decoding or physical audibility. M8.4 as a whole stays open and
M8.0 remains the mainline. Historical flaky/failed jobs are not declared fixed.
PR26 bc6596e6 observation: 12 unfinished workflows; 26 successful, eleven
running and 169 queued jobs, no failures. No push/merge this turn.

## Guarded switch-table lookup — 2026-10-29, local only

`hpclang_rpl_bank_lookup_guarded` reports valid read dependencies, including
nonmatching entries, without publishing a binding after any error. Host tests
inject callback failure, read failure and invalid nibble at each of 85 reads;
unknown/ambiguous switches, missing callback and positive callback error reject
without changing the output. ASan/UBSan `rpl_port` and `rpl_reference` pass.
ARMv4T Thumb compilation and Clang static analysis pass for `rpl-port.c`.

The maintained `bank_switch_maps.py` joins this lookup to the actual C reference
guard builder and validator. Both original-ROM fixtures pass 17 switches each:
85 observed nibbles form 17 guards; unchanged tables validate, all 2,890 single
nibble changes reject, and all 34 capacity-shortage cases invalidate the builder
without publishing a binding. Original ROM read mappings, populated geometry,
unused-bank behavior and unchanged Flash checks still pass. Reports and source
hashes: `/work/oct29-guarded-bank-maps/{hp49gplus,hp50g}/bank-switch-maps.json`.
This does not prove switch-code identity, complete live-reference coverage or
authorize Port1 mutation. The implementation is local, not CI accepted.

PR #26 exact head `bc6596e6` observed four successful workflows and eight
unfinished, with 117 successful / 18 running / 253 queued jobs and no failures.
The prior-head pre-entry Kermit failure remains unexplained. No new push.

## Guarded ACPTR dependency composition — 2026-10-29

The guarded resolver records all 15 source nibbles and 85 ROM switch-table
nibbles through separate callback/context pairs. Output is published only after
both streams succeed. Unit coverage includes 51 bank/offset combinations,
200 positive/negative callback errors and 200 failed/invalid nibble reads across
all 100 positions. ASan/UBSan port/reference units and ARMv4T Thumb compilation
and static analysis pass. No target contents or switch code are authenticated.

Both-model maintained bank-map tests retain all prior ROM mapping checks and
combine constructed ACPTRs with the real ROM tables. Source and ROM deliberately
share numeric addresses under distinct mappings. Each of 34 resolutions builds
20 guards covering 100 nibbles; all 3,400 individual changes reject validation.
Reports with source hashes: `/work/oct29-guarded-acptr/{hp49gplus,hp50g}/bank-switch-maps.json`.
This proves dependency composition for controlled objects, not discovery of
all live Stock pointers or production Port1 mutation safety.

Pre-delivery PR #26 head `bc6596e6`: four workflows pass, eight unfinished;
128 jobs successful, 19 running, 241 queued, no failures observed. The earlier
pre-entry transfer failure remains unexplained. No CI acceptance is claimed.

## Guarded ordinary FlashPtr tables — 2026-10-29, local only

Configuration matching now exposes all 85 consumed nibbles (selected logical
configuration plus all 16 physical configurations). Ordinary header lookup
exposes 14 nibbles (identity, count and selected target). Callback failures,
including positive errors, preserve output. Units inject negative/positive
callback errors, unavailable reads and invalid nibbles at all 99 positions:
396 rejection cases pass with unchanged output and exact dependency coverage.

The C guard-builder integration combines both streams into 20 guards under
separate mapping identities. All 99 changed dependencies reject validation;
221 unobserved cells do not affect it. Capacity 19 rejects the lookup and
invalidates the builder without publishing a target. ASan/UBSan port/reference
units and ARMv4T compilation/static analysis pass. The initial analyzer warning
about temporary outputs was addressed using invalid sentinels plus explicit
success-range checks. No complete Stock pointer graph or mutation safety is
claimed; source FlashPtr, special tables and geometry remain separate obligations.

PR #26 head `abf9135c` observed ten unfinished workflows: six queued, two pending,
two running; five running and seven queued jobs, none completed and no failures.
This is not acceptance. No push was made in this turn.

## Source and special-table FlashPtr guards — 2026-10-29, local only

Guarded decoding records the 12 source nibbles without conflating decoding with
selector resolution; selector 0xfff and index 0xffff remain representable.
Guarded special-table lookup records the count and selected target after the
caller separately proves table location/format. Both preserve output on failure.
The two new paths add 88 per-position callback/read/invalid-nibble rejections,
plus absent-index, unsupported-prologue and missing-callback controls. Together
with ordinary/configuration paths, 484 per-position fault cases pass.

The maintained C integration test now composes source, configuration and either
ordinary or special target lookup under three mapping identities. It validates
111/107 observed nibbles using 23/22 guards, rejects all 218 changed dependencies,
accepts changes to 742 unobserved cells, and rejects both insufficient-capacity
cases. ASan/UBSan port/reference units, ARMv4T compilation/static analysis, full
tracked-file formatting/Ruff/ShellCheck pass. This is controlled parser/guard
composition, not proven production mappings or complete live-reference coverage.

PR #26 `abf9135c`: ten unfinished workflows, 16 successful / 14 running /
15 queued jobs at observation, no failures. No new #26 push this turn.

PR #21 `969ade88` completed all seven workflows: 319 successful jobs and one
conditional PR evidence-publisher skip. GitHub reported a clean mergeable head;
after marking the accepted draft ready, it merged into its parent #20 as
`1ce018599b622d6762cf02e4f5aa9c62873b188f`. Parent #20 now has that head and still
targets main. New parent CI was not polled in the merge turn. This accepts the
child delivery only; parent acceptance and M8.2/M8.3 completion remain open.

## FlashPtr guards against saved-state ROM tables — 2026-10-29

The maintained bank-switch CI test now invokes `flashptr_guards.py`. Each model
resolves seven logical configurations to physical banks; these bank mappings
are checked independently by original-ROM switch execution in the same run.
The helper visits all six ordinary tables and selector 15's special table,
within their geometry bounds. Each model has 3,976 entries, including one zero
target that must return absent without changing the output. Constructed source
FlashPtrs are decoded and their selector/index passed through the actual C
configuration and target resolvers. Every lookup's exact dependency set and
unchanged validation are checked. First/middle/last-entry mutations reject
2,319 dependencies per model, 4,638 in total. All prior bank/ACPTR checks remain.

Reports, input/source hashes and physical mappings are retained under
`/work/oct29-flashptr-rom-guards/{hp49gplus,hp50g}/bank-switch-maps.json`.
Callback exceptions are captured and fail the test, not silently accepted as
negative controls. Sources include the new helper. This proves fixture-specific
table integration; it does not authenticate arbitrary ROMs or discover every
live FlashPtr, and it does not authorize production Port1 mutation.

Pre-delivery #26 `abf9135c`: one successful/nine unfinished workflows;
40 successful, 18 running, 296 queued jobs, no failures observed. Parent #20
`1ce01859` has four workflows/six jobs queued. Neither branch is accepted.

## Bounded ROM-bank reader — 2026-10-29, local only

The Stock-memory adapter now captures separately proven ROM geometry into a
caller-owned native-coordinate reader. It validates both Flash extent and all
touched identity sections, including a bank crossing the 1 MiB boundary. Reads
are bounded by the declared bank size, not by the 128 KiB Saturn window. The
Stock wrapper selects current launcher identity mappings on HP49g+/HP50g; it
does not switch banks or write Flash. Failed captures preserve both outputs.

ASan/UBSan Stock-memory tests cover every nibble of 96 KiB/128 KiB, cross-section
and end-of-Flash examples, invalid dimensions/permissions/identity, boundary
reads, unchanged outputs and unchanged source bytes. Both-model bank-map and
FlashPtr integration now use this C capture reader for all 7,952 ROM table entries,
with 4,638 stale dependencies rejected and every read compared with independent
ROM indexing. The host explicitly supplies section descriptors; it does not
validate the live machine's L1 table. Reports retain source/input hashes under
`/work/oct29-rom-bank-reader/{hp49gplus,hp50g}/bank-switch-maps.json`.

ARMv4T compilation/static analysis pass; the hardware adapter's fixed-address
checker is excluded, as in its preceding analysis. Firmware identity, live mapping
capture, complete references and production Port1 mutation remain open.
PR #26 `d7db49e8` has ten unfinished workflows, four running/five queued jobs,
none completed and no failures at observation. No push this turn.

## Stock ROM-bank witness — 2026-10-29, validation running

The code-relocation application now gates every native call with `rom-banks.c`:
reviewed fixture geometry, all 14 populated banks and two unused entries, actual
launcher L1 identity sections, 3,520 page-edge nibble comparisons, lower/upper
read rejection and unchanged 64-entry Saturn bank-window mapping. The 96 KiB
first bank keeps its declared bound. No ROM writes or Saturn bank switch occur.

Fresh application/six-launcher build passes (64,184-byte payload). ARM analysis
of witness/Stock adapter passes with fixed hardware-address checker excluded.
Independent temporary rebuild reproduces all 16 delivery artifacts exactly;
the temporary build was removed. Full formatting/Ruff/ShellCheck pass.

Both models have passed the first original `native` call/return. Independent
audit checks source/artifact hashes, pre-rewrite entry observations, the original
post-call marker and unchanged full Flash images. Evidence:
`/work/oct29-rom-bank-stock/native-entry-verified.json`, `reproduction.json`,
and per-model input manifests. The complete 14 cases per model remain running;
these two cases are not acceptance of the full 28-case matrix. The emulator
runner sessions were confirmed live (HP49g+ 41099, HP50g 55869). Do not restart
from missing final result files alone. No new push or milestone acceptance.

PR #26 `d7db49e8`: one successful/nine unfinished workflows, 22 successful,
five running and 110 queued jobs at observation, no failures.

## Bank-switch calling-context probe — 2026-10-29

While both Stock matrices remain live, each model has passed native,
native-new-message, native-missing-message, native-remove, native-detach and
native-reattach: 12 cases observed passing, not full 28-case acceptance. Tested
runtime/application sources and artifacts remain unchanged.

Separate original-ROM traces identify the Flash entries' common path at Saturn
0x22fec, whose ARM interpreter compares P before selecting its branch. Controlled
17-entry x 16-P x 2-carry probes run on both saved contexts (1,088 combinations).
All 68 P=0 combinations return with the previously verified mappings. Every
P=1 combination returns with the same physical bank-2 mapping (first page 0x80000,
last page 0x9f800), regardless of selected entry, and leaves P=0. Other altered
contexts include 120 CPU exceptions, four unmapped reads and 100 instruction-budget
exhaustions. The two incoming carry values did not change the observed outcomes.
These are deliberate context variations, not failures of valid Stock execution
or proof of all handler semantics. They rule out authorizing a target mapping
from a switch-table address alone; the supported calling contract is required.

Evidence: `/work/oct29-bank-switch-trace.json` and
`/work/oct29-bank-switch-p-matrix.json`, with both ROM hashes and mapping hashes.
This corrects the scope of earlier mapping evidence to P=0. It does not add a
requirement to support arbitrary firmware: production qualification concerns
supported firmware and calling contexts. No runtime source change or push.

CI: #26 `d7db49e8` has 54 successful/eleven running/210 queued jobs, one successful
and nine unfinished workflows. #20 `1ce01859` has 63 successful/nine running/
96 queued jobs, one successful and three unfinished workflows. No failures
observed at these snapshots; no branch acceptance.

The maintained `bank_switch_maps.py` now rejects saved contexts with nonzero P
and records incoming P in its report. Both models pass all 17 reviewed switches
and their existing FlashPtr dependency checks; P=1 and P=15 reject without a
success report on both models. Evidence: `/work/oct29-bank-context-gate/`, including
`context-gate-verified.json`; original fixtures remain unchanged. This is a test
precondition, not a production firmware qualification mechanism. The separate
full Stock matrix has reached 22/28 passing cases and remains live; no push.

## Live ROM-bank reader Stock acceptance — local, 2026-10-29

Both original processes finish all 14 cases each. Independent final audit reads
all 28 saved post-call markers, distinguishes 18 original returns from ten
rewritten-return fixtures, and verifies all 36 Flash snapshots unchanged. Current
runtime/witness/build inputs match the test manifests and independent rebuild;
all 16 packaged artifacts still match byte-for-byte. Report:
`/work/oct29-rom-bank-stock/verified.json`. ARM analysis, source quality and strict
docs passed separately. This verifies fixture-specific live mappings and bounded
reads, not complete banked-reference coverage, firmware qualification or M8.0.

Submitted as `f9f50972` in #26 with the bounded reader commit `4b6f328e`.
Prior-head `d7db49e8` CI audit found five successful/five unfinished workflows
and 131 successful/17 running/223 queued jobs, no failures observed.
New-head CI was not polled in the push turn; no merge or milestone acceptance.

## Bank overlay calling-context regression — local, 2026-10-29

510 controlled initial/selected bank pairs all return, but invalidate a generic
"P=1 restores the previous mapping" assumption. The maintained bank-map suite now
checks 16 ERAM-entry/Flash-selection/ERAM-exit/Flash-exit sequences per model,
128 original-ROM calls total. ERAM hides Flash selection until ERAM exit; Flash
exit selects bank 2. Unused banks 14/15 can expose physical 0..0x1ffff after ERAM
exit, despite remaining invalid geometry. All 64 pages are compared at every
step, other Read[] windows and Flash remain unchanged. Reports and source hashes:
`/work/oct29-bank-overlay-maintained/{hp49gplus,hp50g}/bank-switch-maps.json`.
Existing 34 isolated-switch and FlashPtr dependency tests also pass. This is
fixture-specific handler evidence, not public Port1 edit authorization. The
public replace/remove path still awaits complete banked-reference qualification.
CI remains incomplete for #26 `f9f50972` and #20 `1ce01859`; no merge or new push.

Original-ROM access tracing now identifies the selected bank (+0xbd0), ERAM
flag (+0xb9c bit 8) and per-page read ownership (+0x848..+0x887). Maintained
overlay sequences check all three alongside all mapping cells. 128 independent
owner-byte controls (64/model) retain precisely the marked page under its old
mapping with ERAM disabled; all other pages select bank 0 and Flash is unchanged.
These deliberately changed states are dependency controls, not valid Stock-call
failures. Reports: `/work/oct29-bank-overlay-state.json`,
`/work/oct29-bank-owner-controls.json`, and maintained complete suite reports in
`/work/oct29-bank-overlay-state-checks/`. Firmware/handler identity and complete
banked-reference integration remain open; no runtime mutation is enabled.

## Owner-aware bank-window model — local, 2026-10-29

The internal C helper `hpclang_rpl_stock_bank_window_select` predicts only the
reviewed Flash-selection update, retaining nonzero-owner pages. It rejects
invalid geometry/retained pages before publishing output; geometry provenance,
handler/calling-context qualification and the separate payload extent remain
required. ASan/UBSan tests cover each retained page, late failures, null inputs,
in-place output, fully hidden invalid banks and Flash-end bounds. ARMv4T compile
and analysis pass. Both maintained ROM suites pass with C predictions compared
at Flash-selection/exit stages; another 128 independent owner-byte controls agree
with the original ROM page-for-page. Reports and source hashes are under
`/work/oct29-bank-window-model/`, including `owner-controls.json`.
No public Port1 edit path is enabled; complete reference integration is open.
The prior 28 Stock call tests remain evidence for submitted `f9f50972`, not a
claim that this new internal helper has been exercised by a public Stock caller.

## Port1 physical mapping guard composition — local, 2026-10-29

Twelve controlled cases compose the C bank-window predictor, physical overlap
resolver and actual internal Port1 replacement/removal guard. ERAM-covered,
differently addressed and mixed-page aliases reject as BUSY without writes;
invalid late pages and out-of-bounds references reject without writes. Disjoint
Flash targets allow each operation. These tests provide one explicit reference;
they do not implement production root discovery or enable the public API.
The complete rpl_mutation ASan/UBSan suite passes (40.40 s), as do full tracked
clang-format/Ruff/ShellCheck checks. Prior stock-memory sanitizer, ARM analysis
and original-ROM mapping comparisons retain their separate scope.

Mapping/guard batch submitted as `dc6fbd39` in #26. Prior-head CI inspected; new-head CI not polled in the push turn. No merge or milestone acceptance.

## Mapped reference graph scheduler — local, 2026-10-29

`hpclang_rpl_reference_visit_graph` composes immediate structural parsing with
bounded cross-mapping scheduling. Exact mapping/address/bound/prologue tuples
deduplicate queued and visited nodes. Inline/compact descendants stay in their
mapping; other edges require an explicit resolver, with missing policies rejected
instead of silently dropping code or banked obligations. Valid parser reads carry
their mapping to the dependency callback. Success counts publish only after the
scan completes; errors invalidate all partial output. It closes only supplied
roots under the supplied policy, not production root coverage or mutation safety.
ASan/UBSan reference tests pass for cross-mapping cycles, duplicate roots,
different bounds, compact ACPTR payload/switch edges, opaque rejection, exhausted
capacity/budget, failed/invalid reads, callback failures and malformed resolver
outputs. ARMv4T Thumb compilation/static analysis and clang-format checks pass.
Actual Stock root classification and qualified resolution remain integration work.

## Saved HOME graph integration — local, 2026-10-29

`research/oct29-home-graph.py` compiles the current reference/parser sources and
reads the existing HP49g+/HP50g Stock saved states without mutation. Both HOME
structural scans succeed and enumerate 38 inline children, 20 attachments,
81 direct references, four opaque objects and one Flash pointer. These are
structural edges, not a closed reachability graph. The strict graph scheduler
rejects the first attachment (library ID 2, target 259640, field 982345) through
the unresolved-policy callback, preserves the unpublished visited-count sentinel,
and records parser dependencies. No unresolved edge is accepted as a terminal.
The two source SRAM/Flash files are byte-identical afterward. Source/input hashes,
all unresolved structural edges and strict rejection results are retained in
`/work/oct29-home-graph/report.json`. This is saved-state integration evidence,
not fresh Stock execution, complete root coverage or mutation authorization.
Next integration work is qualified attachment/catalog target resolution, followed
by the remaining direct, opaque and Flash-pointer obligations.

## Saved HOME attachment targets — local, 2026-10-29

`research/oct29-home-attachments.py` resolves the 20 attachment targets in each
previously captured HP49g+/HP50g HOME as exact 15-nibble DOACPTR objects. The
graph schedules these objects in the captured mapping; no payload bank is
inferred from a catalog binding. All IDs have unique catalog matches. The three
attachment fields belonging to direct-mapped catalog bindings agree with the
identity-checked hash/message header targets. Banked header checks remain open.
The existing ACPTR resolver recognizes 17 wrapper switches per model, but returns
unknown for two `0x22e83` wrappers and one `0x22e99` wrapper. This is a real
resolution gap, not a malformed-object or missing-library result. The strict
graph rejects the first ACPTR edge (field 259645, target 270562, switch 142979)
and leaves visited_count unpublished. Further execution edges remain obligations.
SRAM/Flash files remain byte-identical. Details are retained in
`/work/oct29-home-graph/attachments.json`; the companion report records source
and input hashes. Reader observations are diagnostic evidence, not a complete
transaction guard or proof of supported-firmware identity. Next: establish the
two additional switch semantics before extending production bank resolution.

## Additional HOME bank-switch execution — local, 2026-10-29

Maintained `bank_overlay.verify_attachment_switches`, invoked by
`bank_switch_maps.py`, compares original-ROM entries 0x22e83/0x22e99 against
the standard bank-2/bank-4 switch entries. Both captured supported ROMs pass
six paired scenarios each: initial saved mapping, selected bank 0 and active
ERAM, followed by entry P=0 and exit P=1. All 256 Read[] pages, 256 owner bytes,
mapping flags and both bank selectors match the canonical entry at each stage.
Normal entry selects bank 2/4; exit selects bank 2. ERAM remains visible while
enabled. All calls return with P=0 and unchanged Flash. The normal 17-switch,
16-overlay, guarded lookup and geometry checks also pass for each model.
Reports/source hashes: `/work/oct29-home-switch-regression/{model}/bank-switch-maps.json`.
The exploratory `/work/oct29-home-switches.json` retains baseline comparisons.
Ruff and strict documentation checks pass locally. These tests establish the
observed mappings in captured calling contexts, not a generic address-based
alias rule, complete handler semantics or production firmware authentication.
The runtime resolver still rejects the additional entries pending qualified
identity integration; safe reference movement and M8.0 remain incomplete.

## Guarded bank-alias lookup primitive — local, 2026-10-29

`hpclang_rpl_bank_alias_lookup_guarded` validates caller-supplied independent
identity ranges covering alias and canonical entry addresses, records every
matching nibble dependency, then resolves the canonical entry through the full
validated table. No ROM address or arithmetic alias rule is built in. Expected
ranges must cover the caller-reviewed equivalence proof, including shared code
and metadata; the primitive cannot establish semantic completeness itself.
ASan/UBSan `rpl_port` passes: every identity-nibble mutation and read failure,
all 105 identity/table dependency interruptions, positive callback rejection,
missing canonical coverage, duplicate/absent canonical entry, invalid expected
or observed nibbles, range overflow and missing callbacks preserve output.
ARMv4T Thumb compilation/static analysis and clang-format pass. This internal
primitive is not yet a production firmware profile or a complete ACPTR graph
resolver. Existing execution obligations, owner-aware mapping, ROM geometry and
transaction guards remain required. No Port1 edit capability is enabled by it.

## Alias selector dependencies — local, 2026-10-29

Original-ROM traces show both extra entries and their standard counterparts join
Saturn 0x22fec after loading different D0 addresses. At that boundary the captured
26 register-state words agree except D0: aliases select RAM 0x86063/0x8606d,
canonical entries select 0x860d6/0x860e0. The current selector contents agree,
explaining the earlier map equivalence; ROM code identity alone is insufficient.
`bank_overlay.verify_attachment_switches` now changes the alias selector's first
nibble in isolated emulator RAM. Both models pass six added counterexamples:
normal/bank-0 initial maps follow the changed bank 2/4, ERAM remains visible when
enabled, and P=1 exits still select bank 2. Canonical and unchanged-alias runs
remain independent. All calls return, Flash is unchanged, and the existing bank
and overlay gates pass. Reports: `/work/oct29-alias-selector/{model}/bank-switch-maps.json`;
execution paths/disassembly: `/work/oct29-bank-alias-trace.json`.
The alias API contract now explicitly requires mutable selector dependencies.
Production profiles must validate these data, shared handler semantics and
calling context; address or code-only matching must not authorize relocation.
Ruff, clang-format and diff checks pass. No production alias is enabled yet.

## Alias selector guard composition — local, 2026-10-29

Maintained `alias_guards.py`, invoked and source-hashed by `bank_switch_maps.py`,
uses the existing guarded FlashPtr selector matcher for the alias D0 fields
established by original-ROM tracing. Both saved models resolve selectors 1/3 to
banks 2/4 through unique configuration matches, retaining 85 observed nibbles
in 17 mapping-qualified guards per case. All 340 individual stale-nibble changes
are rejected. A legitimate alternate-bank configuration rejects the old guard
set, resolves to the alternate bank on recapture, and passes its new guards;
restoring the original configuration rejects the new guards. This composes data
resolution with transaction preflight primitives; it does not itself execute a
transaction or authenticate the switch code. Owner mappings and execution/payload
closure remain separate requirements. Both full maintained bank-switch scripts
pass, including original-ROM overlay/selector counterexamples. Reports are in
`/work/oct29-alias-guards/{model}/bank-switch-maps.json`.

## Saved HOME ACPTR payload composition — local, 2026-10-29

`research/oct29-home-attachments.py` now composes guarded selector matching,
validated native ROM geometry and the C owner-aware window predictor for the
first actual HOME ACPTR on both saved models. It requires the captured baseline
with ERAM disabled and all window owners zero; the calculated mapping retains
all other pages. The target at 270562 resolves to bank 2 (physical base 524288),
with exact object span 7291 nibbles. Parser reads retain mapping-qualified
observations. After scheduling that payload, the graph rejects the separately
emitted EXECUTION edge at field 259650, target 142979. No successful visited
count or mutation authorization is published. All 20 attachment objects were
scheduled first, and original SRAM/Flash files remain byte-identical.
This is controlled saved-profile integration, not a production identity profile:
geometry/owner capture and shared handler qualification still need production
freshness guards. Details/source and library hashes are retained in
`/work/oct29-home-graph/attachments.json` and its companion input/source report.
The local delivery batch also passed full tracked-file clang-format, Ruff,
ShellCheck, sanitizer reference/port tests, ARM compilation/static analysis,
both maintained original-ROM bank regressions and strict documentation checks.
Pre-push audit of dc6fbd39: four successful/six unfinished workflows; 153 successful,
20 running and 198 queued jobs, no new failures. PR20 remains three successful
workflows and one queued publisher (168 successful jobs, one queued).

## Address-register immediate decoding — local, 2026-10-29

`hpclang_rpl_code_literal_inspect` now decodes D0/D1 immediate loads of 2/4/5
nibbles into the existing literal descriptor. Loads replace low address nibbles
independently of P; shorter loads preserve high address bits. This identifies
encoded operands, not pointer provenance or complete machine-code references.
Sanitizer `rpl_code` tests pass all six forms across P=0..15, truncation, unreadable
and invalid input cases with unchanged outputs on failure. Original ARM Saturn
interpreter execution on both captured ROMs passes 192 controlled single-step
cases, comparing all general/address registers and P, with exact next PC.
Evidence: `/work/oct29-address-literals/literal-native.json` (source/driver hashes).
Maintained attachment-switch regression now calls the C decoder to obtain alias
and canonical RAM selector addresses instead of using hardcoded mutation targets;
all normal, alternate-selector and ERAM scenarios pass on both models. Reports:
`/work/oct29-address-literals/{model}/bank-switch-maps.json`. ARMv4T Thumb compile,
static analysis, clang-format and Ruff pass. Shared handler control flow and
production identity/transaction integration remain incomplete.

## Resource observer main integration — local, 2026-10-29

PR20 head 1ce01859 passes all four workflows and 169 jobs, including publication.
GitHub reports conflicts with accepted main 3c484673 in roadmap and PWM IRQ test.
The local merge retains main's accepted IRQ/watchdog implementations unchanged
(both files byte-identical to main), which already include elapsed-time waits,
clock-error handling and failure preservation. Observer capture, independent
capacity verifier, UI lifecycle checks and workflow evidence remain present.
The roadmap keeps M0-M7 summaries and current compact status; branch-specific
historical evidence remains in prior commits, sdk-design and the history archive.
Six snapshot tests, seven verifier tests and five UI memory tests pass (18 total),
as do full tracked-file format/Ruff/ShellCheck and strict docs. Logs are retained
in `/work/oct29-resource-integration-quality` and `/work/oct29-resource-docs-check.log`.
The merged version requires fresh CI; neither parent CI nor this integration
completes M8.2/M8.3 or proves unsampled peak capacity.


## 2026-10-30 — Port C++ integration and second PR26 failure

The local PR14 merge preserves the native-allocation parent PR13 and accepted
main resource snapshots. Combining `--artifact` with `--native-release` had
skipped the latter through an `elif`; independent dispatch and a combined-CLI
regression retain both gates. Eight UI verifier tests and Ruff pass. GCC
ASan/UBSan tests `port` (including the real C++ owner fixture), `native_allocation`
and `pool_checkpoint` pass. The first Clang configuration failed because the
container lacks its host ASan runtime; that environment failure is retained in
`/work/oct30-port-cpp-integration/clang-environment-failure.log`. GCC reused the
build directory with a fresh configuration. ARMv4T Object Basics links and strict
docs pass. Logs: `/work/oct30-port-cpp-integration/{unit,arm}.log` and
`/work/oct30-port-cpp-docs.log`. No merged emulator or full SDK result is claimed.

PR26 exact head `6a582958` audit now has two failed jobs. Job 123960552830 passed
Stock execution and original-interpreter verification, then failed in the
`native-missing-message/message-run` transfer before USB server readiness.
The saved emulator log reports `key=6 down=1 ready=1 sampled=0 pressed=1` and
`phase=input-not-sampled`. This is distinct from the HP39g+ packet-57 failure;
its root cause is not established. Downloaded evidence is retained at
`research/oct30-pr26-relocation-failure`, with the job log beside it. Neither
failure is waived. The original 88 native reference/control cases and preceding
native/new-message checks passed, but do not accept the remaining cases.


## 2026-10-30 — Port C++ full SDK gate and additional PR26 failures

Port C++ local integration `3ab04c07` passes the full maintained SDK gate:
installed/relocated external C/C++ (including the owner example), public ARMv4T
assembly checks, six model-specific Notebook builds, three HP39 Aplet variants,
incremental missing-output regeneration and rejected model configurations.
Two builds produce 517 byte-identical outputs. Log:
`/work/oct30-port-cpp-sdk-full.log`; runner:
`research/oct30-port-cpp-sdk-full.py`. Prepared reset assets were byte-checked
against the generator and a fresh hp2aplet host tool compiled; temporary SDK/tool
workspaces are removed by the test. This is local SDK validation, not CI or M8.5
acceptance. New Object Basics application/all launchers also build.

Six-model Direct/Stock owner verification is running under
`/work/oct30-port-cpp-integration/runner`, with application/emulator/server hashes
in `runtime-inputs.json`. The first local wrapper incorrectly enabled keyboard
progression for Object Basics, while runtime-suites.json specifies false. All
three HP39 payloads passed but that wrapper run failed; its log is retained as
`runtime-keyboard-config-failure.log`. The corrected wrapper reads the maintained
suite flag and reruns. Do not count the failed wrapper run as an accepted gate.
The runner uses the separately tested PR29 retry-pacing server; this dependency
is explicit in the input hash and is not remote CI acceptance.

PR26 exact-head audit: 341 successful, one skipped, four running, thirty queued
and four failed jobs. HP50g job 123960552981 in run 41024016583 has the same first
missing-message ARM-abort snapshot as HP49g+: PC 0x10, CPSR 0x1d7, fault address
0x53000000. Its artifact is `research/oct30-pr26-hp50-relocation-failure`.

Console job 123962113880 belongs to run 41024024226 (not 41024016583). The latter
run's passing console artifact was initially downloaded, identified by its
returned/PASS evidence, and retained separately as `hp39-console-pass-control`.
The correctly matched failure artifact is `research/oct30-pr26-hp39-console-failure`.
It stops before payload entry at packet 36: 90 seconds without acknowledged
progress, three NAKs and four resends. All 1218 checked captured data/ACK/NAK
frames pass; the terminal Timeout frame also has valid length/sequence/CRC.
The passing control has 2505 checked frames without failures. These host capture
results do not establish the source of packet loss or accept a failed gate.
Audits are `research/oct30-pr26-console-{packet-audit,pass-packet-audit}.json`.

### 2026-10-30 — M8.5 merged UI resource gate execution

The Port C++ integration source remains `3ab04c07`. All six Direct Object
Basics runs and Stock HP39g+/HP39gs/HP40gs runs pass. The same live process
continues to HP48gII and then HP49g+/HP50g; no restart or six-Stock acceptance
is inferred. Inputs and runtime evidence remain in
`/work/oct30-port-cpp-integration`.

The merged UI application and freshly patched pinned x50ng build pass, using
`research/oct30-port-cpp-ui-build.py`; source hashes and the build log are in
`/work/oct30-port-cpp-ui`. The fresh emulator contains both native-allocation
and resource-snapshot capture support. `oct30-port-cpp-ui-run.py` exercises the
actual combined CI verifier arguments (`--pool --allocation --native-release
--artifact`) and separately checks lifecycle snapshots. The first HP48gII run
is active, not accepted. Verified existing firmware assets and the separately
tested PR #29 Kermit server are reused; this local dependency does not imply
remote acceptance of PR #29 or parent PR #13. Application ownership, whole-UI
acceptance and M8.5 completion remain open.

### 2026-10-30 — Port C++ full runtime matrix and first integrated UI pass

`oct30-port-cpp-runtime-audit.py` passes after the six Direct/six Stock runner
finishes. `/work/oct30-port-cpp-integration/runtime-verified.json` records twelve
Stock reports, settled returns, all target completion markers and unchanged
application/emulator/Kermit hashes. Direct JSON files were replaced by Stock
reports; Direct acceptance retains the per-target log and successful family
completion, not independent retained Direct JSON. The actual owner fixture
exercises move assignment, release/re-adoption, independent snapshot digests
and errno-preserving destruction on the three classic Stock models. Other
contexts explicitly require ENOSYS.

Fresh merged UI integration passes on HP48gII, including both artifact-budget
and native-release checks plus 14 lifecycle snapshots. Native release identifies
6164 released block bytes, including 20 metadata bytes. The snapshot report confirms observed capacity
returns to 12540 bytes and largest free block to 11516 bytes. This is sampled
allocator evidence, not complete physical peak admission. Reports are under
`/work/oct30-port-cpp-ui/{runner/build,snapshots/hp48gii}`.

Two local-wrapper setup errors remain archived: `capture-disabled-*` lacks
CI's pool/allocation capture flags; `missing-firmware` is an explicitly stopped
HP49g+ attempt that lacked the nested firmware directory. The wrapper now sets
both capture flags and checks the shared verified firmware file before launch.
It retains the HP48gII pass and resumes HP49g+ with identical application and
emulator hashes. Remaining UI models and parent #13 integration remain open.

### 2026-10-30 — Native allocation parent reconciled with accepted main

Local parent #13 merge `19e19700` integrates accepted `3b77453a`, retaining
the later Aplet identity and Kermit retry-pacing fixes absent from the current
Port C++ branch. Conflict resolutions match the tested combined UI verifier,
workflow arguments and emulator capture-header set; the CLI regression requires
both image-budget and native-release checks. Eighteen host tests, Ruff and strict
docs pass. A fresh UI build reproduces fifteen delivery files exactly, including
the application, result address, memory layout and six raw/wrapped launchers.
Core runtime, platform, UI and emulator harness source identity also matches the
currently tested C++ integration. The Kermit patch/build/regression files match
PR #29. Six actual HP39 Aplet identities and six mixed-application negatives pass.
Evidence: `/work/oct30-allocation-main-integration/{verified,aplet-verified}.json`.

The first integration audit was stopped before checks to correct its artifact
list and avoid re-reading unrelated generated font assets. Subsequent attempts
identified inherited Python formatting and an incorrect audit-only stage1 path;
those logs are retained as `format-failure.log` and `audit-path-failure.log`.
The final audit passes; temporary builds are removed. No failed attempt counts
as acceptance. Parent #13 remains local/unpushed, and C++ still needs its ancestry
integrated. Fresh combined UI gates pass HP48gII, HP49g+ and HP50g; HP39 runs
remain active. Neither the parent nor M8.5 is remotely accepted.

### 2026-10-30 — C++ parent ancestry integrated

Local C++ merge `ed93a9bd` includes parent `19e19700`. Git confirms the parent
is an ancestor and no changes from tested `3ab04c07` in runtime, platform,
public headers, CMake, examples, Object Basics/UI sources or their build and
emulator preparation tools. The only non-document additions are the parent's
Aplet preflight and Kermit patch/regression/build files. Their sources match
the validated parent. Eighteen host tests, LF-normalized Ruff checks and strict
docs pass (`/work/oct30-cpp-parent-merge.log`); Windows checkout CRLF caused an
initial format-only diagnostic, with no source formatting change required.

Fresh combined UI verification now also passes HP39g+. HP39gs remains live;
HP40gs is pending. `oct30-cpp-ui-final-audit.py` is prepared to independently
recompute all six budgets, native-release checks and lifecycle reports once
the actual runner finishes; it has not yet passed. Parent #13 and C++ #14
remain unpushed. Previous #14 CI retains 319 successes, one skip and fourteen
cancellations; cancelled gates are not accepted. #26 remains queued.

### 2026-10-30 — Preserve pending evidence publishers

GitHub check annotation for job 121289451878 (run 40208342087, parent head
`4a4b36bd`) states that a higher-priority waiting request for
`ci-evidence-publisher` cancelled it. The job had no runner or executed steps.
The retained API evidence is `research/oct30-publisher-cancellation.json`.

Parent commit `700be00e`, merged into C++ as `80fdda5f`, adds `queue: max` to
both Runtime and Font Gallery publisher concurrency groups, retaining
`cancel-in-progress: false` and single-writer serialization. Parsed YAML checks
both groups exactly. [GitHub's concurrency documentation](https://docs.github.com/en/actions/how-tos/write-workflows/choose-when-workflows-run/control-workflow-concurrency)
specifies up to 100 pending jobs instead of the default replacement of the
single pending job. Queue overflow can still cancel additional jobs; this
does not repair old cancellations or prove remote behavior before CI. No
application code changes. Fresh combined UI gates now pass HP39gs as well;
HP40gs remains active. Both delivery heads remain local and unpushed.

### 2026-10-30 — Complete combined UI matrix and delivery audit

The resumed UI runner finishes all six models. Independent audit
`oct30-cpp-ui-final-audit.py` recomputes 79 lifecycle snapshots, six linked
image budgets and native-release outcomes, including actual SRAM/Flash hashes
when an optional native block is present. Application and emulator hashes still
match the original run manifest. `/work/oct30-port-cpp-ui/independent-verified.json`
contains the final model reports. The first three-model reports survive the
local-wrapper corrections; neither invalid setup attempt is counted as a pass.

The Port C++ application/runtime/launcher/owner implementation remains identical
to tested `3ab04c07`; later ancestry and queue commits change transport checks,
publisher policy and documentation. Object Basics six Direct/six Stock, the
517-output installed SDK gate, sanitizer tests and ARM analysis retain their
recorded scope. Independent parent UI reproduction covers fifteen delivery files.
Before delivery, exact remote heads were inspected: #13 `4a4b36bd` has 371
successful, two skipped and one cancelled publisher job; #14 `492926e1` has
319 successful, one skipped and fourteen cancelled jobs. No cancelled gate is
accepted. New-head remote validation remains required, and M8 is incomplete.

## 2026-10-30 — Cooperative C++ timer ownership (local)

Added timer.hpp/cooperative_timer on the M8.5 Port C++ branch. It is move-only,
allocation-free and no-exceptions/no-RTTI C++17. Moving disarms the source;
replacement discards the old destination schedule. Chrono arguments reject
negative durations before sampling time; C clock/overflow failures retain the
schedule and poll output. Polling/armed/cancel keep the C cooperative semantics.
No background callback or hardware lease is introduced. The global sound API
is not wrapped as an owner: it lacks an identity token to prevent stale owners
from stopping replacement requests.

Two CTest targets (real C timer plus new C++ tests) pass ASan/UBSan under
/work/oct30-timer-cpp-host. Tests cover move construction/assignment/self-move,
failed replacement, overflow, missed periodic ticks, inactive no-clock polls,
one-shot consumption and cleanup errno. Ruff and strict docs pass. The new
installed examples/timer-cpp is included in relocated SDK builds, all six
launchers, optional three-model Aplet packaging and output reproduction. That
full SDK run is active in session 87805, log /work/oct30-timer-cpp-sdk.log; no
result or device acceptance is claimed. No push was made.

## 2026-10-30 — Timer SDK and Direct validation follow-up (local)

The full installed SDK run completed: 549 byte-identical outputs, six-model
Notebook and launcher builds, relocated C/C++ builds and three HP39 Aplet
variants pass. Log and source identities are recorded in
/work/oct30-timer-cpp-device/sdk-verified.json. The system-services application
now exercises actual-clock C++ timer move, one-shot expiry, periodic replacement,
cancel and destructor errno preservation alongside its existing gates. All six
Direct emulator cases pass; the original Stock matrix remains live in session
68475. No restart or reduced gate was used. Standalone timer-cpp example runtime
is not yet covered by this integration result.

The maintained analyzer passes five host/ARM source configurations (seven
compile entries before deduplication). cplusplus.Move is disabled only for the
two timer fixtures that deliberately query documented moved-from states;
production sources and other fixtures retain the checker. Eight analysis-tool
tests pass, including exception boundaries. The container requires explicit
GIT_DIR/GIT_WORK_TREE for the Windows worktree; no repository metadata changed.
M8.0 head 2e7885a4 was checked this turn: all ten listed workflows remain queued.
No new commit or push; no new milestone acceptance.

Timer independent replay: six Direct cases pass source/artifact SHA-256 checks, ARM call-site inspection, original input-pixel checks and settled-return fields. Evidence: /work/oct30-timer-cpp-device/runtime-audited.json. Stock matrix remains live; HP39g+ runtime/return passes in its log, with the HP39 family gate still pending. PR #29 run 41031458583 still has HP39gs object-composite job 124102178326 queued; no current failed jobs in that run.

Timer example runtime preparation: research/oct30-timer-example-build.py installs an SDK into a temporary directory, copies the unchanged public main.cpp and adds an external observer entry point. It checks stdout progression (including coalesced ticks), at least five seconds elapsed, final progress five and normal return. Build session 24467 is live; no execution claimed. research/oct30-timer-example-run.py prepares the ordinary six-model Direct gates. System-services Stock session 68475 remains live. M8.0 exact-head CI still lists ten queued workflows.

Installed example observer build completed (session 24467 exit 0): 55,576-byte payload, 1,912-byte static RW, six launchers; temporary SDK removed. Execution awaits existing Stock matrix to avoid concurrent emulator timing load. HP39gs now passes runtime and settled return; HP40gs is running. PR #13 Gallery run 41045600435 had only publisher 124108968421 cancelled before any steps; GitHub annotation says a higher priority waiting ci-evidence-publisher exists. Reran only that job; new job 124134000902 is pending. No gate waived or merge performed.

Example execution is now queued in session 57664 behind OS pidfd for confirmed Stock runner PID 85996 (session 68475). It checks command identity, waits for that process to terminate, requires six completed family/mode groups, runs the independent runtime audit, and only then starts six Direct example cases. A failed/incomplete predecessor stops the chain. No concurrent second emulator or restart.

## 2026-10-30 — Current status consolidation

The following is the previous roadmap status, preserved verbatim. Its queue states and active-process statements are historical, not current acceptance.
## Shared bank-switch body inventory — local, 2026-10-29

The bounded 0x22fec..0x23077 shared-body inventory decodes 31 instructions on
both captured ROMs. Existing descriptors identify P-dependent branches, setting
P=0, reading five nibbles from DAT0 into C, copying C.A to D0 and writing C.B
through DAT0. The path also contains CONFIG/UNCONFIG and return instructions;
those mapping/device effects must not be treated as ordinary RAM writes or
silently skipped. `/work/oct29-switch-body/report.json` records code bytes,
descriptors and source/ROM hashes. This diagnostic framing does not establish
complete semantics or mutation safety. During the concrete #26 CI wait, PR20
integration was prepared and pushed as 4f2ce605 after its prior full CI acceptance.

## Shared switch configuration effects — local, 2026-10-29

Original-ROM instruction-boundary traces retain C, D0, all read/write map cells,
configuration flags and ARM writes. In the tested shared path, the first CONFIG
uses C.A=0xff000 and sets flag 0x20; the second consumes the selected 0x7f000-page
configuration value and replaces that temporary flag with 0x4. The DAT0 byte
store invokes the bank mapping handler; UNCONFIG restores the original flags.
`verify_attachment_switches` now asserts this sequence for aliases and standard
entries under baseline, bank-0 and ERAM initial states, including changed-selector
counterexamples. It compares all Write[] cells as well as Read[] and rejects any
emulated ARM write outside the reviewed interpreter-state window (cpu..cpu+0xc20)
and controlled ARM stack. Flash remains unchanged. Both maintained model runs
pass; report flags, write-scope checks, maps and source hashes are retained in
`/work/oct29-config-effects/{model}/bank-switch-maps.json`. Expanded exploratory
trace: `/work/oct29-bank-alias-trace.json`. This bounds observed effects, not all
possible configurations, pending interrupts or production handler identity.
The memory-store descriptor alone is insufficient to classify the store as RAM;
configuration routing must be retained in production reference analysis.

## Bounded P=0 bank-entry program inspection — local, 2026-10-29

`hpclang_rpl_code_bank_entry_inspect` validates a caller-bounded code mapping:
full D0 literal, GOTO, ?P=0 branch and the complete 29-nibble shared configuration
sequence. It derives the selector/dispatch/body coordinates without fixed entry
addresses and observes every code read through the dependency callback. Output
changes only after complete success. Nonzero P and different code shapes remain
unsupported; truncation, bad reads and callback errors invalidate partial evidence.
Sanitizer `rpl_code` passes arbitrary-location layout, exact operands, every
observed-read failure, every shared-body nibble mutation, every dependency abort,
unsupported/invalid P and truncated body checks. Both maintained ROM regressions
validate extra and standard entry programs, covering exactly 45 unique code
nibbles per entry; the selector/configuration/ERAM tests also pass. Reports:
`/work/oct29-bank-program/{model}/bank-switch-maps.json`. ARMv4T Thumb compile,
static analysis, clang-format and Ruff pass. This is a bounded syntactic path
proof, not interpreter/device authentication: CONFIG routing, mutable data,
owner/geometry freshness, pending IRQs and return roots remain caller obligations.
It does not enable public Port1 edits or close complete execution coverage.

## Program-to-selector composition and all HOME attachments — local, 2026-10-29

Maintained `alias_guards.py` now derives each selector field by C program inspection
on every capture, then matches its current five-nibble value against all native
bank configurations. Code and data observations enter one mapping-qualified guard
set. Each case covers 45 unique code and 85 data nibbles; both models/two entries
reject all 520 individual stale changes. Legitimate alternate selections invalidate
old guards, resolve afresh and then reject restoration under the new guards.
Both full maintained model runs pass; reports and source hashes are in
`/work/oct29-composed-bank-program/{model}/bank-switch-maps.json`.
The controlled HOME integration now uses this inspected-program selector instead
of a fixed alias-to-selector mapping. All 20 attachment payloads per model resolve
through validated geometry and the owner-aware C window predictor to bounded
objects. Each independent wrapper traversal still rejects its separate EXECUTION
edge and leaves success counts unpublished. Whole HOME traversal likewise rejects
its first such obligation. SRAM/Flash files remain unchanged. Details, all payload
bounds and remaining execution edges are in `/work/oct29-home-graph/attachments.json`.
This covers the captured no-ERAM/no-owner-overlay context; firmware interpreter
identity, configuration routing, capture freshness and full root closure remain
production prerequisites. No public edit capability is enabled by these results.

## Program/selector delivery validation — 2026-10-29

Follow-ups through `efeec80a` pass full tracked-file clang-format, Ruff and
ShellCheck, strict documentation build, and rebuilt ASan/UBSan `rpl_code`,
`rpl_port`, `rpl_reference` and `rpl_stock_memory` suites (four of four).
Pre-push exact-head workflow/job audit of PR26 `d0471894` records five successful
and five queued workflows, 178 successful/19 running/174 queued jobs, no observed
failures. PR20 `4f2ce605` remains at twelve queued workflows/twenty queued jobs.
These are unfinished CI results, not acceptance. Follow-up delivery retains all
public Port1 and complete execution-reference gates. No new-head CI is polled in
the push turn. Full source-quality logs remain at `/work/oct28-pr25-format-fix`,
and documentation log at `/work/oct29-current-docs-check.log`.

## Device-routing dependency — local, 2026-10-29

Original-ROM read-before-write tracing identifies device configuration fields
among the incoming bank-switch dependencies. Inspection of the CONFIG and
UNCONFIG handlers shows that UNCONFIG checks configured RAM before the temporary
bank-control device. Changing only CPU+0xba8 from 0x80 to 0x7f makes the reviewed
P=0 path return with flags 5 instead of 3: RAM is unconfigured and Read mappings
change, despite unchanged entry code, selector and selected bank. This synthetic
state is a dependency counterexample, not a claim that ordinary launches use it.

Maintained `bank_overlay.py` now checks this for both alias and canonical entries
for banks 2 and 4 on both models (eight executions), including actual return,
flags [3, 0x23, 7, 5], changed Read maps, identical selected banks, bounded state/
stack writes and unchanged Flash. Both full maintained bank-map runs pass, with
reports/source hashes at `/work/oct29-bank-routing/{model}/bank-switch-maps.json`.
Ruff check/format pass. Read-before-write traces remain at
`/work/oct29-bank-dependency-trace.json`; independent collision traces are at
`/work/oct29-bank-config-collision.json`. Trace coverage does not establish all
possible dependencies. Runtime integration must qualify device-routing state as
well as code, mutable selectors, owners and geometry; public edit gates remain.

Exact-head CI audit: PR26 ac24c17f has eight queued/two pending workflows and
twelve queued jobs; PR20 4f2ce605 has ten queued/two running workflows, thirteen
queued/seven running jobs. Neither is accepted or merged.

## Bank device-routing check — local, 2026-10-29

`hpclang_rpl_stock_bank_route_check` checks the reviewed incoming CONFIG routing
flags, IO overlap for five-nibble selector reads and two-nibble control writes,
and RAM/ERAM/port priority before bank UNCONFIG. It uses native-unit snapshots;
callers still establish handler identity and guard freshness. It neither runs
a switch nor authorizes mutation. Unit coverage includes all 256 low flag values,
high-bit rejection, each RAM collision, IO boundary crossings, inactive fields
and address bounds. Rebuilt Stock-memory ASan/UBSan suite passes.

Both maintained original-ROM runs pass with the C check on normal P0/P1 paths
and reject all eight alias/canonical RAM-configuration counterexamples. Reports
and source hashes: `/work/oct29-bank-route-check/{model}/bank-switch-maps.json`.
Controlled HOME integration uses the same check for every resolved attachment;
all 20 payloads per model remain resolved and separate execution edges still
reject. The report at `/work/oct29-home-graph/attachments.json` records routing
fields and the library hash. These saved snapshots do not prove live freshness.

ARMv4T Thumb compilation and static analysis pass using the repository's existing
`core.FixedAddressDereference` exclusion for memory-mapped hardware. The first
ad-hoc analysis invocation omitted that exclusion and reported four existing L1
fixed-address accesses; no new routing diagnostic occurred. Changed C/Python
files pass formatting/Ruff. Public Port1 edits remain gated; this is a routing
precondition, not full execution closure or firmware authentication.

## Routing-state capture and guards — local, 2026-10-29

`hpclang_rpl_stock_bank_route_capture` reads all five native 32-bit routing fields
through a caller-qualified CPU-state reader and observes all 40 nibbles. Its
coordinates are state-relative nibble offsets, not Saturn virtual addresses.
Output is published only after complete success. Unit tests exercise 160
per-position read/invalid-nibble/negative-callback/positive-callback failures and
preserve the output sentinel. Rebuilt ASan/UBSan Stock-memory tests and ARMv4T
compilation/static analysis pass (existing fixed hardware-address exclusion).

Maintained alias guards combine the code/selector mapping with a distinct native
state mapping, capture routing before checking it, and validate both mappings
together. Four cases across both models retain 37 guards each and reject all
680 individual stale-nibble changes. Alternate valid selector changes still
invalidate old guards and resolve afresh. Both complete maintained model runs
pass; reports and source hashes are in
`/work/oct29-bank-route-guards/{model}/bank-switch-maps.json`. Changed source
format/Ruff and diff checks pass. Capture is not concurrency exclusion or firmware
identity; callers still need exclusive lifetime and complete mapping/geometry/
owner/root coverage. No production edit gate is removed.

## Upper bank-window state guards — local, 2026-10-29

`hpclang_rpl_stock_bank_window_capture` captures Read[0x40..0x7f] and its
64 owner bytes through the qualified CPU-state reader, observing all 640
nibbles and publishing only on complete success. It shares checked word reading
with route capture. The unit suite covers 2,560 per-position read/invalid-data/
callback failures with unchanged output, plus exact page/owner capture.
Rebuilt Stock-memory ASan/UBSan, ARMv4T compile/static analysis and changed-file
format/Ruff pass.

Maintained alias composition now predicts pages from the captured window and
retains the window dependencies alongside routing, code and selector guards.
Each case has 166 guards covering 810 nibbles; four cases across both models
reject all 3,240 individual stale changes. Both complete maintained model runs
pass; reports/source hashes: `/work/oct29-bank-window-guards/{model}/bank-switch-maps.json`.
Controlled HOME resolution also consumes both C captures, records native-state
dependencies under a separate mapping ID, and still resolves all 20 payloads per
model while rejecting separate execution edges. Its saved-profile report remains
`/work/oct29-home-graph/attachments.json`. This does not cover lower mappings,
write maps, geometry freshness, handler identity or complete execution roots.
Exclusive lifetime remains a caller obligation; no public edit gate is removed.

## Full bank read-map prediction — local, 2026-10-29

Review of the original ARM handler at 0x248dc reveals an unchanged-selector early
return, four owner-sensitive read-map quadrants, and a final optional two-page
overlay driven by CPU+0xc48/0xc5c. The earlier upper-window helper never modeled
those whole-handler effects. `hpclang_rpl_stock_bank_map_select` now predicts
Read[0..255], preserving old maps on unchanged selectors and applying overlay
restoration after other updates. It rejects absent banks and unsupported page/
overlay geometry without publishing output, and supports in-place output.

Maintained `bank_map_model.py` runs the original handler for four lower banks by
fourteen populated upper banks under baseline, owner-modified and crossing-
overlay contexts, on both models: 336 executions return and agree on all 256
read pages and bank selectors with unchanged Flash. Another 48 cases reject
absent upper banks without running them. Reports and source hashes are in
`/work/oct29-full-bank-maps/{model}/bank-switch-maps.json`. The full maintained
suite passes on both models. Unit tests cover all 256 malformed-page positions,
invalid selectors/overlays/banks, no-op overlay behavior and in-place results;
ASan/UBSan, ARMv4T compile/analysis and changed-source format/Ruff pass.

Controlled HOME now uses this complete read-map predictor and distinct mapping
IDs for lower/upper pairs; all 20 payloads per model still resolve, while separate
execution edges remain rejected. The saved snapshot is not a production state
guard: full-map/overlay capture, geometry provenance and handler identity remain
open. The predictor does not model write-map/sentinel/cache side effects or
authorize mutation.

## Complete read-map state capture — local, 2026-10-29

`hpclang_rpl_stock_bank_map_capture` observes all 256 read pages, 256 owner bytes,
prior lower/upper banks and two-page overlay fields: 2,592 native-state nibbles.
It publishes output only after complete success. Unit tests cover 10,368
per-position read/invalid-nibble/negative-callback/positive-callback failures
with unchanged output, plus exact full-width field capture. Rebuilt ASan/UBSan
Stock-memory tests, ARMv4T compile/static analysis and changed-source format/Ruff
pass.

Maintained alias composition now feeds this capture into the full map predictor.
Together with routing/code/selector observations, each case retains 558 guards
covering 2,762 nibbles; both models/two entries reject all 11,048 stale changes.
Both full maintained model runs pass, including the 336 original-handler map
comparisons and 48 absent-bank rejections. Reports/source hashes are in
`/work/oct29-full-map-guards/{model}/bank-switch-maps.json`.
Controlled HOME also uses the full C capture instead of direct field assembly;
all 20 payloads per model resolve and execution edges remain rejected. Report:
`/work/oct29-home-graph/attachments.json`. This captures read-map prerequisites,
not all interpreter execution state: geometry, handler identity, write/cache
effects, complete roots and the production exclusive-lifetime adapter remain.
No public edit capability is enabled.

## Bank geometry capture and delivery — 2026-10-29

`hpclang_rpl_rom_bank_capture_guarded` reads the independently qualified ROM
operand pair, count and KiB directory plus all sixteen native bases, then validates
the complete bank layout before publishing sixteen entries. Unused banks are
zeroed. Physical-ROM and native-state observations keep separate mappings.
Unit coverage includes 600 per-position read/invalid-data/callback failures,
unchanged output, unused-base inconsistency and bounds. Rebuilt port ASan/UBSan,
ARMv4T compile/static analysis and changed-source format/Ruff pass.

Maintained composition now captures geometry under a third mapping and feeds it
into the full predictor: 594 guards/2,936 nibbles per case; both models/two entries
reject all 11,744 stale changes. Both full maintained model runs pass, including
336 actual original-handler read-map comparisons. Reports/source hashes:
`/work/oct29-bank-geometry-guards/{model}/bank-switch-maps.json`. Controlled HOME
also uses guarded geometry capture; all 20 payloads/model resolve and execution
edges still reject (`/work/oct29-home-graph/attachments.json`). The caller still
qualifies operand locations, Flash size and handler identity; metadata plausibility
is not authentication.

This batch includes device routing, native-state/geometry guards and complete
read-map prediction. Full tracked-file format/Ruff/ShellCheck and strict docs pass
locally. Pre-push PR26 ac24c17f audit: three successful/seven queued workflows,
27 successful/152 queued jobs, no failures observed. PR20 4f2ce605: five successful,
one running/six queued workflows; 149 successful/21 running/218 queued jobs.
Follow-up submission is not acceptance; no new-head CI is polled in the push turn.
No public edit gate or retained M8 requirement is removed.

## Reviewed ROM content profiles — local, 2026-10-29

No reusable launcher content identity existed; its established Read[] checks
qualify mapping shape, not firmware bytes. Internal `rpl-rom-profile.c` now
identifies the complete immutable physical prefix [0,0x140000) with SHA-256 and
returns model-specific layout locations only on a match. User Flash is excluded.
Reviewed prefix digests:

- HP49g+: `894e146c3252191ad3700b17d24bc0669c6f3f0923e9307c1ed4f3d9857477d8`
- HP50g: `be21f48a44feb9a899a1e9c31799a55e8d1cbdd7e3774e868d64062e41f5105c`

The reader uses blocks of at most 64 bytes and caller-qualified physical access.
No Flash commands, allocation or partial output. SHA-256 unit vectors were
independently generated with Python hashlib for 13 lengths including padding
boundaries and the full prefix. ASan/UBSan tests, ARMv4T compile/static analysis
and full tracked-file format/Ruff/ShellCheck pass. The source is included in the
SDK runtime source list.

Both maintained model runs identify their profile, reject ten changed firmware
bytes/model and the wrong model, accept changes at both user-area boundaries,
and reject four early/late read failures/model without publishing a profile.
Geometry capture now takes its operand/base addresses and Flash size from the
matched profile. Full combination reports/source hashes:
`/work/oct29-rom-profile-composed/{model}/bank-switch-maps.json`. Controlled HOME
also identifies the profile before resolving all 20 payloads/model; execution
edges still reject. Its report records the matched profile and library digest.

This identifies these exact contents, not an authenticated signature or all
possible ROM versions. Physical-reader permission/identity, exclusion while
using the result, CPU-state identity and complete handler/root coverage remain
production obligations. Firmware matching alone does not enable public edits;
performance on calculator hardware has not yet been measured.

## 2026-10-29 — Physical ROM-profile backend, local validation in progress

The read-only Stock ROM backend captures both identity section descriptors and
checks them before each bounded block read. Assembly halfword loads support
physical address zero; the caller must mask IRQ/FIQ and prohibit Stock calls or
mapping/Flash changes throughout capture/read/profile use. Host sanitizer checks
cover odd/even boundaries, invalid ranges and every descriptor bit becoming stale.
ARM analysis passes for the backend, identity, memory reader and Stock witness.
No Flash programming is performed.

The mandatory Stock ROM-bank witness identifies the immutable image before using
its geometry locations. `/work/oct29-stock-rom-profile/reproduction.json` records
16 independently rebuilt, byte-identical artifacts and source hashes;
`native-entry-verified.json` checks both original first-case returns and unchanged
Flash. Both models passed their first three call/catalog cases; the complete
14-case-per-model campaign remains running and unaccepted. These local results
do not establish CI acceptance, production reference safety or M8.0 completion.

Independent saved-memory follow-up: `profile-memory-verified.json` translates
ELF evidence symbols through the original launcher pool table and its build
metadata, then checks both first-case post-return SRAM images. Model IDs 5/6,
immutable extent 0x140000, geometry locations 0x248a0/0xbe0, 14 populated banks,
3,520 samples and both identity-section descriptors match. ELF, metadata and
saved-SRAM hashes accompany the result. This confirms witness execution only;
it does not qualify remaining execution roots or the still-running full matrix.
Exact-head CI audit: #26 b5891517 has ten queued workflow records while its jobs
report two success, one running, thirteen queued. #20 4f2ce605 has six successful,
one running, five queued workflows and 278 successful/19 running/91 queued jobs.
Neither head has a failed job in this audit; neither is fully accepted.

## 2026-10-29 — Bank-control SRAM effects

The maintained bank-map regression now compares the entire saved SRAM image
against an independently expressed model of the reviewed original ARM handler,
and rejects any write outside predicted interpreter fields or its nine-register
stack save. Besides all 256 read pages, it checks Read[256], bank selectors,
conditional overlay write entries and saved read/write cache fields. Unchanged
selectors require no interpreter writes. Four overlay contexts distinguish both,
neither and either individual page already matching the overlay backing page.

Both full maintained runs pass in `/work/oct29-bank-handler-effects/{model}`:
336 original-handler executions and 48 absent-bank rejections per model, along
with existing ROM identity, 17 switch, 16 ERAM and six attachment-sequence checks.
Source and input hashes are in each `bank-switch-maps.json`. Ruff and formatting
pass. This qualifies the tested populated-bank handler's SRAM effects under six
controlled contexts, not all register/interrupt/configuration behavior or a
production execution-edge resolver. The separate live Stock profile matrix
continues against its unchanged application/source manifest.

## 2026-10-29 — Runtime bank-effects predictor

`rpl-bank-effects.c` adds a pure runtime prediction API for the reviewed populated
bank handler. It composes existing read-map validation with selector/sentinel,
conditional write-map and saved overlay-cache updates. Equal selectors preserve
all captured state. Write/cache words remain opaque values, never dereferenced
or certified as writable. Error returns preserve output; exact input/output
aliasing is supported. A caller still needs independently qualified snapshots,
guarded capture, exclusive lifetime and complete execution-reference semantics.

The maintained tests compile this runtime implementation and compare every
predicted field with original ARM execution under all six contexts on both
models: 672 matches, including in-place prediction, and 96 absent-bank failures
with untouched output. Full reports and source hashes are retained under
`/work/oct29-runtime-bank-effects/{hp49gplus,hp50g}/bank-switch-maps.json`.
ASan/UBSan unit test 167 passes null/invalid-page rejection, no-op preservation,
last legal overlay pair (254/255), cache/write values and in-place operation.
ARMv4T Thumb compilation/static analysis pass. The first build exposed a missing
complete geometry-type include; adding `rpl-port.h` fixed it before all passes.
The separate live Stock matrix uses its previously reproduced application;
this predictor is not yet part of that application or a production resolver.

## 2026-10-29 — Guarded bank-effects state capture

The runtime effects capture composes the existing read-map/owner/selector/overlay
capture with the sentinel, 256 write-map words and four saved cache words.
It reports 4,680 unique native-state-relative nibble dependencies and publishes
only a complete snapshot. Readers and callbacks require the same exclusive
mapping lifetime as prediction; partial dependency collections must be discarded
on failure. Raw captured words still require separate semantic qualification.

ASan/UBSan test 167 passes 18,720 fault cases across every read/dependency position
(unavailable read, invalid nibble, negative callback, positive callback), plus
exact field/coordinate coverage and null inputs. Both maintained runs under
`/work/oct29-bank-effects-capture/{model}/bank-switch-maps.json` pass: all 672
original-handler predictions now use C-captured state, independently compared
with raw fixture fields, each recording 4,680 unique dependencies. The 96 absent
bank rejections and all existing suites remain passing. ARM compilation/analysis,
full tracked-source formatting/Ruff/ShellCheck pass. Production execution-edge
integration and full execution-state qualification remain open.

The preceding remote heads remain pending with no failed job in this audit:
\#26 b5891517 has seven queued/three running workflows and 12 successful/three
running/104 queued jobs; #20 4f2ce605 has seven successful/five queued workflow
records and 297 successful/17 running/75 queued/one skipped jobs. Workflow/job
snapshots are reported independently; neither head is fully accepted.

## 2026-10-29 — Complete physical ROM-profile Stock matrix

Both live runs under `/work/oct29-stock-rom-profile` finish all 14 cases and
validate unchanged application/source input hashes. Independent `verified.json`
checks 28 post-call markers, 18 original returns, ten fixture-rewritten returns,
36 unchanged Flash snapshots and 16 reproduced artifacts. The expanded
`profile-memory-all-verified.json` independently translates each ELF evidence
symbol through its saved original pool table: all 28 cases report the expected
ROM model/layout, 14 populated banks and 3,520 samples. Saved SRAM and artifact
hashes accompany the evidence.

A fresh independent rebuild from the current tracked source (including the new
bank-effects module) matches all 16 original HPC1/stage/metadata/launcher artifacts
byte-for-byte; unused bank-effects code is not exercised by this Stock witness.
The updated reproduction manifest records current source hashes, and its temporary
build is removed. The effects capture/predictor remains separately covered by
sanitizers, ARM analysis and the 672 original-handler comparisons. This closes
this local Stock campaign, not M8.0 or production execution-reference acceptance.

Pre-push audit: #26 b5891517 has one successful/nine queued workflows and 16
successful/two running/217 queued jobs, with no failed jobs. #20 4f2ce605 has
seven successful/five queued workflow records and 300 successful/18 running/71
queued/one skipped jobs. Neither head is accepted. Historical unexplained
pre-entry Kermit/PWM failures remain recorded separately.

## 2026-10-29 — Full effects in alias and controlled HOME resolution

The maintained alias composition now uses `hpclang_rpl_bank_effects_capture`
and `hpclang_rpl_bank_effects_select`, recording write-map/sentinel/cache
observations alongside program, selector, routing, geometry and read-map state.
Each alias records 5,024 unique nibble dependencies in 1,011 bounded guards.
Across two aliases and two models, all 20,096 individual stale-nibble changes
invalidate the old result. Legitimate alternate selectors invalidate old guards,
resolve a fresh bank, then invalidate again when restored. Both full maintained
runs pass at `/work/oct29-bank-effects-alias/{model}/bank-switch-maps.json`,
including the 672 original-handler effects comparisons and 96 absent-bank cases.

The research HOME integration consumes the same full effects captures/predictor.
`/work/oct29-home-graph/attachments-effects.json` retains source/library hashes:
all 20 attachment payloads per model resolve and their separate EXECUTION edges
still reject without publishing a completed graph. Saved SRAM/Flash remain
unchanged. This is controlled integration, not the production public Port1 gate.
Formatting and Ruff pass for the changed maintained test.

Exact-head audit: #26 bdeb3227 has eight queued/two running/one pending workflows,
16 queued/two running jobs; #20 4f2ce605 has seven successful/five queued workflow
records and 303 successful/18 running/68 queued/one skipped jobs. No failed jobs
appear in either audit; both deliveries remain unaccepted.

## 2026-10-29 — Unified runtime bank planning

`rpl-bank-plan.c` composes the formerly test-orchestrated sequence: bounded P=0
program inspection, unique configuration-table lookup, guarded selector read,
routing checks, profile-derived geometry capture and full effects prediction.
The three coordinate spaces carry explicit distinct mapping IDs. The selected
table index must also agree with reviewed control-bit semantics. Caller-owned
scratch storage keeps intermediate plans private; only complete success changes
output. The caller still supplies an identified ROM profile, qualified code,
native state/configuration table and exclusive lifetime. This API does not
execute the switch or classify its EXECUTION edge as terminal.

Both maintained runs pass under `/work/oct29-bank-runtime-plan/{model}`. For two
aliases and their alternate configurations, the new C plan matches the prior
staged implementation's program, selected bank, configuration, geometry and full
effects. All 144 failure controls (callback errors at eight stages, mapping-ID
collision and swapped configuration-table rows) preserve output. The existing
20,096 stale-nibble controls, 672 original-handler effects comparisons, ROM
identity and attachment suites continue to pass. ARMv4T compilation/static
analysis and full tracked-source formatting/Ruff/ShellCheck pass; the final
Python counterexample additions also pass repository formatting/Ruff.
Production/HOME single-call integration and complete execution roots remain open.

CI remains pending: #26 bdeb3227 has eight queued/two running/one pending
workflows and 13 queued/five running jobs; #20 4f2ce605 has seven successful/five
queued workflow records and 310 successful/16 running/63 queued/one skipped jobs.
No failed job appeared in this exact-head audit.

## 2026-10-29 — Unified planning across HOME and standard bank entries

Controlled HOME attachment resolution now calls `hpclang_rpl_bank_plan_prepare`
once per banked payload, replacing its manually sequenced inspection/capture/
prediction calls. `attachments-plan.json` and `attachments-plan-verified.json`
under `/work/oct29-home-graph` record script/library/report hashes. Independent
comparison with the previous full-effects path confirms all 40 payload banks,
addresses, spans, mappings and code locations agree, while all 40 separate
EXECUTION obligations still reject and no completed graph is published. The
saved SRAM/Flash remain unchanged; this remains saved-state integration.

The maintained alias suite additionally calls the planner on all 16 standard
bank-table entries per model. All fourteen populated banks produce the expected
selector, configuration and geometry; both absent banks reject without changing
output. Both full suites pass under `/work/oct29-bank-plan-entries/{model}`,
retaining the existing 20,096 stale guards, 144 preparation failure controls and
672 original-handler effect comparisons. Changed Python formatting and Ruff pass.

Exact-head CI: #26 bdeb3227 has nine queued/two running workflows with 15
successful/219 queued/five running jobs; #20 4f2ce605 has eight successful/one
running/three queued workflows with 328 successful/15 running/46 queued/one
skipped jobs. Neither audit shows failures, and neither head is fully accepted.

## 2026-10-29 — Live Stock planning readers and new campaign

`rpl-stock-view.c` provides bounded native-state-relative, physical-ROM and mapped
Saturn nibble readers. Capture validates the complete 0xc60-byte SRAM state span
and user-readable identity sections. Reads reject stale descriptors, unaligned
or out-of-range physical pages, user Flash and MMIO without publishing a value.
Immutable-ROM reads reuse assembly halfword access, including physical zero.
The caller must preserve exclusive state/mapping lifetime and separately prove
ROM/state identity. No native writes or bank switching occur.

ASan/UBSan test 168 passes complete native-state traversal, all 256 map pages'
first/last nibble pairs, SRAM/ROM boundaries, invalid extents/pages and individual
descriptor-bit changes. ARM compilation/analysis and full source quality checks
pass. The Stock witness now runs the unified planner against fourteen populated
standard entries and two aliases, rejects two absent entries, and compares all
0xc60 native bytes before/after. Static workspace avoids putting its snapshots
on the application stack. The application has 11,808 static bytes and requires
six RW pages; generated metadata includes the increase.

`/work/oct29-stock-bank-plan` contains the newly built application/six launchers.
Independent rebuilding matches 16 artifacts; seven relevant ARM units pass
analysis. The HP49g+/HP50g 14-case matrices are running against fixed input
manifests; the first HP50g original Stock case has passed. These new results are
not the preceding completed 28-case ROM-profile campaign and are not complete
matrix or production-reference acceptance.

Exact-head CI remains pending with no failed jobs in this audit: #26 bdeb3227
has two successful/nine queued workflow records and 27 successful/216 queued/
three running jobs; #20 4f2ce605 has eight successful/two running/two queued
workflows and 328 successful/17 running/44 queued/one skipped jobs.


## 2026-10-30 — Stock planner and execution-map follow-up

The completed `/work/oct29-stock-bank-plan` campaign passes the independent
`verified.json` audit: 28 return markers (18 original, ten fixture-rewritten),
36 unchanged Flash snapshots and 16 reproduced artifacts. The additional
`plan-memory-all-verified.json` audit reads all 28 saved SRAM states through the
recorded pool tables and ELF symbols: ROM identity, bank witnesses and planner
counts (16 accepted, two absent, observed dependencies, native extent 0xc60)
match in every case. This closes the local campaign, not M8.0.

The new execution-map predicate compares physical locations page by page without
requiring physically contiguous runs. Unit 169 passes under ASan/UBSan; ARMv4T
compilation and static analysis pass. Maintained original-handler reports under
`/work/oct29-execution-map/{hp49gplus,hp50g}` have matching source hashes. Across
both models, 142 valid switch cases preserve the shared body's physical mapping,
530 remap it, and 96 absent-bank cases reject. The comparison also covers a
range crossing a page boundary. These synthetic contexts demonstrate a missing
continuation condition; they do not establish full Saturn execution safety.
The predicate is not yet part of production planner acceptance.

PR #26 exact head `bdeb322708ebae3ce974a6ac41dfeee46cf140b4` has eleven successful
workflows, 379 successful jobs and two conditional skips. Local follow-ups are
not covered by that CI result; no milestone completion is claimed.


## 2026-10-30 — Planner continuation gate and resource snapshot acceptance

The planner now checks physical mapping preservation for all 29 nibbles of the
inspected shared body before publishing a plan. Both maintained reports under
`/work/oct30-plan-execution` pass the original-handler/alias/standard-entry
regressions. Each populated canonical entry additionally forces a different
incoming code page and a real selector transition: all 28 cases reject and
preserve the output sentinel; restoring the input restores success. This checks
a necessary continuation condition, not all intermediate CONFIG semantics or
execution roots. ARM compilation/static analysis pass, and the application plus
six launchers build under `/work/oct30-stock-plan-execution`. A new 28-case Stock
campaign is running; earlier Stock acceptance remains scoped to its old build.

PR #20 head `4f2ce60534d366a7e84ff06338286d07766edd09` passed all twelve workflows
(390 successful jobs, two conditional skips). Scope review confirmed resource
capture/verifier/UI evidence changes and no production runtime changes relative
to main. It was marked ready and merged as `3b77453a70d0850a42736ba728eb29081fd7c6b1`.
M8.2/M8.3 remain open; snapshot delivery alone is not whole-application acceptance.


## 2026-10-30 — Main integration and HOME continuation regression

PR #26 needs fresh CI after integrating accepted main `3b77453a`: the workflow
conflicts retain both code-relocation stage1/incoming-carry artifacts and resource
memory metadata/snapshots. Historical evidence from both parents is retained.
Eighteen resource snapshot/verifier/UI tests, full format/Ruff/ShellCheck and
strict docs pass in the isolated integration worktree. The previous exact head
`bdeb3227` passed eleven workflows (379 successful jobs, two conditional skips).
This integration does not include the separate local bank-planner follow-ups.

The locally integrated continuation check also passes the controlled HOME
regression under `/work/oct30-home-plan`: forty payload resolutions match the
previous effects path and forty separate execution obligations remain rejected.
The fresh Stock campaign is still running; both initial native cases pass.


## 2026-10-30 — Continuation-build reproducibility

`/work/oct30-stock-plan-execution/reproduction.json` confirms sixteen byte-identical
artifacts from an independent clean rebuild of the current continuation-check
source: HPC1, result address, stage1, launcher memory metadata and twelve model
launcher files. Source hashes were stable during the rebuild; the temporary
build was removed. Eight actual-application ARM analyses pass, including the
new execution-map predicate and its planner integration. The first native
saved-memory witness per model independently confirms profile/bank identity and
16 accepted/two rejected plans; the full live campaign remains in progress.
These results do not reuse earlier-build Stock acceptance.

The exact-head CI audit of #26 `d0795413fad89345a52ad20dc89b7ea018f34f61` found
12 queued workflow records and 20 queued jobs, with no completed jobs yet.
Current status text was shortened; M0–M7 summaries, all M8 stage requirements,
acceptance boundaries and detailed historical evidence remain retained.


## 2026-10-30 — Port2 startup configuration mapping inventory

During the live Stock wait, the new bank planner was applied read-only to the
retained reservation baselines for both models. `/work/oct30-startup-config/inventory.json`
records source script/shared-library hashes, unchanged SRAM/Flash hashes, native
catalog bindings, configuration entry framing and physical locations. Both
inventories match: 59 catalog IDs below 769, of which fourteen have configurations:
0, 1, 2, 12, 13, 171, 221, 222, 223, 226, 227, 229, 255 and 256. All fourteen
configuration roots frame as programs; this does not classify their transitive
execution references or establish startup behavior.

The first exploratory assertion incorrectly equated all lower-ID catalog entries
with configured libraries. The final inventory resolves each library header
through its predicted bank mapping and distinguishes absent configuration fields.
IDs 226, 227 and 229 have configuration-object bytes in mutable user Flash beyond
0x140000; all other configuration roots are below that physical boundary. Thus
immutable-ROM identification alone cannot qualify all earlier startup effects.
This supplies concrete next inputs for execution-reference qualification and
trusted startup ordering, not permission to erase Flash or publish recovery.


## 2026-10-30 — Maintained startup configuration regression

`startup_configs.py` is now part of the maintained bank-switch suite and source
hash manifest. The two reports under `/work/oct30-startup-maintained` pass the
full existing bank/alias/effects matrix plus configuration-root classification.
The helper also passes both retained recovery baselines. Initial fixed-count
assertions exposed a real fixture difference: the launch states additionally
contain ARMToolbox 275, whose configuration object is in mutable user Flash.
Recovery baseline: 59 lower-ID catalog entries, fourteen configuration roots,
mutable IDs 226/227/229. Launch fixture: 60 entries, fifteen roots, additionally
mutable ID 275. The test checks absent configuration output preservation,
program framing, the entire object's physical extent and explicit unqualified
execution status. This is mapping/root coverage, not startup execution proof.

Independent source-hash readback confirms both completed reports match current
sources. Exact-head #26 CI has eight queued/four running workflows and three
successful/six running/fourteen queued jobs, with no failure at inspection.
The separate live Stock continuation campaign remains in progress.


## 2026-10-30 — Complete Stock continuation-check campaign

Both `/work/oct30-stock-plan-execution/{hp49gplus,hp50g}/result.json` reports
completed successfully with fourteen cases each. The independent `verified.json`
audit confirms all 28 post-call markers, 18 original and ten fixture-rewritten
returns, 36 byte-identical Flash snapshots and sixteen reproduced artifacts.
`plan-memory-all-verified.json` independently reads all 28 saved SRAM witnesses
through ELF symbols and original pool descriptors: ROM/profile identity, fourteen
banks/3,520 sampled edges and sixteen accepted/two absent planning entries match.
Source manifests include the execution-map predicate; the planner's full native
state comparison remains mandatory. This completes the local campaign only.

The resource-snapshot main integration `d0795413` was merged into the local
planner branch, resolving only roadmap/history conflicts and retaining both
workflow artifact sets. Eighteen resource/verifier/UI regression tests pass.
The tested application sources and eight-module analysis inputs remain unchanged.
Remote CI has not yet tested the combined planner follow-up.


## 2026-10-30 — Planner follow-up submitted

Head `6a582958` was pushed to #26 after independently checking every preceding
`d0795413` workflow/job: one successful, two running and nine queued workflows;
24 successful, four running and 340 queued jobs, no failures. That preceding
integration was not accepted as complete. The submitted batch includes unified
planning, live Stock readers, continuation mapping checks, the latest completed
28-case Stock witness and maintained startup configuration regressions. Artifact
and source manifests were rechecked before delivery. No new-head CI was polled
in the push turn. Local passing evidence remains distinct from remote acceptance
and from completion of M8.0. The PR description now reflects this full batch.

## 2026-10-30 — Guarded configuration and independent migration tooling

Local M8.0 commit `9e220d9b` records all eight configuration-header nibble
dependencies, including absent configuration. The focused sanitizer test covers
64 observer/read/malformed-input faults; ARM compilation/analysis and maintained
HP49g+/HP50g regressions pass. Saved reports under `/work/oct30-config-guard`
record 480 dependencies per model across 60 catalog entries. This does not prove
configuration execution safety and was not included in submitted `6a582958`.

M8.5 `tools/check-migration.py` adds six lexical review categories, original
source locations after line splicing, text/JSON output and explicit check/error
exit codes. Five unit tests cover comments, ordinary/raw literals, line splices,
identifier boundaries, discovery/deduplication, read-only behavior and input
errors. Actual CMake SDK installation followed by relocation runs the installed
tool on external source and checks diagnostics, source preservation and installed
file identity; `/work/oct30-migration-install.json` retains the result. Temporary
SDK trees were removed. The maintained SDK validator now checks this tool too;
the full existing SDK compiler/application matrix was not rerun for this slice.
Full tracked formatting, Ruff, ShellCheck and strict documentation checks pass.
These are local results, not M8.5 acceptance or a source-compatibility certificate.

The preceding #26 head `6a582958` was audited before further delivery: four
successful/seven queued workflows, with 118 successful, twelve running and
248 queued jobs; no failures in this snapshot. Historical failures remain above.

Migration delivery: `b59fb56d` pushed in draft PR #27; new-head CI was not
polled in the submission turn. M8.5 remains incomplete.

## 2026-10-30 — Full migration SDK client validation

Submitted migration head `b59fb56d` passes the complete maintained relocated SDK
validator with prepared HP39 assets: external C/C++ applications, ARMv4T return
checks, generated fonts/HPC1, six-model launchers, all six model-specific
Notebook builds, incremental-output restoration, invalid-model rejection and
HP39g+/HP39gs/HP40gs Aplet packaging. Two clean builds produce 517 byte-identical
release files. Log: `/work/oct30-migration-sdk-full-prepared.log`, exit 0.
The installed migration checker runs as part of this gate. Temporary SDK/build
and freshly compiled host-tool directories were removed by their context managers.
This supersedes the earlier note that the complete SDK matrix was not rerun.

The first invocation failed during configuration because the selected raw
HPGCC39 asset directory lacked HPCRESET.000; it is not passing evidence.
The corrected run used the prepared SDK assets, checked reset bytes against the
maintained generator and compiled the packaging tool afresh. Its complete run
passed. The original failure log remains `/work/oct30-migration-sdk-full.log`.

Preceding remote audit: #26 `6a582958` has 125 successful, fourteen running and
239 queued jobs, no failures; #27 `b59fb56d` has ten queued workflows and sixteen
materialized queued jobs. Neither branch is CI-accepted. M8 remains incomplete.

## 2026-10-30 — Installed public API conventions

The M8.5 guide `docs/sdk/api-conventions.md` documents service-specific results,
errno handling, versioned output initialization, failure-safe output replacement,
C++ owner/view/lexical-guard distinctions, close errors and exit behavior. Public
object-store iterator declarations now state 1/0/-1 results and output/name rules,
matching the existing implementation. The guide is linked from Getting started,
migration and navigation and installed with the SDK. It does not freeze pending
UI names or imply cross-version object/layout compatibility. The obsolete note
claiming opt-in formatting still awaited remote acceptance was removed.

Strict docs pass. Actual CMake installation and prefix relocation preserve the
new guide byte-for-byte; installed navigation links resolve, and its complete
C11 example compiles for ARMv4T with Wall/Wextra/Werror. Temporary installation
and build directories are removed. Evidence: `/work/oct30-api-contracts-installed.json`.
This documentation/header-comment change adds no runtime behavior; the prior
517-output full SDK result remains separately scoped to `b59fb56d`.

CI audit: #26 `6a582958` has 228 successful/twenty running/129 queued/one skipped
and one failed job (the previously investigated HP39g+ runtime transfer).
\#27 and #29 each have ten queued workflows/sixteen materialized queued jobs;
\#28 has eight queued workflows/twelve materialized queued jobs. No new failure
was found and no branch was accepted.

M8.5 delivery: guide follow-up `5d5195dc` pushed to existing PR #27 after the
preceding exact-head audit; new-head CI was not polled in this submission turn.

## 2026-10-30 — Explicit legacy-format migration hint

Local M8.5 follow-up adds HP007 for set_decimal_digits/set_decimal_separator.
It explains the user's explicit opt-in choice and the named-formatter alternative,
without claiming to prove preprocessor state or format-string compatibility.
Six checker tests pass, including comments/literals, identifier boundaries,
physical positions after line splicing and locally defined opt-in. A fresh CMake
SDK install, relocated to a path containing spaces, passes the updated standalone
checker gate (HP006/HP002/HP007, exit 1, unchanged source). The temporary install
was removed. Full tracked-file formatting/Ruff/ShellCheck and strict docs pass.
This follow-up is local, not submitted or accepted; the earlier 517-output full
SDK reproduction has not been rerun for it.

PR #27 exact-head audit 5d5195dc: seven successful/three queued workflows;
286 successful, 70 queued, eleven running and one cancelled job. Job 124020549105
(HP39gs Stock Object Basics) was cancelled in execution before verification and
artifact upload. Its log endpoint returns 404 BlobNotFound. No cause is inferred
and the incomplete gate is not waived. Audit: research/oct27-reserve-pr27-ci.json.

## 2026-10-30 — Migration hint delivery and CI setup retry

Submitted HP007 as 583f38e6 to existing PR #27 after auditing all preceding
5d5195dc workflows/jobs: seven successful/three queued workflows, 295 successful,
fourteen running, 58 queued and one cancelled job. New-head CI was not polled.
The local checker/installation/quality evidence above applies to this delivery;
full 517-output SDK reproduction remains tied to the preceding implementation.

PR #29 head fce14d73 had 374 successful/two skipped/one failed/one running jobs.
Job 124001018937 failed solely in runner setup: checkout, download-artifact and
upload-artifact v7 could not be resolved. All three refs resolve now via the
GitHub API. Retried that job; run 41031458583 attempt 2 is queued. No project test
executed in the failed job, no passing result is inferred, and no gate is waived.

## 2026-10-30 — Correct stale SDK compatibility status

GitHub confirms PR #17 merged as 88aae022 and PR #25 as 3c484673.
The migration branch's hpgcc-format.c/hpgcc-format.h and hpgcc-sound.c/kos.h
match their corresponding accepted implementations. Getting started and
migration still claimed their acceptance was pending. Removed those obsolete
statements, retaining API behavior and documenting Hz/milliseconds and the
unambiguous sound-status query. Pending UI/resource requirements are unchanged.
Strict documentation passes; this documentation correction remains local.

## 2026-10-30 — Current status consolidation

Historical submitted roadmap from migration head 583f38e6; superseded status, not current acceptance. All requirements are retained.

## 2026-10-30 — UI native heap return regression

The optional `--ui-return` lifecycle-verifier mode is enabled for Stock UI CI.
It requires the HP39 fetch-complete or classic ARMToolbox baseline before PASS,
and checks each heap's usable bytes and largest free block after settled return
against that baseline. Reduced capacity or increased fragmentation fails even
when linked-list structure and the normal return status are valid.
Fifteen snapshot/verifier tests pass, including missing/late baselines, a valid
but depleted free list and equal total bytes split into smaller free blocks.
All 79 original SRAM captures across six models replay with unchanged existing
proof fields; each model restores both capacity measures exactly. Evidence:
`/work/oct30-ui-return-capacity.json`. This is saved-capture validation, not a
new live emulator run, total-memory accounting or a peak bound. M8.2/M8.3 remain
open. Ruff passes with its cache disabled for the read-only source mount.

Preceding CI audit: #26 `6a582958`, 157 successful/eighteen running/203 queued
jobs, no failures; #27 `b59fb56d`, ten queued workflows and sixteen materialized
queued jobs. Neither has completed CI acceptance.

UI return-capacity delivery: `8849b85f` submitted in draft PR #28 after the
preceding CI audit. New-head CI was not polled this submission turn.

### Application SP observation control (2026-10-30, local only)

The resource-observer worktree adds opt-in `HPCLANG_X50NG_STACK_POINTER`
instrumentation to translated application SP writes. Records separate CPSR modes;
native firmware instructions and exception bank switches are outside this scope.
Four host tests cover untouched reservations, mode separation, disabled output,
existing evidence preservation and invalid destinations. A linked-helper symbol
check ensures the QEMU archive was rebuilt, rather than merely relinking stale
objects. The initial op_helper stdio conflict was corrected by placing the helper
in helper.c; the first stale-archive build is not runtime evidence.
HP39g+ Direct completes full UI pixel/resource/return gates in three runs:
baseline, a temporary control reserving 4096 untouched bytes, and tracing disabled.
Independent checks retain identical memory reports (2424 touched stack bytes),
but SP excursions are 2424 and 4144 bytes. The reported deepest PC is verified
against the control ELF's `mov sp, r2` instruction. Disabled tracing creates no
trace. The control does not alter the shipped application source.
Evidence: `/work/oct30-stack-pointer/independent-verified.json`, retained traces,
runtime reports and control disassembly; drivers `research/oct30-stack-pointer-*.py`.
The follow-up is not submitted and does not establish six-model/Stock coverage,
complete stack bounds or whole-system peak memory admission.

The SP follow-up now has a maintained budget verifier and both Direct/Stock
UI workflow gates. CI artifacts retain raw JSONL traces and budget reports.
Eight observer/budget tests and five existing UI memory tests pass; Ruff,
ShellCheck and workflow structure checks pass. The gate rejects absent,
duplicate, truncated, invalid-mode, inconsistent-watermark and exhausted-stack
reports and removes stale success output. A fresh current-branch emulator
contains the linked helper; its UI HPC matches the earlier accepted local image.
All six Direct runs pass UI pixels, update timing, SP budget and return. Current
verifier replay checks all six stored cases and unchanged application/emulator
hashes. Each observes 2424 bytes of System-mode SP use. The original matrix
process continues into Stock; these six Direct cases are not a completed matrix.
Evidence: `/work/oct30-stack-pointer/matrix-independent-verified.json` and
`matrix-runtime.log`; runner `research/oct30-stack-pointer-matrix.py` and replay
`research/oct30-stack-pointer-matrix-audit.py`. Setup first rejected obsolete
firmware filenames before running any target; the corrected setup uses the
model profiles' `boot-49g+.bin` and `boot-50g.bin`. No new push or CI acceptance.

## 2026-10-30 — P=1 bank-exit recognition and Stock SP gate failure

Local, unsubmitted M8.0 recognition now covers the reviewed P=1 bank-exit
shape, including its replacement selector and consumed dispatch bytes.
P=0/P=1 unit regressions pass ASan/UBSan and ARM compilation/static
analysis. This does not restore an arbitrary prior bank, qualify startup
execution, or enable public storage mutation.

The maintained unit fixture follows the reviewed comparison order
(0,2,3,4,5,6,7,8,9,10,1), distinguishes entry/exit selectors, and
rejects each consumed unreadable nibble, callback stop, truncated exit,
body mismatch and absent matching test without changing output.
Host ASan/UBSan and ARM compile/static analysis pass locally; no push.
Artifacts: `/work/oct30-bank-exit/`; reproduction script:
`research/oct30-bank-exit-check.py`.

The Stock matrix stopped at HP39g+: execution/UI/return passed, but the
SP gate rejected the recorded User-mode application because it requires
System mode. Mode qualification and the remaining Stock cases are open.
The process is terminal, not waiting. The retained trace records modes
16 and 19; the gate requires 31. Six Direct passes remain valid; no
Stock SP acceptance is inferred. Runtime log and trace remain under
`/work/oct30-stack-pointer/`.

## 2026-10-30 — Explicit exit planning and shared-stack gate

Local, unsubmitted M8.0 planning now accepts explicit P=0/P=1 and retains
the existing P=0 entry point. Both-model original-interpreter comparisons
pass 32 P=1 page-map predictions and 96 unsupported-P rejection controls.
ASan/UBSan, ARM compile/analysis and current-source artifact checks pass.
This is mapping prediction, not arbitrary-bank restoration, startup
qualification or authorization for public storage mutation.

The maintained `alias_guards.py` runs 16 P=1 ROM entries per model
through the original ARM interpreter, checks return/P reset and compares
all 256 predicted page mappings. P=2/15/16 preserve plan output and emit
no dependencies. Existing P=0, overlay, alias and startup tests pass.
Reports and source hashes: `/work/oct30-bank-exit/plan-verified.json`.
PR #26 exact head `b8d38497` remains ten queued workflows/16 jobs.

SP use). The gate now combines the shared User/System SP bank, matching
bootstrap caller-mode preservation. Nine host tests and replay of all six
Direct cases plus HP39g+ Stock pass, including its nine lifecycle snapshots.
The remaining five Stock cases have resumed; their acceptance stays open.
The original failed gate/log is retained. Replayed artifacts retain
application/emulator hashes; no failed runtime was replaced.
Proof: `/work/oct30-stack-pointer/matrix-user-mode-verified.json`;
remaining Stock runner: `research/oct30-stack-mode-resume.py`.
Shared-bank transition and overflow regressions pass. Exception-stack
and whole-system peak coverage remain outside this local result.

Delivery: PR #26 now points to `af7d7e8b`, including functional
`84fa1a70`. Push and remote head readback succeeded. Pre-push `b8d38497`
had ten queued workflows/16 jobs. New-head CI was not polled; no merge
or M8.0 acceptance is claimed. Full tracked-file quality and strict
docs passed before push.

## 2026-10-30 — Read caller-qualified predicted mappings

`hpclang_rpl_stock_view_mapped` reads through a stable caller-owned
256-page array without changing native mappings. The live reader and
mapped reader share the same physical SRAM/immutable-ROM bounds.
Invalid pages, mutable Flash/MMIO, stale descriptors and invalid
arguments preserve the output. Caller retains plan dependencies,
exclusive lifetime and distinct mapping IDs; this is not a resolver
policy or complete reference guard.

Maintained unit tests exercise different live/predicted maps, every
logical page boundary, descriptor invalidation and unchanged live
page words. ASan/UBSan and ARM compilation/static analysis pass.
Static analysis uses the existing stock-view exclusion for intentional
fixed hardware address reads; no new checker exclusion was introduced.
Saved-state replay covers 17 maps per HP49g+/HP50g model: each has
15,360 successful nibble comparisons, 2,048 rejected reads and 1,024
page selections differing from the live map. Inputs remain unchanged.
Proof/source hashes: `/work/oct30-mapped-view/snapshots-verified.json`.
This is local validation, not a new device execution or submitted CI.

## 2026-10-30 — Device mapped-read integration in progress

The maintained ROM-bank probe now feeds each accepted P=0 plan and
16 P=1 exit plans into the mapped reader (32 plans per launch). It
checks both end bytes of every logical page against direct physical
SRAM/immutable-ROM reads, rejects unsupported pages, and checks the
complete 0xc60-byte native state remains unchanged. Successful return
requires all plan/read checks; this is still read-only prediction.
The fresh application and all six launchers build; eight ARM analyses
pass. Independent rebuild matches all 16 delivery artifacts; the
main frame remains 1064 bytes below the 2048-byte gate. Temporary
rebuild output was removed. Two-model 14-case Stock matrices run in
`/work/oct30-mapped-view/`; no runtime acceptance is claimed yet.

Current UI gate independently replays 8/12 cases: six Direct and
HP39g+/HP39gs Stock, including 17 lifecycle snapshots. HP40gs is live.
Proof: `/work/oct30-stack-pointer/matrix-user-mode-independent-verified.json`.
PR #26 af7d7e8b: eight queued/two pending workflows, 16 queued jobs.
PR #28 8849b85f: six successful/two queued workflows; 300 successful,
one skipped, five running, 49 queued jobs. Neither is fully accepted.

## 2026-10-30 — Clarify UI implementation versus remaining acceptance

Rechecked the frozen M8.2/M8.3 contracts: M8.2a/b/c and the original
sketch review are checked; M8.3 reusable controls, default renderer,
independent backend/theme and keyboard/surface adaptation are checked.
Current UI implementation files have no local changes against the
submitted observer branch. The current roadmap had misleadingly
listed reusable controls/theme independence as remaining work. It now
separates implemented functionality from the still-open smallest-target
memory/update-cost, whole-application resource/lifecycle, six-model
low-memory/return and follow-up CI acceptance. No criterion is removed
and neither UI milestone is marked complete.

M8.0 mapped-reader Stock matrices each passed native and
native-new-message cases and continue on the same live processes.
PR #27 exact head 5d5195dc has four successful/six queued workflows,
138 successful/230 queued jobs; no complete CI acceptance yet.

## 2026-10-30 — Complete local UI SP matrix

The UI SP follow-up is locally complete and prepared for PR #28.
All six Direct and six Stock UI/SP/return cases pass; independent replay
checks all 79 lifecycle snapshots, pool/artifact budgets and unchanged
application/emulator identities. Shared User/System stack use is
2424–2432 bytes of 8192. Nine host tests and full source-quality/strict
docs checks pass. The untouched 4 KiB control detects 4144 bytes while
the watermark stays 2424. CI, native/exception stacks and whole-system
peak admission remain open.

Complete proof: `/work/oct30-stack-pointer/matrix-user-mode-independent-verified.json`.
All Direct and HP39-family Stock cases observe 2424 bytes; HP48/49/50
Stock observe 2432 bytes. Original gate failure and trace are retained.
The replay originally tried to recreate an immutable lifecycle report;
it now recomputes and compares the retained report instead. Final
`--require-complete` replay passes 12/12 and 79 snapshots. No skipped
model, changed application or relaxed stack limit was used.
Pre-push PR #28 audit: exact 8849b85f, six successful/two queued
workflows, 309 successful/one skipped/six running/39 queued jobs.
M8.0 mapped-reader matrices have passed native, new-message,
missing-message, remove and detach cases on both models; they remain live.

UI delivery `79a5fe36` was pushed to PR #28 and the remote head verified.
The preceding exact-head CI was audited before push; new-head CI was
not polled. The nine observer/gate tests are included by the existing
Python unittest discovery. Full tracked-file format/Ruff/ShellCheck
and strict docs passed before push. No merge or UI milestone completion.

## 2026-10-30 — Complete mapped-read device matrix; C data-target composition

The mapped-reader application passes all 14 call/return cases on both
models. Independent `/work/oct30-mapped-view/verified.json` checks
28 post-call markers, 18 original/ten rewritten returns, 36 unchanged
Flash states and 16 independently reproduced artifacts. Every launch
requires 32 P=0/P=1 plan/read checks and unchanged native state.

Separately added `rpl-bank-target.c` joins the actual bank planner to
bounded object-span decoding and a reader for subsequent graph work.
It requires Stock source callbacks over the same captured view,
distinct mapping IDs and a nonzero-switch ACPTR; source-edge and
exclusive-lifetime qualification remain caller obligations. Plan and
payload reads retain mapping-qualified dependencies; output publishes
only after successful parsing. EXECUTION edges are rejected.

Initial real-state comparison resolved 26/40 targets; 14 were blocked
by immutable-only reads. A separate bounded mutable-Flash data reader
now checks identity descriptors on each read and emits no Flash
commands. Immutable-ROM identification stays unchanged. All 40 HOME
targets now match prior independent spans/banks and every payload
nibble matches the saved physical bytes, including 14 mutable-Flash
targets. Outside-object reads preserve output; all 40 execution edges
remain unsupported. Inputs are unchanged. Evidence/source hashes:
`/work/oct30-bank-target/targets-verified.json`.

Registered the new runtime sources and host test in CMake. Composition
unit tests use an isolated planner stub; the saved-state test uses
the real planner and identified ROM. ASan/UBSan, CTest and ARM compile/
analysis pass, including final Flash nibble bounds, callback errors,
stale descriptors, mapping collisions and unchanged failed outputs.
This newer resolver was not part of the completed device artifact;
its device validation, full graph policy and execution closure remain
open. These changes are local/unsubmitted and do not enable edits.

## 2026-10-30 — C data-target device integration started

The updated Stock probe walks actual HOME ACPTR tables, resolves their data
objects through the C planner/reader, reparses their bounded spans, checks the
first out-of-object read, and rejects execution edges. It requires mutable
Flash coverage and preserves the captured native state. The working image
passes ten ARM analyses; an independent temporary build reproduces all sixteen
delivery artifacts and is removed afterwards. Main stack frame: 1064 bytes.
Evidence: `/work/oct30-bank-target/reproduction.json`. HP49g+ and HP50g each
pass the first native call/return case; remaining cases are running, not accepted.
The independent audit now explicitly binds the new resolver, Flash data reader,
code decoder and profile to the reproduced sources. No public edits are enabled.

Exact submitted-head CI audit: UI #28 `79a5fe36` has twelve queued workflows
and twenty queued materialized jobs. Migration #27 `5d5195dc` has four successful,
five queued and one running workflow; 159 successful, 205 queued and four
running jobs. Neither branch is accepted or merged by this audit.

## 2026-10-30 — UI all-PC stack-region observation

Added an optional `HPCLANG_X50NG_STACK_REGIONS` observer and translator opt-in
in the UI follow-up worktree. Unlike the application-PC filter, it records
translated SP writes by ROM and launcher instructions. Fixed-size host storage
separates 32 CPU modes and 4096 address regions; output records extrema, their
PCs and write counts. Zero/end-of-address-space values and boundary crossings
remain visible. Independent opt-in, application-trace coexistence, native PCs,
mode separation, boundary crossings and output failures are covered by four
new host tests; all thirteen stack-observer tests pass, as do Ruff and strict
docs. Disabled instrumentation emits no helper calls unless the existing
application observer is enabled. Guest code and memory are unchanged.

A freshly prepared emulator passes HP39g+ Direct UI/LCD/return checks and the
existing application stack gate using the unchanged `gated-app` image. Nine
mode/region groups are retained, including stage-region SP extrema
`0x0131d3b0–0x0131dff8` and application SP use of 2424 bytes. Native boot and
runtime assignments are included; extrema must not be interpreted as a single
stack when the region contains multiple stacks or initialization phases.
Evidence and artifact hashes: `/work/oct30-stack-regions/direct-verified.json`.
This is local/unsubmitted. Stock runtime integration, implicit mode-bank changes,
non-translated writes, stack-reservation bounds and whole-system peak admission
remain open. No milestone is closed by this diagnostic.

## 2026-10-30 — Direct launcher stack bound reconciliation

Independent `direct-stage-budget.json` binds the raw region trace, tested image,
ELF, launcher layout, Direct runner and settled-return result. The requested
30-page pool places the stack top at `0x0131e000`; observed SP reaches
`0x0131d3b0`, using 3152 of 4096 bytes including eight saved-entry bytes.
The deepest PC resolves to `tinf_getbits` in the linked stage1 decompressor.
This validates the observed Direct workload only. HP39g+ Stock all-PC tracing
is running separately; portal/native/exception stacks and full peak admission
remain open. Evidence directory: `/work/oct30-stack-regions`.

## 2026-10-30 — Stock all-PC observation and stage reconciliation

HP39g+ Stock UI, LCD, application SP, pool and settled-return gates pass with
the optional all-PC observer and unchanged application image. Eight CPU-mode/
region groups include native firmware assignments; the application uses 2424
bytes. Independent reconciliation verifies both pool snapshots (34 stage pages
plus two native workspace pages) and the linked stage ELF: stage SP use is
3152/4096 bytes, deepest in `tinf_getbits`, matching the Direct workload.
Evidence: `/work/oct30-stack-regions/stock-verified.json` and
`stock-stage-budget.json`. These are observed-workload bounds, not complete
native/exception-stack or whole-system admission. Full tracked-source format,
Ruff and ShellCheck pass for both the UI and data-target worktrees; their
temporary normalized source trees are removed. No milestone is closed.

## 2026-10-30 — UI update-cost regression ceilings

The maintained verifier previously accepted any positive unsaturated frame/input
timing. It now enforces 100,000/5,000 microsecond ceilings for the fixed nine-frame,
34-input-edge workload. These common limits retain margin above the existing
six-model Direct/Stock observations (50,416/1,708 maximum); they do not certify
hardware key-to-pixel latency, which includes scheduling/queued input. Failures
require investigation rather than automatic ceiling increases.
Reports retain the raw timing SHA-256, maxima, limits and sample counts; stale
passing output is removed before validation. Direct CI now uploads the report;
Stock's existing JSON glob already includes it. Six verifier tests, Ruff,
Actionlint and strict docs pass. Twelve retained timing records pass via
/work/oct30-ui-update-budget/verified.json, without changing original inputs.
This is local saved-evidence validation only, not a fresh device run, submission,
CI acceptance or M8.2/M8.3 completion. Whole-application resource bounds remain.

UI update-cost delivery 4bcd3fb6 was pushed to PR #28 after the exact preceding
a181a6d2 audit (two successful/ten queued workflows; 23 successful/two running/
133 queued jobs). New-head CI was not polled. This submits the prior local
saved-evidence/negative-test validation; it does not constitute CI acceptance.

## 2026-10-30 — Current status consolidation

Historical UI branch roadmap replaced by the shared compact status. These are superseded observations, not current acceptance.

## hpclang roadmap

Current checkpoint: 2026-10-30. **M8 is incomplete; only M8.1 is accepted complete.**
Docker/WSL is restored. Earlier ID1701 two-model reservation retests pass guarded
recovery, repeat restart, absent recovery and 16 rejection cases per model.
Supported ID769 reservation matrices now pass on both models; full startup
safety and M8.0 remain incomplete.
Accepted main: `3b77453a` (resource snapshots #20, guarded dispatch/origin foundations #25, native catalog/HOME and Port0 fixes #24, physical spans #23, return roots and M0–M7 overview #22, SD Reset #15 and opt-in formatting #17 accepted). Local passing tests, submitted CI, CI acceptance and
milestone completion are separate states. The [development board](https://github.com/maxmixalex/hpclang/issues/1)
tracks current tasks; its compact body now matches independent readback.

## Scope and retained requirements

Reach practical HPGCC application capability parity, then exceed it with one
LLVM-native SDK/ABI, owned services, modern C++, declarative C UI and cross-family
validation. M0–M7 provide the accepted foundation; they do not complete M8.

The previous roadmap and board snapshot are preserved in the
[frozen requirements/evidence archive](roadmap-history.md). **Every original
completion condition remains in force.** This page shortens status reporting;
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
| M8.0 Native Port 0/1/2 | Implemented in part; active mainline | Complete safe reference handling and movement, public library management and Port 1 edits; Port2 trusted recovery installation, authority lifecycle, safe startup and reclamation |
| M8.1 Installable SDK | **Accepted complete** | Preserve installed external C/C++ builds, relocatability, packaging and reproducibility |
| M8.2 Declarative C UI core | Implemented substantially; stage open | Complete whole-application resource/lifecycle acceptance and pending CI; original design reviewed, six host UI regressions pass locally |
| M8.3 Components/renderers | Implemented substantially; stage open | Complete reusable components, renderer/theme independence and six-model interaction/resource acceptance |

| M8.2 Declarative C UI core | Declaration, layout, input and effects implemented; design reviewed; stage open | Smallest-target memory/update-cost and whole-application resource/lifecycle acceptance; pending follow-up CI |
| M8.3 Components/renderers | Reusable controls and renderer/theme independence implemented; stage open | Complete six-model low-memory, resource-budget and clean-return acceptance; pending follow-up CI |
| M8.4 HPGCC source adapters | SD Reset #15, opt-in formatting #17 and async/KOS tone gates #25 accepted; stage open | Complete retained historical application/API coverage, documented migrations and pending branch acceptance |
| M8.5 Modern C++/migration | Implemented in part; stage open | Complete ownership/error/lifetime contracts, migration tooling/guidance and public downstream examples |
| M8.6 Applications/release | Stage open | Nontrivial integrated apps, clean SDK use, cross-family resource/return checks, documentation and release acceptance |

Detailed stage contracts are preserved under [M8 stages](roadmap-history.md#m8-stages).
UI must retain the user's declarative C design: nested ordinary C declarations,
stable keyed identity, controlled inputs, explicit asynchronous state and
revision-driven canvas. A superficially similar imperative API is not completion.

## Current work: M8.0 mainline and independent M8.5 tooling

## Current work: M8.0 mainline and independent UI/C++ acceptance

The mainline remains safe movement and execution-reference coverage for native
library management and Port1 edits, followed by Port2 trusted recovery
installation, authority lifecycle, safe startup and reclamation. Sound
compatibility is independent.

M8.5 migration checker `b59fb56d` is submitted in draft PR #27; ten workflows
and sixteen currently materialized jobs are queued. Local full relocated-SDK
validation now passes external C/C++ builds, all six model-specific Notebook
builds, three HP39 Aplet variants and 517 byte-identical release outputs.
Five focused tests and full formatting/static/documentation checks also pass.
A local installed API-contract guide now documents results, versioned outputs,
owners/views and exit behavior; relocated links and its ARMv4T C11 example pass.
This is not CI acceptance or completion of M8.5; remaining ownership/application
migration acceptance is still required.

M8.2/M8.3 UI return-capacity gate `8849b85f` is submitted in draft PR #28;
eight workflows and twelve materialized jobs are queued. It checks native free capacity and largest-block
recovery after settled return. Fifteen tests, all 79 retained snapshots across
six models, the actual CI commands and strict docs pass locally. This is not a
new emulator run or complete physical-memory admission; whole-application
resource acceptance remains open.

CI follow-up `fce14d73` is submitted in draft PR #29; ten workflows and sixteen
materialized jobs are queued. The failing #26 server lacks the previously tested retransmission pause. The exact downloaded CI binary fails the NAK-turnaround regression;

M8.5 Port C++ `3b06b8c0` is submitted in PR #14 on allocation parent
`97d5ba74` (PR #13). Both await CI acceptance. The latest #14 audit has two successful, two running
and six queued workflows. #13 had five successful, one running, five queued and
one cancelled workflow: only its Gallery evidence publisher was cancelled by
a higher-priority waiting publisher. That job was rerun; attempt 2 is pending.
Neither branch is accepted.
`97d5ba74` (PR #13). Both await new-head CI acceptance: #13 has twelve queued workflows and
\#14 has ten. No completed new-head acceptance is claimed.
All six Direct/six Stock Object Basics runs pass; live Port owners are exercised
on classic Stock models and other contexts require ENOSYS. All six Stock UI
budget/allocation/release/lifecycle gates also pass. Independent replay checks
79 lifecycle snapshots, six image budgets and six release outcomes against
unchanged application/emulator hashes. The installed SDK gate reproduces 517
outputs; the parent independently reproduces fifteen UI delivery files.
Parent integration retains Aplet identity and retry-pacing checks; eighteen
host tests, lint and strict docs pass. The publisher queue fix is locally checked.
Previous #13 CI retains one cancelled publisher; #14 retains cancelled gates.
Remote acceptance, whole-application peak admission and M8.5 completion remain open.

Local M8.5 `cooperative_timer` owns a movable, noncopyable polling schedule
with chrono durations and no allocation/IRQ. Real C/C++ timer tests pass
ASan/UBSan. Installed/relocated SDK validation passes, reproducing 549 outputs
and all six model launchers plus three HP39 Aplet variants. System-services
integration passes all six Direct emulator cases; independent replay confirms
source/artifact identities, timer calls, input pixels and settled returns.
Stock execution remains in progress. Five host/ARM source configurations pass the maintained analyzer;
eight analyzer-tool tests pass. The Move-checker exception is confined to two
fixtures deliberately testing the documented empty moved-from state. The
standalone example runtime fixture now builds with the installed SDK, preserving
its main and checking output progression and elapsed time. Execution is queued
behind the live Stock process and requires its complete matrix plus independent
audit to pass first; HP39g+ and HP39gs runtime/return checks pass so far.
Changes remain local and M8.5 open.

M8.5 migration tools and API guide `5d5195dc` are submitted in draft PR #27;
CI has four successful, five queued and one running workflow; 159 jobs pass, 205 are queued and four run. Checker head `b59fb56d` passed the full relocated
SDK gate, six model-specific Notebook builds, three HP39 Aplet variants and 517
byte-identical release outputs. The later guide/header-comment follow-up passes
installation/relocation, links, strict ARMv4T C11 example compilation and docs.
Remaining ownership/application migration acceptance is still required;
this submission does not complete M8.5.

M8.2/M8.3 UI stack/return-capacity gate `a181a6d2` is submitted in draft
PR #28; ten workflows are queued/two pending and twenty jobs are queued.
The pre-push audit of preceding `79a5fe36`
found twelve queued workflows and twenty queued materialized jobs. The branch
checks application SP and native free-capacity recovery after settled return,
and adds optional native/launcher SP diagnostics. Local evidence below does
not replace CI acceptance or whole-application resource admission.
M8.2/M8.3 stack, return-capacity and update-cost gates `4bcd3fb6` are submitted
in draft PR #28. The preceding `a181a6d2` audit found two successful and ten
queued workflows; 23 jobs passed, two ran and 133 queued. New-head CI was not
polled in the submission turn. The branch checks application SP, native capacity
recovery and fixed-workload processing ceilings, with optional ROM/launcher SP
diagnostics. Local evidence does not replace CI or whole-application acceptance.

The UI SP follow-up `79a5fe36` is submitted in PR #28; CI acceptance is pending.
All six Direct and six Stock UI/SP/return cases pass; independent replay
checks all 79 lifecycle snapshots, pool/artifact budgets and unchanged
application/emulator identities. Shared User/System stack use is
2424–2432 bytes of 8192. Nine host tests and full source-quality/strict
docs checks pass. The untouched 4 KiB control detects 4144 bytes while
the watermark stays 2424. CI, native/exception stacks and whole-system
peak admission remain open.

The optional all-PC SP observer in `a181a6d2` separates CPU modes and 1 MiB stack
address regions, including ROM/launcher assignments. Thirteen host tests, Ruff,
strict docs and a fresh emulator build pass. HP39g+ Direct UI/return and the
existing application SP gate pass on the unchanged application; additional
stage-region observations span `0x0131d3b0–0x0131dff8`. Independent
image/pool reconciliation measures 3152/4096 bytes for this Direct stage
stack, deepest in image decompression. HP39g+ Stock UI/return also passes;
reconciliation against its observed 34-page stage pool measures the same
3152/4096-byte stage stack. Full source quality checks pass. Native-stack
bounds and full peak admission remain open.

The M8.2/M8.3 update-cost gate submitted in `4bcd3fb6` caps the UI workload at
100 ms/frame and 5 ms/input edge. All twelve retained six-model Direct/Stock
timing records pass (maxima 50.416/1.708 ms); six verifier tests include exact
limits, over-limit failures and stale-pass removal. Ruff, Actionlint and strict
docs pass. This is saved-evidence revalidation, not new device execution or a
hardware latency guarantee. Whole-application resource acceptance remains open.


CI follow-up `fce14d73` is submitted in draft PR #29; four workflows pass and six are queued; 126 jobs pass, one is skipped, five run and 243 are queued. The failing #26 server lacks the previously tested retransmission pause. The exact downloaded CI binary fails the NAK-turnaround regression;
a fresh build with the isolated patch passes. Original packet CRC checks pass
at the host capture point; loss inside the emulator/device remains unproven.
The local replay with original CI payload/assets/emulator and only the server
replaced passes application execution, 52 keyboard frames and settled Stock
return. No failing remote gate is waived; the initial packet-loss cause remains
unproven.

M8.0 local follow-up `9e220d9b` captures library-configuration read dependencies;
sanitisers, ARM analysis and both-model maintained regressions pass. It is not
part of submitted head `6a582958` and does not qualify startup execution.

PR #26 now includes the accepted resource-snapshot mainline, unified bank
planning, bounded live Stock readers, continuation mapping checks and startup
configuration regressions. Head `6a582958` is submitted for CI and is not yet
accepted; its local Stock and maintained regression evidence is recorded below.

M8.0 head `21e0822e` is submitted in PR #26, including bounded mapped
reads and C banked data-target resolution. CI has eight queued/three pending
workflows and eighteen queued jobs. The exact
preceding head `af7d7e8b` had eight queued/two pending workflows and sixteen
queued jobs at the pre-push audit. Both fourteen-case Stock matrices pass
locally, with 28 return markers, 36 unchanged Flash states and sixteen
independently reproduced artifacts. Ten ARM analyses, source quality and
strict docs pass; the main frame remains 1064 bytes. Complete graph/execution
policy and public mutation integration remain open.

A local transition planner now composes page-map and guarded CPU-return
predictions from one P context and exclusive snapshot, publishing only after
both succeed. Both maintained ROM regressions pass: 60 combined P=0/P=1
comparisons and 240 whole-output failure controls, alongside 896 varied-CPU
comparisons. Capture retains 296 nibble dependencies and rejects pending
interrupts or P mismatch. Unit sanitizers and ARM checks pass; the combined
entry uses a 208-byte frame. Interrupt execution, continuation qualification
and production integration remain open.


M8.0 follow-up `9e220d9b` captures library-configuration read dependencies;
sanitisers, ARM analysis and both-model maintained regressions pass. It is included
in this delivery, but does not qualify startup execution.

PR #26 now includes the accepted resource-snapshot mainline, unified bank
planning, bounded live Stock readers, continuation mapping checks and startup
configuration regressions. Previous head `6a582958` failed CI; this delivery
adds the verified workspace fix and return-state checks, and awaits CI acceptance.

Local planner tests cover ROM identity, code/selector/routing/geometry guards,
full bank effects and unchanged switch-body physical mappings. Original-handler
comparisons, failure-output preservation and forty controlled HOME payload
resolutions pass; forty separate execution obligations remain open. The previous
live-reader build passed 28 Stock cases. The latest continuation-check build
now also passes all 28 cases locally: independent audits confirm every saved
planning witness, 18 original/ten fixture-rewritten returns, 36 unchanged Flash
snapshots and sixteen reproduced artifacts. Eight ARM analyses pass. This is
local validation; the planner follow-up still needs remote CI acceptance.

Complete execution roots and CONFIG semantics, production exclusive integration,
public library operations and Port1 edits remain open. ROM identity and a valid
predicted data mapping alone do not authorize mutation. Detailed tests, counts,
artifact identities and historical limitations are retained in the validation
history below.

| Work | Verified state | Remaining gate |
| --- | --- | --- |
| Native references and libraries | #25 accepted; #26 follow-up submitted. Guarded TEMP lookup and masked roots pass 304 controlled return cases/480 rejections, sanitizer/API checks and ARM builds. The corrected register-root build passes all 28 HP49g+/HP50g Stock call/catalog cases, with source/artifact hashes and unchanged Flash independently checked. This exercises default RPL3; explicit RPL4 masks retain host/controlled-fixture coverage only. | Complete launcher/opaque/banked provenance, full handler semantics, RAM continuations across exhausted-stack collection, library configuration/public management and a production banked-reference guard for Port1 replace/remove |
| Port0 growth / HOME snapshots | #24 fixes pass 54 six-model lifecycle phases and ten HP49g+/HP50g native library cases locally; sanitizers, ARM analysis, package checks and strict docs pass | Accepted in #24; retain lifecycle regressions |
| Port2 supported binding 769 | Both HP49g+ and HP50g pass guarded/repeated/absent recovery and all 16 rejection cases per model; independent saved-state checks pass | Complete trusted installation, authority lifecycle, safe startup and reclamation |
| Explicit recovery ID | Local primary `4c0f6044`, delivery `2dcb4aa5`; 73 recovery tests and Ruff pass on both; generated witnesses match retained native packages | Accepted in #25. HP49g+ used the preceding harness, HP50g continuation uses the explicit-ID helper |

Guarded ID769 tests retain 23,900 user elements. Earlier complete two-model
matrices used ID1701. Fourteen configured Stock libraries precede supported
ID769 among 59 lower-ID catalog entries in both saved fixtures. Their mapped
configuration objects are now resolved; IDs 226, 227 and 229 lie in mutable user
Flash, outside immutable-ROM identity coverage. Their execution dependencies
still require qualification. Maintained tests cover this baseline and the Stock

Flash, outside immutable-ROM identity coverage. Their configuration bodies invoke `0x7709`. All six ordinary-Stock executions
add the expected HOME record and preserve catalog/Flash/child/sentinel/stack;
current C traversal recognizes the resulting references. Startup execution,
bank-switch calls and allocation effects still require qualification. Maintained tests cover this baseline and the Stock
launcher fixture, which adds ARMToolbox 275: 60 entries, 15 configuration roots
and a fourth mutable-Flash configuration. Passing these checks does not prove startup safety.
All prior artifact-specific evidence and limitations are retained in
[M8 validation history](m8-validation-history.md).

Submitted M8.0 planning `84fa1a70` accepts explicit P=0/P=1 and retains
the existing P=0 entry point. Both-model original-interpreter comparisons
pass 32 P=1 page-map predictions and 96 unsupported-P rejection controls.
ASan/UBSan, ARM compile/analysis and current-source artifact checks pass.
This is mapping prediction, not arbitrary-bank restoration, startup
qualification or authorization for public storage mutation.
The mapped reader submitted in `21e0822e` consumes caller-qualified predicted
pages without installing them. Unit sanitizers, ARM checks and both-model
saved-state physical-read comparisons pass. The device probe now checks
32 P=0/P=1 plans per launch with unchanged native state; both 14-case Stock
matrices pass. Independent audits confirm 28 return markers, 36 unchanged
Flash snapshots and 16 reproduced artifacts.
The C data-target resolver submitted in `21e0822e` joins planning, bounded reads
and object spans, including observed mutable-Flash data. All 40 saved HOME
targets resolve and their execution edges remain rejected. Unit/ARM checks
pass. The device build passes ten ARM analyses and reproduces sixteen
delivery files byte-for-byte; its main frame remains 1064 bytes. Both
models pass all fourteen Stock cases. Independent replay verifies 28
return markers, 36 unchanged Flash states and sixteen reproduced
artifacts, binding the new resolver/reader sources. Full source quality
passes. CI acceptance and complete graph/execution policy remain open.

## Pending delivery

| PR / head | State |
| --- | --- |
| #26 / `6a582958` | **CI failure, not accepted:** HP39g+ Stock runtime failed before payload entry while fetching packet 57. Audit: 228 successful, twenty running, 129 queued, one skipped and one failed job; seven successful/three queued/one running workflows. Earlier `bdeb3227` passed eleven workflows (379 successful jobs, two conditional skips). Historical HP39g+ pre-entry Kermit failure remains unexplained. |

| #26 / `21e0822e` | Submitted; eight workflows queued/three pending and eighteen jobs queued. Bounded data-target resolution passes both-model Stock matrices and local quality gates. Remote acceptance remains open. |
| #26 previous head / `6a582958` | **Five failed jobs retained:** HP39g+ runtime/console pre-entry transfer, plus three HP49g+/HP50g relocation jobs across push/PR runs. Final pre-push audit: 370 successful, one skipped, five failed, three running and one queued job; nine successful, one running and one queued workflow. The workspace fix passes all 28 local call/return cases. HP39g+ packet-loss origin remains unproven; no failing gate is waived. |
| #25 / `752b8999` | **Accepted and merged as `3c484673`.** All eight workflows pass: 355 successful jobs and one intentionally skipped PR publisher. Push evidence publication succeeded. |
| #24 / `6ff8a1e9` | **Accepted and merged as `fee4e4b9`.** All 12 workflows pass: 390 successful jobs; two PR evidence publishers intentionally skipped. Follow-ups are tracked below. |
| #21 / `969ade88` | **CI accepted and merged into #20 as `1ce01859`.** Seven workflows pass: 319 successful jobs and one conditional PR evidence-publisher skip. This does not complete M8.2/M8.3 or accept the parent branch. |
| #18 / `439339b1` | **Three failed jobs remain unresolved.** HP49g+ Direct system-services fails (recorded PWM IRQ `0x46417b03`). HP40gs UI and HP39g+ notebook stall in pre-entry payload transfer. All 3,539 audited data/ACK/NAK frames pass length/sequence/CRC checks at the socat capture point; final device Timeout frames have invalid sequence fields but valid CRCs. Root causes remain unproven. |
| #20 / `4f2ce605` | **Accepted and merged as `3b77453a`.** All twelve workflows pass: 390 successful jobs and two conditional publisher skips. Resource snapshot delivery does not complete M8.2/M8.3. |

Accepted deliveries: #25 merged as `3c484673` (355 successful jobs, one conditional publisher skip); #24 merged as `fee4e4b9` (390 successful jobs, two conditional publisher skips); #22 merged as `038b0f41` (354 successful jobs, two skipped),
\#23 as `f806b299` (373 successful jobs, one skipped). The earlier #24 head
`0e68b3b1` failed eight jobs: four insufficient Stock-growth reservations and
four oversized test snapshots. All eight saved states were investigated; the
current submitted head contains both fixes. A separate publisher cancellation
was caused by a higher-priority pending request, not accepted as a passing job.

Next: complete execution-reference coverage
and public library/Port1 operations; inspect outstanding CI before delivery and
accept only proven gates. Continue Port2 installation/startup/reclamation within
M8, and retain every M8.2–M8.6 requirement above.


Timer Stock HP39 family completed: HP39g+/39gs/40gs all pass original runtime, settled-return and physical-input gates. Independent runtime-audited.json verifies nine Direct/Stock cases with unchanged source/artifact hashes and the ARM timer call present. HP48gII is now running. Status consolidation preserves M0–M7 and stage contracts unchanged; all three maintained documentation copies pass strict Zensical build.

Local timer implementation committed as e0f167de (13 files); no push. Exact preceding remote head 3b06b8c0175e8528ed568f0b9abb325ce2e7f21c audit: two successful/three running/five queued workflows; 106 successful/eleven running/254 queued jobs, no failed or cancelled jobs. Complete audit retained in research/oct30-timer-prepush-ci.json. Local code and SDK/test documentation are committed separately from current-status/history edits. Stock and queued example sessions remain active.

Timer system-services matrix completed with exit 0: all six Direct and six Stock cases pass. Independent audit reports complete=true, twelve cases, unchanged source/artifact identities, ARM timer call present, original input-pixel gates and settled returns. Evidence: /work/oct30-timer-cpp-device/runtime-audited.json. Session 57664 then started the installed example Direct matrix; HP39g+ passed and remaining cases are running. This is local emulator evidence, not CI or hardware acceptance.

Installed example session 57664 completed with exit 0. All six Direct cases pass the unchanged example main under an external observer: strictly increasing stdout tick progress ending at five, at least five seconds elapsed, success return and settled emulator return. Independent replay validates every report, original source/ELF/HPC hashes and the real example call in disassembly. Evidence: /work/oct30-timer-example/runtime-audited.json. Standalone Stock and physical hardware coverage are not claimed. Final preceding-head audit: three successful/two running/five queued workflows, 122 successful/ten running/239 queued jobs, no failed/cancelled jobs.

Timer delivery pushed to PR #14 as d3e27922, including implementation e0f167de and consolidated status/evidence. PR title/body and remote head read back. No new-head CI poll or merge in the submission turn. The prior-head audit and all local gates above remain distinct from remote acceptance.
## Delivery and evidence policy

Before each push, inspect the preceding push's exact-head CI and investigate
failures. Do not poll newly pushed CI in the same turn or merge incomplete gates.
Private saved-state/ROM interpreter checks supplement full Stock tests; they do
not establish hardware behavior or complete milestone acceptance.

Keep M0–M7 summaries and their acceptance links on this page. Keep this page concise. Put reproducible checks in tests and link their reports
from the relevant PR. Keep historical evidence in the frozen archive; do not
append per-turn experiment narration to the roadmap or board. Record only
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

## 2026-10-30 — SDK migration documentation delivery

PR #27 `f960876e` removes obsolete pending-acceptance claims for formatting and
KOS sound, whose implementation files match accepted commits 88aae022 and
3c484673. Strict documentation passes after preserving the branch roadmap
snapshot and resolving its history anchor. This is documentation delivery, not
new runtime validation. Prior exact head 583f38e6 has two successful/five queued
workflows and ten successful/78 queued jobs, none failed or cancelled. New-head
CI was not polled in the submission turn; M8.5 remains incomplete.

## 2026-10-30 — UI allocation failure matrix

Local commit 9a95726b expands renderer allocation failure injection to 131x64
and 131x80, each with 2/4/16 levels. Every failed construction preserves an
existing nonempty accepted image and allocation count; immediate successful
recreation/destruction restores the baseline. Normal declaration/layout/render/
copy checks zero allocation attempts, including rejected attempts. GCC ASan/UBSan
passes ui, ui_surface and ui_surface_alloc; changed C formatting passes.
This is host regression evidence, not whole-device peak memory or native-stack
acceptance. The commit is local and unpushed. Exact-head CI audit records are
research/oct30-independent-ci-26.json and research/oct30-independent-ci-28.json;
both still have unfinished gates and no failed/cancelled jobs.

## 2026-10-30 — Maintained launcher-stack verifier

Local 8c473f80 adds optional --stage-stack verification to the Stock UI gate.
It binds observed shared-bank launcher SP assignments to the actual native
pool, layout and payload; missing/malformed/duplicate traces, adjacent-region
crossings and exhausted reservations reject without leaving a stale report.
Six memory-verifier tests, Ruff/format and strict docs pass. Existing HP39g+
Stock trace replays at 3152/4096 bytes after verifying original runtime input
hashes and normal settled return; this is not a new device execution. Evidence:
/work/oct30-stack-regions/maintained-stage-gate-replay.json. Native/exception
stack bounds, system allocation peaks and six-model stage-trace coverage remain
open. Neither this commit nor 9a95726b has been pushed.

## 2026-10-30 — Stock stage-stack matrix started

Started five remaining models serially with the existing UI artifact and
all-PC observer; HP39g+ retains its independently rechecked prior trace. Runner:
research/oct30-stage-stack-matrix.py; evidence /work/oct30-stage-stack-matrix.
The active HP39gs emulator/process was observed live; no new pass is claimed.
The matrix requires original UI/SP/pool gates, maintained stage-stack gate and
normal settled return, with artifact/emulator/Kermit/assets hashes retained.

PR #13 publisher retry 124134000902 is terminal cancelled with no steps. GitHub
annotation confirms a higher-priority waiting ci-evidence-publisher request.
It is not a project-test failure or acceptance; repeated immediate retry is
deferred. Exact-head audits remain in research/oct30-independent-ci-*.json.

## 2026-10-30 — Deferred verifier cleanup during active matrix

A tested CLI stale-report cleanup patch is preserved in `research/oct30-stage-cli-cleanup.patch` for application after the active matrix; the verifier source remains identical to the run-start hash.
The added CLI regression proves a failed earlier UI gate removes an old stage
pass report; all seven memory tests passed with that patch. Both edited files
were then restored to their committed versions, and every active-run input hash
was independently rechecked unchanged. This patch is not committed or submitted.
The existing matrix process remains live; do not restart it.

## 2026-10-30 — UI allocation and stage-gate delivery

Pushed c59528cc to PR #28 with 9a95726b allocation rollback tests and 8c473f80
optional launcher-stack gate. Prior exact head 4bcd3fb6 has two successful/eight
queued workflows and sixteen successful/126 queued jobs, no failure/cancellation.
Ruff, strict docs and whitespace checks pass. New-head CI was not polled.
The live five-model Stock matrix still uses the original immutable verifier
source; the separate tested CLI cleanup patch remains deferred. No stage or
new device pass is inferred from submission.

## 2026-10-31 — Stock HP39gs stage acceptance and publisher queue repair

The existing serial matrix completed HP39gs: original UI/pool/application-SP
gates and normal settled Stock return pass, with launcher SP 3152/4096 bytes.
Inputs match their recorded hashes; report: /work/oct30-stage-stack-matrix/verified.json.
The same process continues HP40gs; remaining models are not claimed complete.

Draft PR #30, bfddd250, adds queue: max to both ci-evidence-publisher jobs.
GitHub documentation supports up to 100 waiting jobs with serial execution and
cancel-in-progress false. Both YAML structures pass. Actionlint 1.7.12 lacks
this new keyword; only that exact diagnostic was excluded to check the rest.
No test gates changed. Prior remote PR #28 c59528cc audit has four queued
workflows/six queued jobs, none failed/cancelled. New PR #30 CI not polled.
Existing cancelled runs retain old definitions and remain unaccepted.

## 2026-10-31 — Independent HP39gs/HP40gs stage audit

Both fresh Stock runs pass independent replay: UI pixels/themes/fonts, low-memory
reconstruction, application SP 2424/8192, launcher SP 3152/4096, observed pool
35 pages and normal settled return. Frame/input maxima are 14398/610 us and
19036/854 us respectively. Runtime inputs and retained evidence hashes match.
Auditor: research/oct31-stage-stack-matrix-audit.py; partial report in
/work/oct30-stage-stack-matrix/partial-independent-audit.json. Its default full
mode rejects the incomplete five-model matrix without producing acceptance.
Same session continues HP48gII, then HP49g+/HP50g. This is partial local
validation, not CI acceptance or whole-system memory/native-stack completion.

## 2026-10-31 — Completed Stock stage matrix and missing migration CI

The five-model matrix terminated successfully. Independent full audit passes
HP39gs/HP40gs/HP48gII/HP49g+/HP50g with original UI, pool, application-SP,
launch-stack and normal settled-return gates. All stage observations are
3152/4096 bytes; application SP is 2424 or 2432/8192. Previous HP39g+ evidence
is retained separately. Full audit: /work/oct30-stage-stack-matrix/independent-audit.json.
After process completion, applied deferred CLI stale-pass cleanup as local
b15ad2ff: seven regression tests, Ruff and normalized source formatting pass.
No new hardware/native-exception-stack or whole-system peak claim is made.

PR #27 f960876e had zero automatic check runs due docs-only path filters.
Manually dispatched quality/runtime/storage/objects/gallery/FatFs; all six
confirmed queued (41087137996, 41087144988, 41087152004, 41087159812,
41087167665, 41087174489). Core runtime has no workflow_dispatch, so that
current-head coverage remains open. No documentation deployment was requested.

## 2026-10-31 — Manual core validation entry submitted

PR #30 head 97d9eb46 adds workflow_dispatch to Core runtime. The unchanged job
has no push/PR-only event dependencies; Actionlint passes without exclusions.
This follows the docs-only PR #27 head having no automatic core check or manual
entry. The PR also retains publisher queue: max from bfddd250. Prior exact head
had four queued workflows/eight queued jobs, none failed/cancelled. New-head CI
was not polled after push. Mainline integration and PR #27 core coverage remain
open; no existing test, threshold, permissions or publishing policy was removed.

## 2026-10-31 — Migration Quality timeout and targeted retry

PR #27 exact head f960876ec9a57d2de8ef75dce30aa62f57438500 was audited
with all job pages. Before retry: 25 successful, three running, 148 queued
and one cancelled job. Quality job 124171152266 (run 41087137996) is
terminal cancelled. Its annotation reports the 20-minute execution limit;
recorded lint, format, analysis and cleanup steps report success. This does
not establish a successful workflow or explain the timing discrepancy.
No newer Quality run exists on the branch. A targeted job rerun was accepted
(HTTP 201); acceptance remains pending. PR #30 exact-head audit reports
16 successful, eight running and 157 queued jobs, with no failed/cancelled
jobs. Full audit records: research/oct30-independent-ci-27.json and -30.json.
No push or merge was performed.

## 2026-10-31 — C++ migration digit separators

Local migration commit 6d312ad5 fixes a reproduced false negative: two numeric
constants such as `1'000` and `2'000` caused intervening calls to be hidden as
a character literal. Preprocessing-number recognition now preserves those
diagnostics. All seven checker tests pass in the independent container venv,
including numeric bases, fractions/exponents, suffixes, literals, comments and
diagnostic positions. Ruff lint/format pass with cache disabled for the read-only
mount; git whitespace checks pass. Installed-SDK/runtime matrices were not rerun.
The fix is not pushed. Quality retry 124251710102 was confirmed queued.

## 2026-10-31 — Installed migration regression delivery

Commit a785c7e4 extends the maintained installed-SDK checker gate with C++
digit separators. Fresh CMake installation, relocation to a path containing
spaces, expected diagnostic categories, check-mode exit status and unchanged
external source all pass. Temporary installation was removed. Ruff and strict
documentation pass. This targeted gate does not rerun the complete ARM matrix.
Before submission, exact remote f960876e audit reports one successful/five
queued workflows; jobs: 29 successful, three running and 145 queued. No current
failed/cancelled jobs; earlier Quality timeout remains recorded above.

## 2026-11-04 — CI configuration acceptance and migration integration

PR #30 head 97d9eb46 passes four workflows, 181 jobs and two intentionally
skipped PR evidence publishers. Reviewed three-line diff and mergeable head;
merged as dfb3ee874f3861a56da2117833f3f225ee8053ea. Live queue behavior is not
claimed from skipped publishers. Migration branch integrates this exact change
as 22802c34. Prior migration head 3d126411 passes two workflows/all 19 jobs.
PR #14 has seven successful workflows/337 successful jobs/one skip; parent #13
currently returns zero runs, so parent acceptance cannot be re-established.
PR #28 has 195 successful jobs and one cancelled publisher; annotation confirms
queue replacement, no executed steps. Targeted rerun requested for 124311891341.
Reports: research/nov04-independent-ci-{14,27,28,30}.json. Batch audit terminated
on missing #13 runs; no complete new audit is claimed for #26 or #19.
Docker Desktop and existing development container restored; venv executable
is present. No new environment or duplicate validation process was created.

## 2026-10-31 — UI stage follow-up delivery validation

Before delivery, audited previous remote head c59528cc: four queued workflows,
six queued jobs and no failures/cancellations. Seven memory regression tests,
Ruff without a read-only mount cache, strict documentation and whitespace checks
pass. b15ad2ff clears stale stage reports before earlier CLI gates can fail.
The completed five-model Stock matrix and independent audit are retained above;
this delivery does not claim native/exception bounds or milestone completion.

## 2026-10-31 — Stock UI launcher-stack CI integration

The Stock UI workflow now enables the all-PC stack-region observer, removes
prior trace/report files before launch, requires --stage-stack verification and
uploads the raw JSONL alongside existing JSON reports. This promotes the locally
validated launcher reservation check to a recurring six-model CI gate.
Actionlint and four observer unit tests pass; the retained five-model Stock
matrix independently replays successfully. No fresh device run is claimed.
Prior remote e0581c5d has four queued workflows/six queued jobs, no failures
or cancellations. Native/exception bounds and full UI resource acceptance remain open.

### 2026-10-31 implicit ARM stack-bank observations

Local `2cdc9584` adds opt-in `HPCLANG_X50NG_STACK_BANKS` observations at
the emulator's actual bank switch, before loading the incoming r13. Incoming
and outgoing ranges remain separate per mode pair; differences are not stack
usage. Existing traces and guest state are unchanged. Seventeen observer tests,
Ruff and C formatting pass. A fresh emulator builds and HP39g+ Direct UI passes
existing pixel, heap, stack and settled-return gates with 13 observed mode pairs.
Evidence: `/work/oct31-stack-banks/direct-verified.json`. Stock validation is
still running in session 26738. Remote cca560e0 has one queued workflow and
two queued jobs; the local follow-up is not pushed. Reservation bounds,
phase/mapping-aware native-stack accounting and full UI acceptance remain open.

Local follow-up `a751d712` enables bank-switch capture for Stock UI CI, clears
old traces, requires nonempty output after execution and uploads the raw JSONL.
Actionlint passes. This captures evidence; it does not assert stack reservations
or replace resource-budget verification. Stock validation remains active and
neither local follow-up has been pushed.

The original Stock process completed successfully. Independent replay verifies
Direct/Stock input identities, trace structure and hashes, observed IRQ entry
and exit, UI pass, and settled return. Direct records 13 mode pairs; Stock
records 11. Evidence: `/work/oct31-stack-banks/independent-audit.json`.
Before submission, exact remote cca560e0 has one queued workflow/two queued
jobs with no reported failure or cancellation. No native/exception reservation
bound or whole-system peak admission is claimed.
## 2026-10-30 — PR26 HP39g+ runtime transfer failure and retry pacing

PR26 head `6a582958`, run 41024016583, job 123960548578 fails before application
entry: host-gate-failed, no PASS/return, zero payload keyboard frames, PC 0x44c4.
Directory transfer completed; payload send-window 57 stalled for 90 seconds,
with three NAKs and repeated identical retransmissions. All 1,668 audited data
and short ACK/NAK packets have valid length, sequence and CRC at socat. The
final device Timeout packet has a valid CRC but an invalid sequence field.
Evidence: `research/oct30-pr26-runtime-packet-audit.json` and downloaded artifacts
under `research/oct30-pr26-hp39-runtime-failure`. This does not locate the fault
inside the device/emulator or prove a native runtime regression.

The current mainline omitted `ckermit-resend-pacing.patch`, previously tested
on the still-unaccepted pacing branch. An isolated follow-up now applies it
and its PTY regression: retransmissions honor configured SET SEND PAUSE before
updating the RTT timestamp and sending the unchanged packet. Both the older
local server and the exact downloaded failing CI server fail the turnaround
negative test; a freshly compiled patched server passes the entire PTY suite.
Logs, binary and input hashes: `/work/oct30-kermit-retry`. Ruff and ShellCheck
pass. Existing x50ng cache keys already include the build script and all Kermit
patches, so this change invalidates the stale server bundle.
A replay under `/work/oct30-pr26-runtime-replay` uses exact CI application and
assets/emulator with only the Kermit executable replaced; it is still running.
Neither this diagnosis nor local protocol success waives remote CI failures.

The replay completed with exit 0: application PASS, all 52 keyboard frames
checked by the maintained harness, normal return and four settled-return
observations. Original CI asset files compare byte-for-byte; the final status,
input hashes and retained keyboard montage hash are recorded in
`/work/oct30-pr26-runtime-replay/verified.json`. Individual keyboard frames are
removed by the maintained harness after its count check and montage creation.
This local result supports delivery of the pacing correction, not acceptance
of #26 or proof that it explains every original packet-loss event.

### Historical PR18 transport/environment delivery

The following records precede accepted #29; its retransmission fix is now on main. The remaining environment-entry change still requires current CI.

Pacing-branch CI follow-up (local): failed job 121168675610 at fb7dd394
reports Direct HP39gs watchdog result 0x46417b03. Its saved log and artifact
12600331275 retain the failure; that compound assertion alone does not prove
a unique cause. Commit 6074ccaf carries the existing deadline-aware wait and
first-failure diagnostics from c5b88cab. Runtime and Kermit code are unchanged.
All 18 Direct normal/exit/_Exit and six Stock immediate-exit cases pass on all
six models; queue 55984 exits zero. Independent replay checks all 24 unique
saved results, exact summary identity, settled return and payload hashes.
Evidence: /work/oct26-kermit-watchdog/final-audit.json. The reused build mirror
matches all 4031 audited inputs, including the materialized font archive's LFS
SHA-256. Pinned formatting passes. This is local validation, not remote acceptance.
Before this follow-up push, previous #21 has four queued checks; #18 retains
the same failed job alongside incomplete jobs. #13/#14/#15/#17/#20 remain
incomplete; #19's two checks pass but its base conflicts. Review:
research/oct26-conditional-prepush-ci.json. Do not poll newly triggered CI;
M8 remains open.

M8 transfer reliability delivery (local acceptance): Kermit retransmissions now
honor configured SEND PAUSE before sampling the RTT timestamp. A real PTY
regression rejects the previous bundled server and passes with the patch,
including repeated NAK turnaround, byte/CRC identity and the existing timeout,
dropped/delayed ACK, Init-Info and subsequent-file checks. Local setup-runtime
also accepts -- command to inherit bundled tools/libraries; four regressions,
Ruff, ShellCheck and strict docs pass. Existing CI exports remain unchanged.

Using the exact failed CI 40175276034 notebook payload and matching emulator,
explicitly patched Kermit passes HP39gs transfer, three Stock launches, settled
return and independent notebook pixels (queue 35554 exits zero). Evidence:
/work/oct26-notebook-paced/report.json and server-sha256.txt. System-Kermit
control also passes; this proves local acceptance, not elimination of every
intermittent CI stall. Remote transport acceptance and broader M8 remain open.


### 2026-11-04 PR18 remaining environment-entry delivery

Submitted 0390e023 integrates accepted main into PR18. The remaining functional
diff is setup-runtime.sh command execution with the portable PATH/library
environment; runtime, watchdog and Kermit retry-pacing sources match main.
Four real subprocess tests verify literal arguments/status, CI exports, missing
bundled tool rejection and invalid syntax. Ruff, normalized-shell ShellCheck,
strict docs and diff checks pass. The prior-head remote API returns no runs
(research/nov04-pr18-previous-ci-unavailable.json); historical failed jobs remain
unresolved evidence. New-head CI was not polled during submission.

### Original filesystem gate historical delivery notes

The following records precede the accepted merge of #15; its dependency is now satisfied. PR #19 itself remains unaccepted.

Filesystem gate parent synchronization: PR #19 now includes parent #15 at
ca1baf2b. The only conflicts were competing documentation additions; both
filesystem and accepted HPGCC3 graphics evidence are retained. All runtime
files match #15 and all four filesystem gate sources match the previously
Quality-passed 74da9cf3. The merge remains dependent on #15 and its own CI;
older local/submission checkpoints below are historical. M8 stays open.

Original HPGCC2 filesystem delivery (local): pinned example2/example3 sources
build through one relocated installed SDK, with explicit migration diffs and
all-six-model launcher packaging. HP49g+/HP50g Direct and Stock runs pass file
operations, real blocking input, settled return and independent raw FAT checks.
Stock five-frame and Direct six-frame ROM/package-derived console pixel checks
pass on both models, with nine corruption/missing/font negatives rejected.
This gate depends on the protected SD Reset boundary in PR #15 (179b6c23).
Other models have packaging evidence only; multiple volumes and physical-device
acceptance remain open. Caller-supplied original archives/ROMs are not shipped.
Evidence: /work/oct26-fsystem-fixed{,-runs} and oct26-fsystem-console-*.json.

Before submission, reviewed previous #18: checks queued; #13/#14 pending, #15
incomplete. #17 has newly failed system-services Direct jobs: retained result
artifacts show 0x46417b03 on HP40gs/HP48gII/HP49g+ and 0x46417b8e on HP50g.
Those match old fixture failure paths but do not independently prove the root
cause; #17 lacks the deadline/diagnostic correction submitted in #13/#14.
Logs and JSON are retained under research/oct26-format-ci-failures and
research/oct26-ci-121*.log. Remote acceptance of these branches remains open.


### 2026-11-04 Current filesystem SDK and Direct validation

PR19 6a905dfa passes a fresh source-SDK installation, both pinned original
HPGCC2 applications and all six launcher packages. The temporary SDK was
removed after building. Inputs/build report: /work/nov04-fsystem-current-sdk.
Three application HPC payloads match earlier native evidence; launcher binaries
differ, so current runtime checks are required. Both HP49g+/HP50g Direct cases
pass settled return and independent packaged-font console pixels. Current Stock
cases are running in /work/nov04-fsystem-native (session 8642); no full current
acceptance. The first private driver selected the wrong Direct font; after its
terminal verifier failure, the correct newrpl_font6_menus.S was used to replay
retained pixels without rerunning the completed application.

Notebook resource matrix now independently verifies HP39g+/HP39gs/HP40gs
(touched stack 1544, reserved heap peak 9460 bytes each) and HP48gII
(touched stack 1904, reserved heap peak 9924 bytes). Two models remain. This
is the startup/ON workload only; the existing independent-resource-audit.json
records artifact identities and each actual RW/heap capacity.


### 2026-11-04 Notebook resources and original filesystem matrices complete locally

Notebook startup/ON resource/pixel/settled-return gates pass all six Stock models.
Independent audit: /work/nov04-notebook-resources-matrix/independent-resource-audit.json.
Touched-stack/allocator-reserved heap peaks are 1544/9460 bytes on HP39 models,
1904/9924 on HP48gII, and 1912/13660 on HP49g+/HP50g. Observations include
test instrumentation; save/export peaks, untouched stack reservations, native
firmware and launcher RAM remain outside this workload. Verifier formatting
after the sealed run preserves its Python AST; original verifier and both hashes
are retained in research/nov04-notebook-{validated-verifier.py,format-equivalence.json}.
Resource verifier negatives, ARM static analysis and source format/lint pass.

PR19 current installed SDK passes both original source builds and six-model
packaging. Both HP49g+/HP50g Direct and Stock executions pass, with independent
22-frame console checks, settled returns and raw Stock FAT inspection. Audit:
/work/nov04-fsystem-native/independent-audit.json; script
research/nov04-fsystem-final-audit.py. Current-head CI remains pending; these
results do not complete M8.4 or establish physical-device behavior.
Retry-pacing delivery: `fce14d73` pushed in draft PR #29 after auditing and
investigating preceding CI failures. New-head CI was not polled this turn.

## 2026-10-30 — Installed public API conventions

The M8.5 guide `docs/sdk/api-conventions.md` documents service-specific results,
errno handling, versioned output initialization, failure-safe output replacement,
C++ owner/view/lexical-guard distinctions, close errors and exit behavior. Public
object-store iterator declarations now state 1/0/-1 results and output/name rules,
matching the existing implementation. The guide is linked from Getting started,
migration and navigation and installed with the SDK. It does not freeze pending
UI names or imply cross-version object/layout compatibility. The obsolete note
claiming opt-in formatting still awaited remote acceptance was removed.

Strict docs pass. Actual CMake installation and prefix relocation preserve the
new guide byte-for-byte; installed navigation links resolve, and its complete
C11 example compiles for ARMv4T with Wall/Wextra/Werror. Temporary installation
and build directories are removed. Evidence: `/work/oct30-api-contracts-installed.json`.
This documentation/header-comment change adds no runtime behavior; the prior
517-output full SDK result remains separately scoped to `b59fb56d`.

CI audit: #26 `6a582958` has 228 successful/twenty running/129 queued/one skipped
and one failed job (the previously investigated HP39g+ runtime transfer).
\#27 and #29 each have ten queued workflows/sixteen materialized queued jobs;
\#28 has eight queued workflows/twelve materialized queued jobs. No new failure
was found and no branch was accepted.

M8.5 delivery: guide follow-up `5d5195dc` pushed to existing PR #27 after the
preceding exact-head audit; new-head CI was not polled in this submission turn.


## 2026-10-30 — Port C++ integration and second PR26 failure

The local PR14 merge preserves the native-allocation parent PR13 and accepted
main resource snapshots. Combining `--artifact` with `--native-release` had
skipped the latter through an `elif`; independent dispatch and a combined-CLI
regression retain both gates. Eight UI verifier tests and Ruff pass. GCC
ASan/UBSan tests `port` (including the real C++ owner fixture), `native_allocation`
and `pool_checkpoint` pass. The first Clang configuration failed because the
container lacks its host ASan runtime; that environment failure is retained in
`/work/oct30-port-cpp-integration/clang-environment-failure.log`. GCC reused the
build directory with a fresh configuration. ARMv4T Object Basics links and strict
docs pass. Logs: `/work/oct30-port-cpp-integration/{unit,arm}.log` and
`/work/oct30-port-cpp-docs.log`. No merged emulator or full SDK result is claimed.

PR26 exact head `6a582958` audit now has two failed jobs. Job 123960552830 passed
Stock execution and original-interpreter verification, then failed in the
`native-missing-message/message-run` transfer before USB server readiness.
The saved emulator log reports `key=6 down=1 ready=1 sampled=0 pressed=1` and
`phase=input-not-sampled`. This is distinct from the HP39g+ packet-57 failure;
its root cause is not established. Downloaded evidence is retained at
`research/oct30-pr26-relocation-failure`, with the job log beside it. Neither
failure is waived. The original 88 native reference/control cases and preceding
native/new-message checks passed, but do not accept the remaining cases.


## 2026-10-30 — Reproduced first-run relocation abort

Audit of all six saved code-relocation CPU states rejects both missing-message
states (first execution and second launch); the other four return-state checks
pass. First-run PC is 0x10, CPSR 0x1d7, data fault status 0x15, fault address
0x53000000. The earlier key failure diagnosis described a secondary symptom.
`research/oct30-pr26-relocation-cpu-audit.json` retains each state result.

`research/oct30-pr26-relocation-replay.py` uses the original CI emulator/server,
application artifacts and archived missing-message package. A fresh Stock
baseline passes; first missing-message execution reproduces ARM abort locally,
before any second launch. Logs and states remain in
`/work/oct30-pr26-relocation-replay`; input hashes and CPU values are recorded in
`research/oct30-pr26-relocation-reproduction.json`. The recorded fault address
may be secondary to an earlier exception; the initial fault is not yet known.

The local code-relocation verifier now applies the existing Stock CPU-return
check after each producing run, before message/cache relaunch and at the initial
branch probe. An orchestration regression covers abort and undefined modes and
requires that no second transfer occurs; it and 47 recovery-verifier tests pass.
Ruff and formatting pass. This is a diagnostic/acceptance correction, not a
runtime fix, and does not accept PR26 or complete M8.0.


## 2026-10-30 — Relocation fixture stack collision and local correction

Original CI emulator/ELF payload identity was checked against retained
`/work/oct30-stock-plan-execution/app/e2e.hpc` (SHA256
326692cc6a7a25175129c14db47d6df92f5695d512712bfb0032829096418968).
A debugger breakpoint at the data-abort branch (`do_interrupt+622` in this exact
emulator) captures the first data abort at guest PC 0x28 in user mode, before the
ROM handler enters abort mode. Guest breakpoints then show a correct sbrk return
at 0x0122bf52 followed by a zero return address. The allocation starts at
0x0112e2f4, requests 0x28f8 bytes and ends at 0x01130bec, beyond the active
SP 0x011308f0. Clearing it overwrites live stack/return data. Logs remain in
`/work/oct30-relocation-abort-pc/run/emulator.log` and
`/work/oct30-relocation-return/guest.log`. Two earlier instrumentation attempts
were deliberately stopped: the common interrupt breakpoint perturbed USB timing,
and a source-line breakpoint resolved to the wrong optimized location. Neither
is validation evidence; their logs remain separately retained.

The mutually exclusive branch path was inlined into main, reserving 7408 bytes
before calling the 2096-byte native probe, already exceeding the 8192-byte ABI
stack reservation before further callees. Branch edit/guard/address tables now
live in a heap workspace released on every run result; allocation failure has an
explicit test failure code. Main's compiled frame is now 1064 bytes. The source
compile gate `-Wframe-larger-than=2048 -Werror=frame-larger-than` rejects the old
source and accepts the fix (`old-frame.log`, `new-frame.log`). This is a fixture
correction, not a claim that sbrk dynamically prevents arbitrary stack overflow.

ARM application and all six launchers build. The HP49g+ CI-derived baseline and
retained HP50g baseline both pass missing-message removal, catalog/reference
checks, normal return, second-launch message query and unchanged Flash. Both
also pass all 88 branch/control cases with the heap workspace. Results are under
`/work/oct30-relocation-workspace/{hp49gplus,hp50g,branches}`. Full fourteen-case
matrices continue under `full-hp49gplus` and `full-hp50g`; do not infer their
completion from these targeted results. Formatting and the compiler regression
pass. No new remote CI acceptance or milestone completion is claimed.


## 2026-10-30 — Port C++ full SDK gate and additional PR26 failures

Port C++ local integration `3ab04c07` passes the full maintained SDK gate:
installed/relocated external C/C++ (including the owner example), public ARMv4T
assembly checks, six model-specific Notebook builds, three HP39 Aplet variants,
incremental missing-output regeneration and rejected model configurations.
Two builds produce 517 byte-identical outputs. Log:
`/work/oct30-port-cpp-sdk-full.log`; runner:
`research/oct30-port-cpp-sdk-full.py`. Prepared reset assets were byte-checked
against the generator and a fresh hp2aplet host tool compiled; temporary SDK/tool
workspaces are removed by the test. This is local SDK validation, not CI or M8.5
acceptance. New Object Basics application/all launchers also build.

Six-model Direct/Stock owner verification is running under
`/work/oct30-port-cpp-integration/runner`, with application/emulator/server hashes
in `runtime-inputs.json`. The first local wrapper incorrectly enabled keyboard
progression for Object Basics, while runtime-suites.json specifies false. All
three HP39 payloads passed but that wrapper run failed; its log is retained as
`runtime-keyboard-config-failure.log`. The corrected wrapper reads the maintained
suite flag and reruns. Do not count the failed wrapper run as an accepted gate.
The runner uses the separately tested PR29 retry-pacing server; this dependency
is explicit in the input hash and is not remote CI acceptance.

PR26 exact-head audit: 341 successful, one skipped, four running, thirty queued
and four failed jobs. HP50g job 123960552981 in run 41024016583 has the same first
missing-message ARM-abort snapshot as HP49g+: PC 0x10, CPSR 0x1d7, fault address
0x53000000. Its artifact is `research/oct30-pr26-hp50-relocation-failure`.

Console job 123962113880 belongs to run 41024024226 (not 41024016583). The latter
run's passing console artifact was initially downloaded, identified by its
returned/PASS evidence, and retained separately as `hp39-console-pass-control`.
The correctly matched failure artifact is `research/oct30-pr26-hp39-console-failure`.
It stops before payload entry at packet 36: 90 seconds without acknowledged
progress, three NAKs and four resends. All 1218 checked captured data/ACK/NAK
frames pass; the terminal Timeout frame also has valid length/sequence/CRC.
The passing control has 2505 checked frames without failures. These host capture
results do not establish the source of packet loss or accept a failed gate.
Audits are `research/oct30-pr26-console-{packet-audit,pass-packet-audit}.json`.


## 2026-10-30 — Complete workspace-fix matrices and delivery preparation

Both `oct30-relocation-workspace-full.py` processes complete successfully: all
fourteen call/return cases per model. Independent audit checks all 28 post-call
markers, eighteen original and ten rewritten returns, all 36 saved Flash images
and normal CPU state after every producing/query phase. A fresh temporary build
reproduces sixteen release artifacts byte-for-byte, including HPC1, stage1,
metadata and six launcher pairs. Source/artifact manifests and final audit are
`/work/oct30-relocation-workspace/{reproduction,verified}.json`. Both baseline
paths are explicit: HP49g+ uses the CI-derived baseline; HP50g uses the retained
maintained baseline. No full startup or hardware qualification is inferred.

Full tracked-file format/Ruff/ShellCheck pass in a temporary LF-normalized tree;
logs are `/work/oct30-relocation-quality`. ARM static analysis of the changed
branch workspace allocation/use/release also passes. Strict docs pass. The
previous exact-head CI was inspected before delivery: 370 successful, one
skipped, five failed, three running and one queued job. Job 123962117215 in the
PR workflow repeats the HP50g missing-message second-launch failure; its log is
`research/oct30-pr26-hp50-relocation-pr-failure.log`. It is not a new accepted
result. All old failure evidence remains retained; HP39g+ transfer failures are
not waived by the relocation correction.

### 2026-10-30 — M8.5 merged UI resource gate execution

The Port C++ integration source remains `3ab04c07`. All six Direct Object
Basics runs and Stock HP39g+/HP39gs/HP40gs runs pass. The same live process
continues to HP48gII and then HP49g+/HP50g; no restart or six-Stock acceptance
is inferred. Inputs and runtime evidence remain in
`/work/oct30-port-cpp-integration`.

The merged UI application and freshly patched pinned x50ng build pass, using
`research/oct30-port-cpp-ui-build.py`; source hashes and the build log are in
`/work/oct30-port-cpp-ui`. The fresh emulator contains both native-allocation
and resource-snapshot capture support. `oct30-port-cpp-ui-run.py` exercises the
actual combined CI verifier arguments (`--pool --allocation --native-release
--artifact`) and separately checks lifecycle snapshots. The first HP48gII run
is active, not accepted. Verified existing firmware assets and the separately
tested PR #29 Kermit server are reused; this local dependency does not imply
remote acceptance of PR #29 or parent PR #13. Application ownership, whole-UI
acceptance and M8.5 completion remain open.

### 2026-10-30 — Port C++ full runtime matrix and first integrated UI pass

`oct30-port-cpp-runtime-audit.py` passes after the six Direct/six Stock runner
finishes. `/work/oct30-port-cpp-integration/runtime-verified.json` records twelve
Stock reports, settled returns, all target completion markers and unchanged
application/emulator/Kermit hashes. Direct JSON files were replaced by Stock
reports; Direct acceptance retains the per-target log and successful family
completion, not independent retained Direct JSON. The actual owner fixture
exercises move assignment, release/re-adoption, independent snapshot digests
and errno-preserving destruction on the three classic Stock models. Other
contexts explicitly require ENOSYS.

Fresh merged UI integration passes on HP48gII, including both artifact-budget
and native-release checks plus 14 lifecycle snapshots. Native release identifies
6164 released block bytes, including 20 metadata bytes. The snapshot report confirms observed capacity
returns to 12540 bytes and largest free block to 11516 bytes. This is sampled
allocator evidence, not complete physical peak admission. Reports are under
`/work/oct30-port-cpp-ui/{runner/build,snapshots/hp48gii}`.

Two local-wrapper setup errors remain archived: `capture-disabled-*` lacks
CI's pool/allocation capture flags; `missing-firmware` is an explicitly stopped
HP49g+ attempt that lacked the nested firmware directory. The wrapper now sets
both capture flags and checks the shared verified firmware file before launch.
It retains the HP48gII pass and resumes HP49g+ with identical application and
emulator hashes. Remaining UI models and parent #13 integration remain open.

### 2026-10-30 — Native allocation parent reconciled with accepted main

Local parent #13 merge `19e19700` integrates accepted `3b77453a`, retaining
the later Aplet identity and Kermit retry-pacing fixes absent from the current
Port C++ branch. Conflict resolutions match the tested combined UI verifier,
workflow arguments and emulator capture-header set; the CLI regression requires
both image-budget and native-release checks. Eighteen host tests, Ruff and strict
docs pass. A fresh UI build reproduces fifteen delivery files exactly, including
the application, result address, memory layout and six raw/wrapped launchers.
Core runtime, platform, UI and emulator harness source identity also matches the
currently tested C++ integration. The Kermit patch/build/regression files match
PR #29. Six actual HP39 Aplet identities and six mixed-application negatives pass.
Evidence: `/work/oct30-allocation-main-integration/{verified,aplet-verified}.json`.

The first integration audit was stopped before checks to correct its artifact
list and avoid re-reading unrelated generated font assets. Subsequent attempts
identified inherited Python formatting and an incorrect audit-only stage1 path;
those logs are retained as `format-failure.log` and `audit-path-failure.log`.
The final audit passes; temporary builds are removed. No failed attempt counts
as acceptance. Parent #13 remains local/unpushed, and C++ still needs its ancestry
integrated. Fresh combined UI gates pass HP48gII, HP49g+ and HP50g; HP39 runs
remain active. Neither the parent nor M8.5 is remotely accepted.

### 2026-10-30 — C++ parent ancestry integrated

Local C++ merge `ed93a9bd` includes parent `19e19700`. Git confirms the parent
is an ancestor and no changes from tested `3ab04c07` in runtime, platform,
public headers, CMake, examples, Object Basics/UI sources or their build and
emulator preparation tools. The only non-document additions are the parent's
Aplet preflight and Kermit patch/regression/build files. Their sources match
the validated parent. Eighteen host tests, LF-normalized Ruff checks and strict
docs pass (`/work/oct30-cpp-parent-merge.log`); Windows checkout CRLF caused an
initial format-only diagnostic, with no source formatting change required.

Fresh combined UI verification now also passes HP39g+. HP39gs remains live;
HP40gs is pending. `oct30-cpp-ui-final-audit.py` is prepared to independently
recompute all six budgets, native-release checks and lifecycle reports once
the actual runner finishes; it has not yet passed. Parent #13 and C++ #14
remain unpushed. Previous #14 CI retains 319 successes, one skip and fourteen
cancellations; cancelled gates are not accepted. #26 remains queued.

### 2026-10-30 — Preserve pending evidence publishers

GitHub check annotation for job 121289451878 (run 40208342087, parent head
`4a4b36bd`) states that a higher-priority waiting request for
`ci-evidence-publisher` cancelled it. The job had no runner or executed steps.
The retained API evidence is `research/oct30-publisher-cancellation.json`.

Parent commit `700be00e`, merged into C++ as `80fdda5f`, adds `queue: max` to
both Runtime and Font Gallery publisher concurrency groups, retaining
`cancel-in-progress: false` and single-writer serialization. Parsed YAML checks
both groups exactly. [GitHub's concurrency documentation](https://docs.github.com/en/actions/how-tos/write-workflows/choose-when-workflows-run/control-workflow-concurrency)
specifies up to 100 pending jobs instead of the default replacement of the
single pending job. Queue overflow can still cancel additional jobs; this
does not repair old cancellations or prove remote behavior before CI. No
application code changes. Fresh combined UI gates now pass HP39gs as well;
HP40gs remains active. Both delivery heads remain local and unpushed.

### 2026-10-30 — Complete combined UI matrix and delivery audit

The resumed UI runner finishes all six models. Independent audit
`oct30-cpp-ui-final-audit.py` recomputes 79 lifecycle snapshots, six linked
image budgets and native-release outcomes, including actual SRAM/Flash hashes
when an optional native block is present. Application and emulator hashes still
match the original run manifest. `/work/oct30-port-cpp-ui/independent-verified.json`
contains the final model reports. The first three-model reports survive the
local-wrapper corrections; neither invalid setup attempt is counted as a pass.

The Port C++ application/runtime/launcher/owner implementation remains identical
to tested `3ab04c07`; later ancestry and queue commits change transport checks,
publisher policy and documentation. Object Basics six Direct/six Stock, the
517-output installed SDK gate, sanitizer tests and ARM analysis retain their
recorded scope. Independent parent UI reproduction covers fifteen delivery files.
Before delivery, exact remote heads were inspected: #13 `4a4b36bd` has 371
successful, two skipped and one cancelled publisher job; #14 `492926e1` has
319 successful, one skipped and fourteen cancelled jobs. No cancelled gate is
accepted. New-head remote validation remains required, and M8 is incomplete.

### Saved startup configuration shape audit (2026-10-30)

The exploratory shape reader previously stopped at library 223 because its
configuration crosses a logical page. It now reads banked nibbles using the
retained per-page bank-switch maps, checks each entry's first physical address
against the inventory and verifies the unchanged input Flash digest. Both models
complete all fourteen configured roots. Libraries 226, 227 and 229 each contain
DOCOL, inline binary integer equal to the library ID, `0x7709`, and SEMI.
This focuses subsequent execution analysis on a shared entry; it does not prove
its effects, qualify startup or authorize Flash writes. Library 226's shape was
already known; this confirms 227 and 229 in both retained fixtures as well.
Evidence: `research/oct30-config-program-shapes.py` and container artifact
`/work/oct30-startup-config/program-shapes.json`. No product runtime change.

The follow-up runs the actual saved configuration bodies of libraries 226, 227
and 229 on both models in ordinary Stock. Each of six independent runs adds
exactly the expected existing HOME record again: `(226, 550234, 0)`,
`(227, 550264, 550249)` or `(229, 550294, 550279)`. Catalog and Flash are unchanged;
the child header, HOME sentinel and empty stack are checked. Six wrong-record
controls are rejected. Independent snapshot replay passes all six reports, and
the current C traversal recognizes 130 attachment edges;
130 unreadable null-field-nibble controls fail as required.
These tests establish ordinary attachment/reference behavior, not startup
safety, idempotence or complete execution-reference coverage. The copies run
from uploaded RAM; they do not prove execution from damaged Flash during boot.
Read-only ROM listings locate catalog lookup `0x843a`, indirect bank-switch call
`0x21c9e`, wrapper allocation `0x21840` and HOME insertion under `0x7719`.
Listings are exploratory and do not constitute a control-flow proof.
Evidence: `research/oct30-mutable-config-run.py`,
`research/oct30-mutable-config-audit.py`, container
`/work/oct30-mutable-config/independent-verified.json` and its six saved states.
No product runtime change or new CI submission is claimed.

### Application SP observation control (2026-10-30, local only)

The resource-observer worktree adds opt-in `HPCLANG_X50NG_STACK_POINTER`
instrumentation to translated application SP writes. Records separate CPSR modes;
native firmware instructions and exception bank switches are outside this scope.
Four host tests cover untouched reservations, mode separation, disabled output,
existing evidence preservation and invalid destinations. A linked-helper symbol
check ensures the QEMU archive was rebuilt, rather than merely relinking stale
objects. The initial op_helper stdio conflict was corrected by placing the helper
in helper.c; the first stale-archive build is not runtime evidence.
HP39g+ Direct completes full UI pixel/resource/return gates in three runs:
baseline, a temporary control reserving 4096 untouched bytes, and tracing disabled.
Independent checks retain identical memory reports (2424 touched stack bytes),
but SP excursions are 2424 and 4144 bytes. The reported deepest PC is verified
against the control ELF's `mov sp, r2` instruction. Disabled tracing creates no
trace. The control does not alter the shipped application source.
Evidence: `/work/oct30-stack-pointer/independent-verified.json`, retained traces,
runtime reports and control disassembly; drivers `research/oct30-stack-pointer-*.py`.
The follow-up is not submitted and does not establish six-model/Stock coverage,
complete stack bounds or whole-system peak memory admission.

The SP follow-up now has a maintained budget verifier and both Direct/Stock
UI workflow gates. CI artifacts retain raw JSONL traces and budget reports.
Eight observer/budget tests and five existing UI memory tests pass; Ruff,
ShellCheck and workflow structure checks pass. The gate rejects absent,
duplicate, truncated, invalid-mode, inconsistent-watermark and exhausted-stack
reports and removes stale success output. A fresh current-branch emulator
contains the linked helper; its UI HPC matches the earlier accepted local image.
All six Direct runs pass UI pixels, update timing, SP budget and return. Current
verifier replay checks all six stored cases and unchanged application/emulator
hashes. Each observes 2424 bytes of System-mode SP use. The original matrix
process continues into Stock; these six Direct cases are not a completed matrix.
Evidence: `/work/oct30-stack-pointer/matrix-independent-verified.json` and
`matrix-runtime.log`; runner `research/oct30-stack-pointer-matrix.py` and replay
`research/oct30-stack-pointer-matrix-audit.py`. Setup first rejected obsolete
firmware filenames before running any target; the corrected setup uses the
model profiles' `boot-49g+.bin` and `boot-50g.bin`. No new push or CI acceptance.

## 2026-10-30 — P=1 bank-exit recognition and Stock SP gate failure

Local, unsubmitted M8.0 recognition now covers the reviewed P=1 bank-exit
shape, including its replacement selector and consumed dispatch bytes.
P=0/P=1 unit regressions pass ASan/UBSan and ARM compilation/static
analysis. This does not restore an arbitrary prior bank, qualify startup
execution, or enable public storage mutation.

The maintained unit fixture follows the reviewed comparison order
(0,2,3,4,5,6,7,8,9,10,1), distinguishes entry/exit selectors, and
rejects each consumed unreadable nibble, callback stop, truncated exit,
body mismatch and absent matching test without changing output.
Host ASan/UBSan and ARM compile/static analysis pass locally; no push.
Artifacts: `/work/oct30-bank-exit/`; reproduction script:
`research/oct30-bank-exit-check.py`.

The Stock matrix stopped at HP39g+: execution/UI/return passed, but the
SP gate rejected the recorded User-mode application because it requires
System mode. Mode qualification and the remaining Stock cases are open.
The process is terminal, not waiting. The retained trace records modes
16 and 19; the gate requires 31. Six Direct passes remain valid; no
Stock SP acceptance is inferred. Runtime log and trace remain under
`/work/oct30-stack-pointer/`.

## 2026-10-30 — Explicit exit planning and shared-stack gate

Local, unsubmitted M8.0 planning now accepts explicit P=0/P=1 and retains
the existing P=0 entry point. Both-model original-interpreter comparisons
pass 32 P=1 page-map predictions and 96 unsupported-P rejection controls.
ASan/UBSan, ARM compile/analysis and current-source artifact checks pass.
This is mapping prediction, not arbitrary-bank restoration, startup
qualification or authorization for public storage mutation.

The maintained `alias_guards.py` runs 16 P=1 ROM entries per model
through the original ARM interpreter, checks return/P reset and compares
all 256 predicted page mappings. P=2/15/16 preserve plan output and emit
no dependencies. Existing P=0, overlay, alias and startup tests pass.
Reports and source hashes: `/work/oct30-bank-exit/plan-verified.json`.
PR #26 exact head `b8d38497` remains ten queued workflows/16 jobs.

SP use). The gate now combines the shared User/System SP bank, matching
bootstrap caller-mode preservation. Nine host tests and replay of all six
Direct cases plus HP39g+ Stock pass, including its nine lifecycle snapshots.
The remaining five Stock cases have resumed; their acceptance stays open.
The original failed gate/log is retained. Replayed artifacts retain
application/emulator hashes; no failed runtime was replaced.
Proof: `/work/oct30-stack-pointer/matrix-user-mode-verified.json`;
remaining Stock runner: `research/oct30-stack-mode-resume.py`.
Shared-bank transition and overflow regressions pass. Exception-stack
and whole-system peak coverage remain outside this local result.

Delivery preparation: functional commit `84fa1a70` passes full tracked-file
format/Ruff/ShellCheck and strict docs. Pre-push audit of `b8d38497` finds
ten queued workflows/16 queued jobs; no preceding CI acceptance is claimed.

Delivery: PR #26 now points to `af7d7e8b`, including functional
`84fa1a70`. Push and remote head readback succeeded. Pre-push `b8d38497`
had ten queued workflows/16 jobs. New-head CI was not polled; no merge
or M8.0 acceptance is claimed. Full tracked-file quality and strict
docs passed before push.

## 2026-10-30 — Read caller-qualified predicted mappings

`hpclang_rpl_stock_view_mapped` reads through a stable caller-owned
256-page array without changing native mappings. The live reader and
mapped reader share the same physical SRAM/immutable-ROM bounds.
Invalid pages, mutable Flash/MMIO, stale descriptors and invalid
arguments preserve the output. Caller retains plan dependencies,
exclusive lifetime and distinct mapping IDs; this is not a resolver
policy or complete reference guard.

Maintained unit tests exercise different live/predicted maps, every
logical page boundary, descriptor invalidation and unchanged live
page words. ASan/UBSan and ARM compilation/static analysis pass.
Static analysis uses the existing stock-view exclusion for intentional
fixed hardware address reads; no new checker exclusion was introduced.
Saved-state replay covers 17 maps per HP49g+/HP50g model: each has
15,360 successful nibble comparisons, 2,048 rejected reads and 1,024
page selections differing from the live map. Inputs remain unchanged.
Proof/source hashes: `/work/oct30-mapped-view/snapshots-verified.json`.
This is local validation, not a new device execution or submitted CI.

## 2026-10-30 — Device mapped-read integration in progress

The maintained ROM-bank probe now feeds each accepted P=0 plan and
16 P=1 exit plans into the mapped reader (32 plans per launch). It
checks both end bytes of every logical page against direct physical
SRAM/immutable-ROM reads, rejects unsupported pages, and checks the
complete 0xc60-byte native state remains unchanged. Successful return
requires all plan/read checks; this is still read-only prediction.
The fresh application and all six launchers build; eight ARM analyses
pass. Independent rebuild matches all 16 delivery artifacts; the
main frame remains 1064 bytes below the 2048-byte gate. Temporary
rebuild output was removed. Two-model 14-case Stock matrices run in
`/work/oct30-mapped-view/`; no runtime acceptance is claimed yet.

Current UI gate independently replays 8/12 cases: six Direct and
HP39g+/HP39gs Stock, including 17 lifecycle snapshots. HP40gs is live.
Proof: `/work/oct30-stack-pointer/matrix-user-mode-independent-verified.json`.
PR #26 af7d7e8b: eight queued/two pending workflows, 16 queued jobs.
PR #28 8849b85f: six successful/two queued workflows; 300 successful,
one skipped, five running, 49 queued jobs. Neither is fully accepted.

## 2026-10-30 — Clarify UI implementation versus remaining acceptance

Rechecked the frozen M8.2/M8.3 contracts: M8.2a/b/c and the original
sketch review are checked; M8.3 reusable controls, default renderer,
independent backend/theme and keyboard/surface adaptation are checked.
Current UI implementation files have no local changes against the
submitted observer branch. The current roadmap had misleadingly
listed reusable controls/theme independence as remaining work. It now
separates implemented functionality from the still-open smallest-target
memory/update-cost, whole-application resource/lifecycle, six-model
low-memory/return and follow-up CI acceptance. No criterion is removed
and neither UI milestone is marked complete.

M8.0 mapped-reader Stock matrices each passed native and
native-new-message cases and continue on the same live processes.
PR #27 exact head 5d5195dc has four successful/six queued workflows,
138 successful/230 queued jobs; no complete CI acceptance yet.

## 2026-10-30 — Complete local UI SP matrix

The UI SP follow-up is locally complete and prepared for PR #28.
All six Direct and six Stock UI/SP/return cases pass; independent replay
checks all 79 lifecycle snapshots, pool/artifact budgets and unchanged
application/emulator identities. Shared User/System stack use is
2424–2432 bytes of 8192. Nine host tests and full source-quality/strict
docs checks pass. The untouched 4 KiB control detects 4144 bytes while
the watermark stays 2424. CI, native/exception stacks and whole-system
peak admission remain open.

Complete proof: `/work/oct30-stack-pointer/matrix-user-mode-independent-verified.json`.
All Direct and HP39-family Stock cases observe 2424 bytes; HP48/49/50
Stock observe 2432 bytes. Original gate failure and trace are retained.
The replay originally tried to recreate an immutable lifecycle report;
it now recomputes and compares the retained report instead. Final
`--require-complete` replay passes 12/12 and 79 snapshots. No skipped
model, changed application or relaxed stack limit was used.
Pre-push PR #28 audit: exact 8849b85f, six successful/two queued
workflows, 309 successful/one skipped/six running/39 queued jobs.
M8.0 mapped-reader matrices have passed native, new-message,
missing-message, remove and detach cases on both models; they remain live.

UI delivery `79a5fe36` was pushed to PR #28 and the remote head verified.
The preceding exact-head CI was audited before push; new-head CI was
not polled. The nine observer/gate tests are included by the existing
Python unittest discovery. Full tracked-file format/Ruff/ShellCheck
and strict docs passed before push. No merge or UI milestone completion.

## 2026-10-30 — Complete mapped-read device matrix; C data-target composition

The mapped-reader application passes all 14 call/return cases on both
models. Independent `/work/oct30-mapped-view/verified.json` checks
28 post-call markers, 18 original/ten rewritten returns, 36 unchanged
Flash states and 16 independently reproduced artifacts. Every launch
requires 32 P=0/P=1 plan/read checks and unchanged native state.

Separately added `rpl-bank-target.c` joins the actual bank planner to
bounded object-span decoding and a reader for subsequent graph work.
It requires Stock source callbacks over the same captured view,
distinct mapping IDs and a nonzero-switch ACPTR; source-edge and
exclusive-lifetime qualification remain caller obligations. Plan and
payload reads retain mapping-qualified dependencies; output publishes
only after successful parsing. EXECUTION edges are rejected.

Initial real-state comparison resolved 26/40 targets; 14 were blocked
by immutable-only reads. A separate bounded mutable-Flash data reader
now checks identity descriptors on each read and emits no Flash
commands. Immutable-ROM identification stays unchanged. All 40 HOME
targets now match prior independent spans/banks and every payload
nibble matches the saved physical bytes, including 14 mutable-Flash
targets. Outside-object reads preserve output; all 40 execution edges
remain unsupported. Inputs are unchanged. Evidence/source hashes:
`/work/oct30-bank-target/targets-verified.json`.

Registered the new runtime sources and host test in CMake. Composition
unit tests use an isolated planner stub; the saved-state test uses
the real planner and identified ROM. ASan/UBSan, CTest and ARM compile/
analysis pass, including final Flash nibble bounds, callback errors,
stale descriptors, mapping collisions and unchanged failed outputs.
This newer resolver was not part of the completed device artifact;
its device validation, full graph policy and execution closure remain
open. These changes are local/unsubmitted and do not enable edits.

## 2026-10-30 — C data-target device integration started

The updated Stock probe walks actual HOME ACPTR tables, resolves their data
objects through the C planner/reader, reparses their bounded spans, checks the
first out-of-object read, and rejects execution edges. It requires mutable
Flash coverage and preserves the captured native state. The working image
passes ten ARM analyses; an independent temporary build reproduces all sixteen
delivery artifacts and is removed afterwards. Main stack frame: 1064 bytes.
Evidence: `/work/oct30-bank-target/reproduction.json`. HP49g+ and HP50g each
pass the first native call/return case; remaining cases are running, not accepted.
The independent audit now explicitly binds the new resolver, Flash data reader,
code decoder and profile to the reproduced sources. No public edits are enabled.

Exact submitted-head CI audit: UI #28 `79a5fe36` has twelve queued workflows
and twenty queued materialized jobs. Migration #27 `5d5195dc` has four successful,
five queued and one running workflow; 159 successful, 205 queued and four
running jobs. Neither branch is accepted or merged by this audit.

## 2026-10-30 — C data-target device matrix complete locally

Both HP49g+ and HP50g pass all fourteen Stock call/return cases with mandatory
HOME data-target parsing, bounded-read and execution-edge rejection checks.
Independent `/work/oct30-bank-target/verified.json` validates 28 post-call
markers, eighteen original/ten rewritten returns, 36 unchanged Flash states
and sixteen byte-identical rebuilt artifacts. The audit explicitly checks the
new resolver, Flash data reader, code decoder and profile against reproduced
source identities. Ten ARM analyses, main-frame budget (1064 < 2048) and full
source format/Ruff/ShellCheck pass. This local result does not enable public
Port1 edits or close graph/execution qualification, startup safety or M8.0.

## 2026-10-30 — Bank-program CPU and return-slot prediction

Original-ROM experiments with distinct return cells showed that RTN clears
the consumed slot, correcting the initial assumption that all eight cells
survive. Added `hpclang_rpl_bank_cpu_predict`: configuration replaces C's low
five nibbles and D0; P/carry reset; RTN returns the popped address, clears its
cell and decrements the cursor. Other captured bytes survive. Invalid inputs
preserve output, including in-place-use and domain-rejection unit coverage.

Both maintained `bank_switch_maps.py` regressions pass with the new `bank_cpu.py`
comparison: fourteen populated switches, two P contexts, eight cursors and two
register patterns per model (896 cases total). All 144 CPU bytes and continuation
match actual original-ROM execution; Flash and seven unconsumed cells survive.
Unit ASan/UBSan, ARM compilation/analysis, formatting and Ruff pass. Evidence:
`/work/oct30-bank-cpu-effects/{hp49gplus,hp50g}/bank-switch-maps.json`; the earlier
independent observation/model comparison is in `verified.json`. The experiment
clears pending Saturn interrupts; no interrupt or execution-target qualification
is claimed. This follow-up is local, unsubmitted, and does not enable mutation.

## 2026-10-30 — Guarded native CPU capture

`hpclang_rpl_bank_cpu_capture_predict` captures the pending word and CPU slice
through native-relative reads, observing all 296 valid nibbles, checks actual P
against the prepared context and publishes only on success. Original dispatch
at 0x28898 loads native word 0xc24 before instruction execution; nonzero values
are rejected rather than treated as normal-return execution. Caller still
qualifies identity, configuration dependencies and exclusive lifetime.
All 296 read/callback failure positions, positive callback normalization,
32 pending-word bits and P mismatch preserve output under ASan/UBSan.
Both-model original-ROM comparison passes 896 captured/predicted CPU slices
with exact ordered dependency coverage. ARM compilation/analysis and Ruff pass.
Evidence: `/work/oct30-bank-cpu-effects/guarded-verified.json`. This local path
does not model interrupt execution or authorize movement. UI #28 `a181a6d2`
CI audit finds ten queued/two pending workflows and twenty queued jobs.

## 2026-10-30 — Combined bank mapping and CPU transition

Added `hpclang_rpl_bank_transition_prepare` with caller-owned planning storage.
It uses the same P and source snapshot for the existing map planner and guarded
CPU capture, preserving mapping IDs in dependency callbacks. Output publishes
only after both checks succeed; the continuation remains a separate unresolved
mapping/ownership/code obligation. No native writes or allocation are added.
Both maintained ROM regressions pass for P=0 populated entries and all reviewed
P=1 exits: sixty combined map/144-byte CPU/continuation matches, plus 240
pending-word, P-mismatch and signed callback-failure controls preserving the
complete output. The 896 varied-CPU comparisons also remain passing.
Evidence/source identities: `/work/oct30-bank-transition/both-p-hp49gplus/`
and `both-p-hp50g/bank-switch-maps.json`. ASan/UBSan unit, Ruff, ARM compile/
analysis pass; the combined ARM frame is 208 bytes. Changes remain local;
interrupt execution and public mutation authorization are not established.

## 2026-10-30 — Live Stock transition probe integration (in progress)

rom-banks.c now invokes the combined planner for every successful P=0/P=1
mapping probe (32 per application). The expected CPU result uses the original
native snapshot; the live source is neither seeded nor repaired. Pending
interrupts/P mismatch or invalid CPU state must reject, preserving the entire
sentinel-filled transition. Successful results must match the separate mapping
plan and CPU predictor. Original-ROM CPU comparisons remain the separate 896-case
gate; comparing two C paths here is not a replacement for that evidence.
Native state is checked byte-for-byte after the probes, under the existing IRQ
guard. The probe does not install mappings or authorize execution/mutation.

ARM application/six launchers, ten ARM analyses, full source quality and an
independent rebuild pass. All sixteen delivery artifacts reproduce identically;
main frame remains 1064 bytes. Evidence: /work/oct30-bank-transition-device/
reproduction.json and quality/. Both 14-case Stock matrices are running; first
native cases produced entry.json and normal post-call markers on both models.
No full-matrix result or remote acceptance is claimed. Changes remain local.

## 2026-10-30 — Combined-transition Stock completion and delivery

Both original Stock matrices completed normally: fourteen cases/model, sessions
14273 and 72742 exit 0. Independent current-source audit confirms 28 markers,
eighteen original/ten rewritten returns, 36 identical Flash snapshots and
sixteen independently reproduced delivery artifacts. Evidence is
/work/oct30-bank-transition-device/verified.json and reproduction.json.
The current live probe tests the real unmodified suspended CPU and preserves
its output on qualification failures; this does not mean all sampled launch
contexts qualify for execution. Both earlier maintained ROM results still match
all 26 recorded source identities, retaining 60 combined comparisons, 240 failure
controls and 896 varied-CPU comparisons. Ten ARM analyses, main-frame 1064-byte
budget, full source quality and strict docs pass.

Submitted nine implementation/test files as 2e7885a4 in PR #26. Immediately prior
21e0822e audit: two successful/nine queued workflows; 20 successful/224 queued jobs.
The new head was not polled in this submission turn. No milestone acceptance,
public Port1 mutation authority or safe startup claim is made.

## 2026-10-30 — Current status consolidation

The following is the previous roadmap status, preserved verbatim. Its queue states and active-process statements are historical, not current acceptance.

## Current work: M8.0 mainline and independent UI/C++ acceptance

The mainline remains safe movement and execution-reference coverage for native
library management and Port1 edits, followed by Port2 trusted recovery
installation, authority lifecycle, safe startup and reclamation. Sound
compatibility is independent.

M8.5 Port C++ `3b06b8c0` is submitted in PR #14 on allocation parent
`97d5ba74` (PR #13). Both await new-head CI acceptance: the latest #13 audit has two successful,
two running and eight queued workflows (70 jobs pass, fourteen run, 304 queue).
\#14 retains ten queued workflows at its last audit. Neither branch is accepted.
All six Direct/six Stock Object Basics runs pass; live Port owners are exercised
on classic Stock models and other contexts require ENOSYS. All six Stock UI
budget/allocation/release/lifecycle gates also pass. Independent replay checks
79 lifecycle snapshots, six image budgets and six release outcomes against
unchanged application/emulator hashes. The installed SDK gate reproduces 517
outputs; the parent independently reproduces fifteen UI delivery files.
Parent integration retains Aplet identity and retry-pacing checks; eighteen
host tests, lint and strict docs pass. The publisher queue fix is locally checked.
Previous #13 CI retains one cancelled publisher; #14 retains cancelled gates.
Remote acceptance, whole-application peak admission and M8.5 completion remain open.

M8.5 migration tools, API guide and explicit-format hint `583f38e6` are
submitted in draft PR #27. The preceding `5d5195dc` audit found seven successful
and three queued workflows: 295 successful, fourteen running, 58 queued and one
cancelled job. HP39gs Stock Object Basics was cancelled during execution;
verification/upload did not complete and its log endpoint returned BlobNotFound.
The new head has not been polled this submission turn and is not accepted.
HP007 explains explicit legacy-format opt-in; six checker tests, full source
quality and strict docs pass. A fresh SDK installation relocated to a path with
spaces passes the installed-checker gate without changing its input. Earlier
six-model builds and 517-output reproduction remain evidence for the earlier
source. A local SDK documentation correction removes obsolete pending-CI
claims for accepted decimal formatting and KOS sound adapters; strict docs pass.
Ownership/application migration acceptance and M8.5 completion remain open.

M8.2/M8.3 stack, return-capacity and update-cost gates `4bcd3fb6` are submitted
in draft PR #28. The preceding `a181a6d2` audit found two successful and ten
queued workflows; 23 jobs passed, two ran and 133 queued. New-head CI was not
polled in the submission turn. The branch checks application SP, native capacity
recovery and fixed-workload processing ceilings, with optional ROM/launcher SP
diagnostics. Local evidence does not replace CI or whole-application acceptance.

The UI SP follow-up `79a5fe36` is submitted in PR #28; CI acceptance is pending.
All six Direct and six Stock UI/SP/return cases pass; independent replay
checks all 79 lifecycle snapshots, pool/artifact budgets and unchanged
application/emulator identities. Shared User/System stack use is
2424–2432 bytes of 8192. Nine host tests and full source-quality/strict
docs checks pass. The untouched 4 KiB control detects 4144 bytes while
the watermark stays 2424. CI, native/exception stacks and whole-system
peak admission remain open.

The optional all-PC SP observer in `a181a6d2` separates CPU modes and 1 MiB stack
address regions, including ROM/launcher assignments. Thirteen host tests, Ruff,
strict docs and a fresh emulator build pass. HP39g+ Direct UI/return and the
existing application SP gate pass on the unchanged application; additional
stage-region observations span `0x0131d3b0–0x0131dff8`. Independent
image/pool reconciliation measures 3152/4096 bytes for this Direct stage
stack, deepest in image decompression. HP39g+ Stock UI/return also passes;
reconciliation against its observed 34-page stage pool measures the same
3152/4096-byte stage stack. Full source quality checks pass. Native-stack
bounds and full peak admission remain open.

The M8.2/M8.3 update-cost gate submitted in `4bcd3fb6` caps the UI workload at
100 ms/frame and 5 ms/input edge. All twelve retained six-model Direct/Stock
timing records pass (maxima 50.416/1.708 ms); six verifier tests include exact
limits, over-limit failures and stale-pass removal. Ruff, Actionlint and strict
docs pass. This is saved-evidence revalidation, not new device execution or a
hardware latency guarantee. Whole-application resource acceptance remains open.


CI follow-up `fce14d73` is submitted in draft PR #29. Nine workflows now
pass; one is queued. The audit has 375 successful jobs, two skipped and one
queued job. The prior HP39gs Stock object-composite job failed in runner setup
when three Action v7 tags could not be resolved. All three tags now resolve;
the failed job was rerun and attempt 2 remains queued, not accepted. The local
retransmission-pause regression/replay passes; initial packet-loss origin remains
unproven and no gate is waived.

M8.0 `2e7885a4` is submitted in PR #26. It combines bank-map and guarded
CPU-return prediction from one P context and exclusive snapshot, publishing
neither output on failure. Pending interrupts or P mismatch reject. Both
maintained ROM regressions pass: 60 combined P=0/P=1 comparisons, 240 failure
controls and 896 varied-CPU comparisons; all 26 source identities per model
still match. The combined entry uses a 208-byte ARM frame.

The actual Stock probe leaves the suspended CPU unchanged and checks successful
predictions or complete output preservation on rejection. Both fourteen-case
Stock matrices pass locally. Independent audits confirm 28 return markers,
eighteen original/ten rewritten returns, 36 unchanged Flash snapshots and
sixteen reproduced artifacts. Ten ARM analyses, full source quality and strict
docs pass; main remains 1064 bytes. The pre-push audit of `21e0822e` found two
successful/nine queued workflows and 20 successful/224 queued jobs. New-head
CI was not polled in the submission turn. Interrupt execution, continuation
qualification and production mutation integration remain open.

M8.0 follow-up `9e220d9b` captures library-configuration read dependencies;
sanitisers, ARM analysis and both-model maintained regressions pass. It is included
in this delivery, but does not qualify startup execution.

PR #26 now includes the accepted resource-snapshot mainline, unified bank
planning, bounded live Stock readers, continuation mapping checks and startup
configuration regressions. Previous head `6a582958` failed CI; this delivery
adds the verified workspace fix and return-state checks, and awaits CI acceptance.

Local planner tests cover ROM identity, code/selector/routing/geometry guards,
full bank effects and unchanged switch-body physical mappings. Original-handler
comparisons, failure-output preservation and forty controlled HOME payload
resolutions pass; forty separate execution obligations remain open. The previous
live-reader build passed 28 Stock cases. The latest continuation-check build
now also passes all 28 cases locally: independent audits confirm every saved
planning witness, 18 original/ten fixture-rewritten returns, 36 unchanged Flash
snapshots and sixteen reproduced artifacts. Eight ARM analyses pass. This is
local validation; the planner follow-up still needs remote CI acceptance.

Complete execution roots and CONFIG semantics, production exclusive integration,
public library operations and Port1 edits remain open. ROM identity and a valid
predicted data mapping alone do not authorize mutation. Detailed tests, counts,
artifact identities and historical limitations are retained in the validation
history below.

| Work | Verified state | Remaining gate |
| --- | --- | --- |
| Native references and libraries | #25 accepted; #26 follow-up submitted. Guarded TEMP lookup and masked roots pass 304 controlled return cases/480 rejections, sanitizer/API checks and ARM builds. The corrected register-root build passes all 28 HP49g+/HP50g Stock call/catalog cases, with source/artifact hashes and unchanged Flash independently checked. This exercises default RPL3; explicit RPL4 masks retain host/controlled-fixture coverage only. | Complete launcher/opaque/banked provenance, full handler semantics, RAM continuations across exhausted-stack collection, library configuration/public management and a production banked-reference guard for Port1 replace/remove |
| Port0 growth / HOME snapshots | #24 fixes pass 54 six-model lifecycle phases and ten HP49g+/HP50g native library cases locally; sanitizers, ARM analysis, package checks and strict docs pass | Accepted in #24; retain lifecycle regressions |
| Port2 supported binding 769 | Both HP49g+ and HP50g pass guarded/repeated/absent recovery and all 16 rejection cases per model; independent saved-state checks pass | Complete trusted installation, authority lifecycle, safe startup and reclamation |
| Explicit recovery ID | Local primary `4c0f6044`, delivery `2dcb4aa5`; 73 recovery tests and Ruff pass on both; generated witnesses match retained native packages | Accepted in #25. HP49g+ used the preceding harness, HP50g continuation uses the explicit-ID helper |

Guarded ID769 tests retain 23,900 user elements. Earlier complete two-model
matrices used ID1701. Fourteen configured Stock libraries precede supported
ID769 among 59 lower-ID catalog entries in both saved fixtures. Their mapped
configuration objects are now resolved; IDs 226, 227 and 229 lie in mutable user
Flash, outside immutable-ROM identity coverage. Their configuration bodies invoke `0x7709`. All six ordinary-Stock executions
add the expected HOME record and preserve catalog/Flash/child/sentinel/stack;
current C traversal recognizes the resulting references. Startup execution,
bank-switch calls and allocation effects still require qualification. Maintained tests cover this baseline and the Stock
launcher fixture, which adds ARMToolbox 275: 60 entries, 15 configuration roots
and a fourth mutable-Flash configuration. Passing these checks does not prove startup safety.
All prior artifact-specific evidence and limitations are retained in
[M8 validation history](m8-validation-history.md).

Submitted M8.0 planning `84fa1a70` accepts explicit P=0/P=1 and retains
the existing P=0 entry point. Both-model original-interpreter comparisons
pass 32 P=1 page-map predictions and 96 unsupported-P rejection controls.
ASan/UBSan, ARM compile/analysis and current-source artifact checks pass.
This is mapping prediction, not arbitrary-bank restoration, startup
qualification or authorization for public storage mutation.
The mapped reader submitted in `21e0822e` consumes caller-qualified predicted
pages without installing them. Unit sanitizers, ARM checks and both-model
saved-state physical-read comparisons pass. The device probe now checks
32 P=0/P=1 plans per launch with unchanged native state; both 14-case Stock
matrices pass. Independent audits confirm 28 return markers, 36 unchanged
Flash snapshots and 16 reproduced artifacts.
The C data-target resolver submitted in `21e0822e` joins planning, bounded reads
and object spans, including observed mutable-Flash data. All 40 saved HOME
targets resolve and their execution edges remain rejected. Unit/ARM checks
pass. The device build passes ten ARM analyses and reproduces sixteen
delivery files byte-for-byte; its main frame remains 1064 bytes. Both
models pass all fourteen Stock cases. Independent replay verifies 28
return markers, 36 unchanged Flash states and sixteen reproduced
artifacts, binding the new resolver/reader sources. Full source quality
passes. CI acceptance and complete graph/execution policy remain open.

## Pending delivery

| PR / head | State |
| --- | --- |
| #26 / `2e7885a4` | Submitted; new-head CI not polled this turn. Combined map/CPU prediction and both complete Stock matrices pass locally. Remote acceptance remains open. |
| #26 previous head / `6a582958` | **Five failed jobs retained:** HP39g+ runtime/console pre-entry transfer, plus three HP49g+/HP50g relocation jobs across push/PR runs. Final pre-push audit: 370 successful, one skipped, five failed, three running and one queued job; nine successful, one running and one queued workflow. The workspace fix passes all 28 local call/return cases. HP39g+ packet-loss origin remains unproven; no failing gate is waived. |
| #25 / `752b8999` | **Accepted and merged as `3c484673`.** All eight workflows pass: 355 successful jobs and one intentionally skipped PR publisher. Push evidence publication succeeded. |
| #24 / `6ff8a1e9` | **Accepted and merged as `fee4e4b9`.** All 12 workflows pass: 390 successful jobs; two PR evidence publishers intentionally skipped. Follow-ups are tracked below. |
| #21 / `969ade88` | **CI accepted and merged into #20 as `1ce01859`.** Seven workflows pass: 319 successful jobs and one conditional PR evidence-publisher skip. This does not complete M8.2/M8.3 or accept the parent branch. |
| #18 / `439339b1` | **Three failed jobs remain unresolved.** HP49g+ Direct system-services fails (recorded PWM IRQ `0x46417b03`). HP40gs UI and HP39g+ notebook stall in pre-entry payload transfer. All 3,539 audited data/ACK/NAK frames pass length/sequence/CRC checks at the socat capture point; final device Timeout frames have invalid sequence fields but valid CRCs. Root causes remain unproven. |
| #20 / `4f2ce605` | **Accepted and merged as `3b77453a`.** All twelve workflows pass: 390 successful jobs and two conditional publisher skips. Resource snapshot delivery does not complete M8.2/M8.3. |

Accepted deliveries: #25 merged as `3c484673` (355 successful jobs, one conditional publisher skip); #24 merged as `fee4e4b9` (390 successful jobs, two conditional publisher skips); #22 merged as `038b0f41` (354 successful jobs, two skipped),
\#23 as `f806b299` (373 successful jobs, one skipped). The earlier #24 head
`0e68b3b1` failed eight jobs: four insufficient Stock-growth reservations and
four oversized test snapshots. All eight saved states were investigated; the
current submitted head contains both fixes. A separate publisher cancellation
was caused by a higher-priority pending request, not accepted as a passing job.

Next: complete execution-reference coverage
and public library/Port1 operations; inspect outstanding CI before delivery and
accept only proven gates. Continue Port2 installation/startup/reclamation within
M8, and retain every M8.2–M8.6 requirement above.

## 2026-10-30 — Guarded instruction fetch continuity (local)

Added hpclang_rpl_execution_instruction_preserved: framing at a caller-proven code boundary uses the real decoder, checks each nibble mapping before the source read and observes every valid consumed nibble. A cross-page instruction cannot pass by checking only its first address. Errors preserve length and invalidate partial dependencies; ownership, instruction semantics, interrupts and mutation authority remain separate obligations.

The rpl_code and rpl_execution_map CTest targets pass GCC ASan/UBSan in /work/oct30-continuation-fetch-host. Tests exercise a four-nibble instruction crossing two discontiguous physical pages, changed second-page mapping without reading that page, read failures and positive/negative observer failures at each position, truncation and malformed nibble rejection. ARM compile/static analysis pass using the established native-probe compile command. System Clang lacked host ASan libraries, so the installed GCC sanitizer runtime was used. No native execution or push of this follow-up is claimed.

## 2026-10-30 — Kermit retry pacing accepted

Exact PR #29 head fce14d7385878542a52fffce8a79280e9011d328 passed all ten workflows: 376 successful jobs, two intentional pull-request publisher skips. Full audit: research/oct30-pr29-final-ci.json. The formerly setup-failed HP39gs Stock object-composite retry passed. Marked ready and merged with exact-head protection; readback confirms merge 1c0d1e3544f2afa0e4c95518daa483383270fc22 at 15:25:05 UTC. No milestone completion or initial packet-loss root-cause claim.

## 2026-10-30 — Controlled ROM continuation fetch integration (local)

The maintained alias-selector gate retains its original thirty returns per model and adds thirty returns per model to the inspected bank-body first instruction. Original ROM execution must pop the return stack before the observer stops, preventing confusion with initial entry at the same address. The first attempt exposed that observer bug and is retained at /work/oct30-continuation-fetch-rom/hp49gplus.log; it did not pass.

Corrected runs in /work/oct30-continuation-fetch-rom-return pass on HP49g+ and HP50g. Independent verified.json confirms sixty original plus sixty known-boundary returns, 480 complete-output failure controls and 896 varied-CPU comparisons; all 26 source hashes per model and original SRAM/Flash identities match. Each added continuation frames P=0 and rejects a changed physical page before any instruction read. Ruff passes. These are controlled saved-state ROM regressions, not live arbitrary-return qualification or storage-mutation authorization.

## 2026-10-30 — Continuation delivery and independent branch audit

PR #26 head `51b4566e` submits guarded instruction fetch and accepted main
`1c0d1e35`. The complete ARM application and six launchers build successfully.
The current-source ROM audit confirms, per model, 30 retained returns, 30 known
boundary returns, 240 failure controls, 448 CPU cases and 26 source hashes.
The prior-head CI audit found ten queued workflows and sixteen queued jobs;
new-head CI was not polled after pushing. Controlled returns do not qualify
arbitrary continuation provenance or complete M8.0.

Independent exact-head audits of PRs #13/#14/#27/#28 found no failed or cancelled
jobs, but each still has unfinished jobs. No branch was accepted or merged.
Detailed audit records are retained locally in research/oct30-independent-ci-*.json.

## 2026-10-30 — SDK migration documentation delivery

PR #27 `f960876e` removes obsolete pending-acceptance claims for formatting and
KOS sound, whose implementation files match accepted commits 88aae022 and
3c484673. Strict documentation passes after preserving the branch roadmap
snapshot and resolving its history anchor. This is documentation delivery, not
new runtime validation. Prior exact head 583f38e6 has two successful/five queued
workflows and ten successful/78 queued jobs, none failed or cancelled. New-head
CI was not polled in the submission turn; M8.5 remains incomplete.

## 2026-10-30 — UI allocation failure matrix

Local commit 9a95726b expands renderer allocation failure injection to 131x64
and 131x80, each with 2/4/16 levels. Every failed construction preserves an
existing nonempty accepted image and allocation count; immediate successful
recreation/destruction restores the baseline. Normal declaration/layout/render/
copy checks zero allocation attempts, including rejected attempts. GCC ASan/UBSan
passes ui, ui_surface and ui_surface_alloc; changed C formatting passes.
This is host regression evidence, not whole-device peak memory or native-stack
acceptance. The commit is local and unpushed. Exact-head CI audit records are
research/oct30-independent-ci-26.json and research/oct30-independent-ci-28.json;
both still have unfinished gates and no failed/cancelled jobs.

## 2026-10-30 — Maintained launcher-stack verifier

Local 8c473f80 adds optional --stage-stack verification to the Stock UI gate.
It binds observed shared-bank launcher SP assignments to the actual native
pool, layout and payload; missing/malformed/duplicate traces, adjacent-region
crossings and exhausted reservations reject without leaving a stale report.
Six memory-verifier tests, Ruff/format and strict docs pass. Existing HP39g+
Stock trace replays at 3152/4096 bytes after verifying original runtime input
hashes and normal settled return; this is not a new device execution. Evidence:
/work/oct30-stack-regions/maintained-stage-gate-replay.json. Native/exception
stack bounds, system allocation peaks and six-model stage-trace coverage remain
open. Neither this commit nor 9a95726b has been pushed.

## 2026-10-30 — Stock stage-stack matrix started

Started five remaining models serially with the existing UI artifact and
all-PC observer; HP39g+ retains its independently rechecked prior trace. Runner:
research/oct30-stage-stack-matrix.py; evidence /work/oct30-stage-stack-matrix.
The active HP39gs emulator/process was observed live; no new pass is claimed.
The matrix requires original UI/SP/pool gates, maintained stage-stack gate and
normal settled return, with artifact/emulator/Kermit/assets hashes retained.

PR #13 publisher retry 124134000902 is terminal cancelled with no steps. GitHub
annotation confirms a higher-priority waiting ci-evidence-publisher request.
It is not a project-test failure or acceptance; repeated immediate retry is
deferred. Exact-head audits remain in research/oct30-independent-ci-*.json.

## 2026-10-30 — Deferred verifier cleanup during active matrix

A tested CLI stale-report cleanup patch is preserved in `research/oct30-stage-cli-cleanup.patch` for application after the active matrix; the verifier source remains identical to the run-start hash.
The added CLI regression proves a failed earlier UI gate removes an old stage
pass report; all seven memory tests passed with that patch. Both edited files
were then restored to their committed versions, and every active-run input hash
was independently rechecked unchanged. This patch is not committed or submitted.
The existing matrix process remains live; do not restart it.

## 2026-10-30 — UI allocation and stage-gate delivery

Pushed c59528cc to PR #28 with 9a95726b allocation rollback tests and 8c473f80
optional launcher-stack gate. Prior exact head 4bcd3fb6 has two successful/eight
queued workflows and sixteen successful/126 queued jobs, no failure/cancellation.
Ruff, strict docs and whitespace checks pass. New-head CI was not polled.
The live five-model Stock matrix still uses the original immutable verifier
source; the separate tested CLI cleanup patch remains deferred. No stage or
new device pass is inferred from submission.

## 2026-10-31 — Stock HP39gs stage acceptance and publisher queue repair

The existing serial matrix completed HP39gs: original UI/pool/application-SP
gates and normal settled Stock return pass, with launcher SP 3152/4096 bytes.
Inputs match their recorded hashes; report: /work/oct30-stage-stack-matrix/verified.json.
The same process continues HP40gs; remaining models are not claimed complete.

Draft PR #30, bfddd250, adds queue: max to both ci-evidence-publisher jobs.
GitHub documentation supports up to 100 waiting jobs with serial execution and
cancel-in-progress false. Both YAML structures pass. Actionlint 1.7.12 lacks
this new keyword; only that exact diagnostic was excluded to check the rest.
No test gates changed. Prior remote PR #28 c59528cc audit has four queued
workflows/six queued jobs, none failed/cancelled. New PR #30 CI not polled.
Existing cancelled runs retain old definitions and remain unaccepted.

## 2026-10-31 — Independent HP39gs/HP40gs stage audit

Both fresh Stock runs pass independent replay: UI pixels/themes/fonts, low-memory
reconstruction, application SP 2424/8192, launcher SP 3152/4096, observed pool
35 pages and normal settled return. Frame/input maxima are 14398/610 us and
19036/854 us respectively. Runtime inputs and retained evidence hashes match.
Auditor: research/oct31-stage-stack-matrix-audit.py; partial report in
/work/oct30-stage-stack-matrix/partial-independent-audit.json. Its default full
mode rejects the incomplete five-model matrix without producing acceptance.
Same session continues HP48gII, then HP49g+/HP50g. This is partial local
validation, not CI acceptance or whole-system memory/native-stack completion.

## 2026-10-31 — Completed Stock stage matrix and missing migration CI

The five-model matrix terminated successfully. Independent full audit passes
HP39gs/HP40gs/HP48gII/HP49g+/HP50g with original UI, pool, application-SP,
launch-stack and normal settled-return gates. All stage observations are
3152/4096 bytes; application SP is 2424 or 2432/8192. Previous HP39g+ evidence
is retained separately. Full audit: /work/oct30-stage-stack-matrix/independent-audit.json.
After process completion, applied deferred CLI stale-pass cleanup as local
b15ad2ff: seven regression tests, Ruff and normalized source formatting pass.
No new hardware/native-exception-stack or whole-system peak claim is made.

PR #27 f960876e had zero automatic check runs due docs-only path filters.
Manually dispatched quality/runtime/storage/objects/gallery/FatFs; all six
confirmed queued (41087137996, 41087144988, 41087152004, 41087159812,
41087167665, 41087174489). Core runtime has no workflow_dispatch, so that
current-head coverage remains open. No documentation deployment was requested.

## 2026-10-31 — Manual core validation entry submitted

PR #30 head 97d9eb46 adds workflow_dispatch to Core runtime. The unchanged job
has no push/PR-only event dependencies; Actionlint passes without exclusions.
This follows the docs-only PR #27 head having no automatic core check or manual
entry. The PR also retains publisher queue: max from bfddd250. Prior exact head
had four queued workflows/eight queued jobs, none failed/cancelled. New-head CI
was not polled after push. Mainline integration and PR #27 core coverage remain
open; no existing test, threshold, permissions or publishing policy was removed.

## 2026-10-31 — PR13 HP39gs format transport failure

Job 124103093154 in run 41045608034 fails before payload execution.
The downloaded Stock report has saw_pass=false and host-gate-failed; the
transfer gate records no acknowledged progress for 90s at send-window 54.
Independent wire audit checks 407 data/ACK/NAK frames with valid length and
CRC3. Retries already include 50ms pacing; build-ckermit.sh and its resend
patch match accepted main. This is not proof of the initial loss/rejection
cause or a format-runtime failure. Evidence: research/oct31-pr13-format-evidence
and research/oct31-pr13-format-packet-audit.json. Acceptance stays open.

## 2026-10-31 — Installed timer example HP39g+ Stock pass

The original HP39g+ Stock run completed successfully; only the driver then
failed by assuming the Direct-only result field. After terminal exit, retained
the original report and continued with the Stock saw_pass/returned/return_settled
checks. Independent audit passes all recorded source/artifact/firmware/runner
hashes, real example call and settled return. Evidence: /work/oct31-timer-example-stock/partial-audit.json.
Remaining five models continue in session 7681; no full matrix or hardware claim.
PR13 failed-job rerun request was rejected with HTTP403 because its workflow
is still running; original failure evidence remains unresolved.

## 2026-10-31 — Public SDK API usage conventions

Local c19618a8 adds a concise contract summary to the existing getting-started
page: result conventions, errno, versioned records, ownership, C++ cleanup and
capability-query boundaries. Existing UI provisional status is retained.
Strict documentation builds and a real temporary SDK installation pass; the
installed page is byte-identical and its migration link target is present.
The temporary install is removed. This is local documentation delivery, not
remote acceptance or completion of M8.5. Stock timer session 7681 remains live.

## 2026-10-31 — Second Stock timer result and obsolete CI queue cleanup

HP39gs completes the installed timer example and settled Stock return.
Independent partial audit validates both HP39g+ and HP39gs reports and all
recorded input hashes; HP40gs continues in the original session 7681.
Cancelled PR30 old-head bfddd250 runs 41085995365 and 41085995559 only after
checking every job was queued, runner_id=0, with no steps and a corresponding
current-head workflow present. Readback confirms cancellation. Other old runs
with execution evidence or missing current-head replacements were retained.
Evidence: research/oct31-obsolete-ci-cancelled.json. No acceptance is inferred.

## 2026-10-31 — Shipped timer example joins maintained E2E

Local c8ac990e links examples/timer-cpp/main.cpp with a renamed entry into the
existing system-services suite. Its observer checks monotonic progress to five,
at least five seconds elapsed and stdio cleanup; the existing runtime/return
and pixel gates remain. Workflow filters include example changes. ARM build
and all six launchers pass; timer-example.cpp and checks.c pass ARM analysis.
Actionlint passes excluding only its known unsupported queue keyword diagnostic.
Artifacts: /work/oct31-timer-example-integrated. Integrated runtime execution
and remote submission remain pending; the original standalone Stock matrix
continues unchanged in session 7681. Its results do not validate this new image.

## 2026-10-31 — Four Stock example passes and serial integrated validation

HP48gII completes the standalone installed example; independent audit now
passes HP39g+, HP39gs, HP40gs and HP48gII. HP49g+/HP50g continue in session 7681.
Session 21119 waits on the confirmed original driver PID 93996 and requires
its full six-model audit before starting the integrated system-services matrix.
Source/artifact identities are checked across the wait. No second emulator
starts during the standalone run. The linked ARM image contains calls to both
the observer and actual example; /work/oct31-timer-example-integrated/linked-example-audit.json
records the ELF hash. Integrated runtime and remote acceptance remain pending.

## 2026-10-31 — Complete standalone Stock timer matrix; integrated console isolation

All six standalone installed-example Stock cases and the full independent audit
pass. Session 7681 terminates successfully. Evidence: /work/oct31-timer-example-stock/independent-audit.json.
The subsequent integrated run terminates with HP39-family Direct timeouts: the
example hpconio constructor selects blocking legacy stdin, conflicting with
the existing unbound getchar/EOF checks. Retain failed evidence in
/work/oct31-timer-example-integrated. Local c6e801cd defines
HPCLANG_HPCONIO_NO_AUTOINIT only for the example source inside the explicit-stdio
observer fixture; shipped source and original EOF gates remain unchanged.
The v2 image and six launchers build, both changed translation units pass ARM
analysis, and HP39g+ Direct runtime/settled return passes. Session 65071 continues
remaining Direct/Stock checks under /work/oct31-timer-example-integrated-v2.
Full integrated and remote acceptance remain open; no hardware claim is made.

## 2026-10-31 — Integrated timer example six-model Direct acceptance

The corrected c6e801cd image passes all six Direct system-services cases.
Independent audit checks unchanged source/artifact/runner identities, original
physical-input pixel gates, settled return and linked calls to the observer
and actual example. /work/oct31-timer-example-integrated-v2/runtime-audited.json
records six cases with complete=false; the same session 65071 now runs Stock.
Full tracked/new-source formatting, Python/shell lint and strict docs pass.
Temporary quality sources are removed. Stock/remote acceptance remains pending.

## 2026-10-31 — Targeted retry after PR13 Runtime termination

Runtime 41045608034 reached completed/failure. GitHub accepted a single-job
retry of failed HP39gs hpgcc-format Stock job 124103093154 with HTTP 201;
readback is queued. Original transfer/packet evidence remains retained.
This is a diagnostic retry, not a claimed fix or milestone acceptance.
PR14 full-job audit hit HTTP 502 twice; its prior audit is retained and no
new acceptance or push follows this incomplete observation.

## 2026-10-31 — Integrated timer HP39-family Stock acceptance

The original v2 session 65071 completes HP39g+/HP39gs/HP40gs Stock.
Independent runtime-audited.json now records nine cases: all six Direct plus
three Stock, unchanged source/artifact/runner identities, original physical-input
pixels and settled return. Full matrix remains incomplete; the same process
continues HP48gII/HP49g+/HP50g. SDK documentation correction 2bc3ee69 passes
strict docs and actual installed getting-started byte comparison (9539, exit 0).

## 2026-10-31 — Complete integrated timer example matrix

Session 65071 exits 0 after all six Direct and six Stock cases. The independent
audit /work/oct31-timer-example-integrated-v2/runtime-audited.json records
12 cases and complete=true, validates unchanged source/artifact/runner hashes,
original input pixel gates and settled Stock return, and checks ARM calls to
the C++ timer fixture, example observer and actual shipped example. Original
failed console-selection evidence remains preserved. This completes the local
integrated-example matrix, not remote acceptance or the broader M8.5 stage.

## 2026-10-31 — Notebook public release instructions

Local 26c78e2e corrects the installed README's stale native-persistence status
and omitted HP49g+ Port 0 coverage, and supplies standalone model-specific
CMake/launch instructions. app.c, store.c and export.c have no changes between
recorded accepted 5959159a and current branch. The existing SDK gate covers
all six model-specific Notebook builds; it was inspected, not rerun for prose.
Historical run 39928737278 returns HTTP 404 on this audit: historical acceptance
is retained from repository records, not represented as a fresh remote result.
Whitespace validation passes. No runtime, hardware or milestone completion is
claimed. Remaining M8.6 release gates include resource/error/Stock restoration
and the retained independent-launcher evaluation. No push this turn.

## 2026-11-04 — Notebook real-entry cleanup and ON regression

Local 33a9206a executes the shipped main and actual UI/rendering/input code,
with mocked device/storage services and link-wrapped allocations. Before the
fix, ON at the initially focused text field emits CANCEL and main never exits;
the bounded keyboard fixture fails after repeated ON events. Main now honors
ON-down even when the UI emits a cancellation event. It performs no save.
The test exercises all six model IDs/64- and 80-row layouts on the host, every
allocation-failure position, display-begin/present and keyboard failures,
timeout retry, normal ON return and immediate restart. All allocations and
borrowed display ownership are released after each case. These are simulated
services, not six calculator/emulator executions or complete native restoration.
GCC 13 ASan/UBSan passes notebook_lifecycle, notebook_ui and notebook_store.
Formatting/whitespace checks pass. Fresh ATfE 22.1 build of the actual HP39g+
example and launcher passes: 45,128-byte payload and 1,048 static writable bytes,
under /work/nov04-notebook-hp39gplus. Host build is /work/nov04-notebook-lifecycle.
No new Stock/physical execution claimed. No push this turn. Parent Runtime
41836305043 and object-mutation 41836338211 were confirmed queued at turn start.

## 2026-11-04 — Actual Notebook entry target gate

Local d849a22e adds notebook-entry to the maintained builder and six-model Stock
matrix. It links shipped main/app/store/export, renaming main and wrapping
display-present to capture the first frame and schedule GPIO ON scan 56 via
the existing mailbox. Normal app return is required before PASS, followed by
ordinary settled-Stock gates. Standard HP39g+ E2E application/launcher build
passes (50,120-byte payload, 1,560 static writable bytes); eight matrix tests,
ShellCheck, shell syntax, C format and whitespace checks pass. Maintained build
/work/nov04-notebook-entry-gate has not yet run in an emulator.
An earlier byte-checked copy of the actual example with the same observer is
running Stock HP39g+ in session 92461. Do not restart: retain the watchdog.
Logs/partial proof: /work/nov04-notebook-entry-stock; application/inputs:
/work/nov04-notebook-entry. Identity and directory fetch pass, but no app
PASS/return observed yet. Prior PR14 41bfa65d again passes seven workflows,
337 successful jobs/one skip (nov04-notebook-prior-ci-14.json). No push.

## 2026-11-04 — Notebook copied-entry Stock pass and maintained matrix

Session 92461 is terminal: emulator/runtime/Stock gates pass with normal and
settled return. The outer private aggregator then failed with KeyError because
Stock JSON has no result field. No emulator was restarted. Independent audit
checks actual status/saw_pass/returned/return_settled, input and artifact hashes,
source equality, a disassembled call to notebook_application_main, focused blank
editor pixels before GPIO ON, and retained return frame. Evidence:
/work/nov04-notebook-entry-stock/independent-audit.json. Failed original aggregate
is retained. This proves the copied actual entry on HP39g+ original-ROM emulator,
not the maintained fixture binary or physical hardware.
Local ca3da6cc adds a reusable verifier to notebook-entry. It validates title,
input prompt and focused empty editor, tolerates only the known 131/132-column
capture geometry, and requires settled Stock return. Retained actual pixels pass;
blank image, missing image and nonreturned report are rejected in temporary
copies. Originals are unchanged. Eight runtime-plan tests and Ruff pass.
Maintained six-model Stock matrix is live in session 35941, starting HP39g+.
Script: research/nov04-notebook-entry-matrix.py. Evidence/logs:
/work/nov04-notebook-entry-matrix. Builds and runs are serial, inputs/artifacts
are hashed and checked around each case. Do not restart this process; re-poll
the same session or inspect its authoritative process state. No push this turn.

## 2026-11-04 — Branch documentation and Notebook entry gates

PR #13 head 92a09d6b: seven queued workflows, one success, one failure.
Documentation job 126596148899 has no steps; annotations explicitly reject
branch deployment under Pages protection. Local 5bc78efd splits strict builds
from main-only deployment and scopes concurrency by ref. Actionlint and clean
strict Zensical build pass; not pushed. PR #28 head 92e9e897 has two successful
and nine queued workflows (18 successful/134 queued jobs). Audits:
research/nov04-followup-ci-{13,28}.json. No acceptance claimed.

Maintained Notebook matrix session 35941 passes HP39g+ pixel/return checks
and continues on HP39gs. Independent readback confirms report SHA-256 and
status/pass/returned/settled flags. Evidence:
/work/nov04-notebook-entry-matrix/verified.json. Other models remain open.

## 2026-11-04 — Notebook optional-service lifecycle coverage

Local 246a5a66 runs the shipped entry point across six model IDs and three
service configurations: unavailable ports/files, read-only ports, and writable
ports plus file export. Available-port cases load NOTEBOOK_CAPACITY minus one
characters. Each configuration injects every allocation failure and checks
zero live allocations/display ownership, followed by healthy restart; display
begin/present, keyboard failure, and retryable display timeout remain covered.
GCC ASan/UBSan notebook_lifecycle, notebook_ui and notebook_store all pass;
clang-format and whitespace checks pass. This is host lifecycle evidence,
not hardware or whole-stage resource acceptance. The maintained Stock matrix
continues unchanged in session 35941. Commit not pushed.
## 2026-10-31 — Execution-reference provenance through stack transfers

Local 8ae25d33 extends the launcher collector through RSTK=C and C=RSTK.
Transfers carry original source cells without classifying mere copies as
addresses; only later returns/register jumps report roots. Captures, overwritten
slots and generated call returns discard obsolete provenance; transferred roots
use low-20-bit repairs and repeated source uses are deduplicated.
Both stage/register host targets pass ASan/UBSan. ARM analysis, full ARM app/six
launchers and source format/lint pass. Maintained register_roots.py compares
32 new transfer chains plus 576 existing register cases against original ROM
and linked ARM collectors, with 16 linked-ARM capacity cases. Current source/
artifact identities pass /work/oct31-stack-transfer/classification-audit.json.
The ROM comparison retains whole-register effects, including C=RSTK merging
the popped word into C; classification models only the consumed low 20 bits.
Existing two-model 14-case Stock call/movement regressions run in session 83034.
These controlled instruction tests do not establish complete execution coverage,
Port1 public mutation or general library safety; local follow-up is not pushed.

### 2026-10-31 stack-transfer artifact reproduction

Local `8ae25d33` was rebuilt in a temporary container directory while its
original two-model Stock regression continued unchanged. All 16 shipped
artifacts match byte for byte: HPC1, result address, stage binary, memory
metadata and six raw/wrapped launchers. Tracked input hashes remained unchanged
through the rebuild; temporary build output was removed. Evidence:
`/work/oct31-stack-transfer/reproduction.json`. ELF debug paths are excluded
from byte comparison. The Stock regression remains running; no remote submission
or complete execution-reference coverage is claimed by this result.

HP49g+ completed all fourteen Stock scenarios and passed independent saved-state
audit: nine original returns, five controlled rewritten continuations, eighteen
unchanged Flash snapshots and unchanged source/artifact hashes matching the
reproduced binaries. Evidence: `/work/oct31-stack-transfer/verified-hp49gplus.json`.
This report explicitly marks the two-model matrix incomplete; HP50g continues
in the original session 83034.

### 2026-10-31 stack-transfer two-model acceptance

Original session 83034 completed successfully on both HP49g+ and HP50g.
Independent audit verifies all 28 Stock cases, 18 original and 10 controlled
rewritten returns, 36 unchanged Flash snapshots and matching reproduced
artifacts. Evidence: `/work/oct31-stack-transfer/verified.json`. A separate
saved-state replay re-executes the maintained marker, operand, catalog, HOME
attachment and message checks against every saved state, reconstructs matching
entry/package/results, verifies originals unchanged and removes its temporary
output: `/work/oct31-stack-transfer/saved-state-replay.json`. This replay is
not an additional live emulator run.

The stack-transfer implementation remains `8ae25d33`. Prior exact remote head
51b4566e has 61 successful and 223 queued jobs, no reported failed/cancelled
jobs. Strict documentation and diff checks pass. This delivery does not
complete execution-reference coverage, public library/Port1 operations, Port2
installation/authority/startup/reclamation or M8.0 acceptance.

### 2026-10-31 original-entry SRAM snapshots

Local `fce4561d` adds optional pre-instruction SRAM capture to the emulator.
Set `HPCLANG_X50NG_EXECUTION_SNAPSHOT_PC` to an even instruction address and
`HPCLANG_X50NG_EXECUTION_SNAPSHOT` to an output prefix; `TARGET` supplies model
geometry. The first runtime visit writes exclusive `-entry.sram`/`-entry.json`
files. PC comes from the translated instruction, not stale TB-start r15;
`time_us` is explicitly zero because this hook has no frontend clock. The hook
does not change guest state and is disabled without the PC setting.

Seventeen snapshot/resource-verifier tests, Ruff, C formatting and a fresh
emulator build pass. The unchanged stack-transfer application/launchers pass
one maintained native call/catalog case on each HP49g+/HP50g with capture at
`hpclang_call_roots_probe` (0x0122d8c0), before fixture mutations. Snapshot CPU
cursor/helper values match the later entry witness, and input hashes remain
unchanged. Evidence: `/work/oct31-entry-snapshot/native-verified.json`.

Classification against these actual entry snapshots finds one original return
slot per model (slot 5/4 respectively), then follows the existing supported
return/conditional/direct-call sequence and stops at ROM 0x67d2, byte 0xb1.
The source stack/register copies remain unchanged. Per-model reports are
`/work/oct31-entry-snapshot/hp49gplus-classification.json` and
`hp50g-classification.json`. This is classifier replay, not proof of the stopped
instruction's native semantics or complete execution coverage. It identifies
the next real continuation to qualify before production integration.

## 2026-11-04 — CI native-call allocation failure

Exact PR #26 head 73f8e515 audit: ten successful/two failed workflows,
386 successful/four failed/two skipped jobs. The failures are HP49g+/HP50g
code-relocation jobs in two runs. Latest logs 124317907209/124317907288 pass
88 basic cases and fail require_stock_pc on the first native call.
HP50g artifact from run 41106422928 is retained at
research/nov04-pr26-ci-hp50g. PC 0x0122e0ae and marker 0x46410ffe identify
catalog insertion failure. Its HPC SHA-256 matches the earlier local passing
/work/oct31-stack-transfer/app/e2e.hpc (21a088d3faa3ef1cebaf5ce2c5254f9a5416efd6b1e8afd688080078e368cc88).
Saved LR 0x012284af identifies the edit-plan malloc return; the restored
catalog frame at virtual 0x0112f1e0 retains a null plan pointer and capacity
0x20c, a failed 10,480-byte allocation. This contradicts treating old saved-state
local success as sufficient for a fresh CI launch.

Local call-roots.c now allocates traversal roots/work in separate scratch and
releases it after collection, before catalog mutation. All 2048 root/512 work/
4096 edit/4096 guard capacities remain. ARM build, formatting and whitespace
checks pass. Session 57322 runs fresh model-specific HP50g then HP49g+ Stock
validation at /work/nov04-code-relocation-fresh; universal-build CI-equivalent
validation is still required. No fix acceptance or submission claimed.
The initial build attempt ended on CRLF shell parsing; the terminal failure
was corrected by feeding normalized script text, with the old log retained.

Notebook session 35941 passes maintained HP39g+ and HP39gs and continues on
HP40gs. Documentation run 41840517137 build job 126610564436 remains queued.
PR #27 has 67 successful/ten running/86 queued jobs; #28 has 18 successful/134
queued jobs. Audit files: research/nov04-next-delivery-ci-{26,27,28}.json.

Both CI model artifacts now independently identify the same 10,480-byte
failed allocation (research/nov04-pr26-allocation-diagnosis.json). Saved
MMU tables map the restored frame; pointer/count are zero, capacity 0x20c,
and LR matches the malloc return in the byte-identical local ELF.
The universal fix build passes: payload 73,960/static 16,760 bytes. Session
37401 runs fresh universal HP50g/HP49g+ Stock at
/work/nov04-code-relocation-universal. Session 57322 continues the separate
model-specific run; its HP50g initial Stock launch/return passes but native
call matrix is still running. Neither profile is accepted yet.

Scratch-lifetime fix is committed locally as c4058b46. ARM Clang analysis
using the universal build flags passes; result plist is retained under
/work/nov04-code-relocation-universal/call-roots.plist. Both fresh HP50g
model-specific and universal native cases now return at PC 0x8428 with one
library-123 catalog record. Full matrices remain running, so this is focused
regression evidence, not complete acceptance. Notebook additionally passes
HP48gII and continues on HP49g+ in session 35941.

## 2026-11-04 — Maintained Notebook entry matrix complete

Session 35941 exits successfully on all six models. Independent audit verifies
all recorded source/tool and artifact hashes, report hashes, real focused-editor
pixels and pass/returned/settled flags per model. Evidence:
/work/nov04-notebook-entry-matrix/independent-audit.json; reproducer
research/nov04-notebook-matrix-audit.py. This covers the shipped application
entry with physical GPIO ON injection in original-ROM emulators, not physical
hardware or complete release acceptance. Local 246a5a66 adds host lifecycle
coverage and 6abcb849 records independent-launcher packaging tradeoffs without
retiring the option. Strict documentation build passes.

Universal code-relocation session 37401 ended with failure at native-missing-message
after native and native-new-message passed. Preserve its saved state at
/work/nov04-code-relocation-universal/hp50g/verification/hp50g-code-relocation/.
Model-specific session 57322 continues and has passed the first four native
cases; this does not qualify the universal failure.


### 2026-11-04 Notebook sustained-edit lifecycle

Local e18f76a1 extends the shipped-entry lifecycle test with 256 key taps:
191 accepted bytes followed by capacity rejection, then normal ON exit and
restart. All six model IDs and three service profiles pass GCC ASan/UBSan.
The observer forwards to the real update function and checks retained text;
wrapped malloc/calloc attempts remain unchanged after the first frame.
This is host input/render/cleanup evidence with mocked device/storage services,
not ARM heap/stack peak measurement or whole M8.6 acceptance. Format and diff
checks pass. Existing submitted e7a2cfb0 CI remains queued; follow-up not pushed.

The packed-snapshot universal candidate and dynamic-table focused candidate
both ended in Stock-return verification failures. They remain experimental.
Model-specific c4058b46 completed HP50g; HP49g+ session 57322 remains live.


### 2026-11-04 Notebook ARM resource observation in progress

The maintained entry fixture now observes allocator-reserved heap high water
and touched-stack words through runtime cleanup. It preserves the focused
editor pixel and settled Stock-return gates. The verifier rejects missing
reports, invalid schema and exceeded bounds; ten synthetic negative cases pass.
HP39g+ ARM build, packaging and Stock startup/ON return pass. Independent
audit binds inputs/artifacts/report hashes and heap capacity to the HPC1 static
size: touched stack 1544/8192, reserved heap peak 9460/43432, RW 57344 bytes.
Audit: /work/nov04-notebook-resources-matrix/independent-resource-audit.json
(reproducer research/nov04-notebook-resource-audit.py). Five models remain;
Stock six-model run 33829 is live, not accepted. Output: /work/nov04-notebook-resources-matrix. This startup/ON workload
does not cover save/export peaks, untouched stack reservations or total launcher
RAM. An initial build stopped because LTO emitted the wrapped real startup as
a valid weak definition; build-e2e.sh now accepts T or W defined startup symbols.
Follow-up source remains local; Python verifier formatting is still to be
normalized after the active input-hash-checked run finishes.
## 2026-11-04 — Rollback snapshot candidate

The universal native-missing-message saved state has marker 0x46410005,
a preparation allocation error, rather than the prior 0x46410ffe catalog
commit-path halt. Model-specific c4058b46 session 57322 remains running.
To keep its recorded source inputs unchanged, candidate work uses a committed
c4058b46 source archive at /work/nov04-packed-snapshot/src. The catalog
round-trip snapshot packs two nibbles per byte and still compares every
original nibble. Read values above 15 are rejected. Universal build passes
(payload 74,088/static 16,760 bytes). Candidate source is not yet applied to
the working tree or submitted. Session 85855 runs fresh Stock on HP50g then
HP49g+ at /work/nov04-packed-snapshot/stock. Earlier source-edit assertion and
CRLF build failures were terminal; their build log is retained.


### 2026-11-04 Fresh relocation matrices and bounded probe storage

Local c4058b46 completed both fresh model-specific Stock matrices. Independent
saved-state replay rechecks all 88 basic cases and 19 saved executions per
model, including native markers, catalog/bindings, attachments and messages.
Proof: /work/nov04-code-relocation-fresh/independent-audit.json; reproducer
research/nov04-fresh-relocation-audit.py. Recorded input hashes correspond to
c4058b46, before the following candidate was applied to the worktree.

The universal raw, packed-only, dynamic-only and combined coupled-growth
candidates failed preparation. Local ab546017 keeps both table ceilings at
4096, grows only the exhausted edit/guard table, and packs the full rollback
snapshot without dropping comparisons. Universal ARM build/static analysis
and the original HP50g missing-message regression pass; all source/HPC/launcher
hashes are recorded in /work/nov04-packed-snapshot/independent-focused-audit.json.
Complete fresh universal validation at
/work/nov04-packed-snapshot/independent-stock (session 20554) stopped at
native-cache after missing-message/remove/detach/reattach passed. Marker
0x46410ffd identifies failed round-trip validation: the candidate changed the
cache comparison to packed reads but left its writer unpacked. The local fix
packs that writer too, preserves all nibble comparisons and passes ARM build.
All three focused HP50g cache regressions pass (90455), as does ARM static
analysis. The correction is committed locally as 23a49bbc. Fresh corrected
universal two-model validation is active at
/work/nov04-packed-snapshot/cache-fixed-stock (25166); no full acceptance. No public Port1
authority, whole M8.0 acceptance or remote acceptance is implied.

Notebook build support 96bf5a2c accepts strong or weak defined startup symbols
when LTO wraps hpclang_start. Its instrumented HP39g+ build/Stock gate passes;
the change is local and unpushed. Remaining Notebook model runs continue.


### 2026-11-04 Current filesystem SDK and Direct validation

PR19 6a905dfa passes a fresh source-SDK installation, both pinned original
HPGCC2 applications and all six launcher packages. The temporary SDK was
removed after building. Inputs/build report: /work/nov04-fsystem-current-sdk.
Three application HPC payloads match earlier native evidence; launcher binaries
differ, so current runtime checks are required. Both HP49g+/HP50g Direct cases
pass settled return and independent packaged-font console pixels. Current Stock
cases are running in /work/nov04-fsystem-native (session 8642); no full current
acceptance. The first private driver selected the wrong Direct font; after its
terminal verifier failure, the correct newrpl_font6_menus.S was used to replay
retained pixels without rerunning the completed application.

Notebook resource matrix now independently verifies HP39g+/HP39gs/HP40gs
(touched stack 1544, reserved heap peak 9460 bytes each) and HP48gII
(touched stack 1904, reserved heap peak 9924 bytes). Two models remain. This
is the startup/ON workload only; the existing independent-resource-audit.json
records artifact identities and each actual RW/heap capacity.


### 2026-11-04 Notebook resources and original filesystem matrices complete locally

Notebook startup/ON resource/pixel/settled-return gates pass all six Stock models.
Independent audit: /work/nov04-notebook-resources-matrix/independent-resource-audit.json.
Touched-stack/allocator-reserved heap peaks are 1544/9460 bytes on HP39 models,
1904/9924 on HP48gII, and 1912/13660 on HP49g+/HP50g. Observations include
test instrumentation; save/export peaks, untouched stack reservations, native
firmware and launcher RAM remain outside this workload. Verifier formatting
after the sealed run preserves its Python AST; original verifier and both hashes
are retained in research/nov04-notebook-{validated-verifier.py,format-equivalence.json}.
Resource verifier negatives, ARM static analysis and source format/lint pass.

PR19 current installed SDK passes both original source builds and six-model
packaging. Both HP49g+/HP50g Direct and Stock executions pass, with independent
22-frame console checks, settled returns and raw Stock FAT inspection. Audit:
/work/nov04-fsystem-native/independent-audit.json; script
research/nov04-fsystem-final-audit.py. Current-head CI remains pending; these
results do not complete M8.4 or establish physical-device behavior.


### 2026-11-04 — Notebook main-loop persistence interaction

Local commit `3319087c` extends the shipped-entry lifecycle gate through actual keyboard events: type, save, edit again, reload the saved text, and exit. A separate ENOSPC case preserves the edit and succeeds on retry. All six model IDs and three service profiles pass the existing GCC ASan/UBSan build, with zero owned resources after exit and no added main-loop allocations. Storage calls are mocked: this proves interaction/error handling, not calculator persistence or save/export resource peaks. The commit is local; remote PR #14 remains `d2f1ba36`.


### 2026-11-05 — Notebook persistence resource matrix complete locally

All six Stock models pass initial save, replacement and reload/cleanup across
three launches each. Independent replay verifies sealed source/artifact hashes,
all 18 content frames and settled returns, and resource reports against the HPC1
header and launcher memory layout. Evidence:
`/work/nov04-notebook-persistence-resources/independent-persistence-audit.json`.
Maximum touched stack / allocator-reserved heap are 2504 / 9476 bytes for HP39
models, 6456 / 9988 for HP48gII, and 6464 / 12412 for HP49g+/HP50g, within
the configured 8192-byte stack and each package's heap capacity.
These measurements include instrumentation and cover the persistence fixture;
they do not measure the shipped keyboard loop, export/backup peaks, untouched
stack reservations, firmware/launcher RAM or physical hardware. The separate
shipped-entry keyboard/ENOSPC sanitizer gate remains complementary evidence.
Current remote CI and broader M8.6 acceptance remain pending.

### 2026-11-04 — Independent checkpoints across Stock relaunches

Notebook persistence resource instrumentation builds on HP48gII. Its initial run saves and returns normally; relaunch phase 1 replaces the note and reaches PASS, then the memory observer fails because stock-lifecycle.py inherited the initial frame prefix. Exclusive report creation correctly rejects overwriting the initial measurement. Local `cd8b1a11` assigns a separate frame prefix to every relaunch. Seven lifecycle tests pass, including exclusive-create checks for all three families; Ruff passes. The complete suite ran against a normalized container copy because Windows checkout CRLF breaks the unchanged sourced shell helper. Failed state, outputs and hashes remain under `/work/nov04-notebook-persistence-resources/failed-hp48gii`, `failed-artifacts.json`, `failed-inputs.json` and `failed-stock.log`. Terminal session 75078 is superseded by corrected run 10531. Six-model persistence-resource acceptance remains pending. Independent audit script `research/nov04-notebook-persistence-audit.py` checks all three launches and explicitly excludes physical hardware and unmeasured export/backup workloads. No new remote push.


### 2026-11-05 — Notebook export resources and backup stack diagnosis

The unsubmitted SD export candidate completes HP49g+/HP50g Stock execution,
two launches per model. Maintained gates verify maximum-length output,
overwrite refusal, retained raw FAT fixtures, viewport pixels and settled
return. Independent input/artifact identity and resource-bound checks pass:
maximum touched stack 6608/8192 bytes and reserved heap 12412 bytes.
Evidence: `/work/nov05-notebook-export-resources/verified.json` and
`resource-result-audit.json`. This is local validation, not CI acceptance.

The exact failed HP48gII Port0 backup binary returns successfully with an
SP-observing emulator, but its translated application stack reaches 9432 bytes,
1240 bytes beyond the configured budget. The minimum occurs at the push in
`hpclang_rpl_stock_memory_read` (0x0122ab54); this identifies a deepest observed
callee, not the responsible caller or full call chain. Input hashes match.
Evidence: `/work/nov05-backup-stack-diagnostic/diagnostic.json` and original
`initial-sp.jsonl`. The first diagnostic postprocessor incorrectly expected
runtime RW size in static launcher metadata; the report was recovered from
the captured runtime resource words without repeating the execution.
Budget and acceptance remain unchanged; backup stack diagnosis is open.


### 2026-11-05 — Backup branch workspace candidate

The exact failing application reproduces 9432 bytes of translated stack use
with descending-SP attribution. The observation retains outstanding descending
assignments, not a symbolic call-stack unwind: equal-SP returns may replace an
allocation's PC. The save_note prologue independently confirms its large frame
(1940 bytes excluding saved registers); Port0 write/apply and nested directory
validation contribute further live frames. Evidence:
`/work/nov05-stack-chain/run/chain-audit.json` and disassembly of its sealed ELF.
The temporary observer's pop/reuse/deepest retention assertions pass.

The candidate keeps HOME/aplet mutation workspace in a separate noinline helper,
so LTO cannot reserve it throughout Port backup. Existing notebook_store tests
pass GCC ASan/UBSan with warnings as errors. The unchanged six-model resource
matrix is active at `/work/nov05-backup-frame-resources` (session 75146).
No runtime improvement or milestone completion is claimed yet. The preceding
export proof remains tied to its prior source hashes; the store change requires
fresh export regression before submission.

PR28 exact 92e9e897 CI observation completed after a GitHub 502 retry with
smaller job-list pages: 9 successful/2 queued workflows; 365 successful,
2 skipped, 14 queued and 3 running jobs. No reported failure, no merge.


### 2026-11-05 — HP48gII workspace separation runtime result

The changed Notebook passes HP48gII maximum-length Port0 backup/restore/removal,
three-launch persistence, viewport and settled-return/resource gates. First
launch reports touched stack 7744/8192 and heap 10396/27136 bytes, compared with
the old saturated watermark and independently observed 9432-byte SP depth.
Heap consumption is unchanged. Post-LTO save_note local allocation drops from
1940 to 252 bytes; HOME/aplet workspace now belongs to its separate helper.
Evidence: `/work/nov05-backup-frame-resources/verified.json` and per-launch
resource reports. Remaining models and independent audits are not yet complete.

The 448-byte measured stack margin motivates an exact-SP confirmation using
the same new binary, at `/work/nov05-backup-frame-sp` (71515). Export regression
for the changed store source is running at `/work/nov05-export-frame-resources`
(77182). No new CI submission or milestone acceptance is claimed.


The follow-up exact-binary HP48gII SP observation confirms 7744 bytes against
8192 configured, matching the watermark and reducing the prior depth by 1688.
`/work/nov05-backup-frame-sp/independent-audit.json` checks unchanged inputs,
identity with the matrix ELF, return success and agreement with resource words.
This establishes the exercised application path, not arbitrary nesting/hardware.
HP49g+ also passes all three launches at 7752/5912/3664 stack bytes, with first
launch heap 14220/241408. Remaining four models continue in the same matrix.
Changed C formatting, export verifier Ruff checks and strict docs pass; Ruff's
initial read-only cache setup failure was resolved using --no-cache.


### 2026-11-05 — Changed-store export regression complete

Both HP49g+/HP50g export cases pass two Stock launches each after workspace
separation, including maximum-length output, overwrite refusal, raw-card retained
files, pixels and settled return. Independent source/artifact hashes and resource
bounds pass: touched stack 6640 then 3936, heap 12412 bytes on both models.
Evidence: `/work/nov05-export-frame-resources/independent-audit.json` and
`verified.json`. This supersedes the preceding-source export result for this
candidate; runtime/resource acceptance remains local and unsubmitted.

HP50g backup/persistence also passes all three launches, at stack depths
7752/5912/3664 bytes and heap reservations 14220/13812/13812 bytes. The same
matrix continues HP39g+/HP39gs/HP40gs capability and persistence regressions.
PR28 remains unaccepted: 9 successful/2 queued workflows, 376 successful,
2 skipped, 2 running and 4 queued jobs, with no reported failure.
### 2026-11-04 — Fresh universal HP50g relocation result

Local `23a49bbc` completes HP50g fresh Stock verification with the shared universal binary: 88 basic reference/control cases and all 14 native/call scenarios. `research/nov04-universal-relocation-audit.py` independently replays 19 retained execution states, checks source/artifact/report hashes and reproduces the maintained result. Evidence: `/work/nov04-packed-snapshot/cache-fixed-stock/independent-audit.json`; `complete` remains false until HP49g+ finishes. Session 25166 is now running HP49g+. No push, public-library acceptance or full M8.0 completion is claimed.


### 2026-11-05 — Fresh universal relocation validation complete

Local source `23a49bbc` passes complete fresh Stock matrices on HP50g and HP49g+: 88 basic checks, 14 native/call scenarios and 19 saved executions per model. Independent replay reproduces both maintained results with source, artifact, report and saved-state hashes; `/work/nov04-packed-snapshot/cache-fixed-stock/independent-audit.json` now has `complete: true`. The first full-audit attempt encountered the prior partial-audit directory; the audit now uses a temporary directory and removes it after success. No emulator rerun or weakened check was needed.

All four pending source files match the immutable tested snapshot after checkout-newline normalization (`research/nov05-relocation-delivery-source-identity.json`). ARM build/analysis, formatting, Ruff and strict documentation pass. The exact preceding remote 73f8e515 still has ten successful/two failed workflows, 386 successful/four failed/two skipped jobs; failures are the identified fresh-baseline catalog-plan allocation problem. Evidence: `research/nov04-pr26-pre-delivery-ci-26.json`. Fresh remote acceptance and remaining execution-origin/public Port1/library/Port2 requirements are separate.


### 2026-11-05 — Toolchain connection-reset retry coverage

CI job 126801298575 terminated on curl 56 during ATfE download before tests.
The local composite action adds --retry-all-errors to the existing three-retry,
two-second-delay command; curl still fails after exhaustion and extraction only
follows successful download. Downloads use a temporary output file and cleanup
trap. YAML parsing and whitespace checks pass; the existing curl CLI confirms
the option. This candidate is unpushed and not a claimed network-recovery test.
The prior-head targeted retry is running creation tests (126957988835).

Publisher retries in #19/#27 were again cancelled without a code failure;
annotations repeat the higher-priority waiting publisher reason. No repeated
retry loop was started. Docker observations still fail; no original process
restart or new local runtime acceptance is claimed.

## 2026-11-05 — Container recovery, Notebook audit and migration submission

Docker API became accessible without a restart. The original Notebook matrix
PID 42348 remains live and progressed through HP39g+ compilation into emulator
execution; the earlier client handle completed but did not imply guest exit.
Independent replay of the completed HP48gII/HP49g+/HP50g cases validates all
nine launches, source/artifact identity, pixels, settled return and resource
budgets. Highest touched stack is 7744/7752/7752 of 8192 bytes respectively.
The report remains partial (`complete: false`):
`/work/nov05-backup-frame-resources/independent-persistence-audit.json`.

Migration integration `54b5291f` was pushed after auditing the previous exact
head: nine successful workflows, 372 successful jobs, one skip and one publisher
cancelled by the higher-priority queue rule before runner assignment. Seven
migration tests and Ruff pass inside the development container; strict host
documentation passes. New CI is submitted, not inspected in the push turn.
M8.5 is not accepted complete.

M8.0 source review confirms that stage execution-root output currently names
initial stack/A/C cells, while the captured GETPTR/dispatch path needs memory
source fields and their mapping/dependency guards. The existing origin
descriptors and captured-path experiment are not yet production integration.
No unsupported instruction was skipped or new mutation authorization enabled.
PR #26 latest audit: nine successful workflows/one running, 371 successful jobs,
one skip/one running; evidence `research/nov05-native-followup-ci-26.json`.

## 2026-11-05 — Native branch accepted, migration transfer failure and interrupted matrix

PR #26 head 4571d52c passes twelve workflows, 390 jobs and two intentional skips,
then merges as 26140e1d. Evidence: research/nov05-resumed-ci-26.json. The merge
does not complete production memory-origin discovery, public library/Port1
operations or Port2 installation/authority/startup/reclamation.

PR #27 head 54b5291f has ten successful workflows and one failed workflow,
379 successful jobs, one skip and failed job 126971037182. HP40gs hpgcc-format
fails before application entry: directory fetch completes, payload ACK progress
stops for 90 seconds at sequence 0 with three NAKs/six resends. All 437 captured
data/ACK/NAK frame checks pass. A receiver Timeout error frame is retained
separately; this does not establish delivery or the root cause. Artifacts:
research/nov05-pr27-hp40-format; packet report:
research/nov05-pr27-hp40-format-packet-audit.json. No blind retry requested.

Docker reports container exit 255 at 2026-11-05 10:53:49 UTC, OOMKilled=false.
Only after terminal confirmation was the original container started again.
No original child process survived. HP39g+ saved reports show all three Stock
launches and settled returns; the maintained verifier passes after restart,
including pixels/persistence and touched stacks 2504/2504/2224 of 8192 bytes.
The source-input hash seal is checked before resume. HP39g+ artifact hashes
were not persisted before interruption, so recovery explicitly records that
they are captured after restart rather than claiming pre/post identity.
research/nov05-backup-resume.py preserves earlier models and resumes only
HP39gs/HP40gs in the existing output tree, with a one-run marker. Complete
six-model acceptance still requires the remaining results and independent audit.

## 2026-11-05 — Origin repair draft submitted and five-model Notebook audit

Draft PR #31 submits e3e467b2, incorporating the maintained origin-repair gate
and accepted main 26140e1d. Prior pushed parent 4571d52c was audited before
submission: all twelve workflows pass, 390 successful jobs and two intentional
skips. No new-head CI inspection in the push turn. The maintained private-ROM
gates pass 32 baseline/move, 16 origin-plan and 40 omission cases per model,
plus ten altered-input rejections. Strict docs, Ruff and formatting pass.
Evidence: /work/nov05-maintained-origin-repair; source planning evidence remains
under /work/nov05-origin-plan. Production discovery and M8.0 stay open.

Notebook resume completes HP39gs. Independent audit now covers HP48gII,
HP49g+, HP50g, HP39g+ and HP39gs (fifteen launches), retaining HP39g+'s
post-restart artifact-hash qualification in the output. The report remains
complete=false while HP40gs runs in the existing resumed matrix. Evidence:
/work/nov05-backup-frame-resources/independent-persistence-audit.json.
### 2026-11-05 — Interrupted toolchain download regression

The composite action curl arguments were exercised against a local HTTP server
inside the development container. The control terminates with curl 18 after
one truncated response; --retry-all-errors performs a second request and
produces byte-exact content. This tests interrupted-body recovery, not the
original CI curl 56 network path. Report: /work/nov05-atfe-retry-check.json.

## 2026-11-04 — UI accepted-main integration

Exact submitted 2829502c now passes all six workflows and 196 jobs, including
the replacement evidence publisher. Integrate accepted main dfb3ee87 to resolve
mergeability and include accepted Kermit pacing and CI queue/dispatch changes.
Only roadmap/history required conflict resolution; both historical sections
are preserved and current status is reconciled from the working roadmap.
Local integration passes 17 stack observer, nine resource-snapshot verifier and
seven UI memory tests, plus strict documentation and whitespace checks.
The merged runtime workflow retains UI capture and adds the accepted publisher
queue setting. No new emulator matrix is claimed; merged-version CI is required.


### 2026-11-04 — Migration delivery integration

Submitted `00eb48fd` merges accepted main `dfb3ee87` into PR #27. Both sides of the validation history conflict are retained; the roadmap uses current status and preserves M0–M7. Prior uncommitted roadmap retained at `research/nov04-migration-premerge-roadmap.md`. Migration checker, unit tests, SDK check and install rules are byte-unchanged from the preceding head; runtime/platform/workflows and transport files match accepted main. The only public-header difference is the existing iterator contract comment. Seven migration tests, Ruff without cache (host mount is read-only), strict docs and diff checks pass. Exact preceding b89d520d CI has two successful workflows and one running, 162 successful jobs and two running, no failures; evidence is `research/nov04-migration-final-ci-27.json`. New-head CI is not polled this submission turn, and the branch is not accepted.


### 2026-11-05 — Migration integration with accepted UI main

Local merge of cdd6bd86 into 00eb48fd has no code conflicts; both roadmap
and history conflicts are resolved, retaining distinct parent records. Existing
local documents were saved byte-for-byte with SHA256 manifest under
research/nov05-migration-premerge before the merge, and the historical local
appendix was restored. Initial merge refusal was an index/line-ending refresh
issue after restoring HEAD text, resolved without losing the saved documents.

Seven migration-checker tests and Ruff pass on the Windows host; checker, tests,
and installation rules remain unchanged from the prior branch head. Diff checks
pass. Strict documentation build and fresh CI are pending Docker recovery and
submission; this merge remains uncommitted/unpushed. The old publisher retry
cancellation is not accepted as CI success. M8.5 remains incomplete.
### 2026-11-05 — Allocation/UI integration candidate

PR13 head 5bc78efd passes 9 workflows, 199 jobs and one intentional skip after
publisher retry. Merging accepted UI main cdd6bd86 reveals four conflicts.
The isolated m8-allocation-ui-integration worktree preserves both allocation
and SP capture environment variables, all verifier flags, both regression
test groups and both history branches; the roadmap uses current reconciled
status. An added CLI test requires application-stack, launcher-stack and native
release gates in the combined invocation. All 11 test_ui_memory tests pass on
the Windows host; Ruff lint/format and diff whitespace checks pass.
The installed host Actionlint rejects the already accepted queue:max syntax;
that configuration is retained. Docker still returns HTTP 500; combined
emulator validation and modern workflow lint remain pending. No push or PR
acceptance is claimed, and existing dirty worktrees remain untouched.

## 2026-11-05 — Integrated documentation gates on host

The uncommitted migration/UI-main integration and allocation/UI-main integration
both pass `zensical build --clean --strict` with no issues, using an isolated
Windows Python virtual environment and Zensical 0.0.74. Logs are retained in
`research/nov05-m8-migration-check-docs.log` and
`research/nov05-m8-allocation-ui-integration-docs.log`. This proves documentation
buildability only; it does not replace container runtime or emulator acceptance.
Both candidates remain unpushed and unaccepted. Docker API observation still
returns HTTP 500; no existing runtime job was restarted.

PR #26 exact-head audit (`a0a31cb4`) finds nine successful workflows and one
running, 370 successful jobs, one intentional skip and two running jobs. The
toolchain-download retry job 126957988835 completed successfully; the branch
still awaits all gates. Full audit: `research/nov05-current-native-ci-26.json`.

## 2026-11-05 — Migration integration ready for fresh CI

Docker access recovered without restarting the original Notebook matrix.
The integrated migration candidate passes all seven migration tests and Ruff
in the development container; strict host docs already pass. Checker source,
regressions, SDK installation checks and installation rules are unchanged
from 00eb48fd. The merge brings accepted UI main cdd6bd86 into the delivery;
only documentation required conflict resolution. New-head CI remains required;
M8.5 acceptance is not claimed.
## 2026-11-05 — Native delivery integration with accepted UI main

Prior exact head a0a31cb4 passes all ten workflows: 372 successful jobs and
two intentional skips (research/nov05-native-integration-ci-26.json). Main
cdd6bd86 integration resolves history/roadmap conflicts and preserves both
execution-snapshot and stack-observer patch functions in prepare-x50ng.py.
All 19 snapshot tests and 17 stack-observer tests pass inside the container,
as do Ruff and strict host docs. A fresh pinned emulator builds and exports
both helper symbols: /work/nov05-native-integration/verified.txt.
Runtime, platform, public headers and code-relocation test sources are unchanged
from a0a31cb4. This is integration validation, not new runtime coverage or
completion of the production memory-origin collector. Fresh CI remains required.

## 2026-11-05 — Native branch accepted, migration transfer failure and interrupted matrix

PR #26 head 4571d52c passes twelve workflows, 390 jobs and two intentional skips,
then merges as 26140e1d. Evidence: research/nov05-resumed-ci-26.json. The merge
does not complete production memory-origin discovery, public library/Port1
operations or Port2 installation/authority/startup/reclamation.

PR #27 head 54b5291f has ten successful workflows and one failed workflow,
379 successful jobs, one skip and failed job 126971037182. HP40gs hpgcc-format
fails before application entry: directory fetch completes, payload ACK progress
stops for 90 seconds at sequence 0 with three NAKs/six resends. All 437 captured
data/ACK/NAK frame checks pass. A receiver Timeout error frame is retained
separately; this does not establish delivery or the root cause. Artifacts:
research/nov05-pr27-hp40-format; packet report:
research/nov05-pr27-hp40-format-packet-audit.json. No blind retry requested.

Docker reports container exit 255 at 2026-11-05 10:53:49 UTC, OOMKilled=false.
Only after terminal confirmation was the original container started again.
No original child process survived. HP39g+ saved reports show all three Stock
launches and settled returns; the maintained verifier passes after restart,
including pixels/persistence and touched stacks 2504/2504/2224 of 8192 bytes.
The source-input hash seal is checked before resume. HP39g+ artifact hashes
were not persisted before interruption, so recovery explicitly records that
they are captured after restart rather than claiming pre/post identity.
research/nov05-backup-resume.py preserves earlier models and resumes only
HP39gs/HP40gs in the existing output tree, with a one-run marker. Complete
six-model acceptance still requires the remaining results and independent audit.

## 2026-11-05 — Origin-derived repair planning

Local branch m8-origin-repair-plan adds hpclang_rpl_code_origins_plan: resolve
five proven address-source tokens to guarded original nibble cells, check the
consumed value, reject inconsistent duplicate sources, and sort/coalesce edits
by mapping/address. Unchanged digits remain in the plan so an independently
discovered full pointer field can deduplicate. No memory writes or allocation;
errors preserve output. Caller still proves address use, mapping identity,
replacement target, dependencies and complete discovery.

The maintained RPL code tests pass with GCC ASan/UBSan, including all 120 source
permutations, dispersed mappings, duplicate sources, unknown/stale/invalid cells
and callback failures. ARMv4T Thumb compilation and Clang static analysis pass;
clang-format passes. Evidence is under /work/nov05-origin-plan.

research/nov05-entry-origin-plan.py replaces the earlier hand-written repair
fields with plans generated from captured ROM-path origin tokens. Both HP49g+
and HP50g saved-state catalog moves continue through the original ROM path;
independent duplicate system-root discovery merges, and stale/conflicting
plans reject with zero writes. Report:
/work/oct31-entry-snapshot/entry-origin-plan.json. This is saved-state replay
through the first indirect jump, not a fresh Stock return or complete automatic
production source discovery. Candidate remains local and unpushed.

## 2026-11-05 — Maintained origin-repair continuation gate

The maintained threaded_return.py gate now compiles origin-repair.c and the
shared threaded-return.c fixture. Each model retains 32 baseline/move cases
and 40 omission controls and adds 16 origin-plan cases. All pass for HP49g+
and HP50g against the retained original-ROM state and trace. Ten changed-input
controls reject and remove stale reports; Ruff, C formatting and strict docs
pass. Evidence: /work/nov05-maintained-origin-repair. This promotes the repair
experiment to a reproducible repository gate without claiming general source
discovery, later Stock return, or physical hardware acceptance.

## 2026-11-05 — Origin repair draft submitted and five-model Notebook audit

Draft PR #31 submits e3e467b2, incorporating the maintained origin-repair gate
and accepted main 26140e1d. Prior pushed parent 4571d52c was audited before
submission: all twelve workflows pass, 390 successful jobs and two intentional
skips. No new-head CI inspection in the push turn. The maintained private-ROM
gates pass 32 baseline/move, 16 origin-plan and 40 omission cases per model,
plus ten altered-input rejections. Strict docs, Ruff and formatting pass.
Evidence: /work/nov05-maintained-origin-repair; source planning evidence remains
under /work/nov05-origin-plan. Production discovery and M8.0 stay open.

Notebook resume completes HP39gs. Independent audit now covers HP48gII,
HP49g+, HP50g, HP39g+ and HP39gs (fifteen launches), retaining HP39g+'s
post-restart artifact-hash qualification in the output. The report remains
complete=false while HP40gs runs in the existing resumed matrix. Evidence:
/work/nov05-backup-frame-resources/independent-persistence-audit.json.

## 2026-11-05 — Notebook six-model resource audit complete; allocation integration running

The resumed Notebook matrix completes HP40gs and exits successfully. Independent
audit reports complete=true for all six models and eighteen launches, checking
sealed inputs, retained artifacts, content/pixels, settled return and budgets.
HP48gII stack usage is 7744/5904/3656 bytes; HP49g+/HP50g each use
7752/5912/3664; HP39g+/HP39gs/HP40gs each use 2504/2504/2224, all within 8192.
HP39g+ retains the explicit post-restart artifact-hash qualification; the other
five models retain pre-execution seals. Evidence:
/work/nov05-backup-frame-resources/independent-persistence-audit.json.
Four earlier SD-export launches retain separate independent validation under
/work/nov05-export-frame-resources. Strict Notebook docs, Ruff and formatting
pass. These instrumented app/store/UI checks do not complete release or hardware
acceptance. The current remote USB-transfer failure remains unresolved.

Allocation/UI integration now includes accepted native main 26140e1d, with only
history/roadmap conflicts resolved in this latest merge. All 37 combined verifier
tests pass, and a fresh emulator plus universal UI application build succeeds.
The unchanged candidate is sealed for six Direct/six Stock cases, including
native allocation/release, application/launcher stacks and resource snapshots.
The matrix is running at /work/nov05-allocation-ui-combined; no completion claim.
PR #31 is observed queued/running, with no completed failure yet; not accepted.

## 2026-11-05 — CI packet deadline and local ROM fixture diagnosis

PR #31 job 127210261348 fails inside test-kermit-server.py, not native
storage execution. Its debug timer records a 50 ms select pause lasting
4.719 s, so the peer's 3 s packet deadline expires before the retransmit.
The local fix gives packet arrival 10 s of scheduling slack; explicit 30 ms
turnaround, 15 s backoff, byte/CRC and sequence checks remain unchanged.
The full bundled-Kermit PTY test passes in /work/nov05-kermit-scheduling;
a separate 4.719 s delayed-packet check exceeds the previous deadline and
then passes exact payload/CRC checks. This is not a fix for the unresolved
HP40gs calculator USB failures. Change remains unpushed.

Allocation/UI combined validation proves HP48gII Direct and Stock, including
6164 native block bytes returned and fourteen lifecycle snapshots. Its
terminal HP49g+ Direct failure occurred before application entry: the fresh
emulator had no firmware, because the local orchestration omitted the CI
firmware preparation step. Ran the same bootloaders/official make targets;
resume preserves completed case hashes, source/artifact seals, failed log
and state, and adds firmware hashes. Remaining matrix is running under
/work/nov05-allocation-ui-combined; no full-matrix completion claimed.

## 2026-11-05 — Data-instruction value/origin evaluation

Local 17b7f6be adds an internal C evaluator for inspected literals, assignments,
exchanges, memory loads and D0/D1 adjustments. Values and origins advance
together; failed reads/token resolution preserve all output state. Stores and
control transfers remain unsupported. Computed next-PC captures have unknown
origins rather than pretending to name encoded literal cells. Address uses,
mapping guards and path ownership remain the collector's responsibility.

New tests cover data-source propagation, each failed load/token position,
whole-register copies and zeroing, wrapped 16-nibble literal loads, next-PC
capture, address overflow/carry and bounds. The full rpl_code unit executable
passes GCC ASan/UBSan; ARMv4T compilation and Clang static analysis pass.
Independent comparison with captured original HP49g+/HP50g interpreter states
matches 30 supported data steps, including origins and instruction lengths.
This comparison seeds each instruction from its recorded incoming state; it
does not yet prove an autonomous whole-path walker or production integration.
Evidence: /work/nov05-data-step/entry-data-steps.json and analysis.plist;
reproducer: research/nov05-data-step-trace.py. Follow-up remains unpushed while
the previous PR #31 CI runs.

Separately, Notebook integration 3ce8acb0 passes all 172 C/C++ ASan/UBSan tests
in /work/nov05-notebook-parent-unit/run.log. Python tooling is separate (25
focused tests previously passed). Six-model persistence/backup remains active;
no all-model completion is inferred from the completed subset.

## 2026-11-05 — Single-seed execution-path comparison

The reference walker seeds registers, carry and circular return stack once at
the captured entry. C data evaluation plus explicit Python return/branch and
D.A increment semantics calculates 21 instructions on each original 49g+/50g
image through first indirect dispatch. Intermediate recorded states are read
only after each computed step for comparison; no step reloads its values from
the trace. Registers, carry, return-stack cells and cursor all match. Memory
load sources are discovered from computed addresses and propagated tokens.

Evidence: /work/nov05-data-step/autonomous-path.json; reproducer:
research/nov05-autonomous-data-path.py. This strengthens the single-instruction
checks without claiming a production C control-flow walker, complete execution
closure, mutation authorization or hardware qualification. Native integration
remains open. Notebook backup process 14395 and its HP39gs emulator/transport
children were confirmed live; no timeout-based restart was performed.

## 2026-11-05 — C direct-control evaluation

Local 1d798641 adds control_step for RTN/RTNSC/RTNCC, direct jumps/calls and
GOC/GONC including conditional returns. Consumed return origins are reported
before clearing a slot; generated call returns discard the overwritten origins.
Unsupported mode/predicate state is not skipped. All output state is preserved
on errors. Direct branch operand repairs remain a separate responsibility.

GCC ASan/UBSan tests cover all eight circular cursors, both carry states,
taken/untaken conditions, signed displacements, generated calls/returns and
read failures. ARMv4T compilation and Clang analysis pass. Replacing Python
return/branch calculations with this C evaluator preserves both original-model
21-instruction comparisons, including register/carry/stack/cursor state.
Evidence: /work/nov05-data-step/control-path.json and control-analysis.plist;
reproducer: research/nov05-control-path.py. D increment and indirect-dispatch
orchestration remain in Python; production collector/mutation integration and
complete caller coverage remain open. No push or new CI acceptance is claimed.

Notebook integration's five completed model runs are retained; HP40gs is active.
The current independent persistence audit still covers two models, not all six.

## 2026-11-05 — Integrated Notebook six-model acceptance

Integration 3ce8acb0 passes all six Stock persistence/backup cases (18 launches)
and the complete independent input/artifact/pixel/return/resource audit:
/work/nov05-notebook-parent-backup/independent-persistence-audit.json. Artifacts
were sealed before each execution, including HP39g+; no restart qualification
is needed for this new run. Peak touched stack is 7760/8192 on HP48gII,
7768/8192 on HP49g+/HP50g, and 2520/8192 on HP39 models. Backup at maximum note
length is included where supported. Instrumented fixture coverage does not
prove all shipped-loop paths, firmware/launcher reservations or hardware.

Two-model SD export passes four launches and independent retained raw-card
checks, including exact UTF-8, maximum-length output and preserved KEEP.TXT.
All 172 C/C++ ASan/UBSan tests, 25 focused Python tests and strict docs pass.
Before delivery, exact previous head 3312be9c still has one failed HP40gs
system-services USB transfer before app entry; no transport fix is claimed.
The changed, freshly tested integration is a new delivery, not a blind retry
or proof that the historical transport failure is resolved.

M8.0 local 4b325099 adds explicit decimal mode, SETHEX/SETDEC and D.A increment.
Original-ROM probes on both models confirm mode-dependent arithmetic and the
mode field at CPU+0x974. Nondecimal digits in decimal arithmetic are unsupported.
Sanitizer/ARM compile/analysis pass; C-evaluated single-seed paths still match
21 instructions per model, now also comparing decimal mode. Python organizes
the loop and token ownership; production integration remains open. Evidence:
/work/nov05-data-step/arithmetic-mode.json and c-evaluated-path.json.

## 2026-11-05 — Unified C execution-step integration

Local 5b57f7fe combines data, direct-control, PC exchange, indirect dispatch and
C/RSTK transfers. It emits load-address, register-target, memory-target and
return-target source tokens; direct branch operands retain their own descriptor.
Errors preserve the complete simulated state and use report. Sanitizer tests
cover multi-load dispatch, read/token failures, all circular-stack positions,
capture invalidation and generated calls/returns. ARM compile/analysis pass.

Both captured original-model paths now pass 21 calls to the same C step API,
with nine address uses per model. Python provides only mapping/token callbacks,
looping and output comparison. Evidence: /work/nov05-data-step/unified-execution.json;
reproducer: research/nov05-unified-execution-path.py. Production collection and
guarded mutation integration are still open. ARM -Os static local frames are
1464 bytes for execution_step and 1272 for its data_step callee (not a total
stack bound); platform integration must account for nested decoders/callers.

## 2026-11-05 — Discovered origins drive actual catalog movement

The unified C path now starts directly from saved CPU memory and the captured
entry PC; trace states are comparison-only. Its discovered memory-source uses
feed the existing C origin planner and actual catalog mover. Both 49g+/50g
saved states resume along the original ROM path to the same indirect target.
Each valid move performs 10658 nibble writes; conflicting and stale plans both
reject with zero writes and unchanged state. Native caller origins, generated
call returns and unchanged ROM-source obligations are checked in this bounded
fixture. Source locations are selected from reported uses, not manually supplied
memory-field constants. This remains saved-state evidence, not production
collection, complete reference closure or a full Stock return.

Evidence: /work/nov05-data-step/discovered-origin-move.json, linked by hashes to
unified-execution.json and discovered-origins.json. Reproducer:
research/nov05-discovered-origin-move.py. An initial CI status read hit API 502;
the read-only exact-head audit was repeated successfully, without rerunning CI.
Notebook 384ae39d now has 12 queued workflows/20 queued jobs; no CI acceptance.

## 2026-11-05 — Native execution capture delivery

Capture implementation `123fe460` reads the reviewed HP49g+/50g CPU layout
through the state-relative reader, retaining 256 nibble dependencies and native
source identities. Entry-PC provenance remains a separate caller obligation.
Both full unit targets pass GCC ASan/UBSan, including capture failure injection
at all 256 positions for four failure modes. ARM compilation passes; analysis
with the repository's intentional fixed-address-access exclusion reports zero
diagnostics (capture-analysis-qualified.plist). The earlier raw report retains
three fixed-address warnings in existing hardware page-table accesses.

Both captured-execution.json and captured-origin-move.json match current source
hashes. Each model completes 21 evaluated instructions and nine address uses;
the actual catalog move performs 10658 nibble writes and original ROM execution
reaches the first indirect target. Stale/conflicting plans reject with zero
writes. Evidence is under /work/nov05-data-step; reproducers are
research/nov05-captured-execution-path.py and nov05-captured-origin-move.py.
This is bounded saved-state validation, not complete execution coverage,
production mutation integration, full Stock return or hardware acceptance.

## 2026-11-05 — Captured native origins reach repair planning

Local implementation 806f7a21 adds a read-only native-origin resolver for the
existing origin planner. It accepts exactly the 195 source cells seeded by
execution capture, preserves output on failure, and retains caller-supplied
mapping identity and normalized field coordinates. Partial/cross-word sources
remain nibble edits, not whole-register repairs. Full-word native repair guards,
mapping lifetime and mutation integration remain caller obligations.

The complete stock-memory unit target passes ASan/UBSan, including exhaustive
state-offset classification, D0/return-stack/cross-word source planning, stale
consumed values, reader errors and malformed nibble rejection. The target now
links rpl-code.c to exercise the actual planner. ARM compilation and qualified
static analysis pass. Both original saved-state paths project their captured
native return source through this C resolver and reject stale use values;
the prior catalog movement/original-ROM continuation checks still pass.
Evidence: /work/nov05-data-step/native-origin-plan.json and
captured-origin-move.json. Reproducer: research/nov05-native-origin-plan.py.
This is local bounded validation; no production native writeback is enabled.

## 2026-11-05 — Native source edits join catalog transactions

Local implementation 40d7d1b7 converts normalized native source fields into at
most two masked ARM-word edits, retaining full-word expected values and observing
all source-word nibbles. The catalog transaction merges compatible shared-word
edits with register/native-root repairs, preserves unselected bits, and rejects
conflicts or stale complete words before writes. Explicit replacements are not
shifted again. Source identity, disjoint owned storage, target semantics and
exclusive mapping/state lifetime remain caller obligations.

Complete stock-memory and allocation-wrapped mutation unit targets pass
ASan/UBSan. Conversion covers all 70 in-register 1..5-nibble windows and 64
injected cross-word read/dependency failures. Transaction checks include growth,
contraction, order-independent/duplicate merges, existing masked roots and
register aliases, nine malformed/stale/conflicting cases with unchanged native
words and main RAM, and INCOMPLETE after a commit-stage failure. Both changed
runtime sources pass ARM compilation and qualified static analysis.

Both saved HP49g+/HP50g states now use C-discovered return-source tokens through
the resolver, converter and actual catalog transaction. The native caller is
no longer separately supplied as an automatic root. The entire modified native
state matches the expected single caller-field change; original ROM continues
through the first indirect target. Four stale/conflicting native/main-memory
controls per model reject with zero writes and unchanged native/main memory.
Evidence: /work/nov05-data-step/native-writeback.json, linked to the captured
execution report and implementation source hashes. Reproducer:
research/nov05-native-writeback.py. This remains bounded saved-state validation,
not complete execution coverage, live launcher integration or full Stock return.

## 2026-11-05 — Negotiated suspended execution context

Implementation d1f731c9 introduces an optional HPCX capability prefix inside the
code payload (the 16-byte HPC1 header is unchanged). New runtime entry is at
offset eight; existing launchers already use the declared entry offset. After
unpacking, supporting HP49g+/HP50g launchers publish RPL5 only for requesting
images, naming the saved post-ARMSYS PC word. Images without that request retain
the existing context versions. Runtime readers preserve RPL2/RPL3/RPL4 prefixes
and existing Port0/Port1 services; older contexts never expose an execution PC.

Nine related targets pass ASan/UBSan: port_memory, port1_bounds, port, object,
object_store, device, rpl_stock_memory, rpl_mutation and stage_image. Exact-size
old-prefix allocations exercise absent-extension safety. Independent zlib cases
check requested/non-requested prefixes in raw and compressed images. The
code-relocation application and all six launchers build; an independent audit
unpacks each launcher and matches the complete payload, entry and capability
bytes. The legacy artifact has entry offset zero. Stage-image static analysis,
Ruff and strict candidate documentation build pass.

Fresh HP49g+/HP50g Stock native-call fixtures validate that the negotiated PC
field matches the saved return PC and use boot metadata for the CPU state.
Both complete application execution, catalog/attachment checks and original
Stock return; sealed source, binary and initial-state hashes remain unchanged.
Evidence: /work/nov05-entry-context/{unit.log,app.log,artifact-audit.json,stock.json}.
Reproducers: research/nov05-entry-context-{build,artifacts,stock}.py.
This supplies the formal entry contract; it does not yet wire the complete
execution collector into public mutation or prove all execution-reference paths.

## 2026-11-05 — Guarded collection from actual Stock entry

Local implementation bfc3edd2 adds rpl-execution.c/h to the runtime profile.
It captures the negotiated entry and CPU state, observes instruction/data reads,
and reports supported steps and address uses. Boundary stop, budget exhaustion
and unsupported/error termination are distinct; no return means unrestricted
reference completeness or mutation permission. Source/mapping qualification and
exclusive state lifetime remain caller obligations. Work state is caller-owned
scratch; error observations must be discarded.

Ten related CMake targets pass ASan/UBSan, including fault injection at every
read/observation/token position of the two-instruction unit fixture, visitor
errors, budget exhaustion, unsupported continuation and legacy-entry rejection.
ARM compilation/analysis and six-launcher payload audit pass. The collector's
own ARM frame is 248 bytes, not a bound on total nested stack use.

The maintained native-call Stock fixture now invokes the production collector
through live mapped readers and retains/revalidates its guards before recording
EXECOBS. Both HP49g+/HP50g complete 21 instructions, nine address uses and 78
guards through target 0x3130. Observations: 349 instruction, 30 data, 256 native
CPU and eight entry-PC nibbles. Both fixtures retain catalog/attachment checks
and return to Stock. These bounded observations do not authorize new mutations.
Separately, the C collector matches every register, return-stack, mode and PC
state in both saved original-ROM traces; a 20-step budget returns BUDGET and
legacy contexts reject without reads. Evidence under /work/nov05-execution-collector:
stock.json, unit.log, artifact-audit.json and collected-execution.json.
Reproducers: research/nov05-execution-collector-{build,stock}.py and
research/nov05-collected-execution-path.py. Full execution coverage and integration
of collected uses into complete public mutation plans remain open.

## 2026-11-05 — Continuation boundary and toolchain download failures

Original-ROM ARM traces on both saved HP49g+/HP50g states confirm that the two
successive dispatches at Saturn 0x3130 are real executions of 81BD, not duplicate
logging. This instruction changes the low 32-bit halves of B and D, performs
three dependent five-nibble reads, updates A and D0, and selects a new PC.
The first observed execution returns to 0x3130; the second reaches 0x28fc.
All captured register, flag and return-stack bytes match the independently
calculated transitions in both models. Dispatch capture reconstructs mappings
from live SRAM. Original sealed 24-dispatch reports remain untouched.

Evidence: /work/nov05-continuation-arm/{hp49gplus,hp50g}.json and
checked-transitions.json. Reproducers: research/nov05-continuation-{arm,check}.py.
This qualifies only those observed transitions. It does not add production
81BD support, general edge-case coverage or mutation permission. The current
collector still stops at the previously validated 21-instruction boundary;
the next extension needs multiple dependent read origins and arithmetic effects.

Exact-head CI audit found two failures on #19 afc9e70f: Stock ports / hp50g /
installation (127262244111) and retirement (127262244168), both in setup-atfe.
Retained job logs show HTTP 504 on the initial download and all three retries,
then curl exit 22. Emulator setup and native port execution were skipped.
These are observed toolchain-download failures, not evidence of port-test
failure or successful acceptance. The workflow still has pending jobs; no
blind rerun or merge was performed. Logs: research/nov05-ci-127262244111.log
and research/nov05-ci-127262244168.log. Other audited deliveries remain pending.

## 2026-11-05 — Guarded native 81BD execution

Implementation 9865ee8b adds qualified HP49g+/HP50g native 81BD semantics to the
execution evaluator. Each step reports three dependent load addresses and the
resulting memory target. Loaded A digits retain their memory origins; arithmetic
on the low 32-bit B/D words and D0 clears affected origins. Decimal mode does
not change native binary arithmetic. The computed first address remains unknown
for direct repair; zero origins never authorize an unguarded edit. Out-of-range
reads and noncanonical D0 results reject, with state and uses unchanged.

Eleven related sanitizer targets pass, including rpl_code/rpl_execution and
the complete allocation-wrapped mutation target. Unit cases inject unavailable,
malformed and token failures at all 15 dependent data digits, plus instruction
read failures, truncated instructions and pointer-boundary rejections. Tests
check four uses, origin preservation/invalidation and untouched flags/return
stack. ARM static analysis reports zero diagnostics; execution_step's own frame
is 1576 bytes, not a total call-chain stack bound.

The C collector matches all 23 saved original-ROM transition states. A separate
controlled original-ROM matrix passes 16 cases per model, covering B underflow,
high bits, D overflow, both decimal modes and D0's highest canonical result.
These tests do not qualify arbitrary mappings, interrupts or other firmware.

Fresh actual Stock runs on both models pass 23 collected instructions, 17 uses,
84 revalidated guards and final target 0x28fc. Observation counts are 401 code,
60 data, 256 native and eight PC nibbles. Catalog/attachment checks and settled
Stock return pass. Inputs and artifacts remain hash-sealed. All six launchers
build and pass independent payload/decompression audit. Ruff, formatting and
strict docs pass. Evidence: /work/nov05-threaded-execution/{unit.log,stock.json,
artifact-audit.json,collected-execution.json,rom-matrix.json,code.plist}.
Reproducers: research/nov05-threaded-{build,stock,execution-path,rom-matrix}.py.

The maintained fixture deliberately stops after two 81BD steps. Full execution
coverage, computed-reference proofs and integration with complete public
mutation planning remain open; this does not finish M8.0. Exact-head CI remains
pending; #19 retains the two investigated toolchain HTTP 504 failures.

## 2026-11-05 — Collected-use repair batches and catalog integration

Implementation 78ac05bf adds hpclang_rpl_execution_plan_uses. It resolves every
consumed source digit, including unchanged values, into normalized one-nibble
edits. Consistent cross-step/partial aliases deduplicate; stale, unknown,
conflicting or over-capacity inputs latch an error and invalidate the batch.
Replacement meaning, physical alias qualification, guards, direct branches and
complete coverage remain caller obligations. The planner performs no writes.

Integration exposed rejection of a normalized digit already covered by a
complete catalog root. Catalog transactions now reuse agreeing edits wholly
contained in an earlier field, preserving single-write behavior and late
geometry publication. Conflicting or other partial overlaps still reject.
Ninety growth/contraction cases cover all contained windows and stale/conflict
variants. A two-instruction evaluator-to-planner unit path checks all generated
edits, unchanged-source conflicts, resolver failures, unknown origins, capacity
exhaustion and consistent/inconsistent overlapping five-digit windows.

Twelve sanitizer targets pass, including reference planning and the complete
allocation-wrapped mutation target. Both changed modules have zero ARM analyzer
diagnostics; planner's own frame is 200 bytes. Six-launcher build and independent
payload audit pass. Fresh Stock regressions on both models retain 23 steps,
17 uses, 84 guards, catalog/attachment checks and settled return. These Stock
tests exercise collection and catalog regression, not an all-use public plan.
Evidence: /work/nov05-execution-plan-final/{unit.log,stock.json,artifact-audit.json,
plan.plist,mutation.plist}; source hashes are retained and rechecked.

A separately qualified subset from the C-collected saved-state report passes
the new planning bridge, native-word conversion and actual catalog transaction
on both models. Each valid case performs 10658 nibble writes and continues in
original ROM through the first indirect target; four memory/native stale or
conflict cases reject with zero writes and unchanged state. Evidence:
/work/nov05-execution-plan/native-writeback.json; reproducer:
research/nov05-collected-writeback.{c,py}. This subset is not all-use closure.

The 23-step trace still contains three unknown-origin uses: generated return
0x88996 and B-relative loads at 0x88da8/0x88da3. Their semantics require separate
proof rather than omission from a complete plan. Further continuation, public
library/Port1 integration and M8.0 acceptance remain open. Exact-head CI remains
pending; #19 retains its two investigated HTTP 504 toolchain failures.

## 2026-11-05 — Computed address source offsets and relocation

Implementation 8e7f1600 retains low-address source tokens plus a canonical
20-bit modular adjustment. Repeated 81BD B decrements accumulate -5/-10 without
pretending the computed digits reside in the original source cells. The use
planner inverts the offset before validating and merging source repairs.
Full low-address copies/exchanges retain the formula; partial overwrites discard
it, high-only writes preserve it, and unsupported stores/RSTK expression transfer
do not mislabel base digits as computed digits. D/D0 arithmetic remains conservative.

The actual B-relative source is system field 0x806f3, loaded during the helper,
not the initially saved B word. Both saved traces retain its five tokens for
loads at 0x88da8/0x88da3. Twelve sanitizer targets pass, including repeated
decrement, copy/exchange/partial overwrite, memory/literal effects, RSTK
invalidation, modular wrap, inverse-plan aliases and bounds. ARM analysis has
zero diagnostics; execution_step/data_step own frames are 1632/1336 bytes,
not total call-chain bounds. The original-ROM 32-case instruction matrix passes.

Both fresh live Stock runs observe two derived uses from 0x806f3, final offset
0xffff6, 23 steps, 17 total uses and 84 guards; catalog/attachment and settled
return checks pass. Six-launcher payload audit and strict docs pass. Evidence:
/work/nov05-affine-final/{unit.log,stock.json,artifact-audit.json,code.plist,plan.plist};
/work/nov05-affine-execution/{collected-execution.json,rom-matrix.json}.

Separately qualified derived uses enter repair planning and the catalog
transaction alongside existing roots. Both saved-state moves perform 10658
nibble writes and replay all 23 original-ROM steps through two 81BD exits to
0x28fc. Four prior stale/conflict controls plus inconsistent inverse results
and unknown derived sources reject with zero writes and unchanged state.
Evidence: /work/nov05-affine-repair/writeback.json; reproducer:
research/nov05-affine-writeback.{c,py}. This does not establish all-use closure.

The bounded trace now has one unknown-origin use, generated return 0x88996.
Generated-PC semantics, remaining continuation, mapping/state qualification and
complete public mutation planning remain open. M8.0 is incomplete.

\#19 Core runtime 42023596098 completed with only the two investigated setup-atfe
HTTP 504 failures. A failed-jobs-only rerun was accepted; no retry result was
polled this turn. Original failures remain in history and acceptance is pending.
Request record: research/nov05-toolchain-retry.json.

## 2026-11-05 — Generated return producer validation

Implementation 6816ae8d records call PC+1 separately from nibble origins in
simulated return-stack slots. Calls overwrite stale provenance, nested calls
retain their own producers, and returns consume/clear the corresponding tag.
C/RSTK transfers conservatively discard tags instead of pretending a generated
value is an original stored field. Ordinary source planning rejects tagged uses.

hpclang_rpl_code_generated_return_plan re-inspects the guarded producing call,
checks the observed old fallthrough and requires the proposed return to equal
the relocated call's fallthrough. It returns any branch-operand patch through
the existing qualified branch planner; it never invents a return-field write.
Caller still proves mapping identity, complete instruction lifetime, guards and
replacement semantics. Zero proves this relation only, not a complete plan.

Twelve sanitizer targets pass. New tests cover nested calls at all stack
cursors, overwrite/pop behavior, relative and absolute calls, source-only,
target-only and combined movement, contraction, exclusive move endpoints,
20-bit wrap, split instructions, read failures and malformed source records.
ARM analysis has zero diagnostics; execution_step/control_step/generated-plan
own frames are 1680/336/128 bytes, not total call-chain bounds. All six launcher
payloads pass independent audit; strict docs and source quality checks pass.

Both fresh live Stock cases validate one generated return against its original
call and guard the additional reads. They retain 23 steps, 17 uses, two B-derived
uses, catalog/attachment checks and settled return. The saved-state C trace
identifies return 0x88996 as produced by call 0x8898f; no consumed use in this
bounded trace lacks either original source tokens or a generating call.
Evidence: /work/nov05-generated-execution/{unit.log,stock.json,artifact-audit.json,
collected-execution.json,rom-matrix.json,code.plist}.

Generated-return validation joins the separately qualified source/derived
repair fixture. Both catalog moves perform 10658 nibble writes and continue
through all 23 original-ROM steps to 0x28fc. Nine stale/conflict/unknown or
incorrect-producer controls per model reject with zero writes and unchanged
state. Evidence: /work/nov05-generated-repair/writeback.json; reproducer:
research/nov05-generated-writeback.{c,py}. Remaining continuation, complete
all-use mutation integration and public library/Port1 acceptance stay open.

\#18 has eleven successful workflows and one pending ci-evidence publisher
(job 127325531362); no acceptance/merge yet. #19's investigated HTTP 504 retry
is queued, not passed. Historical failures remain retained.

## 2026-11-06 — Continuation boundary and remote delivery audit

Previous turn made progress: generated return producer validation was pushed
in 98094351. Fresh original-ROM observation now records 81 dispatch states per
model without emulator errors. The C collector matches the first 24 transitions
(all registers, flags, PC and return stack), then returns UNSUPPORTED at 0x2900
on B6A. This identifies the next implementation gap; the remaining original-ROM
trace is observational evidence, not supported execution or complete coverage.
Evidence: /work/nov06-continuation-arm/{hp49gplus,hp50g}.json and
/work/nov06-continuation-check/collected-execution.json. Snapshot/ROM hashes are
checked against the original entry; prior sealed reports are preserved.

\#19 afc9e70f passes all seven workflows and 197 jobs, including both previously
failed toolchain-download jobs, and is merged as 89fe4a44. Installed-SDK and
independent four-case console/FAT/return evidence were rechecked before merge.
\#13 e8ad129f and #18 1b24a09f each pass all twelve workflows, 390 jobs and two
intentional skips; neither is merged yet following the main update.
\#14 384ae39d has 400 passing jobs, two skips and two failed Stock jobs:
127337979669 (hp39gs system-services) and 127337980238 (hp39gplus display).
Both logs show USB host-gate failure before application entry. Root causes
remain unresolved; no rerun requested. #31 98094351 has two failed Quality jobs
127654849622/127654830338, both reporting only stage1.c clang-format violations.
The C correction changes whitespace only. Full checking also found Python line wrapping in call_roots.py; its correction preserves the AST. All 621 native files and 146 LF-normalized Python files pass formatting. Remaining CI jobs are ongoing.
Logs: research/nov06-ci-<job>.log. No milestone is newly declared complete.

## 2026-11-06 — Selected-field subtraction and the next provenance gap

Implementation c9a5139f evaluates BfA (A=A-C, fields 0..7), including P/WP
fields, independent borrow and decimal/hexadecimal modes. Unselected register
digits survive. Selected invalid BCD digits reject atomically. Written source
tokens are cleared; overlapping modular-offset expressions are invalidated.
The two-operand expression is not yet represented for relocation planning.

Twelve sanitizer targets pass, including full mutation allocation checks.
Field/P/mode tests cover output and origin preservation/invalidation and each
instruction read failure. 160 controlled original-ROM cases pass across both
models. The ROM fixture executes a real P-setting instruction from a distinct
old P value so interpreter caches are updated; directly overwriting P alone
initially produced an inconsistent decimal fixture, corrected before acceptance.
No ROM behavior was weakened to match the implementation.

Both saved-entry C traces now match all registers, flags, PC and return stack
for 30 transitions, stopping unsupported at 0x2c34. The indirect use at 0x2903
has value 0x2907 and two unknown low source digits following A-C; retaining
numerical execution does not establish repair authority. This is a concrete
remaining source-expression gap, not full reference coverage.

ARM static analysis has zero diagnostics. At -O2 the data-step and execution-step
own frames are 1336/1712 bytes, not total call-chain bounds. All six launchers
pass independent payload/decompression/prefix checks. Fresh maintained Stock
regression passes on HP49g+/HP50g with source/artifact/state hashes checked
before and after, retaining its 23-step bounded probe and settled return. It
does not claim the new 30-step trace is integrated into live mutation planning.
Evidence: /work/nov06-subtract/{unit.log,rom-matrix.json,code.plist,code.su,
artifact-audit.json,stock.json} and
/work/nov06-subtract-continuation/collected-execution.json.

Exact-head audit: #31 1edc4599 has two pending/four queued workflows and seven
queued jobs; no failure reported yet. #13 remains all-green at its head but conflicts with accepted main. During
the mainline Stock wait, #18 integration 8956de50 resolves documentation-only
conflicts with 89fe4a44, preserving both histories. Four actual unittest cases,
Ruff, ShellCheck and strict docs pass; runtime entry and regression source blobs
are identical to green 1b24a09f. Integration still needs submission/new CI;
neither branch was merged.
\#14 retains two diagnosed pre-entry host-gate transfer failures, unresolved.
M8.0 and M8 overall remain incomplete.

## 2026-11-06 — Two-operand source repair constraints

Implementation 4a78bb52 adds hpclang_rpl_execution_plan_subtraction. It verifies
the original result/borrow from recorded operands and the proposed result from
both replacements. A borrow change rejects, preserving carry-dependent flow.
All five left digits and only participating right digits enter the same
normalized edit builder as other consumed values. Unchanged dependencies remain
constraints; aliases merge only when expectations/replacements agree. Left
modular offsets are inverted; adjusted right operands remain unsupported.
The caller still captures the original operands, guards instruction/P/mode and
proves the relation supplies the consumed value. No automatic expression
retention/propagation or complete mutation permission is claimed.

Twelve final sanitizer targets pass (/work/nov06-expression-final/retest.log,
retest-inputs.json). Tests execute original and repaired operands through the
C evaluator, cover decimal/hex borrow, source offsets, stale/unknown operands,
capacity, aliases and unchanged dependencies. An intermediate assertion wrongly
required a conflict on unused right high digits after dependency narrowing;
the corrected case conflicts on a participating digit and separately proves
unused high-digit alias changes are harmless. The original failed log is kept
in unit.log; final retest passes all twelve targets.

Both captured C paths retain pre-subtraction operands from the verified ROM
trace. The actual result 0x2907 depends on five A-source digits at Saturn
0xffec4..0xffec8 (SRAM) and two C-literal digits at 0x28fe..0x28ff (Flash).
The proof resolves physical aliases and requires exactly these seven sources.
Every stale-source control rejects. An earlier consumed value shares A's source;
a locally valid change to 0x3907 is rejected when that earlier use stays fixed.
No native/Flash writes occur. Proof: /work/nov06-expression-plan/source-proof.json;
captured operands and 30-step comparisons: /work/nov06-expression-operands/.
This closes a relation-planning gap, not collection/full-mutation integration.

ARM analysis has zero diagnostics. Own frames for ordinary-use planning,
subtraction planning and its arithmetic helper are 208/272/40 bytes, not total
call-chain bounds. Formatting and diff checks pass. Existing execution paths
and the prior maintained Stock gate are unchanged; no fresh Stock claim is
made for this new caller-driven planning API.

During the concrete mainline sanitizer wait, #13 integrates accepted main as
46a4cc74. Only roadmap/history conflict; both histories are preserved. Runtime,
headers, platform, E2E, tools, CMake and workflow trees equal green e8ad129f.
37 verifier tests, three Aplet identity tests and strict docs pass. Earlier
all-six Direct/Stock resource evidence is retained, not rerun or newly claimed.
Its new integration still requires CI; #18 is also queued/running. #14's two
pre-entry USB failures remain unresolved. M8 is incomplete.

## 2026-11-06 — Automatic arithmetic expression recording in collection

Implementation c1c7bf87 adds an optional caller-owned derivation callback to
the execution collector. The derived evaluator records BfA fields wholly within
the low five digits, using original operands and observed result/borrow. The
callback returns five nonzero result-fact tokens in a separate namespace.
Ordinary copies/exchanges propagate these tokens; partial overwrites replace
only affected facts. Later records can refer to earlier facts, but recursive
planning/partial-expression expansion remain separate work. Physical resolvers
must reject expression tokens; they are not writable memory addresses.
Legacy evaluator entry points retain their prior behavior with no callback.
Failure leaves step outputs unchanged; all speculative callback records must
be discarded if a step or collection fails. Caller supplies bounded storage.

Twelve sanitizer targets pass, including callback errors/invalid tokens,
copy-to-PC propagation, partial literal overwrite and nested record references.
Both captured original-ROM paths reach a deliberate 30-step boundary at 0x2c34,
with all 19 consumed uses carrying original/result facts or a generating call.
One expression is recorded automatically at 0x2900 and consumed at 0x2903.
Injected recorder failure stops at 24 completed steps with no arithmetic-state
publication. The first Python-driver run failed on ctypes pointer slice
assignment; corrected per-element assignment passes. Failed output directory
is preserved separately from /work/nov06-derived-path-final/.

The maintained Stock gate now records EXECOBS version 2 (80 bytes): 30 steps,
19 uses, one recorded/consumed subtraction, and seven source constraints.
Both HP49g+/HP50g fresh runs pass guard revalidation, catalog/attachment checks,
unchanged Flash and settled return; source/artifact/state hashes are sealed and
rechecked. HP49g+ observes 91 guards and code/data/native/PC reads 530/75/256/8.
The current gate validates unchanged expression sources; it does not perform a
new expression-based native relocation. The separate physically normalized
source proof retains seven stale controls and prior-use conflict rejection on
both models. Evidence: /work/nov06-derived-collection/{retest.log,stock.json,
artifact-audit.json,source-proof.json,code.plist,code.su} and
/work/nov06-derived-path-final/{collected-execution.json,operands.json}.

All six launchers pass independent payload/decompression/prefix audit. ARM
analysis has zero diagnostics; own frames are data evaluator 1416, derived
execution step 1720 and legacy wrappers 32/24 bytes, not total call-chain bounds.
Formatting, Ruff and strict documentation checks pass. Current CI for #31,
\#13 and #18 is queued/running; no acceptance or merge is inferred. #14's known
pre-entry USB failures remain unresolved. Full M8.0/M8 completion remains open.

## 2026-11-06 — All consumed sources in one catalog movement

A local integration probe combines all 19 consumed uses in the sealed 30-step
collector path: ordinary values, native return source, two adjusted B uses,
generated return and the automatically recorded subtraction. Physical SRAM
coordinates unify native and logical aliases; Flash coordinates remain distinct.
Both branch operands and the generating call need no encoded patch for this
specific insertion. The normalized builder retains 77 source cells, including
unchanged constraints; four nibble values change. ROM dependencies become guards,
not attempted RAM edits. Recorded code/data/native observations also guard the
actual mutation preflight.

Both HP49g+/HP50g snapshot cases perform the real catalog-grow operation, then
execute the original ARM ROM interpreter for all 30 transitions to 0x2c34.
The complete PC sequence agrees with the relocated captured sequence and Flash
remains unchanged. Stale RAM, Flash and native-state guards, plus a conflicting
RAM edit, each reject with zero RAM/native/PC publication. This is bounded
snapshot replay, not fresh live Stock return, arbitrary continuation or production
root discovery. Maintaining this integration at the execution entry remains open.

Evidence: /work/nov06-all-use-plan-v3/plan.json and
/work/nov06-all-use-writeback/writeback.json. Drivers are
research/nov06-all-use-{plan.py,writeback.c,writeback.py}. C compilation uses
-Wall -Wextra -Werror; source/input hashes are checked again after both cases.
The initial probe passed absolute physical coordinates to a 20-bit per-mapping
field API; the second supplied an absolute end instead of an instruction extent.
Both correctly rejected with BOUNDS. Corrected drivers use region-relative
physical coordinates and remaining instruction extent; original failed output
directories are retained. No runtime implementation change was needed for this
bounded integration. CI #31 is queued; #13/#18 remain unaccepted and #14 retains
its two unresolved pre-entry USB failures. M8.0 and M8 remain incomplete.

## 2026-11-06 — Maintained Stock unified source-plan gate

Implementation b5f6aa09 extends the maintained call-root entry test with one
shared source-edit builder for a proposed 16-nibble catalog insertion. Ordinary,
native and derived uses enter the same physically normalized SRAM coordinate
space; immutable ROM uses separate bounded coordinates. Native tokens resolve
only seeded register cells. Read-map words are guarded along with source values.
Both branch operands and the generating call are checked against the same move;
an unexpected operand patch rejects instead of being omitted. A proposed Flash
write also rejects. The selected boundary still grants no mutation permission.

Both fresh HP49g+/HP50g Stock runs pass all 30 steps/19 consumed uses, 77 merged
source cells, two branch checks, one generated return and one seven-source
subtraction. Two negative controls reject conflicting replacements and stale
native-source values with failed, empty plans. Original guard, catalog, attachment,
unchanged-Flash and settled-return checks remain. EXECOBS version 3 records the
new counters; HP49g+ has 106 guards, four changed plan cells and code/data/native/PC
reads 543/173/1062/8. The live test builds a proposed plan without applying it;
actual catalog movement remains separately covered by the previous snapshot
integration probe, not newly claimed as a live Stock mutation.

Evidence: /work/nov06-unified-collection/{app.log,app-inputs.json,stock.json,
artifact-audit.json,analysis.json}. Input hashes are checked before/after both
Stock runs. All six launchers independently match the payload and negotiated
entry prefix. ARM analysis has no diagnostics; execution visitor/source-resolver
own frames are 320/64 bytes, not nested stack bounds. Ruff and strict docs pass.
No runtime semantics changed, so existing runtime unit results are retained,
not relabeled as fresh runs. Full M8.0 and M8 acceptance remain open.

## 2026-11-06 — Address-field increment/decrement and first-store boundary

Local e96e4552 evaluates E4..E7 / CC..CF (A..D address-field +/-1), generalizing
the former D+1 implementation. Hexadecimal/decimal arithmetic ignores incoming
carry, publishes overflow/borrow and preserves all upper digits. Invalid selected
BCD digits reject atomically; computed low digits lose original-source tokens
and offsets. Unit tests cover all eight operations, both modes/carry inputs,
wrap/borrow chains, invalid BCD, unaffected state and failure non-publication.
All twelve related sanitizer targets pass. The original ARM ROM independently
matches all registers/flags/return-stack state in 512 two-model boundary cases.

Both complete C traces and actual catalog-move snapshot replays now pass 33
transitions, stopping before the store at 0x2c3c. The latter retain 19 uses,
77 normalized source cells and four zero-write negative cases per model.
Both fresh maintained Stock plan/return gates pass 33 steps, three branch checks,
107 guards and two failed-plan controls, with unchanged Flash/catalog invariants.
The live gate does not apply the proposed move; arbitrary continuation and
production integration remain unaccepted. Next work must model store effects,
later reads and address lineage, not silently skip the store.

Evidence: /work/nov06-unit-arithmetic/{unit.log,rom-matrix.json,stock.json,
artifact-audit.json,analysis.json}, /work/nov06-unit-arithmetic-path/ and
/work/nov06-unit-arithmetic-writeback/. A comment-only fixture rebuild has the
same ELF SHA256 de5ad7c0ad98c466d4b11923503e9920099ea3e8896bcf19b620907f1afb9d32
as the packaged executable; prior inputs are retained. All six launcher payloads
match. ARM analysis has zero diagnostics; data/derived-step own frames are
1432/1672 bytes, not aggregate stack bounds. Formatting/Ruff/strict docs pass.
This follow-up remains local to batch delivery while prior CI progresses.
M8.0 and M8 remain incomplete; no scope or hardware-flashing boundary changed.

## 2026-11-06 — Simulated stores and complete first-store source chain

Local 620f17a3 adds execution_step_effects/collect_effects with a caller-owned
store recorder; legacy entries still reject stores. Records retain destination
use, selected source field, entire source value/origins and modular adjustment.
The caller supplies a physical-alias-aware scratch read/token view and discards
all speculative effects after failure. No target writes or general mutation
authority are added. D0/D1 immediate adjustments retain their original source
plus offset; 81BD now retains its first loaded pointer as D0's source plus five.
Carry/effect preservation remains a separate repair obligation.

Twelve final sanitizer targets pass. Tests cover selected/custom store fields,
A/C and D0/D1, P endpoints, readback origins (including unknowns), capacity/bounds,
callback errors and failed-step/collector publication. Both captured original-ROM
paths reach 34 steps and stop at unsupported 81B1, 0x2c3f. Initial investigation
exposed missing D0 lineage; preserving the actual loaded pointer makes the later
+5/-5 cancel and supplies all five original stored-value sources. The final
physical scratch overlay matches the ROM's actual SRAM store with unchanged
Read[] mapping and Flash. All twenty consumed addresses enter one 82-cell plan;
the five stored-value sources already have compatible constraints in that plan.
Actual catalog moves on both snapshots replay all 34 transitions and verify the
five stored nibbles; four stale/conflict cases per model remain zero-write.

Evidence: /work/nov06-store-qualified/{unit.log,stock.json,artifact-audit.json,
analysis.json,path/,plan/,writeback/}. The earlier /work/nov06-store-effects/
records the pre-D0-lineage run; it is not the final source proof. A JSON string-key
lookup in the plan audit was corrected before stored-value checks passed.
Both fresh existing live Stock gates retain their 33-step/no-store boundary and
pass catalog/attachment/unchanged-Flash/settled-return checks. Live store effects
are not claimed. All six launcher payloads match; ARM analysis is clean and the
effects-step own frame is 1808 bytes (not aggregate stack bounds). Strict docs
and source checks pass. This batch stays local while earlier CI progresses.
Full M8.0/M8 remain incomplete; production and later native effects remain open.

## 2026-11-06 — Maintained first-store boundary

Local 58fcece4 moves the maintained call-root gate from 33 steps before the
store to 34 steps after it. The opt-in callback retains the record, guards five
destination cells and their mapping, excludes ROM/native CPU state, and requires all
five payload sources to be covered by existing constraints in the shared 82-cell
plan. Two initial live attempts rejected the gate: the origin resolver coalesces
adjacent cells into a five-nibble edit, whereas the shared plan stores normalized
single-nibble edits. Adding the overlapping field, then matching it as one cell,
both failed. Saved heap evidence shows all five source digits agree with the
existing unchanged constraints; the initial changing-value diagnosis was wrong.
The corrected coverage check expands each resolved field into individual digits.
Failed runs remain in /work/nov06-maintained-store/ and its -final directory.
The gate stops immediately: code/data execution readers reject all later reads rather
than misrepresent original memory as a post-store overlay. Both rejection probes
preserve their output sentinel. Planning/guard readers retain original values.
EXECOBS version 4 contains 28 words, including one store, five stored sources and
two rejected later reads. No production mutation authority is enabled.

Fresh HP49g+ and HP50g native Stock cases pass entry/34-step collection, catalog,
attachment, unchanged Flash and settled return. Source/artifact inputs are sealed
and rechecked. A subsequent report-label-only correction changes
before_first_memory_store to after_first_simulated_store; its exact one-string
diff and unchanged other inputs are audited in report-label-audit.json. The raw
Stock evidence retains its original label, with numeric PC/store fields proving
the actual boundary. All six launchers pass independent payload/decompression checks;
ARM analysis reports zero diagnostics; Python lint/format and strict docs pass.
Evidence: /work/nov06-maintained-store-cells/{stock.json,artifact-audit.json,analysis.json}.
The earlier twelve sanitizer targets and actual-move snapshot replay belong to
620f17a3; they were not rerun or relabeled as fresh live mutation proof here.

Inspection of original-ROM ARM dispatch identifies 81B1's two dependent reads,
A low-field update, jump and D0 increment. Both captured transitions match all
retained CPU bytes and the target after independently reading the two pointers;
the preceding store does not alias either read. Evidence is native81b1-observation.json.
The trace labels change when R7 is
written, before the handler completes, so matching only saturn_pc would omit its
last D0 update. This is investigation, not completed continuation qualification.
The batch stays local while previous exact-head CI runs; #14's two pre-entry USB
failures remain unresolved. M8.0 and M8 remain incomplete.

## 2026-11-06 - Native 81B1 continuation

Local aceeea10 implements A.A=read5(D0), PC=read5(A.A), D0+=5 with
three consumed-address records. A retains upper bits and receives loaded origins;
D0 retains its original origins plus a modular five-digit offset. Native D0
increments beyond the canonical 20-bit range are rejected, not wrapped. Errors
publish neither state nor uses. Tests cover all dependent digits, unavailable or
malformed reads, negative/positive token errors, instruction truncation, missing
memory, bounds, unknown D0 origin and offset wrap, with full-state preservation.

All twelve sanitizer targets pass. Original ROM executes 144 independent cases
across two models, page/address edges, target extremes and carry/decimal flags;
all captured register/stack/PC fields match, with source memory unchanged. Full
captured C paths reach 38 steps and stop at unsupported EA4 at 0x2a19d. All 27
address uses enter one 102-cell plan (four changed digits, four branches).
Actual catalog moves replay 38 original-ROM transitions and verify the five
stored nibbles; four stale/conflict cases per model remain zero-write.

Fresh maintained HP49g+/HP50g Stock entry, first-store boundary, catalog,
attachment, unchanged-Flash and settled-return gates pass at 34 steps. Those
gates still reject post-store execution reads; the 38-step result uses the
research physical-alias overlay and is not live production closure. All six
launcher artifacts match, ARM analysis is clean, effects-step own frame remains
1808 bytes, and strict docs/source checks pass. Evidence: /work/nov06-native-next/
(unit.log, rom-matrix.json, path/, plan/, writeback/, stock.json,
artifact-audit.json, analysis.json). The source-bounded path report's old scope
label was corrected to 38 steps after checking both numeric result records.
No push while previous CI is pending; M8.0 and M8 remain incomplete.

## 2026-11-06 - Maintained simulated-memory continuation

Local 97b7fd12 replaces the first-store stop-only reader with a physical
SRAM-cell overlay. Code/data/token readers normalize through the guarded original
map and return stored values and source tokens across aliases. Dependency and
source-plan readers retain original memory values; simulated read observations
never become original-memory guards. The one-store fixture still requires all
five source cells to be covered by its prior plan and excludes native CPU state,
ROM and unsupported computed payloads. Failed stores publish no overlay.

The maintained gate now reaches 38 steps/27 uses/102 source cells on HP49g+ and
HP50g. It checks all five stored digits through code/data/token readback, a
separate D0-derived use, three B-derived uses and four branches. EXECOBS version 5
has 29 words. Catalog/attachment/unchanged-Flash/settled-return checks pass.
Source/artifact manifests are sealed and rechecked. The first attempt failed
before entry while creating EXECOBS with a 95-byte remote command. A shorter
command creates the same 116-byte string; fixture-command-audit.json proves
that this line alone changed and compiled app/host-test inputs are identical.
The failed transfer is retained in /work/nov06-maintained-shadow/. The 38-step trace itself does
not naturally read the stored destination again; explicit maintained readback
checks and host alias tests cover that behavior instead of claiming it occurred.

All thirteen sanitizer targets pass. The new Linux host target exercises the
actual maintained callbacks with owned SRAM, distinct logical aliases, original
value guards, token mismatch, stale maps, duplicate stores and rejection of
unknown/adjusted sources, out-of-range destinations, native state and ROM. No
target memory writes occur. Six launcher payloads match; ARM analysis has zero
diagnostics and strict docs/Python/source checks pass. Evidence:
/work/nov06-maintained-shadow-fixed/{unit.log,stock.json,artifact-audit.json,analysis.json}.
Prior aceeea10 ROM and actual-move snapshot checks remain separate evidence.
EA4 at 0x2a19d, production Stage1 integration and broader M8 remain open. The
batch stays local while previous exact-head CI is still pending.

## 2026-11-06 - EA subtraction and four-store captured continuation

Local c8eb3166 adds the two-nibble EA encoding of A=A-C.A. Earlier
roadmap references to EA4 included the first nibble of the following instruction;
EA alone is the subtraction. It reuses the existing subtraction relation and
numeric evaluator, preserves upper digits, ignores incoming carry and records
borrow. Tests cover all P settings, both radices, origin clearing/derived facts,
unknown operand origins, callback rejection, bounds and invalid BCD inputs.
All thirteen sanitizer targets and 64 independent original-ROM cases pass.

Both captured paths advance to 59 steps with four scratch stores and stop at
unsupported 820 at 0x2d9f. Every modeled register/carry/mode/return-stack transition
matches the retained original-ROM trace. An old one-store assertion correctly
stopped the first exploratory driver; the expanded run retains all four records.
The second subtraction's unchanged operands and eighteen known payload digits
join all thirty consumed addresses in a 125-cell normalized plan. Four source
cells change; seven branch encodings remain unchanged. Four scalar digits stored
at 0x2a1c1 have unknown origins after increment: this gap is explicitly retained,
not silently treated as original source memory or claimed as full provenance.

Actual catalog moves replay all 59 original-ROM transitions and verify all 22
stored physical nibbles on both snapshots. Four stale/conflict controls per model
remain zero-write. These finite replays do not discharge the missing scalar
relation or general continuation obligations. Collection/report hashes remain
consistent with the plan and replay input seals. Evidence:
/work/nov06-address-subtract/{unit.log,rom-matrix.json,path-qualified/,plan/,writeback/}.

Fresh maintained HP49g+/HP50g Stock gates still stop at 38 steps, retaining their
single-expression/single-store fixture, source readback, catalog/attachment,
unchanged Flash and settled return. Six launcher payloads match; ARM analysis is
clean (effects-step own frame 1808 bytes); strict docs/source checks pass. Those
checks are in stock.json, artifact-audit.json and analysis.json beside the above.
The batch remains local while previous CI is pending; M8.0/M8 remain incomplete.

## 2026-11-06 - Hex unit arithmetic source offsets

Local 39d87747 preserves low-five-digit hexadecimal increment/decrement
origins with a modular offset, including existing expression facts. Missing
sources stay unknown. BCD numeric execution remains supported but clears origins;
a binary offset does not establish BCD provenance. Carry/effect invariance under
changed operands still requires separate qualification.

Thirteen sanitizer targets and 512 original-ROM numeric boundary cases pass.
Both 59-step captured paths retain two subtraction facts and four stores.
Eighteen stored digits have physical sources; four computed digits are bound to
the second subtraction plus one. Both subtraction operands are constrained
unchanged by the same 125-cell repair plan, qualifying that bounded result and
carry. Computed facts are never passed off as physical source cells. Actual
catalog moves replay all 59 original-ROM transitions and verify all 22 stored
digits; four stale/conflict controls per model remain zero-write.

Fresh two-model maintained Stock entry/catalog/attachment/unchanged-Flash/settled
return checks pass at the existing 38-step bound. Six launcher payload audits and
ARM analysis pass. Evidence: /work/nov06-unit-source/ (unit.log, rom-matrix.json,
path/, plan/, writeback/, stock.json, artifact-audit.json, analysis.json).
Multiple-expression/store integration, 0x2d9f, generic recursive and BCD source
relations remain open. Production Stage1 still stops at 0x67d2. This closes a
bounded payload gap, not M8.0 or M8. The batch remains local pending prior CI.

## 2026-11-06 - Maintained four-store continuation

Local 2fd7a761 extends the maintained Stock entry collector from 38 to
59 steps at 0x2d9f. It retains two subtraction facts, qualifies the second fact's
incremented payload with fixed operands, and simulates four non-overlapping SRAM
stores. Eighteen payload digits retain physical origins; four computed digits
use a separate result-fact namespace. Physical source resolution rejects those
fact IDs. First-store address repairs remain in the shared plan; later literal
payloads and subtraction operands add unchanged constraints. Unknown origins,
invalid computation, aliases overlapping earlier stores, ROM/CPU destinations,
capacity and malformed effects reject before publishing overlay cells.

Both fresh HP49g+/HP50g Stock gates verify all 22 cells through code/data/token
readers, original-memory guards, 30 planned addresses, 125 source cells, seven
branches and both plan rejection controls. Entry/catalog/attachment, unchanged
Flash and settled return checks pass. The 116-byte EXECOBS report is now v6.
Thirteen sanitizer targets pass, including actual gate callbacks with four stores,
computed-source rejection, stale mapping, alias overlap and no partial overlay
publication. Six launcher payload checks, Ruff and ARM analyzer checks pass;
individual visit/store/source frames are 336/176/64 bytes, not total stack bounds.

Runtime/include/platform sources remain identical to 39d87747; its 512 original
ROM arithmetic cases and actual-move 59-step replay evidence are retained, not
rerun or claimed to cover more paths. Identity: research/nov06-multistore-runtime-identity.json.
Fresh evidence: /work/nov06-multistore/{unit.log,stock.json,artifact-audit.json,analysis.json}.
The finite fixture rejects overlapping stores and stops before unsupported 820;
full recursive/BCD provenance and production integration remain open. Stage1
still stops at 0x67d2. This is expanded maintained validation, not M8.0 completion.

## 2026-11-06 - Native write mapping and 81BE qualification

Local 0c08b03a guards the native Write[] page (CPU+0x404+4*page) and
both I/O dispatch selectors (CPU+0xba0 and CPU+0xbb0) before publishing simulated
stores. Readable SRAM alone is insufficient: a write-disabled/differently mapped
page or an I/O window may behave differently. Each destination must resolve to
the same ordinary physical SRAM cell through guarded read and write mappings.
The actual maintained callback tests now reject all four of those conditions.
Thirteen sanitizer targets, six launcher audits and ARM analysis pass. Own
visit/store/source frames are 336/200/64 bytes, not aggregate stack bounds.
Fresh HP49g+/HP50g Stock entry/catalog/attachment/unchanged-Flash/settled-return
gates retain 59 steps, four stores and all 22 code/data/token readbacks.
Evidence: /work/nov06-write-mapping/.

Independent original-ROM 81BE tests pass 256 cases across both models, radices,
carry branches, pointer boundaries and overlapping store/load addresses. Carry
set jumps to ROM-qualified constant 0x2e15 without the store. Carry clear stores
D0.A at B.A, increments B's low native word by five, sets D0=(A.A+5) modulo 20
bits, then loads A.A and PC through that new D0 before incrementing D0 by five.
The store precedes dependent reads: overlap must use the new payload.
The evaluator does not yet implement 81BE; these tests establish semantics only,
not origins or production mutation authority. 820 clears a zero HST mask in this
path; full HST state handling is not claimed.

Initial synthetic-ROM harness attempts used the wrong Write[] start (+0x400)
and then retained active I/O windows; the overlapping ordinary-RAM expectation
failed. Correcting the map and isolating I/O windows produced the final matrix,
and exposed the missing maintained-gate checks fixed above. Aligned word reads
also require padded synthetic memory at the final page. Driver, snapshots, ROMs
and harness corrections are sealed in /work/nov06-native-store-next/qualification-audit.json;
all cases are in rom-semantics.json. Prior tests did not qualify these new mapping
conditions. Production Stage1 still stops at 0x67d2; full M8.0 remains open.

## 2026-11-06 - Native 81BE evaluator and detach CI diagnosis

Local e31343b8 implements the previously qualified 81BE semantics.
Carry clear records a D0.A store at B.A before either dependent load, increments
B.low32 by five, derives D0 from A.A+5, then reuses the 81B1 reads and final D0
increment. Low-five-digit origins/offsets are retained; overwritten B high-word
digits become unknown. The store callback supplies subsequent data and tokens
from scratch, including overlaps. Failures leave execution state and uses intact;
callers must discard speculative store effects after a later read/token failure.
Carry set jumps to qualified native-ROM constant 0x2e15 without store effects.
Its target origins remain unknown rather than fabricated Saturn source cells;
full planning still requires separate native-ROM constant qualification.

All 256 C-versus-original-ROM cases match registers, flags, return stack/cursor,
PC and all simulated memory on both models. Tests include both radices and carry
branches, wrap/boundary values and overlapping store/load addresses. Thirteen
sanitizer targets pass; callback tests cover origin propagation, all downstream
read/token failure positions, callback errors, bounds and missing callbacks.
Six launcher payload audits and ARM analysis pass (execution-effects own frame
1816 bytes, not total stack). Fresh maintained two-model Stock gates pass at the
unchanged 59-step/four-store bound; no later maintained continuation is claimed.
Evidence: /work/nov06-native-store-next-impl/.

PR #31 exact head f97b100e has two failed Stock jobs (127698157693 and
127698157726, run 42153189322). Both pass native/new-message/missing-message/remove
then fail native-detach. Saved PC=0x012317b0 and R0=0x46410ffd identify the explicit
application round-trip failure loop, not a pre-entry USB failure. The specific
condition inside that round trip remains unresolved. Artifact/log/state audit:
research/nov06-pr31-detach-audit.json and research/nov06-pr31-failed-stock/.
A focused current-build detach replay reuses the just-built payload under
/work/nov06-current-detach/ and passes both local baselines. CI saved HOME spans
about 166 KB versus about 115 KB locally; library 275 remains attached in CI
but is removed in the successful local case. The full HOME snapshot allocation
is a candidate cause, not yet proven. A matching large-HOME replay is needed.
Comparison: /work/nov06-current-detach/state-comparison.json.
No blind CI retry or acceptance. Production Stage1 remains at 0x67d2; M8.0/M8
remain incomplete.

## 2026-11-06 - Large HOME detach fixture memory fix

Local 9f11ffa0 fixes the two f97b100e native-detach CI failures. Decoding the
saved MMU tables and boot info on both models proves rw_bytes=163840, while the
fixture requests 166034 bytes for the HOME body alone. This cannot fit even
before static data, stack and allocator overhead. The old packed-copy fixture
also fails both local baselines with 60000 bytes of retained padding (snapshot
request 174495 bytes), preserving the same round-trip failure result 0x46410ffd.

The synchronous fixture now forwards reads/writes through a protected-body
observer, rejects any write that would change a HOME-body nibble, and allows
identical writes. It validates every original nibble and retains header, count,
attachment, root/catalog and return checks; no full-body allocation or digest
substitutes for preservation. The mutation backend's stable mapping/write-through
contract applies. Host tests inject a change at each protected nibble, verify
no delegate write, test both boundaries, identical writes and unreadable cells.

Thirteen sanitizer targets, six launcher audits and ARM analysis pass. The fixed
build passes native-detach and native-reattach on both HP49g+/HP50g with 60000
retained padding bytes checked independently after each run. All four runs also
validate the 59-step/four-store entry, unchanged Flash and settled return. The
runtime is unchanged from e31343b8; earlier original-ROM evidence remains retained.
The change fixes test workspace consumption, not a newly proven general mutation
capability or complete M8.0. Fresh remote CI acceptance remains required.

Evidence: /work/nov06-detach-guard/{ci-capacity.json,stock.json,unit.log,analysis.json,
artifact-audit.json} and /work/nov06-detach-before/before.json. The old executable
is reused with sealed inputs and archived source bytes; no redundant old build
was created. CI artifacts/logs remain in research/nov06-pr31-failed-stock/.

## 2026-11-05 — Combined UI twelve-case audit complete; HP40gs CI failure reproduced

Allocation/UI candidate 0d43fe6f completes all six Direct and six Stock cases.
The independent audit rechecks original source/application/emulator/firmware
seals, saved UI/theme/font/canvas pixels, application and launcher stack budgets,
native allocation release and lifecycle free-list/return-capacity snapshots.
It recomputes reports in disposable copies, preserving original evidence, and
publishes complete=true at
/work/nov05-allocation-ui-combined/independent-audit.json.
The earlier local missing-firmware failure and corrected setup remain archived.
All 37 combined verifier tests, three Aplet identity tests and strict candidate
documentation pass. The previous exact remote head 5bc78efd is independently
audited: nine successful workflows, 199 successful jobs, one intentional skip.
These workload observations do not establish hardware behavior, all native/
exception stack reservations or complete M8.2/M8.3/M8.5 acceptance.

The exact PR #27 failing-run replay terminates with exit 1, host-gate-failed,
PC 0x8158 before application entry, and unchanged sealed inputs. Its payload
stalls at send sequence 14, with three NAKs/four resends and no ACK progress for
90 seconds; the original CI failure was at sequence 0. Event accounting checks
1011 host-to-device OUT packets (41293 bytes): every packet reaches its final
FIFO read, with no observed unread clear/discard. Intermediate byte values are
not individually logged, and this does not prove successful delivery to the
firmware Kermit parser. Evidence: /work/nov05-pr27-usb-replay/replay.json,
run.log and usb-out-accounting.json. No transport fix or CI acceptance claimed.

## 2026-11-05 — Notebook current-parent integration and fresh export acceptance

Local merge 3ce8acb0 integrates parent e8ad129f and current native foundations.
Only roadmap/history required conflict resolution. Fresh export on HP49g+ and
HP50g completes both launches per model. Independent audit rechecks sealed
source/application inputs and artifacts, pixels, resource observations and
settled return; maintained execution also checks the raw SD card and fixtures.
Evidence: /work/nov05-notebook-parent-export/independent-audit.json.
Observed stack use is 6656/8192 bytes on export and 3944/8192 on relaunch;
reserved heap is 12412 bytes. These measurements cover the instrumented fixture,
not all firmware/launcher reservations or physical hardware.

25 resource/lifecycle/stack observer tests pass in the container with LF shell
files; strict host documentation build passes. Initial direct-mount lifecycle
test failed on Windows CRLF; first isolated copies lacked fixture dependencies.
The complete fixture copy passes, with no production source change. Evidence:
/work/nov05-parent-python-checks/result.log. Six-model backup and C/C++ sanitizer
processes remain live at this checkpoint. Candidate remains unpushed; old
HP40gs pre-entry USB CI failure and broader M8 acceptance are still open.

## 2026-11-05 — Notebook retained-card and partial persistence recheck

Local merge 3ce8acb0 integrates parent e8ad129f and current native foundations.
Only roadmap/history required conflict resolution. Fresh export on HP49g+ and
HP50g completes both launches per model. Independent audit rechecks sealed
source/application inputs and artifacts, pixels, resource observations and
settled return; maintained execution also checks the raw SD card and fixtures.
Evidence: /work/nov05-notebook-parent-export/independent-audit.json.
Observed stack use is 6656/8192 bytes on export and 3944/8192 on relaunch;
reserved heap is 12412 bytes. These measurements cover the instrumented fixture,
not all firmware/launcher reservations or physical hardware.

The partial persistence audit covers HP48gII and HP49g+ only (six launches); its complete flag remains false. Export audit now independently re-reads both retained raw cards against the sealed manifests and records card hashes. Both UTF-8 output, maximum-length output and preserved KEEP.TXT match exactly. No fixture execution was repeated for this read-only audit.

25 resource/lifecycle/stack observer tests pass in the container with LF shell
files; strict host documentation build passes. Initial direct-mount lifecycle
test failed on Windows CRLF; first isolated copies lacked fixture dependencies.
The complete fixture copy passes, with no production source change. Evidence:
/work/nov05-parent-python-checks/result.log. Six-model backup and C/C++ sanitizer
processes remain live at this checkpoint. Candidate remains unpushed; old
HP40gs pre-entry USB CI failure and broader M8 acceptance are still open.

## 2026-11-05 — Data-instruction value/origin evaluation

Local 17b7f6be adds an internal C evaluator for inspected literals, assignments,
exchanges, memory loads and D0/D1 adjustments. Values and origins advance
together; failed reads/token resolution preserve all output state. Stores and
control transfers remain unsupported. Computed next-PC captures have unknown
origins rather than pretending to name encoded literal cells. Address uses,
mapping guards and path ownership remain the collector's responsibility.

New tests cover data-source propagation, each failed load/token position,
whole-register copies and zeroing, wrapped 16-nibble literal loads, next-PC
capture, address overflow/carry and bounds. The full rpl_code unit executable
passes GCC ASan/UBSan; ARMv4T compilation and Clang static analysis pass.
Independent comparison with captured original HP49g+/HP50g interpreter states
matches 30 supported data steps, including origins and instruction lengths.
This comparison seeds each instruction from its recorded incoming state; it
does not yet prove an autonomous whole-path walker or production integration.
Evidence: /work/nov05-data-step/entry-data-steps.json and analysis.plist;
reproducer: research/nov05-data-step-trace.py. Follow-up remains unpushed while
the previous PR #31 CI runs.

Separately, Notebook integration 3ce8acb0 passes all 172 C/C++ ASan/UBSan tests
in /work/nov05-notebook-parent-unit/run.log. Python tooling is separate (25
focused tests previously passed). Six-model persistence/backup remains active;
no all-model completion is inferred from the completed subset.

## 2026-11-05 — Integrated Notebook six-model acceptance

Integration 3ce8acb0 passes all six Stock persistence/backup cases (18 launches)
and the complete independent input/artifact/pixel/return/resource audit:
/work/nov05-notebook-parent-backup/independent-persistence-audit.json. Artifacts
were sealed before each execution, including HP39g+; no restart qualification
is needed for this new run. Peak touched stack is 7760/8192 on HP48gII,
7768/8192 on HP49g+/HP50g, and 2520/8192 on HP39 models. Backup at maximum note
length is included where supported. Instrumented fixture coverage does not
prove all shipped-loop paths, firmware/launcher reservations or hardware.

Two-model SD export passes four launches and independent retained raw-card
checks, including exact UTF-8, maximum-length output and preserved KEEP.TXT.
All 172 C/C++ ASan/UBSan tests, 25 focused Python tests and strict docs pass.
Before delivery, exact previous head 3312be9c still has one failed HP40gs
system-services USB transfer before app entry; no transport fix is claimed.
The changed, freshly tested integration is a new delivery, not a blind retry
or proof that the historical transport failure is resolved.

M8.0 local 4b325099 adds explicit decimal mode, SETHEX/SETDEC and D.A increment.
Original-ROM probes on both models confirm mode-dependent arithmetic and the
mode field at CPU+0x974. Nondecimal digits in decimal arithmetic are unsupported.
Sanitizer/ARM compile/analysis pass; C-evaluated single-seed paths still match
21 instructions per model, now also comparing decimal mode. Python organizes
the loop and token ownership; production integration remains open. Evidence:
/work/nov05-data-step/arithmetic-mode.json and c-evaluated-path.json.
## 2026-11-05 — Local runtime environment branch integration

PR #18 previous exact head 0390e023 has 389 successful jobs, two skips and
one cancelled Font Gallery evidence publisher; Runtime publishing succeeds.
PR #19 has the complementary unresolved Runtime publisher cancellation, with
Gallery publishing successful. Neither cancellation counts as acceptance.
Audits: research/nov05-pending-ci-18.json and nov05-pending-ci-19.json.

PR #18 now integrates accepted main 26140e1d as 1b24a09f. Only roadmap/history
conflicted; history uses a union merge and the current roadmap is retained.
Relative to accepted main, functional changes remain limited to the local
setup-runtime command entry, its four tests and transport documentation.
All four tests, Ruff, normalized ShellCheck and strict docs pass. The result
was pushed after the previous-head audit; new CI was not inspected that turn.
No milestone or original hardware/transfer failure is declared complete.

The allocation/UI matrix additionally completes HP50g Stock and HP39g+ Direct,
bringing saved passing cases to seven of twelve. The HP39g+ Stock process is
confirmed live. Independent saved-artifact revalidation passes all seven completed cases, including source/artifact hashes, saved pixels, stack budgets, native release and lifecycle free lists. The partial report /work/nov05-allocation-ui-combined/independent-partial-audit.json explicitly has complete=false; full twelve-case acceptance remains pending.
## 2026-11-05 — Original HPGCC application integration and fresh SDK

PR #19 local candidate 113e1a8f integrates accepted main 26140e1d. Only the
roadmap/history required manual conflict resolution; union history preserves
both sides. Functional differences from main remain the four original-application
compatibility gate sources and documentation. Ruff and strict docs pass.

A fresh temporary installed SDK builds both original HPGCC 2.0 SP2 filesystem
applications, all six model packages, and the native observation fixture.
The archive and current implementation inputs are hashed; report and logs live
under /work/nov05-fsystem-integrated-sdk. Temporary SDK storage is removed by
the completed build runner. Four new HP49g+/HP50g Direct/Stock executions are
started under /work/nov05-fsystem-integrated-native using the current sealed
emulator and firmware. Current-source/artifact, independent console/FAT and
settled-return checks remain required; no new runtime completion or push claimed.

The independent allocation/UI matrix now has nine saved passing cases, adding
HP39g+ Stock and HP39gs Direct. The first seven have a separate passing partial
audit; this does not imply that the latest two have already been re-audited.
HP39gs Stock is confirmed running, followed by HP40gs Direct/Stock.

## 2026-11-05 — Integrated original filesystem application acceptance

Local PR #19 candidate 113e1a8f passes all four fresh HP49g+/HP50g Direct/Stock
executions. The final independent audit checks current source/artifact hashes,
all 22 saved console frames, settled return and raw FAT create/rename/delete/
retained-file contents. Fresh installed SDK packaging already passed both
original programs and all six model packages. Evidence:
/work/nov05-fsystem-integrated-native/independent-audit.json and
/work/nov05-fsystem-integrated-sdk/inputs.json. Ruff and strict docs pass.
The pre-push audit of 6a905dfa retains 389 successful jobs, two skips and the
cancelled Runtime publisher; it does not count cancellation as acceptance.
These results do not prove physical hardware, all models' filesystem execution
or completion of M8.4.

The separate PR #27 HP40gs transfer failure now has a diagnostic local replay
with exact failing-run artifacts (run 41942700281, job 126971037182), matching
HPC payload/memory report and the original bundled emulator/tools. Only existing
USB event logging is enabled. The diagnostic is running; no transport fix or
successful replay is inferred. Inputs and results live at
/work/nov05-pr27-usb-replay/replay.json.

## 2026-11-06 — Two-operand source repair constraints

Implementation 4a78bb52 adds hpclang_rpl_execution_plan_subtraction. It verifies
the original result/borrow from recorded operands and the proposed result from
both replacements. A borrow change rejects, preserving carry-dependent flow.
All five left digits and only participating right digits enter the same
normalized edit builder as other consumed values. Unchanged dependencies remain
constraints; aliases merge only when expectations/replacements agree. Left
modular offsets are inverted; adjusted right operands remain unsupported.
The caller still captures the original operands, guards instruction/P/mode and
proves the relation supplies the consumed value. No automatic expression
retention/propagation or complete mutation permission is claimed.

Twelve final sanitizer targets pass (/work/nov06-expression-final/retest.log,
retest-inputs.json). Tests execute original and repaired operands through the
C evaluator, cover decimal/hex borrow, source offsets, stale/unknown operands,
capacity, aliases and unchanged dependencies. An intermediate assertion wrongly
required a conflict on unused right high digits after dependency narrowing;
the corrected case conflicts on a participating digit and separately proves
unused high-digit alias changes are harmless. The original failed log is kept
in unit.log; final retest passes all twelve targets.

Both captured C paths retain pre-subtraction operands from the verified ROM
trace. The actual result 0x2907 depends on five A-source digits at Saturn
0xffec4..0xffec8 (SRAM) and two C-literal digits at 0x28fe..0x28ff (Flash).
The proof resolves physical aliases and requires exactly these seven sources.
Every stale-source control rejects. An earlier consumed value shares A's source;
a locally valid change to 0x3907 is rejected when that earlier use stays fixed.
No native/Flash writes occur. Proof: /work/nov06-expression-plan/source-proof.json;
captured operands and 30-step comparisons: /work/nov06-expression-operands/.
This closes a relation-planning gap, not collection/full-mutation integration.

ARM analysis has zero diagnostics. Own frames for ordinary-use planning,
subtraction planning and its arithmetic helper are 208/272/40 bytes, not total
call-chain bounds. Formatting and diff checks pass. Existing execution paths
and the prior maintained Stock gate are unchanged; no fresh Stock claim is
made for this new caller-driven planning API.

During the concrete mainline sanitizer wait, #13 integrates accepted main as
46a4cc74. Only roadmap/history conflict; both histories are preserved. Runtime,
headers, platform, E2E, tools, CMake and workflow trees equal green e8ad129f.
37 verifier tests, three Aplet identity tests and strict docs pass. Earlier
all-six Direct/Stock resource evidence is retained, not rerun or newly claimed.
Its new integration still requires CI; #18 is also queued/running. #14's two
pre-entry USB failures remain unresolved. M8 is incomplete.


## 2026-11-06 — Environment integration after filesystem acceptance

Integration 8956de50 includes accepted main 89fe4a44. Only roadmap/history
conflicted; both historical additions are retained. Runtime setup and its
regression test blobs are byte-identical to previously green 1b24a09f. All
four unittest cases, Ruff, normalized-shell ShellCheck, strict docs and diff
checks pass. Previous exact-head CI passed twelve workflows, 390 jobs and
two intentional skips. The new integration must pass fresh CI before merge.


Before delivery, main d47dcf50 was integrated into the origin branch. Documentation
conflicts preserve both histories. The six added/changed compatibility and harness
files equal accepted main; runtime, headers, platforms and compiled application
inputs are unchanged. Four fresh setup-runtime tests and strict docs pass. Identity
audit: research/nov06-pr31-main-identity.json. Prior exact-head CI was rechecked:
f97b100e retains 157 successful/two failed/one queued jobs; the two known detach
failures are covered by the above before/after fix. New remote acceptance is pending.

## 2026-11-06 - Native HST capture and masked clear

Local 5f971b61 adds the full native HST word to private execution state and
captures its eight nibbles at CPU offset 0x96c through the guarded reader.
Capture now observes 264 nibbles; all 264 read/observation failure positions
retain the atomic output contract. 82x clears only the selected low-four bits,
preserving upper HST bits, registers, flags, origins and return-stack state.
Unit tests cover every mask/low-HST/flag combination, malformed input, short
instructions and each instruction-read failure without publishing partial state.

The independent original-ROM matrix passes 512 cases across HP49g+/HP50g:
16 masks, four full-word patterns and four carry/decimal combinations per model.
It compares native registers, HST, flags, stack/cursor, PC and simulated memory.
The source collector matches both original-ROM traces for 60 steps, checking
HST at every step, and stops deliberately before 81BE at 0x2da2. Four prior
stores and both subtraction facts remain retained. The next adjusted stored-value
relation is not yet integrated into the relocation plan.

Thirteen ASan/UBSan targets, six launcher payload audits, fresh two-model Stock
entry/return/catalog checks and the ARM analyzer pass. The maintained Stock
fixture remains at 59 steps/four stores; the 60-step result is research evidence.
The execution-step own stack frame is 1824 bytes (previously 1816); this is not
a proof of aggregate nested stack capacity. Production Stage1 remains at 0x67d2,
and M8.0 remains incomplete. No new push or remote acceptance is claimed.

Evidence: /work/nov06-hst/{hst-rom.json,path/collected-execution.json,stock.json,
unit.log,analysis.json,artifact-audit.json}, with sealed build/Stock inputs.
Latest inspected PR31 head 7b9f1d35 has 12 queued workflows and 20 queued jobs;
PR13 head 30cdca4f has 3 successful/9 queued workflows and 93 successful,
8 running/173 queued jobs. PR14 retains two pre-entry USB failures (400 passed,
2 skipped jobs). These observations do not establish CI acceptance.

## 2026-11-06 - Adjusted address relay through RSTK

Local ddd620d9 retains a per-slot modular address offset alongside the original
five source tokens. RSTK=C saves the relation, C=RSTK restores it, returns emit
it as a consumed target, and calls clear the overwritten slot offset before
publishing a generated return. Invalid offsets and generated/adjusted mixtures
are rejected. Tests cover all eight ring slots, four offsets, push/pop, return,
call overwrite and failure atomicity. An initial test caught a missing call
clear; the final implementation passes all thirteen ASan/UBSan targets.

The previously unknown 81BE payload is D0=0x1b86b, sourced from the pointer
at 0x88d9e plus five. The relation was lost at the earlier RSTK save/restore,
not in 81BE. Both models now retain it through the fifth store and continue
66 instructions to 0xb247. All 35 consumed address uses and payload dependencies
merge into 140 physical source cells (four changed); the research constraint
buffer grows from 128 to 192 entries. This is not a production capacity claim.

Actual catalog growth with those repairs passes original-ROM replay through
all 66 steps on both models. All 27 stored digits are checked at relocated
destinations; stale RAM/ROM/native guards and conflicting edits each reject with
zero RAM/native/PC writes. The first replay check used the fifth store's old
address and was corrected to follow its moved destination. The 66-step path
also reads a preceding shadow write: original guards now use the original
memory value after verifying the observed value against the retained overlay.
Simulated post-store data is not an original pre-mutation guard. Earlier failed
reports remain separate from the final passing follow-writeback-v2 evidence.

Fresh two-model Stock entry/return/catalog checks, six launcher audits and ARM
analysis pass; maintained Stock remains 59 steps/four stores. The ARM execution
step own frame is 1856 bytes; aggregate nested stack bounds are not established
by this measurement. Next opcode 805 at 0xb247 invokes the native configuration
routine (0x24ad0), updating CPU configuration flags at 0xb9c in the captured path.
It requires integration with the existing CONFIG/bank-route model, not merely
scalar status-register emulation. Production Stage1 still stops at 0x67d2.

Final evidence: /work/nov06-stack-relay-final/{follow/collected-execution.json,
follow-plan/plan.json,follow-writeback-v2/writeback.json,stock.json,unit.log,
analysis.json,artifact-audit.json}. Initial experiments remain under
/work/nov06-stack-relation/. Local batch is not yet pushed; latest inspected
PR31 head 7b9f1d35 remains queued. PR13 remains incomplete and PR14 retains its
two pre-entry USB failures. No M8 milestone is marked complete.

## 2026-11-06 - Native CONFIG model and execution integration

Local 94c023e8 adds a pure native CONFIG predictor covering every reviewed
flag-dispatch arm: IO setup, size/base phases for main RAM/ERAM/port, bank-control
routing, page-owner priorities, read/write maps, sentinels and conditional overlay
caches. Out-of-range spans and active overlays reject before output changes;
zero-length mappings retain the ROM's sentinel/overlay behavior. Input/output
may alias exactly; there is no allocation or native write. Opaque physical words
are predicted, not certified as accessible memory. ROM identity, guarded inputs
and exclusive lifetime remain caller obligations.

The final original-ROM matrix completes 7,029 cases per model (14,058 total),
checking the handler returns, full SRAM, native write scope and in-place parity.
It covers all 64 low flag states plus high no-op states, full-word C patterns,
zero/power-of-two/non-power-of-two/maximum spans, owner priorities and overlay
boundaries. Another 99 out-of-range combinations per model reject without
publishing output; unsafe native out-of-range writes are not executed.

New execution_step_native/collect_native entry points deliver CONFIG's C.A
value, five source tokens and offset to a scratch callback. Existing entry
points keep their ABI and still reject CONFIG without a callback. Tests verify
metadata, flags, malformed/truncated/read-failed instructions, positive/negative
callback errors and atomic execution/uses outputs. Native-map/reader updates
and original guard retention remain the callback owner's responsibility.

Both models pass 75-step C collection with CPU state and complete non-register
native/map/cache comparisons against independently replayed ROM states. CONFIG
changes flags 3 to 35 in this path. All 37 address uses and the configuration
input merge into 150 original source cells (four changed). Actual catalog growth
then replays all 75 steps and verifies five stores/27 relocated digits, native
configuration/maps/caches, unchanged Flash and four zero-write rejection cases.
The bounded research proof retains 6,712 original guards; it does not establish
a production low-memory guard budget. A numeric probe reaches 80 steps, but its
sixth overlapping store carries derived digits and is not relocation-qualified;
the accepted bounded replay deliberately ends before that store at 0xb265.

Fourteen ASan/UBSan targets, six launcher audits, fresh two-model Stock return/
catalog gates and ARM analyzers pass. CONFIG's own ARM frame is 64 bytes; the
execution-step own frame remains 1856 bytes, without an aggregate-stack claim.
Maintained Stock remains 59 steps/four stores and production Stage1 remains at
0x67d2. Fixed native-ROM targets, general recursive/BCD provenance, overlapping
store planning and the broader M8.0 completion conditions remain open.

Evidence: /work/nov06-config-final/{matrix-return/rom.json,path-75/collected-execution.json,
plan-75/plan.json,writeback-75/writeback.json,native-trace,stock.json,unit.log,
analysis.json,config-analysis.json,artifact-audit.json}. Local batch is unpushed;
latest inspected PR31 head 7b9f1d35 still has twelve queued workflows. PR13 remains
in progress; PR14 retains two unresolved pre-entry USB failures. No new CI or
milestone acceptance is claimed.

## 2026-11-06 - Derived store payloads and overlapping replay

Local 26ab5530 adds a shared payload planner. Physical source cells are resolved
first; only explicit unsupported tokens may use a derived-fact callback. Unknown
zero tokens reject. Adjusted low fields constrain all five base digits, including
partial stores. Conflicts, missing/stale facts and callback/capacity errors clear
the plan. Provenance validity and bounded recursion remain caller obligations.

Both models pass actual catalog growth followed by 80 original-ROM transitions:
38 address uses, 155 original source cells (four changed), six stores and 32 final
stored digits. Five temporal shadow reads per model are checked against only
preceding stores. The overlapping sixth store carries a previous computed value;
its five derived digits resolve through the producer, without fake physical cells.
Each model retains 6,727 original guards and four zero-write rejection controls.
This research storage size is not a production low-memory budget.

The common planner is integrated into the maintained four-store/59-step Stock
fixture. A fixed local store width keeps validation and publication loops bounded
across callbacks; ARM analysis has zero diagnostics. Fourteen ASan/UBSan targets,
fresh two-model Stock/catalog/return and six launcher audits pass. The payload
planner and digit helper each have a 72-byte own ARM frame; execution_store has
216 bytes. These are individual frames, not an aggregate stack bound.

Evidence: /work/nov06-payload/{path/collected-execution.json,plan/plan.json,
writeback/writeback.json}, /work/nov06-payload-final/{unit.log,stock.json,
analysis.json,artifact-audit.json}, and
/work/nov06-payload-maintained/plan-analysis.json. The final fixture-only width
change leaves the runtime/header inputs of the 80-step proof unchanged.
Maintained expansion, production continuation and broader M8.0 remain open.
Latest inspected PR31 CI has two successful and ten queued workflows; PR13 is
still running. PR14 retains two unresolved pre-entry USB failures. No remote or
milestone acceptance is claimed.

## 2026-11-06 - Maintained 80-step continuation and fixture memory bound

Local 8e561821 expands the maintained Stock execution fixture from 59 to 80 steps.
It qualifies six writes, including the final same-destination overlap, retains
producer relations for computed payloads, and checks all 32 final shadow cells
through code/data readers and normalized aliases. Earlier overwritten payloads
remain constrained. Producer indices strictly decrease and recursion is bounded;
unknown/future producers reject without publishing an overlay.

The CONFIG callback constrains its input, guards the full original native state,
and uses the reviewed pure predictor. This fixture requires flags 3 -> 35 with
all other native bytes identical; it rejects map changes or a second CONFIG.
Thus its readers retain the proven unchanged mapping. General CONFIG modelling
exists separately; this fixture does not qualify arbitrary mapping changes.

Both fresh Stock models pass collection, normal return and catalog checks with
38 consumed/planned address uses, 155 source constraints, six stores and 32 final
verified cells and 1369 packed guards per model. EXECOBS is version 7, retaining
its 116-byte size. The separate retained actual catalog-movement ROM replay already
covers the same 80-step path; Stock collection alone is not that movement proof.
Fourteen ASan/UBSan targets include new alias/overlap, future-producer, configuration
mismatch, changed-state guard and capacity-rejection cases. Six launcher audits,
Ruff and ARM analyzer pass. Own ARM frames: store 272 bytes, CONFIG 200 bytes,
visitor 336 bytes; these do not establish an aggregate stack bound.

The fixture has fixed capacities of 1536 packed guards, 192 source edits, six
store records and 32 shadow cells. A compile-time assertion caps its heap object
at 40 KiB on host and ARM. Full application peak memory remains unaccepted.
Evidence: /work/nov06-eightystep-final/{stock.json,unit.log,analysis.json,
artifact-audit.json,app-inputs.json}. Production Stage1 still stops at 0x67d2;
reference closure, public libraries, Port1 and all retained Port2 goals remain.
The local batch is unpushed while preceding PR31 CI remains incomplete. PR14's
two pre-entry USB failures remain unresolved. No milestone acceptance is claimed.

## 2026-11-06 - Conditional comparison qualification and production gap

Production inspection confirms Stage1 publishes a bounded list of original
stack/register cells. The maintained collector additionally needs guarded memory
sources, computed relations and simulated stores; copying its results into the
old pointer-only root list would not preserve those contracts.

Both original-ROM traces now retain 1,001 dispatch states. With the preceding
8e561821 runtime, the C collector agrees for 85 transitions and stops unsupported
at 0xb283 (93A: C.X equals zero, followed by GOYES). The six stores and 32 final
shadow cells remain unchanged. This extended diagnostic is not relocation proof
beyond the retained 80-step replay, nor a claim of complete continuation coverage.
Evidence: /work/nov06-long-continuation/{native-trace,collection}.

Local 03a96178 adds a pure opcode-9 predicate inspector covering all sixteen field
selectors and sixteen operations. It records selected operands, register indices,
relation, taken result and encoded displacement; zero displacement is a conditional
return, not a branch to the operand. Decimal mode does not alter comparison.
Unknown encodings, bad P, truncated/invalid/unreadable instructions leave output
unchanged. The constant-zero operand ignores the synthetic constant register.
No execution/repair authorization is added; predicate preservation and source
relations still need integration before the collector may cross this instruction.

The C inspector matches 13,824 original-ROM cases per model (27,648 total),
including P=0/7/15, six register patterns, both decimal modes, taken/untaken,
positive/negative displacements and conditional returns across all stack cursors.
The oracle checks the entire native state and next PC. Initial fixture failures
exposed stale native P-field mask caches; the final matrix initializes coherent
P and WP masks, and retains the original failures separately. This is numeric
predicate qualification, not proof of arbitrary native-cache consistency.
Evidence: /work/nov06-long-continuation/predicates-c/rom.json.

Fourteen ASan/UBSan targets, fresh application build, six launcher audits, fresh
two-model 80-step Stock/catalog/return checks and ARM analyzer pass. The inspector's
own ARM frame is 72 bytes; aggregate stack and full application memory acceptance
remain open. Evidence: /work/nov06-predicate/{unit.log,stock.json,plan-analysis.json,
artifact-audit.json}. Runtime/launcher artifacts changed, so the previous Stock
run was not substituted for this fresh validation. Local delivery remains unpushed;
previous exact-head CI is incomplete and PR14's two pre-entry USB failures remain.

## 2026-11-06 - Predicate-preserving plans and explicit execution callback

Local 80431b07 adds plan_predicate: validate captured operand fields and original
truth, require replacement truth unchanged, then constrain both selected sources
through the existing normalized payload planner. Constant-zero right operands
consume no fabricated source. Full-word unsigned comparisons, all six relations,
changed outcomes, stale descriptors, missing sources, callback errors and capacity
failures are tested; errors invalidate the builder. Instruction/P/field-selection
qualification and producer guards remain explicit caller obligations.

New step_predicates/collect_predicates entries require a predicate callback before
publishing accepted opcode-9 execution. Legacy entry points preserve rejection.
Taken/untaken GOYES update carry; RTNYES pops only when taken and preserves consumed
source, modular-offset and generated-call metadata. Invalid generated tags reject.
Callback errors preserve state/uses; negative errors propagate and positive errors
become malformed. The original-ROM matrix now compares the full C execution step,
callback entry state, next PC, carry, register preservation and circular stack,
not only the inspector. Both models pass 13,824 cases each (27,648 total).
Evidence: /work/nov06-long-continuation/predicates-step/rom.json.

Extended numerical collection matches 87 original-ROM transitions on both models,
then stops at 0xb28e. Its one comparison at 0xb283 consumes an untagged low digit
produced by C.P=0 at 0xb280. Decoder inspection corrects an initial numerical
interpretation as decrement: the missing relation is constant assignment, not
arithmetic. Applying the new planner to the actual captured predicate rejects
with UNSUPPORTED, zero edits and no resolver calls; zero origins are never
reinterpreted as literal zero. Constant-producer tokens and P/field guards are
next. Numeric continuation is not accepted relocation coverage beyond 80 steps.
Evidence: /work/nov06-predicate-step/{continuation/collected-execution.json,
real-predicate/rejection.json}.

Fourteen ASan/UBSan targets, fresh two-model maintained 80-step Stock/catalog/return,
six launcher audits and ARM analyzers pass. Own ARM frames: execution step 1872
bytes, predicate planner 256 bytes, relation helper 16 bytes; no aggregate stack
claim. Evidence: /work/nov06-predicate-step-final/{unit.log,stock.json,
code-analysis.json,plan-analysis.json,artifact-audit.json}. Production Stage1,
full reference closure and broader M8 goals remain incomplete. The batch remains
local while prior exact-head CI is unfinished; the two PR14 USB failures remain.

## 2026-11-06 - Constant provenance and qualified 87-step continuation

Local a77dbc68 records constant assignments as retained producer facts, with exact
assignment metadata, captured P and its source/offset. Optional callbacks return
nonzero fact tokens for selected digits; unknown zero tokens never mean literal
zero. Unified step_observed/collect_observed callback bundles retain all existing
entry-point behavior and avoid extending each positional callback list again.
Legacy callers still produce unknown constant origins and reject predicates.

plan_constant re-decodes the instruction, checks the retained assignment/digit,
requires the proven constant unchanged, and constrains every producer instruction
cell. Re-decoding with alternate P identifies P-dependent field selection, whose
captured source is constrained too. Derived P facts use bounded owner resolution.
The maintained fixture rejects recursive/future constant producers by strictly
decreasing fact indices. No constant is represented as a fake physical cell.
Tests cover all eight zero-assignment fields at all sixteen P values, callback
errors/missing tokens, stale descriptors/P, capacity exhaustion and cyclic facts.

Both real captured comparisons now plan successfully, alongside all 39 consumed
address uses, eight branch operands, CONFIG and six store effects. The common
batch contains 159 physical source constraints (four changed). Missing constant/P
sources, changed constant values and stale field metadata reject and clear the
batch. Actual catalog movement followed by 87 original-ROM transitions passes on
both models, with 32 final stored digits, temporal shadow reads, unchanged Flash,
native configuration and four zero-write rejection controls. Stop remains before
unsupported 0xb28e; complete execution/reference closure is not claimed.
Evidence: /work/nov06-constant/{continuation/collected-execution.json,plan/plan.json,
writeback/writeback.json}.

The maintained Stock fixture now uses the same constant/predicate planners and
passes 87 steps, six stores, 159 source constraints and all 32 final readbacks on
both models, including normal return and catalog checks. EXECOBS version 8 retains
116 bytes. Its compile-time 40 KiB workspace bound and fixed capacities remain.
Fourteen ASan/UBSan targets, 27,648 original-ROM predicate regression cases, six
launcher audits, Ruff and ARM analyzers pass. Own ARM frames: observed step 1872,
data helper 1432, constant planner 136 bytes; no aggregate stack bound is inferred.
Evidence: /work/nov06-constant-final/{unit.log,stock.json,code-analysis.json,
plan-analysis.json,analysis.json,artifact-audit.json}, and
/work/nov06-long-continuation/constant-predicate-regression/rom.json.

The local batch remains unpushed while prior exact-head CI is unfinished. PR14's
two pre-entry USB failures remain unresolved. Production Stage1 still stops at
0x67d2; public libraries, Port1, retained Port2 goals and all other M8 acceptance
conditions remain open. This progress does not change the approved scope.

## 2026-11-06 - Selected-field increment/decrement provenance

The local arithmetic change inspects AfC..AfF and Bf4..Bf7 across eight fields,
all P values and canonical binary/decimal inputs. Retained facts include input,
output, selected field, radix, normalized carry and source provenance. Planning
re-decodes the producer, preserves carry and P-dependent selection, constrains
producer instructions and uses the existing payload planner for input sources.
Unknown sources, changed carry, malformed facts and capacity exhaustion reject
and invalidate the batch. Derived-fact recursion and mode/map guards remain the
caller's responsibility; production integration is not claimed.

The C implementation and original ROM agree across 24,576 cases on HP49g+/50g.
Native true carry may be a nonzero mask: the model intentionally represents its
truth as 0/1. The oracle additionally checks the next native carry branch; this
is not a claim of byte-identical carry representation. Evidence:
/work/nov06-unit-field/c-rom/rom.json and rom-carry/rom.json.

Numeric collection reaches 92 steps on both captured original paths, stopping
before unsupported 0xb2ab with no unknown consumed address sources. This extends
execution comparison only: qualified catalog-movement replay and maintained
Stock coverage remain at 87 steps. The new arithmetic fact still needs bounded
recursive resolution in the common relocation proof before that gate can move.
Evidence: /work/nov06-unit-field/continuation/collected-execution.json.

Fourteen ASan/UBSan test targets, application build, six launcher artifact checks
and ARM analysis pass. The first unit build exposed a missing callback initializer;
that was corrected and the existing build directory reused for fresh validation.
Individual ARM frames are 1880 bytes for observed step, 1568 for the data helper
and 712 for the unit planner; these do not establish an aggregate stack bound.
Evidence: /work/nov06-unit-field/{unit.log,artifact-audit.json,code-analysis.json,
plan-analysis.json,analysis.json}. M8.0 and all retained M8 gates remain open.

Fresh two-model Stock regression also passes the retained 87-step collection,
normal return and catalog checks with sealed inputs: /work/nov06-unit-field/stock.json.
Code commit d09703ef remains local; prior #31 CI is unfinished.

## 2026-11-06 - Qualified 92-step arithmetic continuation

The selected-field arithmetic producer is now constrained alongside all consumed
addresses, constants, predicates, CONFIG and stored values in one edit builder.
Both model plans contain 162 physical source constraints, four changed cells,
39 address uses and nine branch operands. Five arithmetic rejection cases cover
missing input/P provenance, changed result, stale carry and cyclic producer facts.
Bounded recursive resolution retains producer-index limits and original inputs.
Evidence: /work/nov06-unit-field/plan/plan.json.

Actual catalog movement followed by 92 original-ROM transitions passes on HP49g+
and HP50g. The proof checks temporal shadow reads, all 32 final stored digits,
unchanged Flash/native configuration and four zero-write rejection cases per model.
Evidence: /work/nov06-unit-field/writeback/writeback.json. The stop is before
unsupported 0xb2ab; this is bounded continuation, not complete reference closure.

The maintained fixture retains one arithmetic fact, validates it before exposing
its tokens, and resolves later uses with strictly decreasing producer indices.
Its EXECOBS version 9 keeps the 116-byte layout and compile-time 40 KiB workspace
bound. Unit tests exercise the actual callback, altered output, future producers
and cyclic sources. Fourteen ASan/UBSan targets, six launcher artifact audits,
ARM fixture analysis and Ruff pass in /work/nov06-unit-maintained.
Production Stage1 still stops at 0x67d2; whole-application resource acceptance,
public libraries, Port1 and the retained Port2 requirements remain open.

Maintained 92-step Stock collection, normal return and catalog checks now pass
on both models with sealed inputs (/work/nov06-unit-maintained/stock.json).
Local implementation commit fbc8c5e3 remains unpushed while prior CI is unfinished.

## 2026-11-06 - Verified register-sum inspection

A pure sum inspector now decodes C0..CB and Af0..AfB (f=0..7), retaining
both operands, destination, field, radix, P, result and normalized carry.
It preserves unselected digits, requires canonical selected BCD digits and
leaves output unchanged on failure. The real 0xb2ab stop is C=C+A.A.
No execution callback or relocation source relation is enabled by this change.

The initial independent original-ROM matrix passes 7,776 cases. The C/original-ROM
comparison expands to all sixteen P values: 41,472 cases covering twelve register
combinations, nine fields, two radices and six operand patterns on HP49g+/50g.
It verifies the full native state after each sum and the following carry branch,
and checks retained C metadata/results without mutating input. Native true carry
may be a mask; normalized logical carry does not claim byte-identical storage.
Evidence: /work/nov06-binary/{rom/rom.json,c-rom/rom.json}.

Focused ASan/UBSan rpl_code and stage_image targets pass, including inaccessible
instruction digits, short bounds, invalid BCD, invalid P, overflow and preserved
unselected digits. ARM analysis passes; the sum inspector's individual frame is
120 bytes, not an aggregate stack guarantee. Evidence: /work/nov06-binary/{unit.log,
code-analysis.json}. The prior 92-step relocation and maintained Stock checkpoint
remains the accepted local bound; dual-operand provenance and repair are next.

## 2026-11-12 - Container volume cleanup

The existing container had exited 137 three days before inspection; it was restarted
only after confirming no previous validation process remained live. Volume
hpclang-usb-dev-work is mounted at /work. Initial internal allocation was 44,211,208,192
bytes; cleanup leaves 40,343,937,024 bytes, freeing 3,867,271,168 bytes (3.60 GiB).
This is volume allocation, not Windows virtual-disk compaction or a Docker size limit.

Removed 52,184 dated-workspace CMake intermediate object/dependency files after
checking their enclosing CMakeCache and recording hashes/rebuild paths (959 MiB).
Compressed 541 historical October kermit.log files, verifying decompression against
the original SHA-256 before removal (1.93 GiB). Restore an individual original with
`gzip -dk /work/.../kermit.log.gz` before using a reader that requires its old path.
Released allocated all-zero blocks from 4,882 snapshot/media files using fallocate
--dig-holes, checking unchanged file size and SHA-256 (777 MiB). These snapshots
retain their original paths and byte contents. Font sources, ROM evidence,
toolchains, final applications, uncommitted host changes and reports are retained.

The per-file journal is /work/nov11-work-cleanup.jsonl; summary and independent audit
are /work/nov11-work-cleanup-summary.json and /work/nov11-work-cleanup-audit.json.
Rebuildable checks should reuse build directories; retain independent input trees
only when required for sealed validation, and retire intermediates afterward.
No M8 milestone acceptance changed, and no functional build was restarted for cleanup.

## 2026-11-12 - Retire superseded evidence instead of preserving every experiment

Per the user's correction, a historical documentation link is not a permanent
retention requirement. Keep full local artifacts only for active dependencies,
unresolved failures or irreplaceable inputs. Once a change and its regression
coverage are in main, retain a concise result/commit reference and retire obsolete
source copies, builds and execution snapshots. Local /work artifacts are not
implicitly destined for the public repository.

Verified 23a49bbc/c4058b46 and accepted UI delivery cdd6bd86 are ancestors of main
d47dcf50. Final local reports are complete, and no external symlinks target the
retired trees. Removed /work/nov04-packed-snapshot (816,168,960 allocated bytes)
and /work/oct30-stack-pointer (610,836,480 bytes), not archived elsewhere.
Their prior detailed evidence paths in this historical document are now retired;
implementation/regression history and concise receipt remain available.
Receipt: /work/nov12-retired-evidence.json. Volume allocation is now
38,917,435,392 bytes (36.24 GiB), approximately 4.93 GiB below the initial scan.
The oct25-watchdog-src cache remains an actual dependency of the active combined
UI runner, so it was not deleted with these retired experiments.


## 2026-11-12 — Sum provenance integrated; allocation delivery accepted

Local commit `52b0b6ee` adds sum-source callbacks and repair planning, including
aliased operands, carry/P constraints and bounded recursive source resolution.
The maintained HP49g+/HP50g Stock fixture now reaches 101 steps (`0xb2c2`),
with 41 address uses and 177 source constraints. Both models pass execution,
catalog and return checks with unchanged sealed inputs. Fourteen sanitizer
targets, six launcher payload checks, ARM analysis, Ruff and strict docs pass.
The existing 41,472-case ROM matrix and two-model movement replay also pass.
Current local reports are in `/work/nov06-sum`; they are active validation
artifacts, not permanent archival requirements. Production Stage1 remains
at `0x67d2`; this does not complete production reference coverage or M8.0.

PR #13 (`30cdca4f`) is merged as `91c631c8`, after all 12 exact-head workflows
passed (390 successful jobs and two intentional publisher skips). It accepts
native allocation budgets and Stock release checks, not all M8.2/M8.3 gates.
The sum-source batch is local only; PR #31's earlier USB failure remains open.

## 2026-11-06 - Allocation integration after green parent CI

PR #13 exact head ab7842f255ab0a1d4c899b214920ae45aa3a1dd9 passes all seven
workflows, 195 successful jobs and two intentional publisher skips. It could
not merge because accepted main d47dcf50 caused documentation conflicts.
Integration 7cf08668 preserves both validation histories and the current compact
roadmap. Executable/test input comparison against the green head finds exactly
two changes: tests/e2e/harness/setup-runtime.sh and tests/unit/test_setup_runtime.py,
both byte-equivalent after newline normalization to accepted main. Other runtime,
headers, platforms, tools, build settings, E2E and workflow inputs are unchanged.
Four fresh setup-runtime tests and strict docs pass. Existing six-model Direct
and Stock evidence is retained; no redundant application rebuild is claimed.
Identity audit: research/nov06-allocation-main-identity.json. The integration
requires new exact-head CI; this is not broader M8.2/M8.3/M8.5 completion.
## 2026-11-13 — C++ UI renderer ownership native acceptance

Local runtime head `96bd21e5` passes all six Direct and all six Stock UI cases.
Independent audits recheck sealed source/artifact hashes, current-image pixels,
application SP and memory observations, and settled return. Stock additionally
passes pool/native-allocation reconciliation, launcher stack observations,
native block release and both native heaps' post-return capacity/fragmentation.
Maximum Stock observations are stack 2432/8192 bytes, heap 20076/22880 bytes,
frame 42586/100000 us and input 2562/5000 us (nine frames, 34 key edges per model).
Reports: `/work/nov06-sum/ui-owner-native-runs/independent-audit.json` and
`/work/nov06-sum/ui-owner-stock/independent-audit.json`; audit drivers are
`research/nov13-ui-owner-direct-audit.py` and `research/nov13-ui-owner-stock-audit.py`.
This closes the local owner validation batch, not remote acceptance or whole
M8.2/M8.3/M8.5 completion. Native exception-stack reservations and whole-system
transient-memory admission remain open. PR #14's preceding-head readiness
failure remains unaccepted; its separate harness correction is PR #39.


## 2026-11-14 — M8.5 retained acceptance audit

The original three M8.5 requirements remain unchanged. This audit maps their
implementation and evidence instead of adding an unspecified broader feature set.

| Original requirement | Inspected implementation and evidence | Remaining acceptance |
| --- | --- | --- |
| Owned C++ wrappers and composable UI helpers; C remains first-class; destruction/exit behavior | Object/store/Port/stream/surface/renderer owners, lexical declaration/scope guards and cooperative timer; actual C runtime remains underneath. Thirteen host ASan/UBSan targets pass on the current integration tree, including runtime exit and immediate-exit ordering. Existing six-model UI Direct/Stock audits remain independently recorded. | Current main integration #43 CI is incomplete. Host exit hooks do not replace native runtime/return evidence. |
| Migration guidance/tooling for historical APIs, precision, ownership, capabilities, encoding/fonts and retired raw access | Installed migration guide and checker HP001–HP013; twenty tests and the actual installed/relocated CLI pass. HP013 is based on the original HPGCC3 address-translation declarations, with no fabricated replacement API. | Latest HP013 commit 1d71eb21 is local; publication and CI remain pending. |
| Public C/C++ examples, API conventions and deterministic installed resources | Installed C and C++ examples; public ownership/error/lifetime guide; local integration SDK audit reports 613 identical outputs, six Notebook builds and three HP39 Aplet packages. Latest guide commit 27d96119 passes strict docs. | Guide update is local and main integration is pending. UI names remain explicitly provisional; conventions are not a claim to freeze the unfinished UI ABI. |

Current host audit: `/work/nov14-cpp-acceptance/result.json`; complete=true,
source hashes unchanged, all thirteen targets pass, temporary build removed.
Installed/relocated CLI: `/work/nov14-migration-address.json`. Earlier full SDK
report `/work/nov14-main-sdk-full.json` applies to 3e6023e2, not a claim that the
later documentation/tool-only commits received a fresh full application matrix.
M8.5 remains open. Native exception-stack and whole-system transient-memory
proofs remain requirements of M8.2/M8.3 and are not established by owner tests.



## 2026-11-12 — Fixed A-field predicate execution

Local `0f2f2bb3` supports 8A/8B comparisons through existing predicate-source
qualification and branch/return handling. Both original ROMs pass 1,728 cases
each: comparison results, forward/backward branches, conditional returns and
full native CPU state. Native carry may be a nonzero mask; its truth is verified
then normalized to the evaluator boolean contract. Fourteen sanitizer targets,
additional 8A/8B step/return/callback-failure tests and ARM analysis pass.
Both numeric continuation traces reach 106 steps at `0xb2d7`, with seven stores,
37 shadow digits and no unknown consumed address origins. This is not yet
repair-plan or Stock qualification for the extended path; maintained Stock
remains at 101 steps. Current reports reuse `/work/nov06-sum/fixed-predicates`
and `/work/nov06-sum/fixed-continuation`. PR #31 head `5d4cb7bd` was submitted
in the preceding turn; this local follow-up has not been pushed.


## 2026-11-12 — Seventh store and second CONFIG replay

Both fixed-predicate continuations pass a common 187-cell repair plan for all
42 consumed addresses. Actual catalog movement then replays all 106 original-ROM
transitions and verifies 37 final stored digits, unchanged Flash, matching native
configuration and four zero-write rejection controls per model. Current reports:
`/work/nov06-sum/fixed-plan/plan.json` and `fixed-writeback/writeback.json`.
The retained computed-copy negative controls explicitly target the sixth store;
the seventh store adds five ordinary physical-source digits.

The second CONFIG at `0xb2d1` changes flags 35 to 7 and the native I/O dispatch
window at offset `0xbb0` from `0xffffffff` to `0x7f`. Original-ROM full-state
comparison establishes this transition; it is not equivalent to the first
flags-only CONFIG. The maintained Stock fixture currently rejects it and remains
at 101 steps. Its simulated configuration and I/O access qualification must be
extended before importing the longer path. Production closure remains open.


## 2026-11-12 — Maintained 106-step Stock checkpoint

Local `cb800ecd` qualifies both CONFIG operations and the seventh store in the
maintained fixture. The second configuration preserves ordinary address maps
and activates I/O window 0x7f; shadow reads and writes into that window reject.
Original native guards remain original-state observations. Host sanitizer tests
verify no real SRAM mutation, original guard revalidation, blocked window access
and rejection of an additional CONFIG. The 40 KiB fixture budget is unchanged.

Both HP49g+ and HP50g pass maintained Stock execution, catalog and return checks
at 106 steps, 42 address uses, 187 source constraints, ten branches and 37 shadow
digits. Input hashes remain stable. Six launcher checks, ARM analysis and Ruff
pass; reports reuse `/work/nov06-sum/config-stock.json` and the existing app build.
The preceding 106-step actual-movement replay remains complementary evidence.
Production Stage1 is still at 0x67d2; the next maintained boundary is 0xb2d7.
Remote 5d4cb7bd was audited at 11 queued workflows/18 queued jobs; this follow-up
is local and no CI acceptance is claimed.


## 2026-11-12 — Bank-selector write classification

Local `d97a3fd6` adds a side-effect-free write-dispatch classifier. Native word
0xba0 has priority over the bank window at 0xbb0; the address supplies lower
selector bits 5..6 and upper selector bits 1..4. Original ROM inspection shows
that matching words 0xbcc/0xbd0 return before any mapping change. The captured
0xb2d7 store to 0x7f024 selects the existing pair (1,2), with no SRAM, Flash or
native CPU change in a complete single-instruction replay on either model.

Sanitizer tests cover all 4,096 window addresses, both changed selectors,
priority collisions, bounds and unchanged output on error. A 512-case two-ROM
matrix verifies actual store dispatch to either the early return or map-update
entry; it does not establish changed-map effects. ARM analysis has no diagnostics.
Current reports reuse `/work/nov06-sum/io-store-probe`. The execution callback
remains closed to I/O writes pending dependency guarding/integration; maintained
Stock stays at 106 steps. No generic device-write permission is added.


## 2026-11-12 — Guarded bank write in maintained Stock

Local `209157a8` integrates the unchanged-selector write at 0xb2d7, preserving
original native dispatch/selector guards and address-source constraints. The
callback rejects changed selection, missing origins, relocated target addresses,
unexpected instruction/window and repeat effects. It never inserts the I/O
effect into the SRAM shadow. Host sanitizer tests verify zero real SRAM changes
and stale-selector guard rejection. Both maintained Stock models pass 107 steps,
43 address uses, 187 source constraints and 37 shadow digits with clean return
and unchanged sealed inputs. Six launcher checks, ARM analysis and Ruff pass.

The matching actual-movement ROM replay verifies all 107 transitions, final
stored digits and four zero-write controls per model. Current outputs reuse
`/work/nov06-sum/bank-stock.json`, `bank-plan` and `bank-writeback`. The next
boundary is UNCONFIG at 0xb2da; production Stage1 remains at 0x67d2. Exact-head
CI for 5d4cb7bd has 8 workflows running/3 queued and 1 successful job/13 running/
4 queued. These local follow-ups are not submitted or accepted remotely.


## 2026-11-12 — UNCONFIG dispatch and initial effects

Local `a84ba592` describes native UNCONFIG precedence and initial effects:
64-nibble IO block, enabled RAM, enabled ERAM, enabled Port, then bank page.
The descriptor records resulting flags, a base word to clear, and whether full
map rebuilding is required. It does not implement or authorize RAM-device map
rebuilding. The real 0xb2da path only changes flags 7 to 3 and bank window 0x7f
to UINT32_MAX; a full original instruction replay verifies that on both ROMs.

Each original ROM passes 1,848 cases spanning all 64 normal flag combinations,
high flag words, six effect kinds, colliding devices and high C bits. Map-rebuild
branches stop at the actual rebuild entry after verifying initial state changes.
The IO comparison mask is 0xfffc0, so all addresses in its block match.
Sanitizer tests cover all 4,096 offsets, precedence, disabled devices and error
output preservation; ARM analysis passes. Current reports reuse
`/work/nov06-sum/unconfig-probe`. Execution/Stock integration remains pending;
the accepted local Stock checkpoint is still 107 steps.


## 2026-11-12 — Explicit UNCONFIG observation and extended trace

Local `a6e5c8ec` adds a separate eighth observation callback for UNCONFIG, carrying
the C.A value, source tokens and adjustment. Missing callbacks reject; legacy
CONFIG callbacks cannot accidentally approve cancellation. Read failures, short
instructions and negative/positive callback errors preserve execution and output
observations. Fourteen sanitizer targets pass with unchanged sealed inputs; ARM
analysis has no diagnostics. The maintained Stock fixture explicitly leaves the
new callback absent and remains at its accepted 107-step checkpoint.

The independent collector uses the qualified cancellation descriptor for the
bank window and compares every complete numeric state against both original-ROM
traces. Both reach 168 steps at 0x3019 with 78 address uses, 13 SRAM stores,
59 shadow digits, four predicates, six constants, two unit operations, eight sums
and three subtraction expressions. No consumed address has an unknown origin.
RAM-device rebuild effects remain rejected. These extended numeric traces are
not yet common-repair-plan, actual-movement or maintained-Stock qualification.
Current outputs reuse `/work/nov06-sum/unconfig-continuation`; future ctypes
observed-callback clients must use the new eight-slot internal layout.


## 2026-11-13 — Bounded native collector edit allocation

The e77ad904 HP49g+ Stock failure snapshot has a 61,064-byte heap capacity
before allocator overhead and other live objects. Its read-only registration
collection needs 2,344 guards and no edits, but reserving 512 edit slots raises
the requested peak to 65,536 bytes. Start with 64 edit slots and retain doubling
on exhaustion, the 4,096-entry ceiling, all guard records and all validation.

Actual-snapshot ASan/UBSan replay passes under a 60,000-byte requested-allocation
budget: peak 56,576 bytes, all 2,344 guards byte-identical to the large-table
baseline, no native writes, and complete cleanup after scratch/table allocation
failure. Maintained reference and call-root shadow sanitizer tests pass. Fresh
ARM build and 144-configuration ARM analysis pass. Reproduction driver:
`research/nov13-collector-budget-check.py`; build and sealed-input Stock runner:
`research/nov13-native271-budget-build.py` and
`research/nov13-native271-budget-stock.py`.

Stock validation is still running in `/work/nov06-sum/native271-budget-stock`;
this is local validation, not Stock or CI acceptance. Finish this bounded batch,
then rotate to UI/native exception-stack reservation work without extending
M8.0's scope. Original milestone requirements remain unchanged.


## 2026-11-13 — Include round-trip snapshots in collector budgets

The 8ba0f42d Stock run completed HP49g+ base return, 88 reference/control
cases, native and native-new-message, then native-missing-message halted with
0x46410005 at PC 0x01233d9a. Its 4,422-byte round-trip snapshot remained live
beside the collector; the preceding collector-only budget omitted that cost.

Guard growth now uses 128-entry increments, retaining all guards and the
4,096-entry ceiling. The actual missing-message snapshot replay peaks at
59,054 requested bytes including the snapshot and host-sized probe, preserves
all 2,344 guards byte-for-byte, and passes allocation-failure cleanup. The old
512-entry growth fails the same 60,000-byte budget. Reference/shadow sanitizer
tests pass. Drivers: research/nov13-missing-message-budget.py and
research/nov13-missing-message-negative.py. Fresh native validation remains
required; this does not close M8.0 or establish general production discovery.
## 2026-11-13 — Two-model native collector acceptance

Local runtime `34034bd9` passes the complete HP49g+/HP50g Stock matrix
(session 7501 exit 0). Independent saved-state replay passes both models:
88 basic reference/control cases and 19 saved executions per model, including
all 14 native/catalog/call scenarios. Sealed input hashes and recomputed
results match. Reports are under `/work/nov06-sum/native271-snapshot-stock`;
`independent-audit.json` now records complete=true. Reproducer:
`research/nov13-native271-snapshot-audit.py` (session 95157 exit 0).

This validates the payload-scoped provenance memoization and bounded collector
allocation fixes, including the round-trip snapshot's live allocation. All
2,344 guards remain; the 4096-entry ceiling is unchanged. The prior exact-head
CI failures remain unaccepted pending a new delivery. Public native library
management, Port1 and the retained Port2 requirements are not completed by this
fixture acceptance.

### Native heap observation core — local, 2026-11-13

M8.2/M8.3 whole-system transient admission remains open. Existing lifecycle
snapshots cannot establish intermediate peaks. The new host-only observation
core validates both native free lists, including flags, reciprocal links,
footers, bounds and cross-heap overlap. It accumulates the lowest combined free
capacity from a single observed event, retaining both heaps from that event;
it does not add independent minima that never coexisted. Rejected observations
are counted and cannot overwrite the last valid state or minimum.

The ROM profile extractor qualifies the existing allocator fingerprints and
their common return instruction at entry + 0x88 for all six model fixtures.
The planned live hook must execute before that return, after list updates,
and delimit the lifecycle being measured. These profiles alone do not prove
that live allocator events have been captured or that every native memory
owner is accounted for.

The C core passes ASan/UBSan tests covering an intermediate capacity reduction
hidden by equal initial/final capacity, independent-heap minima, corrupt and
overlapping lists, read failure and exhausted heaps. Nine existing snapshot
verifier tests pass. Its decoding matches the independent Python verifier on
79 retained snapshots across all six models; six modified allocator return
instructions are rejected. No emulator rerun or new full SRAM copy was needed.
Report: /work/nov06-sum/native-heap-replay/report.json; temporary replay binaries
were removed. The live emulator hook, phase coverage and actual transient
resource acceptance remain required before this can close an admission gate.


### 2026-11-13 — Native heap live observation, local integration

The qualified allocator-return hook now links into x50ng and receives Stock
lifecycle phase marks independently of full SRAM snapshots. An actual HP50g
Stock UI run passes execution, settled return and independent input/report/profile
checks. Its 20 phases contain seven accepted observations, zero rejected and
three failed allocation returns. The ARMToolbox launch interval reaches 1,672
combined usable bytes; the minimum retains both heaps from the same event.
Report: `/work/nov06-sum/native-heap-live-qualified/independent-audit.json`.

Five sanitizer-backed trace tests pass (disabled observation, phase minima,
rejected samples, invalid phase ordering and invalid profile settings). Fresh
QEMU compilation exposed a missing exported-function prototype, now fixed;
the rebuilt emulator and actual run pass. This is local validation only, with
remaining models pending. Empty phases are unsampled, not zero free capacity.
One allocation function does not establish whole-system transient admission
or native exception-stack reservations. Rotate to other M8 deliveries before
the next bounded UI coverage batch.


### 2026-11-13 — Six-model live native heap observations

The formatted observer/Stock frontend emulator completes all six original-Stock
UI executions and settled returns in one uninterrupted matrix (session 45058,
exit 0). Independent input, artifact, ROM profile, status and trace checks pass;
four altered-trace/status negatives per model are rejected. The maintained
verifier has five tests, alongside five sanitizer-backed trace tests. Reports:
`/work/nov06-sum/native-heap-matrix/independent-audit.json` (`complete=true`).

| Model | Accepted allocator returns | Failed allocation returns | Minimum sampled usable bytes |
| --- | ---: | ---: | ---: |
| HP39g+ | 44 | 37 | 1928 |
| HP39gs | 44 | 37 | 1256 |
| HP40gs | 44 | 37 | 1256 |
| HP48gII | 52 | 37 | 1256 |
| HP49g+ | 7 | 3 | 1672 |
| HP50g | 16 | 3 | 1672 |

All observations have zero rejected samples. Allocation failures are null
allocator returns, not failed application runs. Counts may vary with Stock
activity; no count is a universal bound. The reused UI-owner application is
sealed by artifact hashes, not claimed as a fresh build from this branch.
Long HP39 transfer waits resolved within the same runs without retries. The
current formatted emulator supersedes the previous single-model experiment's
binary; the earlier experiment remains historical evidence. No claim closes
other allocation paths, native exception-stack bounds or whole-system peaks.


## 2026-11-14 — Optimized Notebook export native regression

Current ad9ffada passes a fresh HP49g+/HP50g Stock export/relaunch matrix
(four launches). Independent checks verify exact UTF-8 and maximum-length
raw-card contents, retained fixture data, pixels, lifecycle phases, settled
return, and sealed source/artifact identities. Both models retain measured
stack peaks of 6656/8192 bytes on export and 3944/8192 on relaunch; reserved heap
is 12412/245504 bytes. The smaller isolated export frame does not reduce this
whole-application observed peak. This result does not prove whole-system
transient memory or native exception-stack reservations.

Evidence: `/work/nov14-notebook-export-native/independent-audit.json` and
`verified.json`. This is local native acceptance of the exporter change;
\#43 CI/main integration and broader M8.6 acceptance remain pending.


## 2026-11-14 — Installed C++ header/profile acceptance

The relocated SDK check now compiles each of its nine public C++ headers in
an independent translation unit using the installed ARMv4T toolchain. Eight
headers pass C++17; display.hpp passes C++20 (its span interface requires it).
Each translation unit rejects enabled exceptions/RTTI and verifies its actual
language level, preventing a newer default dialect from hiding requirements.
The public API guide states these language requirements.

The focused real install/relocation check passes all nine headers. Deliberately
enabling exceptions and RTTI in a disposable installed toolchain is rejected
by the new gate. Source hashes remain unchanged during validation and temporary
SDK/build directories were removed. Ruff and strict docs pass. Report:
/work/nov14-cpp-public-headers.json. This is header/profile qualification;
existing owner lifecycle/native and full application SDK gates remain separate.
The check is integrated into tests/sdk/check.py, but this local follow-up has
not yet received remote CI. M8.5 remains open.


## 2026-11-14 — Independent entry runs a bounded HPC1 program

A local experimental HP50g program embeds a 380-byte Thumb HPC1 payload and
uses the existing common bootstrap/MMU/cache implementation. All six backing
pages (code, page tables, boot/data/stack) are inside the RPL program's owned
reserved storage. On a copied, fingerprint-checked baseline without library
275, the application returns 42 and writes model 6, 16384 RW bytes and its
expected data marker. Independent snapshot checks confirm payload/code guards,
object containment, exact data, RPL return 124275, unchanged Flash, restored
L1 slots and SWI vector, and unchanged caller CPSR control bits.

Evidence: `/work/nov14-independent-hpc1-live/verified.json`; reproducible local
build/run/verifier drivers are `research/nov14-independent-hpc1-*.py`.
This is a bounded embedded HPC1 experiment, not an arbitrary-app loader,
service-coexistence proof, other-family acceptance or a released launcher.

The experiment exposes a defect in the earlier independent-entry description:
its outer direct MSR executes in user mode. Recorded CPSR control is 0x10 before
and after the common bootstrap call, so the outer attempt does not mask IRQ/FIQ.
The common bootstrap uses its SWI-based save/disable/restore path during HPC1
execution, but the standalone entry's claimed C-call masking requires a real
fix and native revalidation. No hardware run is authorized by this finding.


## 2026-11-14 — Independent entry masks IRQ/FIQ through shared SWI helpers

The maintained entry now links `runtime/bootstrap/sync.S` and uses its existing
save/disable/restore routines. A 20-byte owned observation record captures
caller, C-call and restored CPSR control plus the original/restored SWI vector.
Fresh HP50g Stock USB execution records `0x10 -> 0xd0 -> 0x10`, both vectors
`0x0003f568`, valid owned workspace/stack/guards, RPL return 124275 and unchanged
Flash without library 275. All ten corrupt-snapshot checks reject their inputs.
Two independent source copies include the shared assembly and produce identical
artifacts. After formatting-only build-script changes, the final build retains
identical program/ELF/binary/metadata and passes verification against the actual
executed snapshot. Program SHA-256:
`bb5db8b714920e939855894caf952406e54d2ae66370e0ca331d34a792e28234`.

The bounded embedded HPC1 experiment passes a fresh run with the corrected
entry too: application result 42, expected model/data, owned pages, restored
L1 mappings/vector, RPL return and unchanged Flash. Outer C control is now
`0xd0` before/after common bootstrap; entry caller control restores to `0x10`.
This closes the observed entry defect, not general launcher/service acceptance.
Reports: `/work/nov14-independent-entry-swi-live/verified-final.json`,
`/work/nov14-independent-entry-swi-live/negative.json` and
`/work/nov14-independent-hpc1-swi-live/verified.json`.
The fix is locally validated; existing #40 CI still tests head 5476624d.


## 2026-11-14 — Independent HPC1 prototype on HP49g+

The maintained fixture now selects hp49gplus (model 5) or hp50g (model 6),
records the target in its build manifest and checks the matching ROM fingerprint
and boot metadata. Core CI builds both targets twice in isolated source copies.
Both two-copy comparisons pass locally. The default HP50g transfer package
remains byte-identical to the executed prototype and its native snapshot still
passes. Cross-model artifact/snapshot pairings are rejected.

A fresh HP49g+ baseline was booted with boot-49g+.bin and the original shared
2.15 firmware, without library 275. The first transfer completed but the
execution verifier rejected it: the factory baseline was in algebraic mode and
EVAL entered an expression instead of executing the recalled program. The
failed screen/snapshot remain in /work/nov14-hpc1-hp49-live. A new baseline
explicitly selected RPN through the existing Stock MODE-form sequence.

The corrected run passes model 5, app result 42, 16 KiB RW, owned six-page arena,
RPL result 124275, absent library 275, unchanged Flash and restored MMU/SWI/CPSR.
All fifteen corrupted snapshots reject. Program SHA-256:
42ae935a06ff0823e300147f847bfd41e1d2abdf3a5c742a3129f8ad6e88f0bf.
Inputs remain unchanged. Independent two-model/native/build/mismatch audit:
/work/nov14-hpc1-hp49-live-rpn/independent-audit.json. Ruff and strict docs pass.
This is local bounded-prototype qualification; arbitrary applications, native
services and HP39/HP48 independent launch remain unqualified. M8.6 stays open.


## 2026-11-14 — Independent-launcher evaluation decision

Reconciled the original M8.6 wording: it requires a connected HPC1 prototype,
three-family allocation/MMU/root/service/exit evaluation and an explicit
migration decision/acceptance plan. It does not require retiring ARMToolbox or
implementing a full independent replacement before the evaluation can finish.
The retained prototype now has HP49g+/HP50g native evidence; the source-backed
family assessment and future replacement gates remain in sdk-design.md.

A fresh same-input comparison measures 15,540-byte existing classic transfer
packages versus 71,148-byte independent packages. Both use the exact respective
380-byte HPC1 image and 16 KiB application RW contract. The standard layout
requires twelve pool pages on classic models; HP39 layout-only packages require
fourteen, including two native pages, before Aplet envelopes. Repeated builds
match and source/input hashes remain unchanged. These are serialized/layout
measurements, not total peak-memory savings or new standard-package execution.
Report: /work/nov14-launcher-comparison.json; temporary repeated builds removed.

The local evaluation decision is to keep current launchers/dependencies as the
supported default and retain the independent fixture for experiments. Missing
native context, HP39 portal ownership and HP48 physical-range support prevent
claiming a replacement. Future rollout tests are distinguished from evaluation
deliverables. Release resource acceptance, documentation/integration and M8.6
remote acceptance remain open; no original requirement is removed. Strict docs
pass.


### 2026-11-14 — Reproducible SDK distribution archive

The maintained packer exports an installed source SDK as a deterministic ZIP,
with normalized timestamps/modes and a complete file-size/SHA-256 manifest.
The SDK gate now packages twice after relocating the prefix and changing file
timestamps, checks byte equality and the manifest, then deletes the original
installation and builds from the unpacked archive. Core CI includes the new
tool in its path filters.

On the #40 base e3879545, all 4,111 SDK files pass archive verification. The full
external gate passes C/C++, fonts, 581 byte-identical release outputs, six-model
Notebook builds and three HP39 C/C++ Aplet families. Three packaging regression
tests, Ruff and strict docs pass. Temporary installations and archives are
removed; no ROM or external ARMToolbox binaries enter the archive. Report:
`/work/nov14-sdk-distribution.json`. This accepts the local archive/installation
path, not the pending main integration, native resource bounds or all of M8.6.


### 2026-11-14 — SDK distribution and ownership integration rehearsal

Local merge 4dd9da7e combines #43 b92a15ee and #40 e5b87c44. The SDK-check
conflict retains both parent functions unchanged: distribution extraction runs
before independent C++ header/profile validation. Runtime, include, platform
and example Git trees remain identical to #43. Both validation-history tails
are retained and the current roadmap comes from the synchronized board.

The combined full SDK gate passes: 4,117 archived files, two identical ZIPs,
nine standalone C++ headers/profile checks, migration and assembly checks,
613 byte-identical release outputs, all six model-specific Notebook builds and
all three HP39 C/C++ Aplet families. Packaging unit tests, Ruff and strict docs
also pass. Source hashes remain unchanged and temporary SDK/build directories
are removed. Report: `/work/nov14-sdk-owners-integration.json`; parent-function
and source-tree checks: `research/nov14-sdk-integration-preservation.json`.
This is a prepared local integration, not remote CI or main acceptance.


### 2026-11-14 — Filesystem native evidence provenance review

The current #41 source matches all 4,344 recorded host-check inputs, 4,142
installed/relocated SDK inputs and four signature-audit inputs. Replaying the
older native audit against current files initially rejects `object-store.h`.
A complete comparison identifies exactly two changed sealed paths: that header
adds only an API documentation comment, and `cmake/install-sdk.cmake` adds the
migration checker and API guide to the install list. Original Git blobs, with
checkout newline normalization accounted for, match the hashes sealed by the
native run. All other sealed source inputs remain identical.

The provenance audit verifies unchanged C tokens in the header and exactly the
two install-list additions. All eight saved native result hashes, pass/return
states and both classic-model raw-card persistence oracles pass again. This
reconciles the earlier native execution with current code; it is not a new
native run or a claim that every source byte remained unchanged. The separate
current-source SDK gate covers the expanded installed package.

Reports: `/work/nov14-fsystem-acceptance-source-audit.json` and
`/work/nov14-fsystem-native-provenance.json`. Current #41 CI still has eight
queued workflows, ten queued jobs and one running job, with no reported failure;
CI and final stage acceptance remain pending.
### 2026-11-14 — Installed public documentation links

The migration guide linked to an uninstalled development document. Its optional
historical comparison now links to the online documentation; the public guide
retains the formatting instructions. The SDK gate checks required public guides
and their inline local file links after archive extraction, rejecting missing
files and targets outside the installation while ignoring code examples.

Actual CMake installation and extraction of the 4,111-file SDK pass all thirteen
local documentation links. Three focused regression tests, Ruff and strict docs
pass. Temporary installation/archive outputs are removed. Report:
`/work/nov14-installed-docs.json`. This focused documentation check does not rerun
application or native gates and does not complete M8.6. The preceding submitted
e5b87c44 has two pending and five queued workflows, eleven queued jobs and no
reported failure; the documentation fix remains local pending submission.

### 2026-11-14 — Compatibility, ownership and SDK integration

Local ad929ac9 combines filesystem #41 (70563299), the #43/#40 integration,
and the installed-documentation fix. Changed filesystem runtime/header files
match #41 exactly; C++ owner headers and all three SDK validation functions
retain their parent implementations. Only documentation and validation-entry
conflicts needed manual resolution.

Twenty combined ASan/UBSan ownership, storage, UI, timer, Notebook and exit
targets pass; the temporary build is removed. The initial driver named a
nonexistent standalone filesystem-bridge target; that source belongs to the
tested storage_metadata target. Report: /work/nov14-compat-owners-check/result.json.
Three document-link regressions, Ruff and strict docs pass. The full SDK gate
passes archive identity (4,117 files), nine C++ headers, fourteen document
links, migration and assembly checks, 613 byte-identical release outputs,
all six Notebook model builds and all three HP39 C/C++ Aplet families. All
4,149 sealed inputs remain unchanged; temporary installations/builds are removed.
Report: /work/nov14-sdk-compat-owners-integration.json. This is local full-SDK
integration, not remote CI, main or milestone acceptance.

Fresh HP49g+/HP50g Stock Notebook export/relaunch passes all four launches with
the combined filesystem runtime. Independent verification rechecks exact raw
SD-card UTF-8/maximum-length outputs and retained files, viewport pixels,
settled returns, all 4,445 sealed inputs and application artifacts. Both models
retain stack peaks 6656/8192 on export and 3944/8192 on relaunch, with heap
12412/245504. This does not prove whole-system transient-memory or native
exception-stack bounds. Report:
/work/nov14-compat-notebook-native/independent-audit.json. Four historical
filesystem signature regressions also pass on the combined tree. No remote
submission or broader milestone acceptance is claimed by these local results.

### 2026-11-14 — Original-source interfaces on the combined SDK

Submitted #43 source 45d6d525 passes a fresh relocated installation check against
all four caller-supplied HPGCC archives. All 76 original/repaired window names
compile and link in C and C++ ARM applications. Original HPGCC 2.0 example2 and
example3 compile and produce all six launcher envelopes; source hashes and exact
migration diffs are retained. Packaging on a model does not establish SD service
availability there. This is source/link/package evidence, not another native run.

The installed inputs and archive hashes remain unchanged. Temporary SDK and
build directories are removed. Concise reports and migration diffs are in
/work/nov14-combined-compat-source. The accepted HPG, tone, RTC and window commits
listed in the acceptance map were independently rechecked as main ancestors.
The M8.4 integration/final acceptance gate remains open while #43 awaits CI.

### 2026-11-14 — Window string lifetime migration hints

HP014 identifies borrowed win_text_get_text results: no free/adoption, copy
before the next window call, and use set_text for growth. HP015 distinguishes
chooser options/labels retained from the caller and non-owning get_choice
results. The hints follow the installed headers and implementation; they are
lexical review requests, not a finding that every call dangles.

Twenty-one migration tests, Ruff and strict docs pass. The actual installed and
relocated CLI finds all four new call spellings while preserving input bytes,
existing source-encoding behavior and earlier diagnostics. Temporary SDK/build
directories are removed; report: /work/nov14-migration-window-lifetime.json.
The maintained SDK gate includes these cases. This follow-up is local and does
not change window runtime behavior or complete M8.5 acceptance.


## 2026-11-14 — Separate low-SRAM stack observations

The region observer retains full 1 MiB summaries and additionally records SP
assignments in `[0x08000000, 0x08001000)` by CPU mode. This avoids treating a
switch to borrowed SRAM as consumption of all intervening addresses. The
initializer verifier validates optional window geometry/counts and stack-top
coverage; old traces remain readable without gaining new window evidence.
Twenty observer, initializer and UI-memory tests, Ruff, fresh emulator build
and strict docs pass.

HP50g and HP39gs Stock UI runs pass pixels, resources and settled return with
explicit region capture. Independent verification confirms sealed inputs,
twelve shared firmware hashes, all five initializers/model and trace identity.
Observed IRQ/FIQ/SVC downward extents are 200/36/104 bytes on HP50g and
176/0/104 on HP39gs. Zero means no descent observed, not zero required capacity.
Evidence: `/work/nov14-native-stack-window-live-v2/independent-audit.json`.
Two local setup omissions (firmware inputs, then the region-capture switch)
were corrected before this successful matrix. Other models retain earlier
full-region evidence; fresh low-window runs have not been claimed for them.

This is local executed-path observation, not a reservation proof, whole-system
transient-memory admission, physical-device qualification or M8 completion.


## 2026-11-14 — Six-model low-SRAM stack observations

All six Stock UI runs pass application pixels, resources and settled return.
The independent replay verifies each completed status, all sealed inputs,
twelve shared firmware hashes, five ROM bank initializers per model and the
qualified allocator traces. The current formatted verifier reproduces all six
saved stack reports. The native observer and existing UI payload are unchanged;
this is new observer coverage, not a rebuild of the application.

| Model | Observed IRQ/FIQ/SVC downward extent, bytes | Minimum sampled native usable bytes |
| --- | --- | --- |
| HP39g+ | 120 / 0 / 112 | 1928 |
| HP39gs | 176 / 0 / 104 | 1256 |
| HP40gs | 176 / 0 / 104 | 1256 |
| HP48gII | 200 / 36 / 104 | 1256 |
| HP49g+ | 200 / 36 / 104 | 1672 |
| HP50g | 200 / 36 / 104 | 1672 |

Zero means no downward excursion was observed in this window. Neither these
extents nor the sampled heap minima establish reserved capacities or bounds
on unobserved paths/allocators. Native stack reservations and whole-system
transient-memory admission remain open. Combined report:
`/work/nov14-native-stack-window-remaining/independent-audit.json`.
Formatting-only follow-up 4d2dd3fd is submitted in #44; CI remains pending.


## 2026-11-14 — Saved user-stack observation

The ordinary translated-register SP observer missed ARM LDM user-bank loads.
The HP50g ROM task restore at 0x3f3e0 uses this instruction. The preparation
patch now emits an optional host-only observation after loading register 13,
with the instruction PC and user-bank mode 16, without changing guest state.
Other registers and disabled/empty tracing emit no observer. Four emitted-code
checks and eighteen existing observer tests pass, as do a fresh emulator build,
Ruff and strict docs.

Fresh HP50g Stock UI execution passes pixels, resources and settled return.
Independent source/artifact/firmware, native heap and initializer checks pass.
The user-bank SRAM maximum now includes 134344700 at PC 0x3f3e0, eight bytes above
the old recorded maximum; this is concrete previously missed saved-bank evidence,
not increased active-stack consumption. Application stack remains 2432/8192.
Report: /work/nov14-user-stack-live/hp50-independent-audit.json.
HP39gs subsequently passes on the same sealed inputs. The two-model independent
audit passes source/artifact/firmware identity, pixels/resources/settled return,
native heap profiles and ROM initializer reconciliation. Report:
/work/nov14-user-stack-live/independent-audit.json.
This closes one observer coverage gap, not native reservation bounds or
whole-system transient-memory admission. The change remains local.


### 2026-11-14 — Separate cold-boot and runtime stack layouts

The optional maintained boot-layout decoder validates all thirty mode/SP
initializers in six original ROMs. Seven focused tests pass, including wrong
bootloader/layout, mode, SP-load, literal and truncation rejection. Runtime
trace reconciliation retains its previous output unless the option is selected.
This adds static boot coverage only; native stack reservation and whole-system
transient-memory requirements remain open. Evidence:
`/work/nov14-boot-stack-layout.json`.

### 2026-11-14 — Corrected stack observer completes all six Stock models

The remaining HP39g+, HP40gs, HP48gII and HP49g+ runs pass on the same sealed UI
artifact with the corrected LDM user-bank SP observer. Together with the earlier
HP39gs/HP50g runs, independent replay verifies all six input/artifact/firmware
identities, UI pixels, stack observations, native heap profiles, ROM runtime
initializers and settled returns. Application peaks are 2424/8192 bytes on
HP39g+/HP40gs and 2432/8192 on HP48gII/HP49g+.

Observed low-SRAM IRQ/FIQ/SVC downward spans are 120/0/112 bytes on HP39g+,
176/0/104 on HP39gs/HP40gs, and 200/36/104 on HP48gII/HP49g+/HP50g. These are
observations below decoded runtime tops, not reserved capacities; a zero span
does not prove a handler cannot use its stack. Whole-system admission and native
stack reservation bounds remain open. Report:
`/work/nov14-user-stack-remaining/independent-audit.json`. This closes the
corrected observer's six-model regression coverage, not all M8.2/M8.3 acceptance.

### 2026-11-14 — UI observer joins the combined release candidate

Local merge 76fd9c57 integrates #44's corrected stack observer and six-model
validation record with the compatibility/C++/SDK branch and HP014/HP015 migration
hints. All six changed observer files match the validated parent exactly.
Runtime, public headers, platform, examples and CMake trees remain identical to
the full-SDK/native-tested ad929ac9 base; C/C++ unit sources are unchanged.
The only changed SDK-check function is the separately installed/relocated-tested
migration follow-up. No new native execution is inferred from this merge.

All 295 Python regressions, focused Ruff and strict docs pass. Preservation
report: research/nov14-ui-combined-preservation.json. Remote CI/main acceptance,
native stack reservations and whole-system resource admission remain open.

## 2026-11-14 — Owned-tail Port1 edit regression

The object-mutation fixture now exercises internal Port1 same-size replacement,
growth, contraction and removal on two fresh tail records. A refusing guard
must leave the chain unchanged; successful edits preserve the following owned
record and restore the original chain length and prefix. The guard is valid
only for records created by this invocation and never exposed to resumed Stock.
It does not supply the production live-reference collector or enable public edits.

The probe is compiled for hp4950/all only. HP48gII builds with the probe excluded;
its temporary build was removed after dependency checks. ARM static analysis
passes. HP49g+ and HP50g each report the three expected lifecycle phases and
settled return. Independent audit confirms all six phases, settled return and unchanged sealed
inputs/artifacts: `/work/nov14-port1-owned-edit-native-v2/independent-audit.json`.

The first local attempt used the SD harness without installing Stock fixtures
and failed the existing PORTONE read at 0xb4, before entering the new probe.
The corrected run uses the maintained USB fixture installation. Reports:
`/work/nov14-port1-owned-edit-native-v2/result.json` and
`/work/nov14-port1-hp48-build/result.json`. This is local validation, not CI or
M8.0 acceptance.
