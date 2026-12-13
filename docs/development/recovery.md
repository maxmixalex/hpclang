# Port 2 recovery design

The recovery library for HP 49g+ and 50g is an opt-in part of application
packaging. Start with the [native storage guide](../sdk/ports.md) for the
public operations and the [acceptance criteria](validation.md#m8-native-port-acceptance)
for current coverage. The implementation notes below describe the installed
library first, followed by the experiments that led to it.

## Application recovery library on HP49g+ and HP50g

The installed SDK's `hpclang_target_flash_recovery` builds a position-independent
Stock configuration library and embeds its 48-byte identity in the calling
application. The normal launcher and Port 1 resident launcher have different RAM
permissions. Both use the same Flash service. Builds without the helper retain
the ordinary append path.

Enrollment starts from the active native catalog binding and the complete
library at that physical allocation. The identity includes a SHA-256 digest
of the normalized image. Enrollment checks all six banks and claims a blank
tail immediately after the library. If two aligned sectors cannot fit, it
uses the first slot in the penultimate bank, or the preceding bank if the
library itself occupies the penultimate bank. An occupied slot is a conflict.
For mixed use, install ARMToolbox 275 first while the first user bank has
room. In emulation, PrRUN failed before application entry on both ROMs when
SETUP placed ARMToolbox in the last bank. A deleted record in the first bank
also reproduced this failure without a recovery library on HP50g. The
Port 1 resident launcher has no such installation dependency. The location is
fixed by the library address, so an unrelated magic string cannot redirect
replay. A partially programmed enrollment can consume the slot without
granting permission to erase.

An ordinary write first validates its input and tries the available tails.
On insufficient space it can reclaim a deleted suffix outside the library
and reservation banks. The check uses the ROM profile, CPU maps, registered
libraries and bank-qualified native pointers in retained RAM and Flash.
The scan conservatively includes opaque bytes. A reference or an unknown
selector can stop the operation. Live records keep their physical addresses.
The service checks its current binding again on each launch. Before starting
reclamation it also compares Stock's count of free five-nibble cells with the
return/data stack gap. It requires room for the full library copy plus 4096
bytes for startup. This check applies to the current launch. Changes to the
available space before the next boot are outside this measurement.

The application owns a 4 KiB RAM buffer and retains the Flash mapping while
it stages the retained prefix of the first sector. It verifies this copy
in the reserved image sector before publishing a log entry in the other
sector. Each entry binds the library identity, log address, physical suffix,
sector count and image checksum. Recovery validates the resulting complete
Flash view, restores higher sectors first and writes the bank identity last.
Retirement precedes the ordinary write retry. With 64 consumed entries and
no pending replay, an independent marker in the image sector permits the
log erase to resume after an interruption. A new verified image must replace
the marker before the next publication.

Stock runs CONFIG from its own RAM copy with a private stack and scratch
space. The service also finishes recognized append and replacement intents
after a cut following retirement. Stock may already have skipped a library
when the identity of its bank was torn. Returning directly after a repair
left its bytes intact but its catalog binding missing. After successful writes
the entry restores the Stock stack, mapping and interrupt state and requests
one more initialization through Stock's reset service. The clean invocation
returns normally. The user's HOME and STARTUP remain in place. Applications
may still need to retry a request.

The two supported Stock ROMs dispatch library configuration in ascending
number order. An earlier CONFIG could observe a torn bank or run twice across
the second initialization. Before starting reclamation, inspect stored live
libraries in all three ports, including records absent from the current RAM
catalog. Reject a conflicting recovery number or unrecognized earlier CONFIG.
The known factory prefix and ARMToolbox are recognized by full digests.
Plain data libraries, deleted programs and later CONFIGs do not block this
check. Direct placement does not erase a bank and skips this check.

Explicit retirement requires the same enrollment, an idle operation log,
a read-only native tail preflight and a verified installation. Only then can
the application clear the enrollment byte from `7f` to `3f`. Both values
validate against the original header CRC. Startup accepts only `7f` for
recovery. A cut during this single bit change can leave the previous state
or a permanently inactive allocation. Retirement never erases a sector,
removes the library or authorizes reusing the slot.

The service assumes a trusted calculator environment, intact installed
code and exclusive access while it runs. Stock maintenance that moves or
overwrites the library or reservation is outside the verified installation
lifetime.

## Independent recovery envelope

The experiments in this section trace the recovery design from a standalone
test program to a registered startup library. Open items in the early
experiments describe those builds. For the supported installation and
reclamation sequence, see the [application recovery library](#application-recovery-library-on-hp49g-and-hp50g)
and [Port 2 guide](../sdk/getting-started.md#experimental-automatic-space-recovery).

`tools/package-recovery.py` is an internal HP49g+/HP50g Stock recovery packager. It
wraps a trusted position-independent ARM-entry binary in a self-copying RPL CODE
object without invoking Library 275. This is separate from the installed SDK's
HPC1 application launcher. Its current entry relies on the hp4950 main-RAM map;
other models are rejected until their entry boundaries are validated.

```sh
python3 tools/package-recovery.py --model hp50g --elf \
  --binary-output recovery.bin recovery.elf recovery.hp
```

ELF mode uses `llvm-nm`, `llvm-readelf` and `llvm-objcopy` from PATH (or explicit
`--nm`, `--readelf`, `--objcopy` paths). It checks the retained relocation kinds,
entry symbol and BSS/image bounds, derives the runtime extent from the ELF, and
extracts the initialized image into temporary storage before writing outputs.
`--binary-output` is optional. E2E uses this same tool; there is no separate
fixture-only packager. Its accepted ELF layout is the owned recovery layout,
not an arbitrary ARM program.

For a separately verified raw image, `--runtime-size SIZE` replaces `--elf`.
`SIZE` is the eight-byte-aligned total runtime image size, including initialized
bytes, BSS, workspace and the owned stack. The packager reserves those bytes
inside the CODE object, copies initialized bytes to an eight-byte-aligned
destination and returns to RPL without adding a stack result. The ARM payload
must initialize BSS, establish its stack, preserve hardware/native state and
return through LR. Raw mode requires separate rejection of unsafe relocations; a raw
binary cannot supply that proof. The complete program, including its original
initialized payload, reserved runtime copy and RPL framing, must fit within the
256 KiB Stock main-RAM window; oversized programs are rejected before encoding.
This physical ceiling does not deduct OS/other-object use. This envelope neither
allocates MMU pages nor proves sufficient installation memory. Installation-space budgeting and a
distributable recovery tool remain pending.

Recovery-time memory is a separate installation requirement. A local retained-RAM
fault experiment on both HP49g+ and HP50g stores a verified 26,000-element DOREAL
array after leaving USB transfer, leaving a 37,823-byte RPL stack/heap gap. The
existing bound configuration witness has a 46,698-byte transfer package (including
its eight-byte header). Following reset with an erased target sector, the observed
startup does not repair Flash or retire the armed journal/authority. A Stock-ROM
program counter alone does not establish successful startup. Less constrained
states recover, so successful fresh-state installation is insufficient admission
evidence. Before destructive work, the installed protocol must ensure recovery
execution storage remains available across restart, including retained user RAM;
passing the packager's physical ceiling does not provide that guarantee.

### Flash copy and binding

The optional `--flash-copy` configuration mode reduces this witness from 46,698 to
29,682 bytes by aligning the initialized image downward within each fresh RAM
copy, rather than retaining a second original image. All sixteen nibble
placements preserve the instruction prefix and image bounds. Both models pass
the existing configuration recovery checks (retained RAM, RAM loss, callback-body
damage and subsequent no-op warmstarts). Both also recover under the same
37,823-byte-gap condition above, preserving every element of the real array;
independent checks validate the catalog, complete Flash transition, code, stack,
TLS and guards. Its lifetime
contract requires a fresh copy from immutable Flash on every invocation: a
modified RAM copy cannot be reused as the initialized source. Production
integration must enforce that distinction and still guarantee recovery memory;
reducing the footprint does not establish arbitrary low-memory recovery.

`--flash-copy` requires `--library-id`; the resulting library must be installed
in Flash, not Port 0/RAM. The caller remains responsible for proving that
placement and the fresh-copy contract. `--program-output PATH` optionally emits
the configuration program for independent verification; it is not a reusable
RAM application when compact mode is selected. All input/output paths must be
distinct. Without `--flash-copy`, the original image remains available for
repeated RAM execution. The maintained configuration fixture builds both the
library and its companion program and checks low-memory recovery plus a later
unchanged restart, preserving the full real array. The existing Runtime artifact
glob includes the companion; no separate workflow or resource exception is needed.

The internal packager also accepts `--reservation-name NAME`,
`--reservation-bytes SIZE` and `--reservation-prefix TEXT`, supplied together
with `--library-id`. It generates a small configuration and six hidden commands;
the large recovery program is copied to RAM only after checking/releasing the
reservation. No calculator-side compiler or exported command names are needed.
The name is a non-space ASCII identifier, the prefix is opaque UTF-8 bytes, and
the exact string capacity must cover the recovery program while remaining below
the Stock main-RAM ceiling. The library keeps ordinary and compact program
lifetimes unchanged.

The guard checks the HOME object's string type, exact capacity and prefix using
real literals and `SAME`. A mismatch preserves the object and skips recovery;
an absent object permits normal recovery. The generated library passes local
HP49g+/HP50g low-memory recovery with a controlled 32 KiB string and a 20,898-byte
initial RPL gap, preserving all 24,000 user real-array elements and passing a
later unchanged restart. Comparable HP50g pressure without releasable storage
leaves the transaction armed and Flash unrepaired.
Instrumented native rejection checks on both models preserve wrong-type,
wrong-capacity and wrong-prefix objects with unchanged Flash; an independently
cleared/recreated completion marker proves the guard ran. The maintained
bound-configuration flow runs these scenarios in the existing Stock recovery
jobs and saves both generated packages. Synthetic busy reads exercise SDK
recovery, with a required nonzero operation count and exact read budget; Stock
uses its normal installation driver to construct the fixture first.

This is an internal packaging mechanism, not a trusted installer. Production
admission must bind the expected name/header, capacity and lifetime to the actual
installation root and current transaction before destructive writes. A fixed
name or matching header alone is insufficient. Release and recovery share one
configuration invocation; ordering against earlier system callbacks remains a
separate unresolved requirement. Capacity validation alone is not a guarantee
of all startup allocation requirements.
Creation must reject an existing reservation name even when its bytes exactly
match the planned reservation. The publication fixture uses create-only object
storage and checks this boundary before publishing either transaction record;
matching content never grants permission to adopt an existing user object.
The fixture also tracks attempted native RAM writes. An error after the first
attempt retains execution in an owned failure loop with interrupts disabled,
before any Flash publication; it cannot safely return an ordinary false
predicate after a possible directory/arena mutation. A separate fault build
injects a lost acknowledgement after the first actual RAM write. Its verifier
requires exact execution code and its owning CODE object, intact stack guards,
the owned failure PC, and zero Flash operations. This is failure containment,
not rollback or recovery after a restart.
The internal `hpclang_rpl_recovery_reservation_create` step now owns this
create-and-check boundary: it accepts a validated string snapshot, observes
native write attempts, resolves HOME again after creation moves it, and checks
every stored nibble before returning the new object's address and capacity.
Preflight errors leave the output unchanged; a failure after any write attempt,
including a failed or mismatched readback, returns `MUTATION_INCOMPLETE`.
The caller must retain execution and IRQ ownership in that case. The returned
address is useful only within the current exclusive invocation. It must not be
saved as a persistent identity across native allocation, garbage collection or
restart; durable installation/transaction binding remains required.

`hpclang_rpl_recovery_reservation_check_created` revalidates that original
receipt against HOME, the required hidden directory, exact address/capacity and
the complete untouched snapshot without changing RAM or consuming the receipt.
The installation publication witness now stages/retries an unarmed authority,
validates the installed staged transaction and rechecks the fresh receipt before
activating it. A separate negative witness changes the receipt capacity after
staging: it must retain execution with interrupts disabled and the authority
unarmed, preserving the reservation, unrelated HOME data, catalog, CODE and stack
guards. The receipt remains an exclusive-invocation capability; this sequence
does not reconstruct creation provenance after reset or authorize later reuse.

An internal draft `HPCOWN1` creation claim reserves 240 bytes as a native deleted
allocation (status and metadata zero), so Stock skips its payload. A separate
phase byte records intent (`7F`), verified creation (`7E`) and closure (`00`);
other subsets of `7E` are closing, and `FF` is incomplete. The immutable CRC
covers its physical slot, complete `HPCMEM2` binding, exact printable name and
canonical padding. The codec checks record/target/library/journal/authority
separation, name limits and exact expected binding. It stores no RAM address.
Offline native fixtures cover incomplete, intent, created, closing and closed
payloads; they are invisible to Stock and preserve Flash/catalog across restart.

### Ownership of the reservation

The optional sealed admission root now binds the claim allocation and checks
the runtime record as described below. A production publisher remains open:
the exclusive producer must verify name absence before publishing intent and revalidate the
fresh creation receipt before publishing created. Cuts during either publication
need explicit retry/cancellation handling. A matching decoded record alone must
never authorize adoption, activation or RAM release, and its storage must not be
erased/reused while a bound root or transaction can survive. These remain open
integration requirements, including interrupted native RAM creation.

The internal `hpclang_rpl_flash_publish_creation_intent` primitive now writes a
validated claim into a caller-owned erased allocation. It verifies the immutable
body, publishes the native deleted envelope, and commits phase `7F` last.
`hpclang_rpl_flash_finish_creation_intent` retries that same owned attempt: phase
`FF` permits compatible partial writes; phase `7F` requires exact complete bytes
and performs no writes. Other phases and an occupied following end marker reject.
Neither entry establishes allocation ownership or reservation-name absence;
the installer must prove both and retain exclusion. A partial write retains
ownership and prohibits returning to Stock or starting RAM creation. Native
producer integration, cancellation and restart ownership remain required;
the receipt-gated CREATED transition is described below.
`hpclang_rpl_recovery_reservation_complete_creation` connects the original
creation receipt and untouched snapshot check to the durable CREATED transition.
It takes the name and binding from the trusted original INTENT, checks the full
RAM object and its header, then calls `hpclang_rpl_flash_complete_creation`.
The Flash primitive compares every immutable byte and permits only INTENT or
CREATED; it clears the single phase bit and verifies readback. A repeated CREATED
acknowledgement makes no writes. No RAM bytes or receipt fields change. All views
must remain exclusively owned in the same invocation; neither entry supplies
name-absence-before-intent ordering, restart provenance or startup safety.
The maintained `installation-creation` native witness exercises name-absence
checking, an exact fresh fixture tail, a driver-level partial INTENT write and
retry, native RAM creation, then receipt-gated CREATED and an idempotent repeat.
Its verifier independently constructs the complete expected Flash and checks
reservation contents, unrelated HOME data, native catalog, owning CODE, guards
and Flash busy accounting. The fixture's claim address is explicit and checked;
it is not yet a production claim-bound root installation or a power-loss test.
`hpclang_rpl_recovery_installation_staged` validates an exact unarmed authority
and READY journal without a sector scratch buffer. It checks native allocation
boundaries and root/catalog identity in both current and proposed Flash views;
staging never justifies damage to current Flash. The companion
`hpclang_rpl_recovery_installation_creation_staged` additionally requires the
exact CREATED claim, complete binding/journal CRC and its deleted allocation
boundary in both views. Both are read-only; original ownership, fresh receipt
validation and startup ordering remain separate activation prerequisites.
The native fixture stages its pair after creation, then invokes a separate small
admission program to reject a wrong transaction binding and accept the exact one.
Neither program activates the authority or erases target data.
The claim-bound real-template storage witness additionally publishes its READY
journal and staged authority after the root, following the four-extent plan in
one exclusive invocation. Every driver callback is bounded to the current owned
allocation; a publication failure retains the invocation. The claim allocation
remains erased and target data is unchanged. Its independent verifier reconstructs
all records at the planned coordinates and checks complete Flash before and after
Stock restart. This is unarmed installation staging, not resource creation,
activation, recovery ownership reconstruction or startup-order acceptance.
The subsequent creation-intent extension resolves HOME and checks name absence
before the first root write. After root and pair publication, it encodes HPCOWN1
at the fourth planned extent using the resealed identity and exact transaction
CRC. It stops at INTENT without creating RAM or arming the authority. The name
check and Flash publication share one exclusive invocation; returning or resetting
does not turn the claim into permission to adopt a later same-name object. The
maintained negative case supplies an existing string and requires rejection before
Flash programming, preserving that string and the input template.
The real-root resource extension continues within that same exclusive invocation:
it creates the 32 KiB string from an immutable bound snapshot, retains the fresh
receipt, and calls receipt-gated creation completion before returning. A repeated
completion must make no extra Flash writes. The authority remains staged (7F).
Native verification compares all resource bytes and the CREATED claim, and checks
that root, Flash and resource survive Stock restart. Persistence does not by itself
approve adopting a recreated resource or satisfy safe early startup/activation.
The witness reuses its owned, word-aligned preparation buffer for the immutable
resource snapshot after the root has been stored. The Flash library and original
HOME template remain separate and verified; no extra 32 KiB CODE
allocation is needed.
The installer must not execute inside movable USEROB while creating that HOME
resource. Its entry supplies the complete live image bounds, including stack and
buffers; before Flash publication the witness validates their physical mapping
and containment in one TEMP allocation, then uses those bounds as mutation
fences. The one-shot test retains the executable on the RPL stack while purging
only its HOME binding before evaluation. Original input templates are preserved.
This contract permits the tested USEROB creation without TEMP allocation or GC;
it is not permission to relocate the running image. Negative coverage executes
directly from USEROB and requires rejection with unchanged Flash. Stack guards
and the subsequent Stock-return check remain mandatory after successful creation.
`hpclang_rpl_recovery_installation_prepare_creation_in_place` explicitly accepts
an exclusively owned mutable template as both source and destination. It performs
the same namespace, four-extent, layout, identity, resealing and repeated placement
checks as copying preparation. Partial overlap and separate destinations are
rejected; the copying APIs continue to reject all aliases. A failed operation may
have changed the owned draft, which must then be discarded, while output geometry
and Flash remain unchanged. The real store witness aliases its source/prepared
buffers for this API, preserving the original HOME template separately. After the
root is stored, the same buffer becomes the immutable resource snapshot; validation
checks complete stored library bytes and snapshot contents at their respective
lifetimes rather than requiring both copies to remain resident simultaneously.
After validating the registered root, catalog and CREATED claim, the installer
passes that claim's binding and name to `hpclang_rpl_recovery_reservation_activate`.
It checks the original receipt and complete HOME snapshot, then matches the
READY journal's target and CRC to the claim before using its Flash slots.

### Publishing and cancelling staged records

The underlying `hpclang_rpl_flash_activate_staged_authority` verifies the
journal and authority body and clears only the phase byte (7F to 7E), preserving
an occupied successor. The same owner can retry a lost acknowledgement at 7E
while the reservation is intact. Startup still requires separate validation.
`hpclang_rpl_flash_close_creation` is the final claim-record transition after
the caller has closed the transaction and safely released its resource under
uninterrupted ownership. It compares every immutable byte against the original
INTENT, accepts CREATED, partial CLOSING or already CLOSED, and clears only the
phase byte. INTENT, unknown phases and changed records reject without writes;
an occupied adjacent allocation is preserved. Failed or unconfirmed programming
retains ownership and permits a same-owned retry. This primitive does not inspect
RAM, authorize its removal, reconstruct ownership after reset or reclaim Flash.
The combined native cancellation witness exercises fresh INTENT/CREATED and
transaction staging before cancellation, releases only its original untouched
reservation, then closes the claim and repeats that closure without programming.
Its oracle requires exact Flash contents, a consumed receipt, absence of the
released variable, preservation of unrelated HOME data and the catalog, normal
Stock return and unchanged closed records on restart. This tests same-invocation
cleanup; it does not reconstruct the receipt across a native return or reset.
Real-root installation has a separate pre-registration boundary:
`hpclang_rpl_flash_cancel_staged_pair` accepts the original READY journal and the
coordinates of a complete pair published by the same exclusive invocation. It
checks both immutable bodies and the unchanged target, then finishes the journal
tombstone before clearing authority metadata and status. A partially cancelled
pair can be retried under that same ownership; armed or partially published
records, body mismatches and reversed cancellation order reject. This primitive
does not discover allocation ownership, inspect the root/catalog, release RAM or
authorize a restart adoption. The existing registered-library cancellation API
retains its native membership and exact root/catalog checks; both share the
ordered envelope commit implementation.
The internal packager accepts optional `--creation-claim-slot` for a guarded
admission ELF with a sealed identity. It patches only the aligned initialized
`hpclang_recovery_creation_slot` symbol, which must contain `UINT32_MAX`, and
rejects bank-header/end-marker overlap or overlap with journal/authority storage.
The optional layout field `admission_creation_nibble` includes the native
allocation envelope, like the other binding coordinates. The slot is patched
before sealing, so changing it changes the root digest; an identical placeholder
without that symbol is left untouched. Missing symbols/identity and invalid
geometry leave existing output files unchanged. This provides packaging support,
not native allocation ownership. Packaging the same existing images without
the option retains byte-identical output. Claim-aware placement and draft
preparation are described below.

### Finding space for a creation claim

The internal `hpclang_rpl_flash_plan_creation_space` planner searches erased
native tails for the library, journal, authority and 240-byte claim together.
If a three-extent placement leaves no room for the claim, it tries other bank
combinations. All extents exclude the target sector and do not overlap; outputs
change only on success. The original three-extent planner uses the same logic
without allocating a claim and preserves its selection order. Neither planner
reserves Flash.

`hpclang_rpl_recovery_installation_prepare_creation` applies that planning after
the existing cross-port/catalog namespace check. The caller supplies the trusted
layout's `admission_creation_nibble`, including the allocation envelope; the
field must not overlap identity or transaction descriptors. Preparation updates
the claim address before resealing, then revalidates all four placements. Source
and output coordinates remain unchanged on failure; staging is disposable.
This prepares bytes in RAM and does not publish a claim or establish ownership.
The maintained `installation-template-creation` witness uses the actual sealed
recovery/admission template and checks its entire rebound draft against the
independent packager. Both native models verify four erased-tail extents, source
and catalog preservation, CODE/stack guards and zero Flash writes. Ordinary and
claim-bound variants share the same build generator. Integrated root storage and
publication remain separate requirements.
The `installation-template-creation-store` variant uses the same selected-slot
writer. Its verifier decodes the stored claim coordinate, independently rebuilds
the library, checks all four extents and preserves every byte outside the library.
A subsequent Stock restart must discover the exact stored library. This stores
the root only; it does not publish the journal, authority or creation claim.
The internal `hpclang_rpl_recovery_installation_creation` reader revalidates
the installed transaction and journal CRC against the caller's trusted binding.
It requires the record to occupy an exact native deleted allocation boundary,
not an interior payload, and validates its full binding, name and phase. Pending
transactions use the validated restored view for allocation membership; closed
transactions use actual Flash. Outputs change only on success. Admission with
a sealed claim slot additionally requires CREATED before checking the RAM
reservation. An unbound placeholder preserves the existing admission path.
This is a read-only gate, not creation provenance or permission to release RAM.
Native tests build the claims offline; the production publisher, interrupted
creation and lifetime/reclamation integration remain required.

The internal 80-byte `HPCMEM2` payload header records the full sealed
`HPCROOT1` identity, physical library/journal/authority coordinates, target,
status-independent journal CRC and exact RAM capacity. It contains no RAM
pointer. The installation witness derives it from its validated initial plan
and desired capsule before fresh creation; the independent native verifier
reconstructs it from the installed library and original target image.
`hpclang_rpl_recovery_reservation_match` checks a native string's type, exact
capacity and all header bytes without writing. Neither the encoder nor the
matcher supplies ownership by itself. Durable publication must follow verified
fresh creation, prevent intervening native/user writes and retain the
installation's one-use lifetime; startup admission must verify that same
installation and active transaction before this header can authorize release.
The maintained automatic predicate now compares this binding after the sealed
installation/transaction preflight. Durable creation/publication proof and the
complete lifetime/startup-order protocol remain open.

### Sealed admission

An internal sealed-admission path addresses the circularity of an executing
library needing to recognize its own complete content. The packager locates an
owned `hpclang_recovery_identity` ELF symbol and fills its 48-byte `HPCROOT1`
descriptor: magic, native object span, descriptor nibble coordinate and SHA-256.
The digest covers canonical packed object nibbles with only its own digest and
the native CRC cleared; packaging then regenerates the native CRC. Descriptor
coordinates exclude the allocation envelope. No signature search is involved.
An optional owned `hpclang_recovery_library_id` ELF symbol reserves an aligned
four-byte `UINT32_MAX` placeholder. Library packaging fills it from `--library-id`
before sealing, so the executing predicate checks the requested library rather
than a compiled fixture number. The standalone admission artifact remains
unbound and rejects execution as an installed predicate. A misplaced symbol or
non-placeholder value is rejected before output files are written.

The owned `hpclang_recovery_reservation` symbol contains a 144-byte `HPCRESV1`
contract: magic, capacity, name length and a 128-byte name field. Packaging fills
it from the reservation options before sealing; standalone artifacts retain an
unbound placeholder. This admission requires `--reservation-prefix HPCMEM2`.
The RPL wrapper checks that prefix after ARM checks the complete binary binding.
The ARM phase rejects a different installation, physical location, transaction
CRC or capacity before either release or replay. An absent object permits the
normal recovery path without releasing RAM, preserving RAM-loss recovery.

`hpclang_rpl_recovery_installation_stream()` validates a unique live library,
native catalog/bank switch, complete sealed content, exact journal/authority
membership and all native bank allocation tails. Pending transactions supply
the restored sector view; closing/retiring transactions require actual target
equality, while closed transactions use current Flash. The recovery allocation
must lie wholly outside the target. It streams the journal instead of retaining
a sector-sized scratch buffer. The descriptor, transaction coordinates, catalog
and Flash mapping must come from one trusted, stable, exclusively held view.
Outputs change only on success; the operation neither writes Flash nor releases
RAM. Content identity is not authentication, installation provenance, a fresh
transaction claim or permission to release a matching HOME object.

The Runtime `identity` suite invokes the sealed admission command through its
installed native library and checks complete initialized code, fresh CODE
ownership, stack guards, mappings, catalog/Flash preservation and native return.
It also covers changed library content with a valid native CRC and constrained
memory with preserved user data. Tests that append a configuration completion
marker reseal the resulting library at the owned descriptor coordinate, so an
invalid digest cannot masquerade as correct rejection of another condition.
The maintained automatic admission fixture uses the same streaming check and
complete resource binding before the RPL reservation guard. Its stack is 4 KiB:
the earlier 2 KiB predicate stack
was insufficient for the combined entry, catalog scan and identity call chain.
This improves installation/transaction validation but does not replace the
separate ownership checks required before releasing a reservation.

## Independent test application

The standalone `tests/e2e/port-recovery` witness builds its ARM entry, guarded
stack/TLS layout and actual shared sector-replay implementation entirely from
repository sources. Set `ATFE` to the extracted toolchain and run
`poetry run poe recovery-build` to build the four configurations used by
Core CI. Look under `build/port-recovery/` for `normal`, `interrupted`,
`retirement` and `configuration`. Only the last one binds a journal slot.
Use `--slot` when the Stock fixture uses a different address.

For just the default witness, put ATfE's `bin` on PATH and use CMake directly.

```sh
cmake -S tests/e2e/port-recovery -B build/port-recovery \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/cmake/toolchains/hpclang-armv4t.cmake" \
  -DCMAKE_BUILD_TYPE=MinSizeRel
cmake --build build/port-recovery
```

The linker rejects unhandled sections rather than allowing the packaging step
to silently omit newly introduced data. Core CI builds this witness and checks linked relocation kinds, image entry and
BSS bounds before producing `recovery.hp`. The fixture records replay, mapping,
TLS and clock diagnostics for independent saved-state verification; its marker
alone is not acceptance. It keeps the preflight journal snapshot separate from
the replay read buffer, using the existing two-record workspace.
`hpclang_rpl_flash_sector_replay_expected()` requires the complete durable
journal to match that snapshot before touching the target; overlapping buffers
are rejected. This binds replay to the inspected image, without establishing
transaction freshness, reference safety or authority to reclaim native data.
The saved-state verifier checks both copies independently.
`tests/e2e/port-recovery/recovery_verify.py` compares complete
before/after Flash images against the CRC-checked sector journal, checks the
native empty stack and absence of Library 275, and verifies owned image/stack,
guards, TLS, mapping restoration, clock progression, repeat-write counts and
return to Stock ROM. It takes explicit saved-state paths, built ELF/binary/package
paths and journal/target addresses; it does not modify the saved state. Its host
tests reject collateral writes, incomplete replay, corrupt journals and truncated
state.

`tests/e2e/port-recovery/prepare.py` creates a separate fault-state directory
from a clean HP49g+/HP50g Stock boot or an installed recovery fixture. It validates
the six native bank identities, allocation chain and erased journal tail,
preserves the target sector in a CRC-protected journal,
then erases that sector in the copied Flash image. The original state and any
existing destination are preserved. The copied state must undergo hardware
reset before transfer so Stock rebuilds its catalog from the damaged Flash.
This is explicit offline fault injection, not a model of an erase/program pulse
interrupted while the chip is busy.
Targets may be aligned sectors anywhere inside the first user bank; the journal
and optional authority must fit at a real free allocation boundary, leave an
erased end marker and avoid the target sector. They may share its bank. Bound
replay scans the validated restored view so a damaged bank header does not hide
its own journal; scanner scratch cannot overwrite that image. Retiring phases
still compare the actual target before applying this view. This permits body-only faults that leave
the bank identity and earlier library headers intact. The configuration fixture
derives its Stock 2.15 library-229 callback sector from the saved catalog and
Flash header, verifies the expected bank mapping and rejects a target sharing
the bank/library header sector. It checks exact recovery, the complete catalog,
owned recovery state and an unchanged subsequent warmstart. Successful repair
does not by itself prove which earlier factory callbacks executed or were skipped.

### Fresh firmware, reset and replay

`tests/e2e/port-recovery/run.py` orchestrates the fresh firmware boot, offline
fault preparation, hardware reset, USB transfer and independent verification.
CI runs ten `--suite` choices on both models. Each starts with a fresh firmware
boot and writes its own results. The default `recovery` suite tests interrupted
replay. `identity` checks sealed admission and `installation` covers lookup,
staging and cancellation. `template` exercises the recovery library itself.
`creation` and `registration` check the RAM resource and its binding.
`reclamation` and `backup-reclamation` exercise space recovery.
`retirement` closes the claim. `publication` tests resource conflicts, repeat
publication, cancellation and multi-sector recovery.

The multi-sector fixture selects an append slot and journal locations
from the original bank layout. It binds the same `HPCBTCH1` record
to the staging, replay and retry programs before transfer. Replay can then
find its journals even if an interrupted erase damages the target bank header.
The decoder checks the checksum, sector bounds, journal order and separation
from the target bank. The internal `hpclang_rpl_flash_stage_installed_batch()`
also requires matching bindings in the expected recovery and admission
programs, verifies the registered library on media and rechecks the pending
append and donor positions before staging journals. The caller still owns
the reservations. Staging alone grants no erase or startup permission.
The installation test also stores the recovery library through Stock and
invokes its ARM command with a 19-byte ROMPTR program. It compares the entire
staged Flash image with the standalone program’s output. A changed library
with a valid native checksum and a repeated request must both fail before
any programming operation.
The installed library's configuration program invokes command zero and
consumes its Boolean result. It leaves the user's STARTUP program intact.
An erased first status byte means there is no published request. Once the
first journal is ready, configuration can finish staging and replay the
bound batch. A partially retired first journal requires a published final
journal. After retirement the command checks the closed journals without
touching later allocations. The test checks a clean first boot, interrupted
erase, loss of RAM, repeated warmstarts, native recall after a new allocation
and the user's own STARTUP counter while RAM survives.

This fixture supplies a trusted one-use binding. It does not yet select
recovery resources dynamically for an ordinary application.

The recovery suite performs another hardware reset and compares the complete native library
catalog against the clean boot (IDs, bindings, bank switches and flags, independent
of ordering). The repaired Flash and retained journal must remain unchanged, the
stack empty and execution back in Stock ROM. This catches recovery that returns
once but leaves libraries missing or incorrectly bound on the next startup.
The optional `--interrupted-build` accepts a second witness built with
`-DHPCLANG_RECOVERY_STOP_BEFORE_IDENTITY=ON`. It stops before the bank-identity
program command, retaining IRQ/stack ownership in its failure loop. The verifier
requires the exact completed sector body with erased identity, intact initialized
code/guards/journal and the expected failure diagnostics. After hardware reset,
the native catalog must still match the damaged-bank baseline. The runner then
uploads the normal witness under a different name and retries recovery, retaining
both program objects. Core exercises this path on both supported models. This
is interruption between completed Flash commands, not a simulated busy-chip
power loss.

### Retirement and warmstart

`--retirement-build` accepts a witness built with
`-DHPCLANG_RECOVERY_RETIRE_JOURNAL=ON`. After replay and catalog reconstruction,
it verifies the journal and target again, clears only the journal status, and
repeats retirement with no further writes. With more than one configured busy
read, the runner first interrupts that status write after clearing one selected
bit, verifies the entire Flash image and neighboring byte, resets Stock, then
resumes retirement. A partially retired journal only authorizes finishing its
status transition when the target already matches; it never authorizes another
erase or replay. Both resets must retain the clean catalog. A final invocation
reuses the installed witness and must report no pending journal, zero erase/
program calls and an unchanged complete Flash image. The Kermit helper supports
remote commands without uploading another copy, avoiding fixture memory growth.
The verifier selects `--operation replay`, `retire` or `check`; `check` validates
the known retired record and its target as well as the no-write invocation.
This is an owned
transaction fixture, not transaction-freshness proof for arbitrary journals or
an automatic startup-recovery implementation. CI also builds the configuration
mode described below alongside these three witness modes.

The retirement witness also exercises the documented
[`STARTUP` warmstart entry](https://hpcc.org/calculators/hp50g/hp50g_aur.pdf#page=617)
in a separate copy of the fresh damaged fixture. USB installation stores the
program without recalling or evaluating it; the complete Flash image must stay
unchanged before reset. The first warmstart must execute the owned recovery
entry, restore the sector and retire its journal. A second warmstart must find
no pending journal, perform zero erase/program commands, leave Flash unchanged
and retain the clean native library catalog and empty stack. Both invocations
use the same image/TLS/stack/mapping verifier and the configured Flash busy-read
model. This path passes locally on HP49g+ and HP50g.

This establishes automatic invocation for the fresh fixture, without Library
275. Production installation must still preserve an existing user `STARTUP`,
establish ordering relative to library configuration and other startup work,
and enforce transaction ownership/freshness before allowing native mutation.
The fixture does not install a recovery service into an existing user's HOME.

Native HP49g+/HP50g Stock 2.15 ordering probes install a temporary Port 0 library
whose configuration appends `C` to a HOME string, while `STARTUP` appends `S`.
After warmstart, independent RAM inspection finds `CS` on both models, the
installed library in the rebuilt catalog and execution back in Stock. Thus HOME
`STARTUP` alone cannot guarantee recovery before library configuration accesses
a damaged bank. A separate HP50g probe puts libraries 1701 and 1702 in Port 2:
both installation orders run 1701's configuration before 1702's, then `STARTUP`.
This is evidence for that pair, not a reserved earliest callback or a guarantee
across arbitrary library IDs, ports and firmware configurations.
Two further HP50g probes compare a Port 2 library numbered 769 with Port 0
libraries: 769 runs before 1702 but after 768. Stock accepts the latter even
though it is below the documented user-library range. A callback that appends
to a HOME string demonstrates the consequence of recovery's internal restart:
the earlier 768 callback executes twice during fault recovery, whereas the
later 1702 callback executes once. Both runs finish with the complete 63-entry
catalog and exact Flash repair/retirement. Choosing 769 alone therefore cannot
establish a safe production entry; earlier callbacks may have side effects or
access the damaged bank before recovery runs.
Further native probes install a Port 0 library numbered 768 before a Port 2
library numbered 4 (unused in these clean fixtures). Both HP49g+/HP50g run 4
before 768 and then `STARTUP` on two consecutive restarts, preserving the exact
catalog ID set and Flash. This demonstrates Stock acceptance of that earlier
entry, not a reserved ID policy or safety of the preceding system callbacks.
An existing ID must never be replaced merely to obtain early execution; the
installer still needs availability, firmware and complete startup-safety checks.
Production recovery also needs an entry that survives loss of HOME RAM; the
RAM-resident witness does not establish that property.

### Stock configuration under a child directory

Ordinary Stock probes on HP49g+/HP50g evaluate configuration 2 while a child directory is current. They add a duplicate HOME attachment; the child header remains `0x7FF`.

The maintained `tests/e2e/port-library/configuration_audit.py` checks those two
snapshots and three additional HP49g+ executions: inline BINT 2, inline BINT 12
and the original ROM configuration-2 program. The library-2 cases add the same
duplicate HOME record. Library 12 adds `(12, 0, 550399)` to HOME, preserving
the other records, catalog, Flash, child header and sentinel with an empty stack.
All five audits and five deliberately wrong expected-record controls pass;
reports are in `/work/oct28-configuration-audit`. The exploratory scripts that
expected the child header to equal the library number failed their assertions;
these failures do not establish failed execution. This is ordinary Stock
configuration behavior, not startup safety or permission to move its references.

`configuration_references.py --audits /work/oct28-configuration-audit --output
/work/oct28-home-reference-maintained` compiles the current C reference scanner
and replays those five hash-bound snapshots. It matches all 109 nonzero HOME
attachment edges and skips 21 zero fields, while reading every nibble of each
zero field. All 105 injected unreadable-nibble cases return `UNAVAILABLE`;
partial visitor output is not accepted. These local checks need private native
snapshots and are not ordinary CI coverage or a complete relocation proof.


Supported-ID-769 fixtures bind the recorded recovery/admission ELF artifacts
through the maintained packager. Both HP49g+ and HP50g pass installation,
guarded low-memory repair, reset checkpoint verification, repeat restart,
absent-reservation recovery and all 16 rejection cases each. Guarded recovery
preserves 23,900 array elements; 21,702 free bytes admit the 20,994-byte admission
copy but not the recovery copy. Independent saved-state checks verify all 32
rejections preserve Flash and user data, complete the configuration witness and
issue no Flash operation or reset. HP50g's missing phases continue from reverified
checkpoints without replaying its completed recovery. Inputs, results and audits
remain under `/work/oct27-supported-recovery/<model>`.
The harness accepts an explicit library ID (default 1701), rejects unsupported
IDs before fixture creation and records the selected ID in new results. Its
ID769 witness packages match the retained native fixtures byte-for-byte. These
checks establish supported bindings, not complete pre-recovery callback safety.

The internal `hpclang_rpl_library_configuration()` resolver reads the configuration
offset from a validated library ID header in a caller-selected stable mapping.
It distinguishes a zero offset from read failures, malformed IDs and out-of-bounds
relative pointers; it neither executes nor classifies the callback as safe.
Native saved-state checks on both models resolve 17 callbacks and 45 absent
callbacks in the 62-entry fixture catalog when using the emulator state's observed
physical bank bases. Entry zero starts at `0x48000`, unlike the ordinary Flash
formula's `0x40000`. The latter fails ID-header validation for libraries 221, 223
and 257; earlier exploratory inventories skipped these bindings. With the observed
mapping, 221 and 223 have callbacks and 257 has none. This does not alter the
validated physical layout of user Port 2 banks. Native watchpoints on both models
observe Stock initialization of that bank array, followed by reads in the mapping
builder and library scanner, with normal Stock return. The initialization reads
the ROM directory's count and per-bank KiB sizes: a 96 KiB first bank followed by
thirteen 128 KiB banks, ending exactly at 2 MiB. Production capture must validate
the directory, mapping and bounds together; the private probe's state-relative
offset is not an SDK contract. Callback behavior/order remains a separate proof.
No numeric-ID or skipped-entry heuristic
provides permission to start a destructive transaction.

## ROM bank layout and selection

`hpclang_rpl_rom_bank_layout()` validates a stable captured size directory against
all sixteen native bank-base cells, including zeroed unused cells. Bank extents
come from the per-bank KiB sizes; the first bank starts immediately after the
directory and the final bank must end exactly at the supplied Flash limit.
Zero/oversized banks, mismatched bases, truncated coverage and overflow are errors,
including when the requested index is unused. Output changes only for a valid
populated bank. Callers must supply a firmware-verified directory location and
capture stable inputs; plausible bytes or a successful parse do not identify a ROM
or authorize recovery. Both native saved-state inventories use this parser and
the first bank's actual 96 KiB bound when resolving configuration entries.

`hpclang_rpl_bank_lookup_guarded()` records every valid nibble read while
resolving a switch, including nonmatching entries needed to exclude ambiguity.
The caller qualifies these addresses with a proven mapping and feeds them into
the existing reference guard builder. Callback failures invalidate the lookup;
the output changes only on a complete match. Positive callback errors are
rejected as malformed, never mistaken for lookup success. Discard partial
dependencies after failure. This records table dependencies only: switch-code
identity, bank geometry and complete live-reference coverage remain separate
requirements, with stable ownership required through commit.

`hpclang_rpl_acptr_resolve_guarded()` additionally observes the source ACPTR's
prologue, pointer and switch operand. Separate callback/context pairs retain
source and ROM mapping identities even when their numeric addresses coincide.
Both dependency streams must be discarded on failure; output is published only
after the complete resolution succeeds. The target contents are not read.

`tests/e2e/code-relocation/bank_switch_maps.py` compares all sixteen Flash
switches and the ERAM switch with original ROM execution on both HP49g+/HP50g
fixtures. Populated banks match all 64 read-map cells; ERAM maps to physical
`0x08020000`. Unused Flash entries 14/15 still have callable switches, but install
a repeated dummy page and return no usable geometry. A successful switch lookup
alone therefore cannot qualify a target. The mapped window can also exceed a
bank's declared size: callers must retain the geometry bound. These checks do
not establish a complete banked-reference graph or authorize Port1 edits.
The mapping comparison uses the fixture's `P=0` calling context. A separate
controlled probe over both carry values and all 16 P values found that entry
identity alone is insufficient: for `P=1`, all 17 entries in these saved contexts
return with the same physical bank-2 mapping, while `P=0` selects the expected
bank. Other altered contexts can fault or exceed the instruction budget. These
are deliberately changed register contexts, not failures of valid Stock calls.
Production qualification must establish the supported handler's calling contract
and relevant register dependencies before treating a table match as a target map.
P=0 alone is also insufficient when the ERAM overlay is already enabled. The
maintained `bank_overlay.py` sequences ERAM entry, Flash selection, ERAM exit and
Flash exit for all sixteen Flash selectors. The visible window remains ERAM
through Flash selection, then exposes the selected Flash bank on ERAM exit;
the final Flash exit selects bank 2. These are controlled original-ROM sequences,
not complete caller qualification. For unused selectors 14/15, ERAM exit can
expose a continuous physical-zero window instead of the isolated switch's dummy
page. Geometry validation must still reject them: neither contiguity nor a
successful switch establishes populated storage. Production qualification must
include overlay state and the intended entry/exit sequence.
In these reviewed fixtures the interpreter stores mapping flags at state+0xb9c,
the selected Flash bank at +0xbd0, and the bank-window Read[] ownership bytes at
+0x848..+0x887. The maintained sequence verifies ERAM bit 8 and owner 2 during
overlay, then cleared bit 8 and owner 0 after exit, independently of the selected
Flash bank. Original ARM code at 0x249a0..0x249ac skips updating each read-map cell
whose owner byte is nonzero. Controlled per-page owner changes confirm that even
with the ERAM flag clear, a page can retain its previous mapping. These offsets
are fixture evidence, not a production firmware identity check; flags or selected
bank alone must not substitute for qualifying all affected page mappings.

### Selecting a Flash window

`hpclang_rpl_stock_bank_window_select()` models the reviewed Flash-selection
update of the 64-page bank window from stable prior pages, per-page owners and
separately proven bank geometry. Zero-owner pages select the new Flash page;
nonzero-owner pages retain their old mapping. It validates retained physical
pages and geometry before publishing any output, supports in-place output and
does not access native memory. The predicted 128-KiB window does not widen the
bank's separately retained payload extent. Original-ROM overlay and independent
per-page controls compare the C prediction with actual mappings. This helper
does not infer the switch handler, P/entry/exit semantics or owner provenance,
model other windows/write maps, or authorize Port1 mutation; those remain caller
obligations for the complete reference integration.
For each switch it also retains all 85 table nibbles as 17 guards, verifies the
unchanged table, rejects every individually changed nibble through the C guard
validator, and rejects insufficient guard capacity without publishing a binding.
Controlled ACPTR objects combined with these ROM tables produce 20 guards for
100 observed nibbles. Separate source/ROM identities preserve overlapping numeric
addresses, and changes in either stream reject validation. These constructed
objects test dependency composition, not discovery of all live Stock pointers.

For ordinary FlashPtr tables, `hpclang_rpl_flashptr_bank_guarded()` retains the
selected logical configuration and every physical-bank configuration needed to
exclude ambiguous matches. `hpclang_rpl_flashptr_lookup_guarded()` retains the
bank header identity, table count and selected target. Callers preserve separate
mapping identities while accumulating both streams in one guard builder. Errors
leave output unchanged; callback errors follow the bank-lookup contract. These
entries do not authenticate the mapping or geometry or dereference targets.
`hpclang_rpl_flashptr_decode_guarded()` records the source object's 12 nibbles,
including both indices; decoding alone does not resolve a selector, so all
three-nibble selector values remain representable. The separate bank resolver
rejects unsupported selectors. `hpclang_rpl_flashptr_table_lookup_guarded()`
records the count and selected target of a separately proven special table;
it must not be used to infer table format or location from plausible bytes.
Both entries use the same failure/output contract. Source, configuration and
target dependencies compose under their respective mapping identities; discard
the whole accumulated plan after any failure. Proven mappings, table locations,
geometry and complete live-reference discovery remain required before mutation.

The maintained bank-map test also runs `flashptr_guards.py` against both saved
Stock fixtures. It resolves seven configured logical selectors to physical
banks whose read maps were independently checked against original ROM switch
execution. Six ordinary tables and selector 15's special table are read within
the declared physical geometry. All 3,976 entries per model agree with direct
ROM data, including one absent entry. Constructed source objects feed the C
decode/configuration/lookup chain; exact dependency sets are checked for every
entry. Mutating each dependency of the first, middle and last entries produces
2,319 rejected validations per model. Fixture-specific locations are reviewed
test inputs, not runtime ROM identification or complete live-pointer discovery.

`hpclang_rpl_stock_rom_bank_capture()` supplies the bank reader used by that
integration test. It accepts separately proven geometry, checks the Flash extent
and each touched ARM identity section's user-read permission, then bounds native
reads to `0x40000 + 2 * bank.bytes`. The 96 KiB first bank cannot expose the tail
of the 128 KiB switch window. Invalid captures preserve both caller-owned outputs;
invalid reads preserve the nibble output. `hpclang_rpl_stock_rom_bank_reader()`
uses the current launcher identity mappings on HP49g+/HP50g. Neither entry changes
the Saturn bank, allocates memory or writes Flash. The caller retains geometry
provenance, context storage and stable mappings; shape checks do not identify a
ROM. Host tests supply explicit section descriptors and compare each captured
read with the independently indexed ROM bytes; they do not inspect live ARM L1.

### Observing original ROM switches

The code-relocation Stock witness runs `rom-banks.c` before its existing native
call/movement checks. For the reviewed two-model fixtures it captures the actual
launcher L1 descriptors, validates all 14 populated ROM geometries and two unused
entries, compares 3,520 page-edge nibble samples against physical bytes, and
rejects reads below/after each bank. It verifies all 64 Saturn bank-window read
map entries remain unchanged. Any failure prevents the application's normal
return, so a passing native post-call marker also gates this witness. Firmware
locations remain fixture-specific; this does not qualify arbitrary firmware or
complete the production live-reference graph.

The maintained installation witness exercises this capture on ARM, using the
supported Stock 2.15 fixture's verified initializer literal-pool addresses and
state layout. Its existing missing-library and matched-installation invocations
emit every catalog ID, library header, selected bank and resolved configuration
entry. The host reconstructs each row independently from the ROM directory and
saved catalog, while the installation verifier checks owned execution memory,
stack guards, restored mappings and unchanged Flash/catalog. An absent callback
is recorded only after successful header validation; an unsupported mapping or
failed inventory is rejected by the verifier. This gate does not certify callback
behavior or make fixture addresses a production firmware-discovery mechanism.

Journal integrity is separate from transaction authority. A host regression
keeps a valid ready journal and adds a valid backup inside its target sector.
Whole-port overlay preflight still accepts the old image, because that image
hides the later allocation. No erase is attempted: public write preparation
rejects the ready or partially retired journal without modifying any Flash byte.
Pinning the journal bytes alone cannot detect this stale-target case. Production
startup replay requires a durable transaction ownership protocol before this
internal recovery primitive can authorize writes outside a controlled fixture.

An HP50g prototype stores the owned recovery program as a hidden Port 2 library
command. Calling its ROMPTR after Stock startup passes the image/stack/TLS and
return checks with unchanged Flash and no journal. This establishes execution
from the installed library through a RAM-owned CODE copy. Configuration-time
probes both through that hidden command and with the program directly in the
configuration entry restore an injected damaged sector and retire its journal:
complete Flash images match the independent replay oracle with 64-read busy
intervals. Stock GC moves the containing CODE object, sometimes by an odd
nibble, before the final warmstart snapshot. The verifier's explicit
`--relocated-image` mode reconstructs its bytes and original execution address
from the saved errno pointer and ELF TLS layout, then checks original alignment,
RAM bounds, stack/TLS diagnostics, complete immutable image/guards and the
owning CODE envelope. Both paths pass; ordinary probes retain strict unmoved
alignment by default. This verifies this owned witness, not arbitrary active
ARM callers or complete native-reference repair.
The return-only configuration entry also passes these checks on HP49g+, but
leaves only 59 of the original 62 catalog entries on both models. A subsequent
warmstart restores all exact bindings. Production recovery must therefore
rebuild the catalog before dependent library/application code continues.
An HP50g test with that entry also clears the
complete 512 KiB external SRAM before reset, leaving the installed Flash library
and fault journal unchanged. After cold initialization completes, exact replay/retirement,
the relocated-image checks and Stock return pass. The initial 16-second capture
was still in firmware initialization; continuing that same state establishes
completion without reintroducing saved HOME data. This remains an isolated
fixture, not complete loss of every peripheral/on-chip state, production
installation, transaction freshness or physical battery removal acceptance.

## Configuration recovery tests

The maintained runner includes a fresh Flash-configuration fixture with
`--configuration-build`. This witness enables retirement and
`HPCLANG_RECOVERY_RESTART_AFTER_REPAIR`: after successful retirement and Flash
mapping/interrupt restoration, a nonzero discovered journal slot requests Stock's reset
service. The resulting startup finds no pending journal and returns normally.
An unexpected return from the reset service stops the witness instead of
resuming an incomplete catalog. CMake rejects restart mode without retirement
or together with the interrupted witness. This is an internal recovery mode;
the general reset API remains deferred.

The host packager wraps the owned CODE program in a configuration-only native
library with no exported commands, hash table or command-link table. It checks
the program envelope and emits the native library length and CRC. The optional
`--library-id` accepts the documented user range 769..1791; it does not reserve
the ID, install recovery or establish callback priority. Stock stores the
packaged fixture in Port 2 and the transfer variable is removed from HOME;
calculator-side library compilation is unnecessary. A clean restart establishes its catalog baseline;
after fault injection, one host reset must finish with exact replay/retirement,
the complete catalog and a verified final no-op recovery image. No second host
reset may be needed to obtain the complete catalog. A later independent reset
then checks unchanged Flash/catalog and no repeated recovery. A HOME string
must survive every phase, distinguishing reinitialization from loss of user RAM.
On HP49g+ and HP50g, the fixture stores a user `STARTUP` program before installing
the Flash library. Its HOME string stays at `user` during installation and gains
one `S` per retained-RAM warmstart, including bank-header repair, callback-body
repair, low-memory recovery and the subsequent clean restarts. The same runs
verify the complete catalog, exact Flash transition and final no-op image.
The workflow builds this configuration mode alongside normal, interrupted and
returning-retirement witnesses. The library ID and temporary names
are fixture-local, not a production reservation or existing-user installation.
The synthetic busy-read model is enabled for the recovery warmstarts, after
Stock constructs the fixture: applying it to Stock's installation driver fails
in the emulator and is not an accepted hardware-timing model for that driver.

The optional `--flash-busy-reads N` delays each program/erase operation by
`N` status reads. During that interval the emulator toggles DQ6, reports DQ7
status and ignores command writes; the array changes only at completion. The
runner requires saved operation/read counters and no pending operation after
each transfer, so an emulator that ignores the option cannot pass silently.
This deterministic polling model does not represent physical pulse duration
or partially programmed cells after power loss. The default zero preserves
the immediate-completion model for other scenarios.
The fault helper also accepts a completed-bit mask for a pending operation:
programming clears only selected requested bits, while erase sets only selected
bits within the erase extent. Host tests exhaust all program masks and independently
exercise shared replay after selected torn program/erase outcomes.
`--power-cut OPERATION READS BITS` terminates the emulator during the selected
busy operation after the given number of status reads, applying the completed-bit
mask and synchronously persisting Flash without normal emulator teardown.
The runner requires the dedicated termination status, an exact operation record
and an independent whole-Flash comparison before resetting Stock. A partially
restored bank must remain hidden; if the selected outcome completed the entire
sector, the original catalog must already be restored. Recovery is then retried
and the final catalog checked as usual. An already completed recovery must make
no further Flash writes; zero busy-operation counts are valid in that case.
The option can be repeated for consecutive failures;
for example `--power-cut 2 16 0x5555 --power-cut 1 16 0x0101` first tears a
program word and then tears the retry's erase, so the latter acts on nonempty
Flash. Use a busy-read budget larger than the selected read count. These are
explicit fault outcomes, not an exhaustive model of physical power loss.
Core's **Stock recovery** matrix uses the shared portable x50ng setup and
Kermit watchdog, and retains phase logs, screenshots and saved states. The runner
requires a new output directory to prevent stale evidence, reaps its child
processes on failure/cancellation, and emits `result.json` only after verification.
With the portable Stock runtime prepared and its tools/libraries on the process
search paths:

```sh
python3 tests/e2e/port-recovery/run.py \
  --model hp50g \
  --dist build/x50ng/dist --build build/port-recovery \
  --output build/port-recovery-evidence --nm "$ATFE/bin/llvm-nm"
```

`--model hp49gplus` selects HP49g+; the runner reads the existing target profile
and verifies that the initial Flash contains that model's bootloader. Both
models use the same recovery image and independent verifier. This gate covers
their explicit erased-header-sector scenario. It does not provide user-facing
installation/error handling, HP48/HP39 entry support or busy-chip power-loss
coverage.
