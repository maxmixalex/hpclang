---
search:
  exclude: true
---

# Native port implementation history

The M7.3 review identified which records lived in RAM and Flash. The M8
experiments below then established how to enumerate, change and recover
them. Phrases such as “remains open” refer to the build described in that
paragraph.

For an application, use the [native storage guide](../sdk/ports.md). For
the current acceptance boundary, see the [native port checks](../development/validation.md#m8-native-port-acceptance).
The [recovery protocol](../development/recovery.md) and [relocation design](../development/relocation.md)
describe the resulting implementation.

## Reviewed port limitations

On 2026-10-04 the maintainer accepted these individual M7.3j limitations:

| Namespace | Native model | Limitations recorded at review |
| --- | --- | --- |
| Port 0 | Main RAM, containing library/backup objects | Enumeration, owned reads and backup create/replace/remove have local Stock coverage, including three-launch persistence. Complete library mutation and relocation remain in M8.0. |
| Port 1 | Extended/banked RAM, containing library/backup objects | HP49g+/HP50g owned reads and backup/library creation pass local Stock, including relaunch and native RPL recall. Repeating a byte-identical backup save succeeds without writes. Changing or deleting a backup still requires bank/reference handling. |
| Port 2 | Flash, containing library/backup objects | Owned backup/library reads and enumeration pass HP49g+/HP50g Stock across three launches. Backup creation uses validated erased tails with synchronous error cleanup; removal preserves the payload and clears its status only. Replacement appends before deleting the old status; reclamation and power-loss behavior remain open. |

HPGCC3 `libs_workspace/headers/sat3.h` documents these object types and memory
areas explicitly. None has HOME-style subdirectories. Acceptance of these
limits does not claim implemented port APIs or remove the follow-up goals in
the roadmap.

## M8 native-port implementation

Native port implementation is scheduled under M8.0. Initial local Stock 2.15
fixtures on HP49g+ and HP50g store an exact integer through each of `:0:PORTZERO`,
`:1:PORTONE` and `:2:PORTTWO`; the resulting named DOBAK envelopes are captured
from RAM/Flash after the existing object-mutation application passes and returns.
The private decoder checks paired name lengths, contained-object extent,
checksum-object structure and the native nibble CRC. Host tests retain those
three independently Stock-generated encodings, truncation and corruption cases.
This establishes backup-format evidence, not completed public port services.
HP48gII's Port 0 produces the same backup encoding. All three local probe runs
retain the existing object-mutation PASS and settled native-return gates.

The bounded RAM-port iterator validates library/backup records and their CRCs,
copies names and library IDs into invocation-local metadata, and stops at the
native zero prologue. It has been checked against all three captured Port 0
chains, including HP48gII's library immediately followed by the new backup.
That adjacency exposed an older library-span bug: the length field already
includes the CRC, so adding four extra nibbles crosses into the next object.
The corrected parser agrees with the 2404-byte L275_48 transfer file (eight-byte
header plus 4792 object nibbles) and the native next-object address. All 74 host
tests and the three affected parser tests under ASan/UBSan pass locally.
Flash allocation records use the separate slot traversal described below;
their write transactions remain open. The RAM iterator must not be applied
to raw Flash records.

### Library lookup and port iteration

On Stock HP48gII, HP49g+ and HP50g, `hpclang_library_query(id)` looks up a
12-bit library number in the system catalog and the HOME attachment list.
Check for a negative return before testing `HPCLANG_LIBRARY_REGISTERED` and
`HPCLANG_LIBRARY_HOME_ATTACHED`. Zero means the ID is absent from both lists.
A library stored in a port can still return zero. When two RAM ports hold the
same library number, use `hpclang_port_library_is_registered(port, id)` to
identify the copy selected by Stock. A return of 1 confirms its record address
and bank selector match the catalog. Check for -1 before using the result.

Applications can enumerate both lists with `hpclang_library_list(NULL, 0)` to
obtain the count, then call it again with an array of `struct hpclang_library_info`.
Each row contains one library number and its combined status flags. The numbers
are sorted in ascending order. If the list grows between calls, the second call
reports `ENOSPC` and leaves the array intact. Use the port iterator to discover
stored library records, including those awaiting registration.

The initial `<hpclang/port.h>` API provides `hpclang_port_iterator_open/read/close`
and `hpclang_port_backup_get`. Iterators own their metadata; returned values are
independent `hpclang_object` snapshots released with `hpclang_object_release`.
Backup names are exact calculator bytes, while library metadata includes its
numeric identifier. `hpclang_port_library_get` copies a complete library by
number without installing, attaching or executing it. The current backend
reads classic Stock Port 0 and HP49g+/HP50g Stock Port 1/2.
Other valid port indices and unavailable runtime contexts return `ENOSYS`,
which describes this implementation rather than hardware absence. Invalid
indices return `EINVAL`, missing names `ENOENT`, damaged encodings `EILSEQ`,
and mapping failures `EIO`. Local Stock execution on HP48gII, HP49g+ and HP50g
verifies public enumeration and the exact integer backup read before the
existing object-mutation application passes and returns. Library retrieval
also passes a native HP48gII probe against the installed ARMToolbox library,
followed by the existing application and return gates. Host ownership/error
tests pass with ASan/UBSan, and Clang static analysis passes for the public backend.
The object-mutation suite now prepares `PORTZERO` through its versioned
`stock-setup.json`, enumerates it and checks its exact integer value. It also
reads installed libraries (including ARMToolbox on HP48gII). The same harness
and application pass locally on all three classic models. These initial reads
and create-only writes are integrated into main at `f36d1d80`. The further
mutation and persistence work below remains a local M8.0 extension.

### Creating backups and libraries

`hpclang_port_backup_create` prepares a complete owned backup encoding before
changing native storage. Port 0 creation opens space at the HOME/port boundary
using the existing validated USEROB relocation machinery, writes the record,
then publishes the new port start. Existing port objects and libraries remain
at their original addresses. Exact duplicate names return `EEXIST`; native
space exhaustion returns `ENOSPC`. It never replaces an existing backup.

`hpclang_port_library_create(0, snapshot)` uses the same Port 0 space reservation
to store a complete owned library encoding. It validates the library format and
CRC before moving memory, rejects a duplicate library number in that port with
`EEXIST`, and leaves existing library records at their original addresses. The
input snapshot remains owned by the caller. A non-library value returns `EINVAL`;
Unsupported launch contexts return `ENOSYS`. Capability discovery
reports `HPCLANG_PORT_CREATE_LIBRARY` separately from backup creation.
This stores a record only: it does not register, attach or execute it. Library
replacement/removal, active-library lifecycle and relocation remain open.
The separate `port-library` fixture passes two Stock launches on HP48gII,
HP49g+ and HP50g, including original-system RCL into HOME between launches,
byte-for-byte owned readback, duplicate-ID refusal and settled return.

On HP49g+/HP50g, `hpclang_port_library_create(1, snapshot)` appends to ERAM using
the same validated chain and launcher-owned limit as backup creation. Existing
records stay at their addresses; the body and next terminator are prepared
before the new prologue is published. Space for the native six-nibble terminator
is included in the limit check. A missing ownership boundary returns `ENOSYS`;
insufficient owned space returns `ENOSPC`. The shared `port-library` fixture
passes both launches on HP49g+ and HP50g with independent native RCL witnesses
for both ports. Library registration, attachment and execution remain separate.

Port 2 creation on HP49g+/HP50g validates all six native banks and duplicate
names under one exclusive Flash mapping, then appends into erased tail space.
It preserves existing addresses and does not erase or reclaim deleted slots.
Returned write errors finish and verify a native deleted slot before releasing
the mapping and expected RAM record. Persistent hardware failure retains RAM
execution, as does a chip that never leaves BUSY; normal return and both exit
paths cannot bypass this synchronous operation. This does not guarantee
power-loss recovery.
New Flash backup envelopes round their complete allocation size to four bytes,
matching independent native STO captures across four backup-name lengths.
Existing halfword-sized SDK envelopes remain accepted for failed-write cleanup.
An internal library encoder also matches the native 43-nibble library record
captured on HP49g+ and HP50g; its unused padding remains erased. This encoder
supplies the record for public Port 2 library creation; registration remains open.
`hpclang_port_library_create(2, snapshot)` validates the full library and CRC,
checks library-ID uniqueness across all six user banks, and appends under the
same exclusive mapping and failed-write cleanup as backups. Existing libraries
and backups remain at their original addresses. The operation neither registers
nor attaches the library. Full media returns `ENOSPC` without reclamation.
`hpclang_port_library_remove(2, id)` clears the native status byte of one library.
A registered or HOME-attached ID returns `EBUSY`. A successful removal keeps
the payload and adjacent records in place. The independent `port-library` client
checks native recalls, duplicate IDs and whether deletion persists across relaunch. Host coverage includes IDs with different titles, CRC/type rejection,
all-bank preflight, full media and cleanup at each programming failure point.

### Registration and relocation

On HP49g+ and HP50g, `hpclang_port_library_register` and
`hpclang_port_library_unregister` expose the Port 0 and Port 1 catalog
transaction to C callers. Registration and first attachment use the
[Stock relocation checks](../development/sdk-design.md) before moving system data.
Stock owns configuration and can rebuild the catalog after a restart.

The following observations explain the relocation requirements.
Paired HP49g+
and HP50g Stock probes first create library 123 in Port 0 through the SDK, then
use native `:0:123 RCL 2 STO` between launches. The first launch finds no matching
system-catalog binding; the second finds one unbanked binding, a catalog count
increase of one and a TEMP-bottom increase of 16 nibbles. The probe stores its
first-launch measurements in HOME and checks the deltas in the second launch.
Consequently, registering a stored library cannot be implemented as merely
writing an ID into the current table: catalog growth must preserve the following
memory and its live references. This observation does not establish registration
or attachment support in the SDK, or safe replacement of an executing library.
The internal catalog insertion planner validates every existing record and
strict ID ordering before identifying the insertion slot and old table end.
It rejects unreadable tails even after finding an existing ID, and preserves
its output on rejection. Actual C execution against saved HP49g+/HP50g catalogs
matches the native position for ID 123 and detects its registered form. The read-only planner runs before
reservation, relocation and publication of a new catalog entry.
Paired saved states from the same native operation identify the intervening
region on HP49g+/HP50g: 17 ACPTR objects followed by graph storage. The graph
bases and pixel pointers include four five-nibble cells below the existing
SYSUPD scan (`8068D`, `80695`, `806D0`, `806D5`). All four advance by 16 nibbles
when the catalog grows. The Stock mutation backend now supplies those
model-validated display roots explicitly; the scanner reports their provenance
and includes them in relocation preflight/commit. Host tests cover one-time
updates, unchanged out-of-range values, unreadable cells and overlapping root
definitions. Actual C traversal matches all four changes in both paired states.
HP48gII display roots and complete catalog-growth relocation remain unverified.
The same paired operation updates 17 HOME attachment fields pointing to those
ACPTR objects. The relocation scanner now includes both pointer fields of each
bounded HOME attachment record, preserving its library ID. It processes them
through the old HOME root before SYSUPD updates that root, so moving HOME carries
the corrected fields. Actual C traversal matches all 17 native updates on both
HP49g+ and HP50g. Host coverage includes unreadable-field rejection without
writes, TEMP relocation, and growth/contraction where HOME and its referenced
object move together. Other embedded references and complete registration still
require their own validation.
The combined display/HOME-root changes also pass the two-launch HP50g Stock
library fixture: all three ports create and retain the library, original RPL
recalls each one, duplicate creation is refused, and return settles normally.
On both paired states, actual C root enumeration identifies 24 references into
the metadata interval following the catalog insertion point: 17 HOME attachment
fields, four display fields and three SYSUPD fields. Each matches the native
16-nibble relocation. A saved-state insertion simulation also matches the new
catalog entry, every subsequent catalog record, all 17 ACPTR objects and the
unchanged graph objects byte for byte; menu pixels change during native recall.
This establishes the metadata-prefix behavior for these probes. It does not yet
validate moving the TEMP allocations and return stack or updating references
embedded in their contents, and does not enable SDK registration.
The internal per-edge relocation planner now computes five-nibble patches for
absolute runstream references, unbanked ACPTRs and HOME attachment fields. Library
relative fields account for movement of both the field and its target, including
backward offsets. It rejects partial-field moves, address overflow, opaque
contents and unresolved banked ACPTRs. Child traversal and indexed ROM/Flash
resolution remain separate obligations; a no-patch result is not a graph-safety
claim. Actual C parsing and planning reproduce all 17 native HOME patches on
both paired models. TEMP comparison across these full application launches also
shows intervening allocations, so those snapshots do not establish a uniform
TEMP shift or complete registration safety.
An independent saved-state relocation probe now passes on HP49g+/HP50g: it
inserts the binding for library 123, moves the catalog suffix, metadata, TEMP
allocations and return stack by 16 nibbles, updates 44 enumerated root fields,
and adjusts AVMEM by the change in whole free stack cells. Native RCL then
produces the library witness, and a fresh application invocation verifies the
binding, catalog count and TEMP bottom before returning normally. The witness
program's native registration call is removed in both the probe and its
control; without the injected relocation, the control fails the missing-binding
check (`0x46410060`). This is evidence for the sampled suspended Stock states,
not for relocation while an ARM application owns pages or for arbitrary opaque
TEMP contents. The public path separately verifies the active launcher,
bank switches and stored objects before planning repairs.

The internal `hpclang_rpl_port0_register_library_repaired` now connects the
registration plan to catalog publication. It re-reads the actual Port 0 root,
validates the complete source and catalog chains, matches the expected library
geometry, and derives the stationary Port 0 binding instead of accepting an
arbitrary caller address. The existing catalog transaction retains count-last
publication and its non-replayable `INCOMPLETE` outcome. It neither attaches the
library to HOME nor executes configuration code. Exclusive ownership and complete
data/execution repairs remain caller obligations; the fixture collector is not
production authorization. Local ASan/UBSan mutation tests and a fresh ARM fixture
build pass. HP49g+/HP50g Stock registration and removal pass, including independent
replay of all four saved executions with unchanged inputs.

Live registration probing also exposed a separate return-address source:
HP49g+/HP50g Stock's Saturn instruction return stack contains eight ARM-stored
20-bit slots at `SAT_CPU+0x978`, with a circular index at `+0x998`. These
are distinct from the RPL return stack in mapped main RAM. ROM push/pop code
masks pushed addresses, wraps the index modulo eight and clears popped slots.
The initial live HP50g probe passed its application checks
but crashed on return; updating these slots made the same registration,
native-RCL witness and second invocation pass. The same two-invocation HP49g+
probe passed when those slots were provisionally published as launcher roots.
That unconditional publication was subsequently removed: `RSTK=C` also saves
ordinary numbers, as described in the original
[safe-GC programming notes](https://www.hpcalc.org/hp48/docs/programming/garbage2.txt).
The suspended live probe contains three candidates in byte-identical TEMP
copies of library 275 commands: offsets 106 and 111 in command 0 (`PrRUN`,
213 nibbles), and offset 165 in command 4 (1164 nibbles). The last lies inside
an inline CODE object. A probe accepting only these three positions passes
HP49g+/HP50g registration, a native-RCL witness and a second invocation; accepting
only the first position rejects the call before catalog modification. These
checks establish provenance and the observed caller's requirements, not the
types of arbitrary machine stack contents. Offsets in this experiment are not
a production classification rule. Current launches use the return roots identified by the
launcher. The public registration tests leave the suspended PC and return
stack intact and check the resulting Stock calls after control returns.
The internal catalog-growth primitive now reserves one 16-nibble entry using
the launcher's native-page fence, a five-nibble guard and hidden stack-cell
reservation. It preflights the complete moved byte extent and known roots,
preserves AVMEM reservations, and handles an empty RPL return stack. Host
failure tests require unchanged RAM and ARM roots for unreadable contents,
unreadable roots, malformed positions/counts and insufficient space. Banked
bindings retain their addresses. The caller still owns object-body relocation
proof and must fill the gap and publish the catalog count under the same stable
mapping before returning to Stock. Replacing the probe's manual movement with
this primitive passes HP50g registration, native recall and a second invocation.

## Port 2 records and interrupted writes

The separate `port-flash-backup` client passes three independent launches on
HP49g+/HP50g Stock. Native RPL recalls the created value before each relaunch,
and the application consumes the witness then verifies duplicate refusal.
Normal return, `exit()` and `_Exit()` preserve the backup. Independent image
comparison confirms only the intended 30-byte allocation changed.
The current short-name regression uses `BB`: all three HP50g Stock launches
pass, and its 28-byte saved record matches native `987 :2:BB STO` byte for byte.
Port 2 removal uses a native tombstone: only the status byte changes from `53`
to `00`. Whole-port preflight rejects malformed banks and ambiguous duplicate
names before writing; missing names return `ENOENT`. Partial status writes are
completed while mapping and interrupt ownership remain held. Payload, extents
and existing pointers are unchanged, so deletion does not reclaim capacity.
Independent HP49g+/HP50g native `PURGE` probes confirm this behavior with a value
on the stack, an explicit Flash ACPTR, and a program deleting itself while
executing. This immediate deletion evidence does not establish reference safety
for compaction, space reclamation or library relocation.
The independent `port-flash-remove` client passes three Stock launches on both
models, consuming native absence/presence witnesses around deletion and
same-name recreation. Owned snapshots survive removal. Final Flash images
contain the two expected deleted records and no unrelated changes.
Port 2 replacement reuses whole-port preflight, reserves disjoint erased space
for a durable intent and new backup, and publishes the intent before touching
the new value. It verifies the complete new backup, finishes old-status deletion
and retires the intent under the same mapping lease. Native readers cannot
observe the temporary duplicate-name interval during an owned SDK call.
Returned programming/readback failures use the same durable recovery rules as
restart recovery: unpublished bodies roll back, while verified publication can
finish committing even if the programming acknowledgement was lost. The result
reports the recovered outcome, and the mapping remains owned until it is known.
Existing payload addresses and references do not move. Missing names and full
media fail without deleting the old record. Each replacement consumes an extra
44-byte intent allocation; neither it nor old payloads are reclaimed. Explicit
restart recovery is implemented, but automatic calculator-startup integration
remains open.
The internal `hpclang_rpl_flash_recover_tails` primitive preflights identities
and discard plans for all six user banks before recovering uncommitted bodies
behind erased `FF` status markers, plus complete backups with partially written
statuses, including interruptions of recovery itself. Those backups require valid CRC, allocation
extent, metadata and erased padding; only their status is cleared to `00`.
They never become live objects. An unreadable or unknown later bank prevents
all writes. During commit, a backend error may leave earlier tails recovered;
retry requires continued exclusive mapping ownership. Recovery changes only
discard headers and preserves preceding live records and partial payloads.
`hpclang_stock_flash_recover_tails` applies this operation under one Stock Flash
mapping lease, restoring mappings and interrupt state afterward. The standalone
Flash fixture exercises explicit whole-port recovery before further append/read
operations, plus a repeated recovery that must leave the image unchanged.
Host restart tests also abort the actual append callback at every programming
position with zero, partial and complete halfword programming, bypassing all
returned-error cleanup. A fresh recovery invocation receives only the stored
Flash bytes: FF tails are discarded, fully committed records remain unchanged,
and validated partial-status backups are tombstoned. The existing named
backup and unrelated bytes survive each case. These are host fault-model tests,
not evidence of calculator boot behavior after physical power loss.
Separate saved-state Stock probes change only an otherwise complete backup's
status: native RCL reports Undefined Name for `73` on HP49g+/HP50g and `03`
on HP50g. Full Flash comparisons show no native repair beyond the injected byte.
These samples alone do not establish all intermediate states or permission to
repair an unknown allocation; normal enumeration still rejects those states.
The subsequent native backup matrix covers all 255 status values other than
the `FF` end marker, including every state reachable during recovery itself.
Each status has an independently named, CRC-valid backup, followed by a live
control backup. On HP49g+ and HP50g, native RCL sees only the `53` record and
still recalls the later control; stored HOME results and complete Flash-image
comparison verify visibility and absence of native repair. This establishes
backup visibility, not record-integrity checks or library/cold-boot recovery.
A second 255-state matrix sets zero metadata and invalid bodies on every hidden
record while preserving the valid `53` record and later control. Both models
again recall only the live entries and leave every Flash byte unchanged. This
checks native traversal of the discard marker independently of SDK recovery.
Explicit recovery uses tombstones for these validated interrupted backups.
Before clearing a hidden superset of `53`, it first clears and verifies bit zero;
neither programming step can accidentally expose a live `53` status. Fault tests
exhaust all clearing masks at both byte alignments and cut whole-port recovery
without caller cleanup. For an incomplete FF-marked body, recovery verifies zero
metadata together with its discard extent before clearing status bit zero.
After another cut, any even hidden status with zero metadata is recognized only
when its bounded, halfword-aligned allocation covers the revalidated tail discard
plan, with no non-erased data beyond the allocation. Failed-append cleanup may
retain its original reservation, larger than the partially written body; it
verifies the same zero metadata before clearing an FF status. Tests fail each
append programming step and then cut each cleanup step before restarting solely
from Flash. Tests also cut explicit recovery twice in succession during extent,
metadata and status programming, then resume using only Flash bytes and verify
preservation and idempotence. This discard marker is separate from metadata-one
backups, which still require valid CRC and padding. Unknown encodings, partial
libraries and damaged later banks are rejected without preflight writes.
Port 2 backup creation and replacement encode the caller's snapshot directly into one
heap buffer for the padded Flash record. Allow room for both the snapshot and that
buffer. A bank can hold a record of up to 130,808 bytes including its envelopes and
name. A larger record returns `ENOSPC` before programming Flash.

### Recovery on access and replacement intents

Normal Port 2 backup create/replace/remove and library creation now run recovery
under their existing mapping lease before the requested mutation. Preflight
errors return without writes; after programming starts, recovery keeps ownership
and retries until the chain is verified. A repaired tail stays repaired even if
the requested operation subsequently reports an existing/missing name or full
media. Opening Port 2 enumeration, backup reads or library reads also runs the
same recovery before accessing native records. An already-open iterator owns
its snapshot and needs no repair; capability queries remain non-mutating.
Unknown later-bank corruption prevents all repair writes and returns an error
instead of exposing an earlier matching value. This is recovery on SDK access,
not calculator startup repair: library status recovery and interrupted sector
erasure still require separate protocols. Replacement intents use the protocol
below.
Replacement has a distinct restart boundary: a cut after the new record commits
but before the old status clears leaves two valid same-name backups. A host test
reproduces this with different value types, drops the in-memory transaction,
and verifies that preparation preserves both records and replacement refuses
the ambiguity without writes. Recovery must not infer intent from name/order.
A candidate hidden transaction envelope with metadata `2` and status `7E`
(or its publication intermediates `7F`/`FE`) is skipped by native RCL on both
HP49g+ and HP50g, even with an invalid body; a later live control remains readable
and every Flash byte is unchanged. This establishes native visibility only:
the complete replacement writer and recovery executor remain unfinished.
The internal intent codec now defines a 44-byte allocation with metadata `2`,
committed status `7E` and versioned magic `HPCREPL1`. It stores its own physical
slot plus the old/new allocation addresses, byte lengths and CRC32 values, all
little-endian. A separate CRC32 protects the envelope and body except the mutable
status byte. Record-identity CRC32 excludes only the record status; ordinary
object shape/CRC validation remains mandatory before acting on either reference.
Encoding and decoding reject overlapping allocations, bank-header addresses,
cross-bank extents, missing end-marker space and relocation of the intent itself.
Decoding distinguishes unpublished, ready, retiring and retired states but does
not authorize mutation. Host tests cover every status byte, each single-bit
corruption, truncated input, a separately computed checksum vector and a valid-CRC
overlap. Native probes using the actual C encoder pass on both models with a
later live control and unchanged Flash. Backup replacement now emits this format
and uses the target-state verification and recovery below. Calculator-startup
integration remains required before claiming full power-loss coverage.
The internal replacement planner validates all six banks before returning the
old allocation, checksums and two erased reservations. It tries both same-bank
and cross-bank placement, so a small journal-only tail can be paired with an
earlier tail that fits only the new object. Insufficient combined capacity,
duplicate names, damaged later banks and failures while rereading the old value
leave the output and Flash unchanged. The plan uses no heap allocation and
requires stable caller ownership until publication; it is not itself a write.
An internal publisher now plans the transaction, programs and verifies the whole
intent body, then publishes hidden status `7E`, without touching the old backup
or new reservation. Its output identifies the attempted transaction before the
first write; a programming/readback failure returns DIRTY and requires recovery.
Whole-port recovery can retire such an intent when the old live backup still
matches its type, allocation length, native CRC and recorded CRC32, and the new
reservation remains entirely erased. Publication cuts behind FF use ordinary
dirty-tail recovery; complete unpublished/ready/retiring intents use the validated
abort. Corrupt intent data and stale old contents are rejected before any recovery
writes; non-erased reservations require one of the validated recovery paths below.
Host tests cut each publication write,
inject returned errors/readback failures and verify recovery without transaction
RAM state.
For a fully committed new backup, recovery verifies both allocation boundaries,
lengths, native object CRCs, recorded CRC32 values and exact names. It accepts the
old status as live, partially deleted or deleted, finishes its tombstone, then
retires the intent; both payloads remain unchanged. A retiring intent requires
the old deletion to have already completed. Unpublished intents with a committed
new value, mismatched names/content, interior addresses and multiple active
intents are rejected before any writes. Host tests cover all old-deletion states,
same/cross-bank layouts and hard cuts while deleting the old status or retiring
the journal.
For an incomplete new body still hidden by FF, recovery requires the original
backup to remain live, a published intent, a NOR-compatible reserved extent and
an erased remainder of the bank. It verifies the exact reserved extent with
zero metadata before clearing the new status, then retires the intent. This
preserves both payloads and resumes from the discard marker after another cut.
Whole-port preflight still precedes all writes; the active intent is resolved
before generic cleanup, independent of bank order. Host tests interrupt every
new-body programming position and every rollback write with partial halfword
masks. Invalid phases, changed old values, incompatible headers and data beyond
the reservation fail without writes.
A partially published new status on the FF-to-53 path requires a ready intent,
an unchanged live old backup and a completely verified new backup. Recovery
finishes and verifies the new status before deleting the old value and retiring
the journal. FF still takes the rollback path even when its body is complete.
Tests enumerate all 256 new statuses, interrupt actual append publication in
both bank orders and cut the recovery publication itself. Invalid phases,
premature old deletion and corrupt new bodies fail without writes.
The public replacement path now emits this journal and uses its recovery for
both normal completion and returned errors. It no longer uses append's legacy
discard-on-error policy. Host tests interrupt every actual replacement write,
recover without transaction RAM, and retain the refusal to resolve legacy
duplicate backups lacking an intent. Returned zero/full programming failures
and readback failures are tested at each write; repeated outcome queries do not
write again. The internal reclaim planner builds a sector image from the native deleted suffix and
encodes it for the journal slot named by the installed recovery library. It checks
the catalog, the journal and authority slots, and the projected native allocation
chain before returning the image. Both slots must be outside the target bank.
A host NOR regression stages and activates that binding, replays one sector,
retires the journal and closes the authority. It appends a CRC-valid backup at
the previously occupied address and compares the entire six-bank image.
When preparing a recovery installation for an append, the allocator scans
all six banks, then places the recovery library, journal, authority record and
creation claim outside the target bank. Appending any of these records after
the deleted suffix would consume the space the caller needs. The registered
root is checked against the same placement before the journal can be published.
If the other banks lack room, preparation returns `NOSPACE` before writing Flash.

### Registered recovery and sector reclamation

On HP49g+ and HP50g original ROMs, the registered recovery fixture stages a
one-sector journal, checks its RAM reservation and activates the authority using
the native Flash driver. On the next boot the installed guard restores the free
tail and retires the transaction. A second boot performs no Flash writes.
The fixture then stores library 123 in the reclaimed slot and restarts Stock.
It checks that this boot leaves the complete 2 MiB Flash image intact and
performs no Flash writes, then uses Stock `RCL` to read the library into HOME.
Public Port 2 writes still return `ENOSPC` when the erased tails are full.
Automatic reclamation needs a trusted installation with exclusive ownership and
recovery that runs before other Stock code can use the affected sector.

For a suffix spanning several sectors, `hpclang_rpl_flash_stage_reclaim_sectors`
checks the whole range and donor space, then writes each journal using one
4,124-byte record buffer. It reports the planned donor addresses before the
first write. A later failure returns `DIRTY` with those addresses available
to the owner. When ownership was acquired for specific donor addresses, use
`hpclang_rpl_flash_stage_reserved_sectors` with the list returned by
`hpclang_rpl_flash_plan_reclaim_slots`. It compares the entire list with the
current placement before writing any journal.

For a pending backup or library append, use
`hpclang_rpl_flash_stage_append_reclaim` with the packed record, the owned
append slot and sector count, and those reserved donor addresses. It checks
the backup name or library ID across all six banks. A duplicate returns
`EXISTS`. If a direct write now fits or placement has changed, it returns
`OCCUPIED`. Both checks precede the first journal write. The target bank
stays intact throughout staging. While the owner
still holds those slots and knows replay has never started,
`hpclang_rpl_flash_finish_staging_sectors` rebuilds the expected records from
that bank and checks every reservation before completing the unfinished
journals in place. A conflicting record stops the operation before any write.
Repeating a completed staging operation performs no writes.
Under continuing exclusive ownership, `hpclang_rpl_flash_replay_reclaim_sectors`
checks every READY journal against the ordered donor slots and consecutive
targets, then restores the suffix from last sector to first with one record
buffer. A caller that retains exclusive ownership and the ordered slots can use
`hpclang_rpl_flash_resume_reclaim_sectors` to finish the transaction. It reads
the durable phase, replays outstanding sectors and verifies all targets before
closing the journals. After a cut during retirement, it verifies the targets
and finishes closing the journals without erasing again. Repeating the call
before releasing ownership performs no writes once all journals are closed.
Automatic recovery at boot still requires a trusted installation to recover
ownership of the batch and supply its coordinates.
The separate `port-flash-replace` client passes three HP49g+/HP50g Stock launches.
Native RPL independently recalls the grown and shrunken integer values before
relaunch; owned snapshots retain the prior value. Normal return, `exit()` and
`_Exit()` pass. Saved images retain all three payloads and change no unrelated
Flash bytes. Host fault injection covers every programming position and full
media without sacrificing the old backup.
As with HOME mutation, the captured
RAM mapping must remain stable during commit; preflight does not promise
rollback for an artificial backend that fails writes midway through commit.
The three classic Stock models locally pass creation/readback of integer 987,
duplicate rejection, the subsequent HOME mutation suite and settled return.
Saved native RAM retains both the newly created backup and pre-existing port
objects. Independent local relaunch probes on all three classic models use
Stock Kermit commands to recall both backups through native RPL and store the
results in a native directory; the recorded values are 987 and 123. Resumed
USB enumeration requires restoring the saved interrupt-enable masks into the
protocol backend. A reusable native-RPL recall gate remains required; the
three-launch public-API gate below is a separate persistence witness.

## Editing RAM backups

`hpclang_port_backup_replace` and `hpclang_port_backup_remove` now support
existing exact names in Port 0. Missing names return `ENOENT`; replacement does
not implicitly create a missing record. Replacement can grow or shrink a backup.
References to its previous complete record, including interior value pointers,
are preserved in TEMP before mutation. The classic library-address table joins
the existing stack, environment and system reference scan; banked references
are distinguished from numerically equal main-RAM addresses. Operations requiring
relocation of a preceding library still return `ENOTSUP` while library code
alignment and active execution safety are being completed.

All three classic models locally pass grow/shrink/read/remove plus HOME mutation
and settled return. They also pass three independent Stock launches: create an
integer backup, read and replace it with a string after relaunch, then read and
remove the string after another relaunch. No reinstallation, reset or fixture
injection occurs between launches. Internal library-record creation preserves
existing record addresses and rejects duplicate library IDs; it does not yet
provide public library installation or attachment.

On HP49g+ and HP50g, Port 1 can replace and remove self-contained backups
and inactive data libraries across launches. Check the operation flags in
`hpclang_port_query`. Identical replacement preserves the address and
performs no writes. An absent name gives `ENOENT`. The runtime returns
`EBUSY` for a known reference into the affected range, including the
following records when the size changes. The checks cover suspended
launcher roots, the user stack, TEMP, HOME, the Stock library catalog, D0,
D1, all eight hardware return addresses and records in the three ports.
The record scans also inspect configuration and exported programs.
The Flash check follows backed-up subdirectories and retained PURGE
payloads across all six banks without programming Flash. An unresolved
reference prevents the edit. The separate new-record flag still allows
edits to a launch's own allocations under the
[documented conditions](../sdk/getting-started.md).

### Port 1 references and library movement

On HP49g+/HP50g Stock 2.15, the Port 1 edit fixture calls the runtime's shared
catalog and HOME attachment check before moving records. It reads the ERAM bank
selector and HOME pointer from the suspended system, and validates both tables
against the affected ERAM range. An unknown selector or unreadable table stops
the edit.

The fixture also checks address fields inside
sequences, tags, backups, directories and ordinary or linked arrays. For arrays
it decodes compact elements using their declared prologue. A pointer into the
edited range blocks the write. Standalone ROMPTR and FLASHPTR commands and
native CODE on the stack also prevent editing: their target or instructions
cannot be resolved by this range check. The same rule applies inside containers. A parse failure or exceeded traversal budget
also prevents the edit.

Port 1 enumeration and owned reads use the HP49/50 physical ERAM window after
checking its live identity mapping. They do not switch Saturn banks or claim
the free tail as writable storage. Host tests cover packed-nibble bounds,
invalid mappings, backup/library snapshots and damaged records. HP49g+ and
HP50g Stock tests create `PORTONE` through native RPL before launching, then
enumerate it and verify integer 456 on all three lifecycle invocations while
Port 0 and HOME mutations run.

`hpclang_port_backup_create(1, ...)` now appends a validated record before the
launcher-provided ERAM ownership fence. Existing records and library addresses
do not move. The body, CRC and next terminator are prepared before publishing
the prologue. Insufficient unowned space returns `ENOSPC`; no native space is
borrowed from the application heap. Older launchers without the fence return
`ENOSYS`. HP49g+ and HP50g Stock create integer 789 and read it across subsequent
launches. Independent native-RPL probes then recall both that record and the
original 456 through Stock Kermit. The cross-launch edit test places a
backup and an inactive library before the 789 record. It resizes and
restores the Stock backup, changes both inserted records and removes them
after another launch. Each launch checks the 789 record.

Native HP50g `RCL` probes distinguish stored records from recalled values:
both an integer and the nested list `{ 123 456 { 789 321 } }` become complete
main-RAM objects on the data stack. Native `PURGE` removes the list's Port 1
record while leaving the recalled list intact. A binary-transferred program
containing two integer literals also recalls as a byte-for-byte main-RAM copy.
This establishes copy semantics for those values, not for attached libraries, executing programs or
extended bank pointers; those cases still need independent relocation checks.

A native Port 1 program that purges its own backup still completes its two
remaining integer literals. A separate program halted through the calculator
UI retains a return-stack address inside a main-RAM copy of the program.
These probes cover ordinary program execution; library and other banked
references still require their own checks before public replacement/removal.
Internal ERAM edit primitives validate the backup chain before resizing or removing
a record within the launcher ownership fence. A moving library may contain an
inline, one-dimensional string message array and a configuration program made up
of character and string literals. The classifier checks the relative table
offsets, complete array and program extents, and final SEMI before the CRC.
The same layouts are accepted as replacement libraries of the same ID. The old target
may have a different body. The caller must establish that the library is unregistered
and unattached and guard the entire affected range for live references. These
internal operations still require a public mutation backend. Host/sanitizer tests cover growth,
shrinkage, same-size replacement, removal, CRC damage, I/O failure and bounds.

For the owned Port 1 fixture on Stock 2.15, a match in Saturn D0, D1 or any
of the eight hardware return-stack slots refuses the edit. The check compares
20-bit addresses with the half-open range of affected records while interrupts
are masked. An ordinary numeric value in a return slot can also cause a refusal.
The caller still checks catalog, HOME, RPL stack and launcher roots separately.

On HP49g+ and HP50g Stock 2.15, a native Port 1 test stored integer 456
as `:1:BEFORE`, then installed library 123 (title X) immediately after it.
The backup occupied 50 nibbles. Across warmstart the library header stayed
at Saturn address `0x40042`. Stock's `:1:BEFORE PURGE` moved the intact
library to ERAM offset zero and updated its catalog header to `0x40010`.
Its switch stayed `0x23c21`, the entry read from the ROM ERAM switch table.
With ERAM coordinates relative to `0x40000`, the C catalog relocation planner
matched every field of the 62 resulting catalog records on both models.
Flash was unchanged. The library had no HOME attachment and Stock rejected
`123 ATTACH` for this fixture. A second run used ARMToolbox library 275. Stock attached it to HOME during
warmstart. Purging the same preceding backup left both HOME fields pointing
to their original main-RAM ACPTRs. The payloads of those two pointers moved
from `0x40321` and `0x400ab` to `0x402ef` and `0x40079`. The library header
moved from `0x40094` to `0x40062`. Both models preserved the switch words,
library bytes and Flash. The C ACPTR resolver and relocation planner reproduced
both payload updates from the saved states. The Port 1 host regression checks
this two-pointer case. The public API refuses to displace a registered library.

The guarded edit fixture checks the live library catalog before each backup edit.
It reads the ERAM switch from the Stock 2.15 ROM table and compares each binding
using that switch with the affected ERAM nibble range. Read failure anywhere in
the catalog prevents approval, even after an earlier match. On saved HP49g+ and
HP50g states, the check located library 123 at offset `0x42` before native purge
and `0x10` afterward, and library 275 at `0x94` and `0x62` respectively. Adjacent
ranges excluded those bindings. The fixture retains its separate proof that Stock
has never seen the newly appended records. For earlier records the public
API also checks the ROM profile, execution roots and bank switches.

The edit guard also walks both cache fields of every HOME attachment. For each
nonzero field it reads the 15-nibble ACPTR from fixed ROM or main RAM. It checks
the target offset across all bank switches because ERAM can overlay the Flash
window. A coincident Flash offset can therefore veto an edit. An unreadable
later field or an unsupported wrapper vetoes the edit even after an earlier hit.
On saved HP49g+ and HP50g Stock 2.15 states, this check picked out both library
275 targets before and after native PURGE, excluded the adjacent offsets and
rejected an injected read failure at the end of the attachment list.

A combined replay on HP49g+ and HP50g Stock 2.15 moved library 275 and its
terminator down 50 nibbles in an offline ERAM copy, then applied the C catalog
and HOME cache edits to the same SRAM image. All 62 catalog records and both
cache words matched the original-ROM purge. After resuming each image, Stock
executed `:1:275 RCL 'MOVEDLIB' STO`. The HOME copy matched all 13,671 nibbles
of the original library.

The guarded Port 1 edit also reads the raw RPL data-stack pointer cells from
DSKTOP up to the bottom marker. A cell pointing into the affected part of the
bank window blocks the edit. This includes launcher-private levels. In the
Stock fixture, the test pushes a Boolean, then substitutes a Port 1 pointer
for that slot in the guard's reader only. The replacement must return busy
and preserve the record bytes. Restoring the reader allows the ordinary
replacement, growth, contraction and deletion cases to run. The fixture also
checks the full set of direct roots configured by the Stock mutation backend
against the affected bank-window interval, using the same scanner as the
main-RAM removal checks. An RPL return cursor inside the interval blocks an
edit even when it points past the object header. Host tests check that the
exclusive upper endpoint is outside the interval and that a malformed later
catalog still reports an error after a cursor match. Both Stock 2.15 ROMs
passed the ordinary edits and both relaunches locally. Indirect object
references and execution state outside the configured roots remain open.

Execution has a separate gate. Before relocation, invoking the attached
library's `PrRUN` launched an SDK program that created the HOME string
`MOVEDRUN` with value `Port1 PrRUN` and returned to Stock on both models.
After relocation the same call displayed `PrRUN Error: Reinstall ARMToolbox`
and the marker was absent. Native `:1:BEFORE PURGE` produced the same screen
pixel for pixel on both models. A warmstart of the replayed state reproduced
the error on both. Two smaller moves distinguish the placements on both models.
Shortening the preceding CRC-valid backup name from `BEFORE` to `BE` moved
the library from ERAM offset 50 to 42 nibbles. Stock recalled all 13,671
library nibbles, then PrRUN executed the SDK program, created its HOME marker
and returned. Shortening the name to `BEFOR` moved the same library to offset
48. Recall passed but the reinstall screen matched the native purge pixel
for pixel. The unmodified offset-50 controls passed on both models. These
observations qualify the tested word-preserving move for this library.
The executable's internal placement requirement and general live-reference
coverage remain open. Public size-changing edits that move libraries stay gated.

The local HP48gII fixture accepts Port 0 storage but reports native error `#A`
(Port Not Available) for `1 PVARS` and `2 PVARS`. Capability discovery must
preserve this difference from HP49g+/HP50g rather than fabricating three ports
on every model. HP39 Aplet/catalog namespaces remain separate.

## Flash slot and reference decoding

Port 2 has a separate internal Flash-slot iterator. On the examined HP50g
Stock image, user banks have a `0xf0` bank type and slots begin at bank-relative
nibble `0x20a`. A slot contains a status byte, a five-nibble extent relative to
that extent field, and one metadata nibble before the ordinary backup/library
object. The metadata nibble must not be included in the extent. Live slots use
`0x53`; an erased `0xff` status ends traversal. Native `PURGE` changes only the
status byte to `0x00`, preserving the extent and stale payload. Deleted slots
are skipped without interpreting that payload.

The iterator validates live objects and CRCs within their slot boundaries;
unknown states, malformed extents and read failures leave the caller's cursor
and result unchanged. Host/sanitizer checks and captured native HP50g Flash
verify four existing libraries plus a newly stored integer 987, then the same
four libraries after native deletion. The public read backend checks the
physical Flash identity mapping and each user bank's type/number, then scans
all six banks. Metadata and objects are copied before returning; no borrowed
Flash pointers escape. Host tests cover later-bank objects, deleted entries,
missing mappings, corrupt bank headers and snapshot survival after mapping
loss. HP49g+ and HP50g local Stock acceptance passes all three lifecycle
invocations, reading native integer 987, enumerating its backup and library 275,
copying that library and rejecting a natively purged backup. Typed port discovery, erase/write and
power-loss behavior remain separate M8.0 requirements.

`hpclang_port_query()` exposes native medium, implemented operations and
launch-available operations without touching port contents. This separates
absent model ports from unavailable launch contexts and from unfinished write
services. It does not replace data/mapping checks in the actual service calls.

Internal reference traversal can resolve a bounded native ACPTR through
caller-validated ROM switch tables into a bank kind/index and relative nibble
offset. Source and ROM readers remain separate; unknown switches, malformed
tables and out-of-window targets leave output unchanged. Resolution does not
require the target allocation to be live: native HP49g+/HP50g pointers remain
directed at preserved payloads after `PURGE`. The C resolver also matches a
saved HP50g ERAM pointer. This is one component of reclamation safety; indexed
FlashPtr objects and executable references still require their own traversal.

FlashPtr decoding keeps its three-nibble selector and four-nibble table index
separate, consistent with [Rick Grevelle's original description](https://www.finseth.com/hpdata/hp49g.php).
Logical selectors are resolved by matching their live RAM configuration cells
against the physical-bank configuration table. Zero/unrecognized configurations
remain unresolved, and duplicate matches are rejected without changing output.
Selectors must never be used directly as physical-bank indices. The C mapper
matches the saved HP49g+/HP50g configuration tables; addresses are caller-supplied
and the tables must remain stable throughout lookup.
The internal ROM-table lookup takes the resolved physical bank, a caller-mapped reader and header location;
it validates the native `0F` identity and bounded entry count before reading a
target. It rejects user `F0` allocation chains and preserves output on failure
or absence. Fixed-ROM targets remain distinct from selected-bank addresses.
The C lookup matches 3,941 entries in each examined HP49g+/HP50g image. This does
not generalize those header locations or mappings to unexamined ROM versions:
selector 15 uses a different window and table format. Native probes on the two
examined models copy its 35-entry table under the original configuration code,
restore the prior configuration and return without changing Flash. Per-page
content comparisons identify the pages needed by the observed references;
ambiguous pages remain unavailable rather than being assigned guessed addresses.
The internal count-prefixed-table resolver accepts caller-validated mappings
and bounds without requiring an ordinary `0F` header. The ordinary lookup still
requires that header. C lookup matches all 35 captured entries and the missing
end index. These results do not generalize the mapping to other firmware or
establish executable-reference and relocation safety.
See the API reference for the operation masks and descriptor version contract.
