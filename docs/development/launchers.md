# Launcher design and memory measurements

Use the [SDK guide](../sdk/getting-started.md) to select a launch path and
[memory budgets](../sdk/memory.md) to size an application. These design notes
trace the independent launcher experiments, startup checks and measurements.
The [approved resource scope](roadmap.md#approved-resource-scope-2026-11-14)
defines what the measurements establish.

## Independent-launcher assessment and migration proposal

The SDK retains the existing launchers as the supported default. Developers can
build experimental independent Notebook packages for all six models. Each
family supplies its own entry and storage arrangements. The installation guide
lists the CMake targets, transfer files and Stock commands for each package.
[Notebook installation instructions](https://github.com/maxmixalex/hpclang/blob/main/examples/notebook/README.md#install-on-the-calculator)

**Concrete benefit:** a qualified independent package could remove library-275
installation and launcher-version coupling on classic models. Sharing the
existing HPC1 ABI and bootstrap would preserve application source and virtual
layout. These are expected packaging benefits, not measured savings: embedding
startup code and reserving storage inside each RPL object can increase package
size and peak memory. HP39 also needs an Aplet package and native service bridge;
removing a classic RPL library dependency alone does not replace that path.

A same-input packaging comparison now measures that tradeoff. Both classic
prototype images have 380 code bytes, 12 static bytes and exactly 16 KiB of
application RW. The current SDK packages those same HPC1 files, without altering
them, using the existing launchers. The other-family rows use the same image
only to measure layout/packaging; they are not execution claims for that image.

| Package/layout | Serialized transfer bytes | Required pool layout |
| --- | ---: | --- |
| Existing HP49g+/HP50g wrapper | 15,540 | 12 pages / 49,152 bytes |
| Independent HP49g+/HP50g prototype | 71,148 | Six backing pages inside the RPL object's reserved copy; separate 4 KiB entry stack already included in that copy |
| Existing HP48gII wrapper, layout only | 15,540 | 12 pages / 49,152 bytes |
| Existing HP39 wrappers, before Aplet envelope | 15,588 | 14 pages / 57,344 bytes, including two native workspace pages |

The independent transfer is 55,608 bytes larger for this bounded workload.
It embeds its entry/loader and reserves copy/arena storage; the standard package
compresses its embedded image. The table is not a whole-system peak comparison:
the standard pool ledger excludes native allocation policy/overhead, stored
objects and transfer staging, and the prototype's internal arena must not be
added again to its containing RPL object. HP39 rows also exclude Aplet envelopes.
Rebuilding the standard packages reproduces their bytes; source/input hashes
remain unchanged. [Original packaging comparison](m8-validation-history.md#2026-11-14-independent-launcher-evaluation-decision)

The original compute prototype established the following properties:

- The maintained `tests/e2e/independent-entry` fixture proves HP50g Stock ARM/C
  entry and RPL return without library 275, owned stack/storage and privileged
  IRQ/FIQ masking/restoration. Two-copy builds and native corrupt-snapshot checks
  are reproducible from the repository.
- The maintained `tests/e2e/independent-hpc1` experiment uses `stage-image.c` validation and the
  shared `runtime/bootstrap/{mmu.c,run.c,enter.S,sync.S}` implementation. A
  380-byte Thumb payload returns 42, with expected boot/data contents, restored
  L1 slots and SWI vector, RPL return and unchanged Flash. Its six backing pages
  reside in the enclosing program's reserved storage. The package is 71,148
  bytes; its copied ARM payload is 35,528 bytes, including a 28,672-byte alignment
  arena and a separate 4,096-byte entry stack. The program also reserves 71,063
  nibbles for that copy. These are experiment dimensions, not an application
  memory budget or a claimed improvement over another program.
- This experiment supplies zero `saturn_state` and `platform_cookie`. It therefore
  has no production native mutation fence, HP39 portal or established relocation
  roots. Successful compute-and-return execution does not qualify object/file/UI
  service coexistence. The maintained builder reproduces the executed package
  byte for byte; two isolated source copies reproduce all six artifacts and
  their manifest. The maintained verifier accepts the matching native snapshot
  and rejects fifteen corrupted copies. Core CI includes build reproducibility;
  the native USB run remains a separate locally executed gate.

### Notebook assessment on original ROMs

Core CI exercised Notebook from the verified SDK on all six original ROMs for
\#80 at `15028794`. The transfer and allocation figures above apply to the
380-byte compute prototype. The Notebook measurements below use the editor.
A local rebuild from the downloaded CI archive (SHA-256
`2e917391339fff1137adfccb026463ef07760abc07c64cc05b9543dc323be9ee`)
reproduced all three HP39/40 Aplet transfer sets and both HP48gII launcher
hashes from the emulator reports. Local HP49g+ and HP50g emulator runs from
the same archive reproduced the complete ten-case JSON reports byte for byte.
The prospective merge tree `17e8281f`
produced identical Notebook images and independent transfer files for all six models.
[Six-model original-ROM run](https://github.com/maxmixalex/hpclang/actions/runs/46181600945)

| Family | Independent Notebook path | Behavior verified in the emulator |
| --- | --- | --- |
| HP39g+, HP39gs, HP40gs | The four-file Aplet transfer set owns its note in Aplet custom data. Its model-specific layout includes the native workspace and font mappings. | All three models save, exit and reopen the note. HP40gs also reopens a 191-byte copy while preserving the original. |
| HP48gII | A HOME-resident launcher uses the read-only object store. A separate Port 0 resident launcher supports saving the HOME note on the 256 KiB model. | Both launchers return to Stock with the caller’s two stack values in order and unchanged Flash. The Port 0 case also saves and reopens the HOME note. |
| HP49g+, HP50g | The launcher maps the Notebook image from a named Port 1 record and leases nine aligned KOS pages for writable data and page tables. | Both models save and reload a HOME note, back up to Port 0 and export to SD. The live-editor test retains the unsaved digit `2` across moving GC, saves `20` after the next edit and returns to Stock. |

The following sizes are the transfer files from six model-specific MinSizeRel
builds of the same installed Notebook source at `a84e87c8` (ATfE 22.1.0).
HP39/40 totals include all Connectivity Kit files, including the bundled library
in the default Aplet. The classic default column assumes ARMToolbox is already
installed. HP49g+ and HP50g use the default offset for an empty Port 1.
These are file lengths before transfer; wire overhead, calculator
storage allocation and runtime RAM have separate costs.

| Model | Default transfer bytes (files) | Independent transfer bytes (files) |
| --- | ---: | ---: |
| HP39g+ | 51,965 (5) | 56,578 (4) |
| HP39gs | 51,973 (5) | 56,562 (4) |
| HP40gs | 51,957 (5) | 56,570 (4) |
| HP48gII | 56,860 (1) | 120,301 (1, HOME) or 122,333 (1, writable Port 0 launcher) |
| HP49g+ | 75,048 (1) | 108,479 (3) |
| HP50g | 75,040 (1) | 108,479 (3) |

On HP39/40, dropping library 275 removes one transfer file but adds about
4.6 kB to the Aplet set. On HP48gII the writable independent launcher more
than doubles the application transfer. On HP49g+ and HP50g the three-file
set adds about 33.4 kB and requires the destination Port 1 offset at build time.

Integration `451eb1fc` measured a 77,824-byte aligned bitmap frame for the
Notebook on each HP39/40 model. On HP48gII the Port 0 launcher mapped 16
code pages and eight writable pages. Across save and return the verifier
checked the Stock stack bounds and free-cell count, and found both original
stack values intact on return. These measurements apply to this Notebook build.

The independent packages remain experimental. The supported launchers retain
their documented service coverage and installation paths. Promoting an
independent path would require qualifying additional applications against the
family's allocator, relocation roots, native services and exit behavior.

Before offering a future independent replacement for application use:

1. Preserve a maintained HPC1-connected prototype with source/artifact manifests,
   isolated reproducible builds and no-library-275 native execution evidence.
2. Qualify each family's entry, owned allocation and return path. Account for
   package storage, transfer staging, page tables, stage and application stacks,
   and native workspace together; reject inadequate space before mutation.
3. Integrate the real native context, relocation roots and mutation fences.
   Exercise object persistence, UI/effects, timers and supported storage through
   normal return, initialization failure, `exit` and `_Exit`; test restoration
   before any backing storage is released.
4. Preserve all six SDK targets, HPC1 ABI, HP39 Aplet packaging and documented
   compatibility with the existing paths. Publish installation/migration and
   fallback instructions before considering a default change or dependency
   retirement. A default change requires its own explicit decision and evidence.

## Startup resource admission

This section records how the launcher and the validation checks evolved.
Statements about pending CI refer to the experiment being described.
The [resource scope](roadmap.md#approved-resource-scope-2026-11-14)
and [workload measurements](../sdk/declarative-ui.md#memory-and-update-costs)
record the accepted application budgets and the remaining research.

The wrapper's native request word is `0x0fc00000`, not a byte count. The
Launcher V3 format in HPGCC 1.1's `ARMToolbox/LibFmt.txt` and HPGCC 2.0 SP2's
`sources/ARMToolbox/masd_source/ARMTBX_3_SOURCES.DIR` assigns bit 22 to the MMU
packer, bit 23 to optional ARM OS RAM, and bits 24–27 to native stack-growth
reservation in 16-byte blocks. Our word sets both flags and all 15 stack blocks
(240 bytes), the largest representable request. Runtime fences still bound
each mutation; this request does not promise unlimited or unconsumed capacity.
With the packer enabled, the low 20 bits describe space to leave for TEMPOB
growth, not the application's pool size; this word leaves that field zero.
Writing a 36 KiB application limit there would change native free-space policy,
not enforce a 36 KiB allocation.

The exact-head `0e68b3b1` object-mutation CI failures on HP49g+ and HP50g
expose a concrete USEROB capacity limit on the third invocation. Independent
reads of both captured MMU tables, boot bounds and Saturn RAM give DSKTOP
`0xe0012`, RSKTOP `0x88de4`, USEROB fence `0xe0000` and five reserved nibbles.
Only 13 nibbles remain for growth, despite a raw stack gap of 356,910 nibbles.
Replacing integer 987 (14 nibbles) with the unchanged 34-character test string
(78 nibbles) needs 64 nibbles and would lower DSKTOP to `0xdffd2`, below the
required `0xe0005`. Both captured TLS errno cells contain ENOSPC (28). The
native-page fence must remain intact; total free RAM is not contiguous USEROB
capacity. The failed wrapper requested only one 16-byte stack-growth block.

Reproduction artifacts are retained in `research/oct27-object-ci`: the two
full SRAM/on-chip captures and `capacity-audit.json` with SHA-256 input identities.
`research/oct27-object-ci-capacity.py` checks the bounds against both captures.
The original CI jobs are 121826320519 and 121826320547. The historical Launcher
V3 source's MMUARMJUMP subtracts the stack-growth request from DSKTOP before
assembling main-RAM pages. The 240-byte candidate now passes the complete
three-invocation Stock object-mutation lifecycle on both models, including
settled return and phases 0x4f530400/401/402. All five retained CI code artifacts
(application ELF/HPC, two launcher ELFs and stage1 ELF) match byte-for-byte;
only the wrapping request changes. The production wrapper reproduces both
tested packages exactly. `research/oct27-port0-reserve-identity.py` and
`/work/oct27-port0-reserve/{code-identity,verified-results}.json` retain the
artifact checks and six result records. All six models now pass: three invocations each on HP48gII/HP49g+/HP50g
and 15 each on HP39g+/HP39gs/HP40gs, totaling 54 lifecycle phases with settled
return. The independently checked structured records are retained in
`/work/oct27-port0-reserve/verified-results.json`, separately from the subsequent
catalog suite which reuses the harness build-output paths. The accepted-main integration preserves
all three family payloads/result addresses and six launchers byte-for-byte;
integration port/mutation/reference/physical-mapping sanitizer tests pass.
New CI remains required; these local passes do not complete M8.0.

The code-relocation CI failures (HP49g+ job 121826775448 and HP50g job
121826775572, same `0e68b3b1` head) are test allocation failures before HOME
detachment. Independent snapshots from both models agree on the following bounds. The retained PC
`0x0122c298`, malloc return LR `0x0122c45f`, stack operands and TLS errno 12
identify the one-byte-per-nibble HOME snapshot: 246,907 requested bytes exceed
the complete 229,376-byte RW region. HOME is `0xc3a60`, its body begins at
`0xc3b04`, and Port 0 begins at `0xfff7f`. The candidate packs both nibbles into
each snapshot byte, needing 123,454 bytes for this odd-sized body, and still
compares every native nibble after detach/reattach. ARM build, formatting and
static analysis pass. All ten native detach/reattach/cache cases across
HP49g+/HP50g now pass from fresh standard Stock installations. The 62,136-byte
payload, verifier inputs and every packaged case match the saved input hashes;
`research/oct28-packed-home-audit.py` replays all checks against the retained
RAM/Flash without running the emulator. The replay verifies catalog bindings,
HOME attachments, cache lookup/message behavior and original Flash preservation.
New delivery CI is still required. Failure RAM, matching-image identity and allocation audit
remain under `research/oct27-code-ci`; `oct27-code-ci-allocation.py` reproduces
the address/size/errno checks. This fixture fix changes neither production
mutation behavior nor its memory fences.

The historical implementations assemble a pool from available native memory
and optionally append an OS allocation. Their OS probing policy varies: the
1.1 HP48 source leaves 4 KiB after its probe, while the other 1.1 source leaves
16 KiB; the 2.0 final-launch path also probes before reserving its block.
Those source facts explain why a single static native-reservation number would
be misleading. They do not prove a specific six-model firmware allocation or
allocator overhead. Runtime admission validates the supplied pool; whole-system
acceptance still needs model-specific observation of the native allocation,
stored objects and transfer staging. The linked minimum in `memory.json` is a
requirement on that pool, not an observation of its actual size.

Source audit provenance: the inspected `hpgcc-2.0-SP2-Linux.tar.bz2` has SHA-256
`e4f9d632e65316101717f39c00523c2f43608a11156d4a4d4e8fae3195771029`;
the member is `hpgcc_20/sources/ARMToolbox/masd_source/ARMTBX_3_SOURCES.DIR`.
The 1.1 comparison uses `ARMToolbox/masd_source48/SYSMEM.ARM` and
`ARMToolbox/masd_source/SYSMEM.ARM` in the retained 39G-support release archive.

For runtime observations, set `HPCLANG_E2E_CAPTURE_STAGE_POOL=1` on a Stock
harness invocation. At each existing memory checkpoint the host reads the
boot page's native-state pointer, ARMSYS page count/table/block fields and the
original coarse table through the stage mapping. It requires the table address
to match the active stage descriptor and every observed page to have a valid,
distinct physical mapping. HP39's two native workspace pages are recorded
separately from the stage count. Inconsistent or repurposed native registers
reject the observation; it does not guess a count from trailing table contents.

Each checkpoint writes immutable `*-pool-ID.json` with version 1, checkpoint
ID, model, RW bytes, stage/native-workspace page counts, native OS block pointer,
table address and physical page addresses. The pointer is not an allocation
size. The normal memory report and its acknowledgement remain unchanged.
Stock run setup removes previous pool reports. No guest bytes, fields, symbols
or allocations are added by this observer.

A read-only ROM audit identifies the native allocator's block format in the
six retained emulator images. The allocation code rounds requests to four-byte
alignment, places a 16-byte header before the returned pointer, and maintains
a four-byte size footer after the block's usable extent. The header contains
usable extent, flags and two list links; the free path compares the stored
extent with the footer before unlinking. Consequently, a validated live block
occupies its recorded usable extent plus 20 bytes. The usable extent must not
be equated with the original request: allocator splitting/exact-fit behavior
can retain slack. Page alignment can exclude further bytes from the mapped pool.

| Retained ROM model | Allocation routine | Free routine |
| --- | --- | --- |
| HP39g+ | `0x10554` | `0x106ac` |
| HP39gs | `0x2ca34` | `0x2c12c` |
| HP40gs | `0x1485c` | `0x149b4` |
| HP48gII | `0x145e0` | `0x14738` |
| HP49g+ / HP50g | `0x1c88c` | `0x1c9e4` |

These are firmware-specific research addresses, not callable SDK interfaces.
The 344-byte allocation bodies match exactly except four PC-relative literal
displacements in HP39gs; the free-path header/footer validation prefix matches
on all six. `research/oct24-native-allocator-audit.py` retains the comparison,
with image/code SHA-256 identities in `/work/oct24-native-allocator-code.json`.
HP39gs places its free routine separately; adjacency is not assumed.
This static evidence does not validate the observer's pointer as a live block
or establish current allocation/installation peaks. Live header, flags, footer
and page-range checks are still required before accounting for an allocation.

The opt-in `HPCLANG_E2E_CAPTURE_NATIVE_ALLOCATION=1` observer, used together
with `HPCLANG_E2E_CAPTURE_STAGE_POOL=1`, now performs those checks within the
audited SRAM bounds. It rejects free-block flags, inconsistent size footers,
nonreciprocal links, duplicate pages and partial overlaps with mapped pages.
It writes a separate immutable `*-allocation-ID.json` containing pointer,
usable extent, flags/links, metadata bytes, mapped-page count and usable bytes
outside those pages. A zero native pointer produces zero allocation fields.
The existing pool report schema remains unchanged. This is one block's
accounting; other native allocations and installation/transfer peaks remain
outside its scope. Native acceptance of this additional observer is pending.

Use `tests/e2e/ui/verify.py stock FAMILY --pool --allocation` to require both
checkpoint reports, cross-check their block pointer and model against the pool,
recompute mapped-page intersections and require identical observations across
cleanup. Any page intersecting only allocator metadata is also rejected. The
reported pool/block union is pool bytes plus unmapped usable bytes plus block
metadata; it avoids counting shared pages twice. It remains a partial resource
ledger, not total native allocation or a sufficient installation budget.

`--native-release` additionally requires settled Stock return and checks the
saved post-return SRAM free list. It verifies the reviewed allocator code hash
before locating that firmware's free-list root, then checks all list links,
flags, aligned sizes, footer agreement and nonoverlapping ranges. A free block
must cover the complete previously observed allocation, including metadata;
coalescing is permitted. A residual old header is insufficient. Unreviewed
allocator code is rejected instead of applying an assumed layout.

The local Runtime workflow enables both observers for Stock UI jobs and requires
`--pool --allocation --native-release`. Successful release verification writes
`*-native-release.json` with model, pointer, released bytes, allocator/Flash/SRAM
hashes and free-list roots. The job retains the post-return SRAM with allocation,
pool, release and Stock-status reports for independent replay. Fresh Stock setup
removes an old release report before executing another application. This workflow
change has passed actionlint, shellcheck and exact-step replay on all six
models; remote acceptance remains pending.

Both native sequences complete successfully on all six models, with independent
UI, memory, pool, allocation and post-return free-list checks. Values are bytes:

| Observed resource | HP39g+ | HP39gs | HP40gs | HP48gII | HP49g+ | HP50g |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Distinct mapped pool | 147,456 | 143,360 | 143,360 | 151,552 | 385,024 | 385,024 |
| Native block usable extent | 6,144 | 6,144 | 6,144 | 6,144 | 86,016 | 86,016 |
| Block metadata | 20 | 20 | 20 | 20 | 20 | 20 |
| Block bytes shared with pool pages | 0 | 0 | 0 | 0 | 81,920 | 81,920 |
| Pool/block union | 153,620 | 149,524 | 149,524 | 157,716 | 389,140 | 389,140 |
| Block extent returned to free list | 6,164 | 6,164 | 6,164 | 6,164 | 86,036 | 86,036 |

Both memory checkpoints agree. Evidence is retained under
`/work/oct24-native-accounting{,-rest}-src/build`; exact CI verifier replays and
independently checked SRAM proof hashes are under
`/work/oct24-native-release-ci-replay{,-rest}`. The first HP48gII replay used an
incorrect HP49/50 family argument and correctly failed geometry validation;
using its actual HP48 family passes without changing the evidence or verifier.
Negative replay rejects an otherwise consistent free list missing the released
block, unsettled return and a changed allocator code fingerprint.
Other native allocations, stored objects and transfer/installation peaks remain
outside this ledger. These are emulator observations, not physical-device results.

The preceding raw HP39g+ capture passes UI pixels, memory/pool checks and Stock
return. Both checkpoints show pointer `0x080053ac`, extent 6,144 bytes and
allocated flags `0x2102`, with no mapped pool page inside that extent. Its
neighborhood capture alone does not validate the distant footer or list links;
the stricter observer above must pass before treating it as a measured block.

Run `tests/e2e/ui/verify.py stock FAMILY --pool` to require both pool reports,
correct target identity, 36 KiB RW, valid unique physical pages and identical
pool observations before PASS and after runtime cleanup. The ordinary UI
pixel/memory/return checks still apply. Initial HP50g execution with the
unmodified launcher records 94 distinct pages (376 KiB) and a 36 KiB RW arena.
HP39g+ also passes the complete UI and return flow: 34 stage pages plus two
native-workspace pages, with identical records before PASS and after cleanup.
HP39gs passes the same flow with 33 stage pages plus two native-workspace pages.
The linked layout and observed distinct pages give this pool ledger for the
maintained UI acceptance artifact (all values in KiB):

| Pool use | HP39g+ | HP39gs | HP40gs | HP48gII | HP49g+ | HP50g |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Stage extent, alignment and original-table prefix | 20 | 20 | 20 | 20 | 20 | 20 |
| Stage stack | 4 | 4 | 4 | 4 | 4 | 4 |
| Application MMU workspace | 4 | 4 | 4 | 4 | 4 | 4 |
| Application code | 56 | 56 | 56 | 56 | 56 | 56 |
| Application RW, including heap-backed LCD buffers | 36 | 36 | 36 | 36 | 36 | 36 |
| Native-call workspace | 8 | 8 | 8 | 0 | 0 | 0 |
| Supplied pages beyond this layout | 16 | 12 | 12 | 28 | 256 | 256 |
| Total distinct supplied pages | 144 | 140 | 140 | 148 | 376 | 376 |

The application RW row includes its boot page, static data, heap and reserved
8 KiB stack; these must not be added again. This is the acceptance fixture's
linked image and observed calculator state, not every UI application's budget.
It measures the supplied mapped pool, not native allocator metadata,
installation storage or transfer-time peak usage. All six Stock models pass
the complete UI/return flow and both pool checks locally. The local Runtime
workflow now opts Stock UI jobs into capture and
requires `--pool` verification, uploading the linked `launchers/memory.json`
alongside observed reports. Other suites and Direct runs retain their existing
behavior. This workflow change is submitted in `d409b014`; CI acceptance is
pending.

Stock startup has an earlier admission boundary than the application's RW
budget. Stage0 must fit the linked stage1 memory extent (including its prefix,
alignment gaps and BSS) plus a complete stage stack page in the supplied pool.
It rejects zero/undersized pools and counts beyond the coarse-table capacity
before changing the mapping, switching SP or copying bytes. The minimum is
derived from the stage1 link result. HP39's two native-workspace pages are
excluded before this check. Stage1 subsequently checks application code, its
MMU workspace, static data, boot page and application stack. This does not
reduce the legacy launcher's reservation or guarantee application heap demand.

The Direct harness exercises zero, one and 257 supplied pages before normal
application execution. Each rejection must return with the caller registers,
interrupt state and mappings intact and leave the entire temporary pool
unchanged. Normal payload PASS, pixels and Stock return are still required.

## Opt-in lifecycle SRAM observation

The local Stock frontend supports `HPCLANG_X50NG_RESOURCE_SNAPSHOT=/new/path/prefix`.
When set, named sequence captures, installation completion, application PASS and
settled return write `prefix-PHASE.sram` and `prefix-PHASE.json`. The sidecar records
model, emulated time, PC/CPSR, base address and exact SRAM length (256 KiB on
HP48gII, 512 KiB otherwise). No guest memory or register is written. Unset/empty
configuration performs no resource reads and preserves ordinary execution.

Use a fresh prefix per emulator invocation, especially for repeated application
launches. Outputs are exclusive: existing evidence is never overwritten, malformed
phase/model selections and read failures reject capture, and partial new outputs
are removed after write failure. The frontend treats capture failure as an E2E
failure. The snapshot helper has six passing host tests; the observation frontend
builds with the existing headless configuration. The initial HP50g run in
`/work/oct26-resource-snapshots` fails the watchdog assertion on a reused older
emulator; its 19 snapshots validate structurally but are not a successful run.
The clean pinned-source build passes HP50g Stock transfer, application execution
and settled return in `/work/oct26-resource-snapshots-clean`. All 20 captured
stages have valid metadata/lengths and complete validated allocator free lists.
Heap 0x100 free usable bytes are 105,116 before USB, 104,072 during USB, 105,116
before launch, 19,080 at application PASS and 105,116 after settled return.
The 86,036-byte application interval difference is consistent with the earlier
86,016-byte usable native block plus 20 bytes of metadata; ownership attribution
still requires the block/pool evidence. These sampled values are not peak bounds.
Remaining-model validation runs in `/work/oct26-resource-snapshot-matrix`. Named screenshot phases identify capture events, not necessarily
stable allocator states; an independent allocator/ownership analysis must validate
and interpret each snapshot before using it for admission or peak-memory claims.

The maintained verifier accepts a completed run directory containing
`MODEL-stock.json`, `MODEL-PHASE.{json,sram}` and `state/flash`:

```sh
python3 tests/e2e/harness/verify-resource-snapshots.py /path/to/run \
  --model hp50g --report /new/path/verified-lifecycle.json
```

Use `--rom` when the matching packed ROM is stored elsewhere. It rejects an
unreviewed allocator implementation, mismatched model/length/schema, malformed
lists, orphan sidecars, missing PASS/return captures, invalid lifecycle order or
an unsettled/failed execution. It requires an earlier snapshot before PASS; it
does not infer that every possible intermediate phase or transient peak was
captured. Reports fingerprint the ROM, status and each SRAM image and preserve
phase/time, total free bytes and the largest block in heap 0x100.
The reviewed allocator links allocated blocks at the global immediately after
its free-list descriptor. Report creation is
exclusive so a prior result cannot silently be overwritten.

The optional native allocator-return observer complements these snapshots.
Generate a model/ROM-qualified profile with `native-heap-profile.py`; set
`HPCLANG_X50NG_NATIVE_HEAP` to a new JSON output path and set the corresponding
`HPCLANG_X50NG_NATIVE_HEAP_MODEL`, `HPCLANG_X50NG_NATIVE_HEAP_PC` and
`HPCLANG_X50NG_NATIVE_HEAP_ROOTS` values from that profile. The PC is the
profile's `return_pc`, before the common return instruction executes. The Stock
frontend supplies phase boundaries even when SRAM snapshot capture is disabled.
The output contains bounded phase summaries rather than per-allocation files.

Stock UI CI enables `HPCLANG_E2E_CAPTURE_NATIVE_HEAP=1`. Each Stock runner
derives the observer's numeric settings from its selected firmware immediately
before the measured emulator starts. Full NOR fixtures use their existing
addresses; Kinpo update files are mapped at offset `0x4000`, retaining their
16-byte header. Unknown allocator fingerprints stop the run. For the two-process
SD transport, only the application run is observed. The resulting
`build/<model>-native-heap.json` is checked against the actual loaded flash and
settled Stock result, and uploaded with the UI evidence. The capture switch is
optional for local runs and defaults to disabled.

```sh
python3 tests/e2e/harness/verify-native-heap-trace.py /path/to/hp50g-heap.json \
  --model hp50g --rom /path/to/matching/flash \
  --stock-report /path/to/hp50g-stock.json --output /new/path/heap-verified.json
```

This verifier checks the ROM profile, execution/settled-return result, phase
intervals, rejected-event counts and minimum sampled free capacity. Allocation failures
are reported separately from invalid observations. Unsampled phases have no
measured minimum, rather than zero free capacity. Boot events before the first
phase, other allocation functions and native exception stacks remain outside
this measurement; it does not close whole-system transient-memory admission.

The HP50g 20-snapshot run passes. Thirteen observer/verifier host tests pass;
real-capture negatives reject missing return SRAM, wrong model, reordered phases,
truncated SRAM and unsettled execution. Evidence is in
`/work/oct26-resource-snapshots-clean/verified-lifecycle.json` and
`/work/oct26-resource-verifier-negatives.json`.

HP39g+ also passes Stock execution and all nine captured phases through the
maintained verifier. Heap 0x100 usable bytes are 13,212 before transfer,
12,168 during USB, 13,212 after fetch, 7,048 at application PASS and 13,212
after settled return. Each sample has two free blocks. The largest free block is 1,024 bytes smaller than the usable total. The
6,164-byte application interval difference does not by itself identify an
allocation owner. Evidence:
`/work/oct26-resource-snapshot-matrix/hp39gplus/verified-lifecycle.json`.
HP39gs passes eight captures with usable bytes 12,540 before transfer, 11,496
during transfer, 12,540 after fetch, 6,376 at PASS and 12,540 after return.
Its independent report is
`/work/oct26-resource-snapshot-matrix/hp39gs/verified-lifecycle.json`.
All six models now pass: HP40gs adds eight snapshots, HP48gII 14, and HP49g+
20. Independent replay verifies all 79 captured stages and their saved reports;
`/work/oct26-resource-snapshot-matrix/final-audit.json` fingerprints the evidence.
These successful sampled runs do not establish a transient peak bound.

## Cold-boot stack layout

`verify-native-stack-init.py --include-boot-layout` additionally decodes the
reviewed cold-boot mode/SP sequence, without requiring that a restored Stock
snapshot executed it. Boot tops differ from the later runtime tops:

| Bootloader family | Undefined / Abort / IRQ / FIQ / Supervisor stack tops |
| --- | --- |
| HP39g+, HP49g+ | `08006D7C / 08006E7C / 08006F7C / 08006FFC / 08006CFC` |
| HP39gs, HP40gs, HP48gII, HP50g | `08006450 / 080064A0 / 080065AC / 0800662C / 08006400` |

The checker validates mode changes, SP-load instructions and literal values
against each model's reviewed layout. Six original ROMs pass all thirty
initializers. These are static tops, not lower bounds or reserved capacities;
restored-state UI runs do not establish cold-boot stack usage. Existing dynamic
runtime reconciliation is unchanged. Report: `/work/nov14-boot-stack-layout.json`.

## UI resource measurements

The `ui_demo_lifecycle` sanitizer test executes the shipped declarative-UI
entry point with real UI/effect/rendering code and simulated display/keyboard
services. Across all six model IDs it injects each startup allocation failure,
display acquisition/presentation and keyboard errors, and a recoverable refresh
timeout. It checks ON exit with a pending scan, exactly-once effect cleanup,
paired display release, zero live allocations, allocation-free idle processing
and successful restart after failed initialization. This is host lifecycle
coverage, not native stack-capacity or whole-system peak-memory acceptance.

The UI E2E application limits its mapped writable arena to 36 KiB. Its test-only
startup wrapper fills the unused reserved stack with a pattern before C/C++
initialization, then samples the lowest changed word during main and after
libc finalizers and runtime resource cleanup. The entry frame is retained. This
measures touched stack words including instrumentation overhead, not a bound on
stack-pointer excursions through unwritten storage. Heap observations count
allocator-reserved bytes; deliberate exhaustion is excluded from the normal
workload high-water observation.

The optional `HPCLANG_E2E_CAPTURE_STACK_POINTER=1` family-runner flag also
records translated application SP writes, separately for each CPSR mode, in
`*-frame-stack-pointer.jsonl`. UI CI enables it for Direct and Stock and invokes
`tests/e2e/ui/verify.py --stack-pointer`. Bootstrap preserves the caller mode;
the gate combines User/System observations of their shared SP bank and requires
the expected stack top, an excursion covering the touched watermark and usage
below the 8 KiB reservation. Missing, malformed, duplicate-mode and out-of-budget
reports fail; a failed check removes its prior budget report. The output binds
the trace and memory report by SHA-256.

This observes reserved but untouched frames without writing guest memory.
An HP39g+ Direct control reserves 4096 untouched bytes: SP use reaches 4144 bytes
while the existing watermark stays at 2424. The deepest reported PC matches the
control's `mov sp, r2`. The control is a separate test build, not part of the
application. Coverage is limited to executed application instructions using the
translator's register-store path; native firmware, exception bank switches and
unexecuted paths still need separate accounting. These observations alone do
not establish whole-system peak admission.

For investigation, `HPCLANG_X50NG_STACK_REGIONS=/absolute/path/trace.jsonl`
enables translated SP-assignment observations at all code addresses, including
ROM and launcher code. Records retain CPU mode, the SP's 1 MiB address region,
write count, extrema and their instruction addresses. Distinct regions and
modes remain separate; their address distance is not stack consumption. A
region boundary crossing produces separate records and must not be discarded
when checking a known stack reservation. The original application-only trace
can run alongside it. Both outputs refuse to overwrite existing evidence.
This diagnostic uses host memory only and is disabled by default. It also records ARM `LDM ...^` writes to the saved user SP, attributed to
mode 16 and the actual load instruction address. This covers the ROM task-restore
path that bypasses the ordinary translated register-store helper. Such saved-bank
assignments are not active supervisor-stack use. Implicit bank switches and other
SP updates outside these two paths remain separate, and these observations do not
by themselves certify a stack bound or memory admission.

For SRAM region 128, new records also include `low_sram`: independent counts,
extrema and instruction addresses for SP values in `[0x08000000, 0x08001000)`,
or `null` if no assignment falls in that window. This separates the fixed low
ROM stack initializers from borrowed stacks elsewhere in the same SRAM region;
the full-region observations are retained. The 4 KiB window is an observation
partition, not a reserved stack arena. A stack leaving it remains visible in
the full-region record. Its address range must not be used as a capacity limit.

The initializer verifier checks the optional window's geometry, counts and
coverage of each expected stack top. Legacy traces without this field remain
readable and produce no low-window evidence. Enable `HPCLANG_X50NG_STACK_REGIONS`
explicitly when running the harness outside CI; application-only
`HPCLANG_E2E_CAPTURE_STACK_POINTER=1` does not request this trace.

For a Stock UI run, save that trace as `build/<model>-frame-stack-regions.jsonl`
and pass `--stage-stack --pool --artifact /path/to/ui-artifact` to the UI verifier.
The optional gate reconciles the linked image and observed native pool before
checking the launcher's one-page stack, including its eight saved-entry bytes.
Missing/duplicate/malformed observations, adjacent-region crossings and exhausted
stack observations reject and remove any stale stage-budget report. The report
records trace, pool, layout and payload hashes. This checks observed shared-bank
launcher assignments only; native/exception stack bounds and system allocation
peaks still require separate evidence.

`tests/e2e/harness/verify-native-stack-init.py` reconciles each supported ROM's
five runtime bank initializers with a saved stack-region trace:

```sh
python tests/e2e/harness/verify-native-stack-init.py --model hp50g \
  --flash build/hp50g-state/flash \
  --trace build/hp50g-frame-stack-regions.jsonl
```

It checks the mode selector, CPSR write, SP literal load and known stack top,
rejects missing/duplicate/malformed observations, and emits input hashes plus
all observed regions. Output is JSON on stdout; success proves initializer
reconciliation only. In particular, top minus observed minimum is not a reserved
capacity, and adjacent bank tops do not establish ownership of the intervening
memory. Six saved Stock UI runs pass locally, as do 132 real-input rejection
variants and four unit tests. Comprehensive native reservation bounds and whole-system worst-case
transient-memory research are deferred by the 2026-11-14 user decision;
supported-flow budgets, isolation and failure handling remain required.

Before the launcher removes the mappings, the test requests a memory checkpoint.
The shared Direct/Stock harness accepts a word-aligned descriptor within the
reported application RW arena: `{id, count, words[count]}` with 1–64 words.
The request is `0x4d100000 | offset`, where `offset` is relative to the boot page;
the acknowledgement is `0x4d200000 | offset`. Invalid geometry, inaccessible
memory or output failure rejects the checkpoint. Each ID produces one immutable
`*-frame-memory-ID.json` artifact with `version`, `id` and `words` fields.

UI report ID 1 contains eight words: schema version 1, entry stack use, main
watermark, post-cleanup watermark, reserved stack bytes, normal heap high-water
bytes, heap capacity and mapped RW bytes. The verifier requires the final sample,
monotonic stack observations below the 8 KiB reservation, valid heap bounds and
the unchanged 36 KiB RW limit. These test measurements do not reduce or measure
the Stock launcher's physical reservation and do not change the public ABI.

## Stock UI lifecycle CI evidence

Stock UI jobs enable the lifecycle observer in a new per-model directory under
`build/resource-snapshots/`. The validation step preserves final packed Flash
and Stock status and runs even after a failed execution; an incomplete or failed
run cannot produce a successful report. Raw captures and proof reports are
uploaded with the existing UI evidence. Other suites remain unchanged.

The original six-model local run captured 79 snapshots. The tests also
check missing returns, preservation of failure reports and inactive suites.
[Runtime CI](https://github.com/maxmixalex/hpclang/actions/runs/43130132986)
accepted the supported UI workloads. These measurements cover application
launch, interaction and return. Whole-system peak memory and Stock exception
stack capacity remain separate research topics.
