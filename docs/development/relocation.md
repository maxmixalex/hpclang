# Native catalog relocation

Adding a library binding can move objects that the original OS still uses.
The runtime must identify the affected references before changing the catalog.
This page describes the planner and its limits. See the
[object ownership model](object-service.md) for the public contract and the
[relocation tests](relocation-tests.md) for ways to reproduce the checks.

## Catalog relocation plans

The internal `hpclang_rpl_catalog_plan_relocation()` assembles the catalog part
of a reference-repair plan. The caller supplies a stable reader, a resolver for
physical mapping identities and bounded output buffers. Every binding is resolved,
including unbanked entries. For N entries the plan contains 2*N edits (address
and bank-switch fields) and 1+2*N guards (count, IDs and flags). The resolver
supplies separate physical mapping identities for the library payload and its
switch function; executing the switch is what selects the payload mapping.
Nonzero switch-function targets relocate under their own mapping. Zero means
no switch and stays zero; moving a function to that sentinel is unsupported.
Duplicate IDs remain distinct records. Identical addresses in different physical
mappings do not imply the same target. On failure both output counts are zero;
partially filled buffers must be discarded. Planning performs no native writes.

The caller must retain exclusive ownership, validate the resulting guards and
edits, and incorporate all other native roots before committing any relocation.
The catalog plan alone establishes neither complete reference coverage nor
permission to return to Stock after moving data.

`hpclang_rpl_mutation_catalog_grow_repaired()` combines caller-proven main-RAM
edits/guards with a snapshot of native root repairs. Every edit names its original
field before movement. Exact duplicate repairs coalesce, including discoveries
shared with native traversal; conflicting repairs, partial overlaps and edits
that split across movement boundaries reject before writes. Unchanged native
roots also constrain caller edits. ARM-held roots are identified by their cell
addresses, independently of native nibble addresses. Geometry publication follows
field repairs and movement. The legacy internal grow entry uses the same path
without additional edits.

The operation allocates temporary ARM heap storage for the root snapshot; an
allocation or preflight error leaves native memory and ARM roots unchanged.
Callers retain exclusive ownership and stable mappings/inputs throughout.
`HPCLANG_RPL_MUTATION_INCOMPLETE` distinguishes commit failure from preflight
rejection: even the first failed native nibble write may follow an ARM-root
update. This status is not rollback or permission to resume Stock, and this
geometry operation cannot simply be replayed. Temporary plan storage is released
on success and on either failure path; this is not recovery of changed native
state. Other physical banks, complete
object/code coverage and registration publication remain separate obligations.

`hpclang_rpl_mutation_visit_guarded_roots()` also reports every native nibble
read during root enumeration, including stack/table boundaries and traversal
metadata. Root provenance and order remain unchanged. The caller can coalesce
these read dependencies into bounded guards; either callback failing invalidates
all partial output. The adapter does not forward native writes. IO configuration,
mapping identity and ARM-side root values still require caller-owned stability;
they are not native-memory read dependencies. This traversal does not replace
catalog bank resolution or object-body reference discovery.

Catalog root traversal distinguishes `LIBRARY` (an unbanked payload binding)
from `LIBRARY_SWITCH` (a nonzero executable switch address in the current
mapping). RAM switch functions participate in reference preservation and
relocation; their bank-selected payload addresses do not inherit that mapping.
Zero/no-switch fields do not produce executable roots. The structural object
visitor likewise emits a separate `EXECUTION` event for a nonzero ACPTR switch
field, in addition to the ACPTR payload event. Compact and nested objects retain
the true native field address. These execution events still require code and
mapping analysis; the ordinary reference planner does not certify them safe.

`hpclang_rpl_reference_plan_execution_shift()` explicitly plans the stored
address of a validated EXECUTION event with separately qualified field/target
mappings. It accepts only a nonzero five-nibble execution target with zero
extent/auxiliary; a move to the no-function sentinel is rejected. Catalog switch
planning uses this entry instead of reclassifying executable pointers as data.
Ordinary data planners still reject EXECUTION. The RAM repair scan sends
every nonzero catalog switch to the execution resolver, even for an
unattached library with no cached tables. Missing
resolution stops planning with `HPCLANG_RPL_MUTATION_UNSUPPORTED`.
For reviewed Flash switches, `hpclang_rpl_bank_check_ram_shift()` predicts
both entry and exit. Each must preserve the read and write mappings across
the old and new RAM intervals. The caller separately qualifies the ERAM
routine, opaque launcher code and live return addresses.

## Library registration and Port 1 edits

The HP49g+/HP50g RAM catalog API holds the interrupt mask from the Stock
snapshot through publication. A resize requires a current RPL5 launch with
the saved PC in the repair set and a caller return identified by the launcher.
Older frames retain the cached attachment path. The runtime checks the ROM profile and
live mapping, all 14 backed Flash switches, two aliases and the ERAM selector.
The resolver recognizes the shipped SETUP code objects by length and digest,
and checks the layout and ownership of the launch descriptor and Stock scratch
buffer. It scans both RAM ports and the six Flash banks for references into
the moved range or a removed slot. Unknown code or storage can prevent a
resize even when the library itself is valid. The cached attachment path
avoids this scan when it needs no new wrappers.

Before a RAM catalog or cache shift, and before editing older Port 1 records,
the runtime qualifies the suspended PrRUN caller. The named post-ARMSYS PC
must lie at the RTN in the reviewed command. The current machine-stack cursor
selects the consumed return cell. Both must be distinct whole-word roots
from the launcher. The caller, saved stream at `0x8076b` and PC must all
agree on one TEMP allocation. Its 1,175 nibbles are checked against a digest
of ROMPTR 275:4 and the complete command from SETUP.BIN. The third root must
own a complete TEMP descriptor matching the saved helper address. The port
scan separately checks the installed helper. The runtime leaves other stack
cells alone. A different saved path fails before publication.

Registration inserts one 16-nibble binding. Unregistration removes that
binding after checking the port and attachment state. Port 1 can reserve
15 or 30 nibbles for missing HOME table wrappers. Each path plans the
affected references before writing. A failed commit with partial changes
stops the runtime because the suspended Stock state may no longer be usable.

Port 1 replacement and removal can also edit existing self-contained
records on a launch with a writable ERAM boundary and a saved execution PC.
The runtime suspends interrupts through validation and publication. It
checks the displaced interval against the native roots, saved CPU, stack,
catalog, HOME, TEMP, cache and all three ports. The Flash walk includes
payloads retained by PURGE. The scanner skips closed Port 2 replacement
intents only after verifying the physical slot, checksum and retirement
status. An application paired with the optional recovery service can also
exclude its two exact allocations after checking the live catalog, program
identity, enrollment and closed log. Other hidden records still need a known
representation.
The three factory libraries and ARMToolbox 275
are verified separately, so records stored before ARMToolbox installation
are checked individually. The verified slot determines the physical entry
address in the launch descriptor. A changed program or unknown reference
can prevent the edit. An edit of an older record never grants ownership
of the following records.

For Port 1, `HPCLANG_PORT_EDIT_NEW_RECORDS` uses the lifetime of a new
allocation. Stock stays suspended while hpclang appends records at the free
end of ERAM. A pair of offsets in application BSS tracks the contiguous
suffix of self-contained records. The backend clears the end on a native
write. Only a successful tracked append or edit can restore it. A main RAM
write, a Flash program or erase attempt, or a return through Stock ends
that ownership. The edit validates the current terminator, the launcher's
writable limit and the affected range, including every record displaced by
a size change. Known aliases still block the operation. Earlier records
remain outside the allocation even if their contents match a new record.

## Guards and nested objects

`hpclang_rpl_reference_guards_begin()` and `guards_observe()` collect those
observations in caller-owned storage, sorted by physical mapping and address.
Repeated identical reads consume no additional space; adjacent observed cells
merge into fields of up to five nibbles, without covering unobserved gaps.
Conflicting observations, invalid input or capacity exhaustion latch an error
and invalidate the output count. Restart collection after any failure and use
the guards only after the entire traversal succeeds. Storage demand depends on
the observed addresses and their order; callers must handle exhaustion rather
than assume a fixed catalog or root count. The builder allocates no memory and
performs no native reads or writes.

`hpclang_rpl_reference_visit_nested()` uses a caller-owned work array and node
budget to enumerate INLINE/COMPACT descendants in a stable mapping. Immediate
edges retain native order; queued children are visited last-in first-out.
Repeated array aliases are visited again and consume budget. Workspace or budget
exhaustion invalidates partial results. The scheduler is iterative; underlying
object parsers retain their bounded recursion, and the node budget does not
bound their reads. External targets remain for bank-qualified resolution, and
opaque/execution entries remain explicit unresolved obligations. A successful
structural walk therefore does not certify a complete relocation graph.

`hpclang_rpl_reference_visit_graph()` adds a bounded worklist across explicitly
qualified mappings. It deduplicates exact mapping/address/bound/prologue tuples,
including nodes still queued, so cycles terminate without confusing equal numeric
addresses in different mappings. Inline/compact children keep their source mapping.
Every other edge requires the caller's resolver to supply a bounded target, prove
it terminal, or reject it; a missing resolver cannot silently drop opaque or
execution obligations. Parser-read dependencies retain their mapping identity;
resolver reads need separate dependency capture. Counts publish only on success,
and any failure invalidates partial callbacks/workspace. This supplies scheduling,
not complete root discovery, handler identity or permission to mutate.

`hpclang_rpl_reference_edits_begin()` and `edits_add()` merge separately
discovered fields into a caller-owned, sorted batch. Identical edits consume
one slot, including unchanged fields retained for preflight. Conflicting old
or replacement values and partial field overlaps invalidate the entire batch;
capacity and input failures also latch until collection restarts. Physical
mapping aliases must already be normalized. This removes duplicate writes
when root, catalog and object visitors identify the same native field, while
retaining conflicts as errors. It performs no IO and does not replace complete
reference discovery or later expected-value validation.

## Saved execution state

Native execution context is a separate root source from the calculator's RPL
return-stack cells. During a live ARM invocation the original runner can retain
continuation addresses into movable RPL code outside the roots registered by
stage1. A successful payload marker therefore cannot establish
return safety; acceptance must include the return to Stock and a subsequent
invocation. Platform integration must establish the types, ownership and layout
of these saved execution fields rather than infer roots from address-looking
integers or command-specific offsets.

Historical relocation routines do not establish a general machine-code safety
contract. HPGCC 1.0.3's `examples/libtests/stack.c` demonstrates stack inspection;
the 1.1/2.0 `sat_createtemp.c` allocates by moving the RPL return-stack area and
adjusting boundaries. HPGCC3's `sat3_garbcol.c` calls `__sat3_fixptrs` in
`sat3_free.c`; that helper repairs enumerated system roots, rather than decoding
arbitrary object bodies or saved CPU registers. Its directory counterpart
`__sat3_fixptrs2` has the same limited role. These are implementation observations,
not proof that omitted references are safe to ignore in hpclang.

Chapter 8 of [HP 49 Assembly Language Examples](https://literature.hpcalc.org/community/hp49-asm-examples.pdf)
explicitly distinguishes collecting while machine code is running from a movable
region from returning to SysRPL and restarting code after collection. This is
evidence that the native execution boundary matters, not that a CODE prologue
alone guarantees safe relocation. The proposed distinction between native-contract
compatibility and arbitrary hidden-address repair awaits maintainer confirmation;
existing preflight and M8 completion requirements remain in force meanwhile.

The classic ROM's machine stack has eight 20-bit cells and a modulo-eight
cursor; its pop helper clears the consumed cell. This layout is not a type
guarantee: the interpreter also calls these helpers for `RSTK=C` / `C=RSTK`,
which can store ordinary numbers. Publishing all eight cells as unconditional
relocation roots would corrupt such values. A platform contract must classify
the suspended caller's entries, or use an entry/return path whose root ownership
is established independently.

A standalone entry does not by itself establish that ownership. Read-only
HP49g+/HP50g captures through the independent recovery envelope, with library
275 absent, still contain one machine-stack value inside the movable TEMP
range. The surrounding Stock evaluation path therefore remains part of the
execution-root analysis even when the ARM image and its stack are owned.

For HP49g+/HP50g, stage1 recognizes a bounded return path:
when the saved post-ARMSYS PC points to `RTN`, `RTNSC` or `RTNCC`, the next
instruction consumes the circular machine-stack top as an execution address.
It publishes that cell as an invocation-local relocation root alongside the
hidden launcher object and saved PC. If the consumed target names another
proven return, discovery continues, up to eight distinct cells. Direct
`GOTO`, `GOLONG` and `GOVLNG` may lead to that return without consuming a cell.
The path is bounded to 64 instructions, including jumps and returns; conditional
branches, calls and register-mediated jumps require separate analysis and stop
this walker. Jump semantics follow chapters 41–42 of
[Introduction to Saturn Assembly Language](https://literature.hpcalc.org/community/intro-saturn-asm.pdf).
Identifying consumed stack cells does not repair embedded jump operands.
Recognition
validates the next-push cursor and each 20-bit target; it does not scan arbitrary
lower slots or infer past calls from nearby instruction bytes. Unsupported or
unreadable instructions stop discovery; this does not certify
complete execution-reference coverage or permit public reclamation.

## Cached programs and bank identity

`hpclang_rpl_cached_program_match` verifies a caller-bounded TEMP allocation
containing a ROMP identity followed by a DOCOL program against an independently
resolved catalog/bank/command source. It requires the complete allocation extent
and identical program nibbles, and publishes its view only after all checks pass.
The caller supplies stable mappings and the validated source identity; this is
not a byte-pattern search. A matching cached program and an instruction boundary
inside it still do not establish the pointer type of an arbitrary machine-stack
value. Execution-root classification remains a separate requirement.

Live cache validation must retain the catalog binding's bank identity. A command
installed in a user Flash bank cannot be compared through the main-RAM reader;
resolve its switch through the native bank table, validate the physical reader,
then expose that bank's logical window to the command parser. The cache and
original use separate readers throughout comparison. A structural diagnostic
can distinguish nested RPL boundaries from a machine-call return inside a CODE
body, but neither reverse instruction matching nor a matching boundary proves
that a saved scalar was produced by that call. The platform still owes the
suspended caller's provenance contract before publishing relocation roots.

## Instruction and register origins

The internal `rpl-code` literal inspector describes LC/LA register writes at
proven instruction boundaries. A caller-proven P value determines a 64-bit
write mask and positioned value, including nibble wrap; untouched register bits
survive. The encoded literal location is retained for guards, not declared to
be a pointer field. Numeric constants alone never establish address provenance
or mapping identity. A later register copy may propagate an independently
proven address fact, but these primitives do not authorize relocation.
The exchange inspector describes simultaneous standard-field swaps between
A/B/C/D pairs or A/C and R0..R4, including the launcher's `ACEX W` instructions.
Both fields must be read from the pre-instruction state before either is
replaced; bits outside the selected field survive. P/WP fields require the
proven current P. A/C exchanges with D0/D1 are also decoded: EX swaps five low nibbles,
XS swaps four while preserving the fifth address nibble; higher A/C nibbles
survive. Plain D0/D1=A/C assignments likewise copy five low nibbles, while
D0/D1=AS/CS copy four and preserve the fifth address nibble; the source remains
unchanged. P exchanges and custom fields remain unsupported. This is a data-flow building block, not a complete
launcher analysis or permission to treat arbitrary register values as roots.

`A=PC` and `C=PC` now expose `NEXT_PC` as their assignment source, with
`instruction+4` in the descriptor's constant field. This distinguishes an
execution address in the instruction reader's mapping from an arbitrary
literal. Only the low five nibbles change; PC exchanges remain unsupported.
An address-space-crossing next PC is rejected. The maintained `pc_capture.py`
driver compares the C decoder with one synthetic instruction executed by the
original ARM Saturn interpreter: 192 cases across HP49g+/HP50g, both registers,
three instruction locations and every P value pass, preserving all unrelated
registers, flags and machine-stack cells. Reports and source/input hashes are
under `/work/oct28-pc-capture/<model>`. The earlier extreme-boundary probe reached
an unmapped interpreter fetch; it does not prove wrap semantics. These checks
establish capture semantics, not launcher reachability or relocation permission.

`hpclang_rpl_code_memory_inspect` describes DAT0/DAT1 loads and stores involving
A/C: direction, address register, selected register field and transfer length.
The register field starts at its selected nibble while memory starts at D0/D1;
the address register does not advance. Standard fields and explicit counts are
covered by 3,456 unit combinations, with truncated/unreadable instructions and
unsupported/custom fields rejected without publishing a descriptor. No data
memory is read by this inspector, and memory contents are not classified as
pointers merely because a transfer exists.

The maintained `alternate_return.py` now checks every such transfer along its
controlled original PrRUN return, including the R0-to-A-to-stack path. Both
models pass all 192 baseline, repaired and deliberately stale-register cases,
including original-allocation variants: 960 stores and 864 loads match C
descriptors while preserving unrelated register bits and D0/D1. Reports in
`/work/oct28-memory-return` retain source/input hashes and transfer observations.
These are controlled continuation checks, not complete entry reachability,
incoming-register provenance or permission to enable public relocation.

The `hpclang_rpl_code_origins_*` operations compose those descriptors over
caller-owned per-nibble tokens. Assignment snapshots its source, exchange
snapshots both registers, and memory transfers snapshot their input before
updating any destination, including overlapping token arrays. Untouched fields
retain their tokens; scalar constants clear them, while PC captures require
separately established mapping-aware tokens. All register/field bounds are
checked before changes. These are abstract origins, not numeric execution,
pointer classification or a general control-flow interpreter. Callers must stop
or invalidate facts at unmodeled writes and retain all code/mapping dependencies.

`alternate_return.py` composes the original R0.A-to-A.A, DAT1-to-C.A,
A.A-to-DAT1, D1=D1-5, C.A-to-DAT1 segment. Copies and transfers use these C
operations; `hpclang_rpl_code_address_adjust_inspect` decodes the address step.
The fixture checks the resulting D1, replaced carry and unchanged remaining
register/flag/return-stack state, and invalidates D1 origins rather than copying
tokens through arithmetic borrow. Both stack slots
have independently checked addresses and distinct token storage.
Across both models, all 192 controlled return cases pass: 96 follow all five
instructions, carry R0 tokens into the original stack cell, and preserve the
old top's tokens in the adjacent cell; the other 96 do not enter it. The 48
original-allocation variants additionally qualify the new TEMP allocation
through the current C whole-chain visitor, requiring its exact start at the
preceding TEMPTOP plus one and the corresponding new TEMPTOP. They compose
`AD0EX`, `D0=A`, `AR0EX` at `5bc2/5bc5/5bc8` using the C exchange/assignment
operations, then reject any later write to R0 before allocation return, even
if a write preserves its numeric value. The completed object's parsed span
must equal the allocation extent. These qualified R0 tokens feed the return
segment instead of fresh symbolic seeds. Interior/adjacent candidates and
unreadable chain metadata are rejected with query output unchanged (six checks
per allocated case). This covers the exercised no-GC allocation path; it does
not establish every allocator/launcher path or safe execution across native ARM.
The allocation proof's captured instruction, chain and object-span reads are
revalidated by catalog transaction guards before writing: main-RAM dependencies
use mutation IO and ROM dependencies use a distinct read-only mapping. Across
the 32 allocated move attempts, 96 deliberately mismatched witnesses reject
before any memory, entry or register update. The register repair also receives
the full R0 word captured at qualification, rather than rereading it when
constructing the repair. Another 64 cases alter either its address bits or its
non-address bits after qualification; all reject with memory, entry and register
values unchanged. After successful movement, a new
whole-chain query and span parse must find the same-sized allocation and all
object nibbles must match. The 32 baseline/repaired cases retain qualified R0;
the 16 deliberately stale-R0 controls fail the exact-allocation query. These
guards bind the recorded inputs, not unobserved launcher or caller behavior.
Unit tests cover descriptor composition,
overlapping copies, simultaneous exchanges, clearing constants, and unchanged
state on invalid inputs. `/work/oct28-continuous-return/matrix` retains current
hash-bound reports; the earlier three-step and fixed-address-step evidence
remain in `/work/oct28-origins-return` and `/work/oct28-origin-stack`.
Seeding R0 tokens identifies their origin; it does not by itself prove the
incoming value is a valid object, establish the whole caller path, or authorize
movement. The deliberately stale-R0 controls retain that distinction.

### ARM return and address adjustments

`alternate_return.py --arm-return preserve` additionally executes a six-instruction
ARM leaf through the original ARMSYS handler before the controlled relocation
and return checks. It changes ARM r1/r2/r3/r12 and condition flags, preserves the
incoming r0 continuation, and returns with BX LR. The observed boundary supplies
Saturn PC `88c73` in ARM r0 and SAT_CPU in r1. This is the Stock boundary contract,
not an ordinary C return value; stage0's saved r0 has the same role. Both models
pass all eight cursors and three relocation/control modes (48 cases). With
`--arm-return clobber`, a seventh instruction changes ARM r0 to `11`; all 16
cases observe Saturn PC `11` at the next dispatch and stop before executing it.
This 256-case subset includes the preceding 192 cases and 320 pre-write
guard rejections. These leaves establish this boundary behavior, not arbitrary
application side effects, an installed SDK application run, or continuous
launcher-to-application-to-Stock acceptance. By default, the later controlled
return sets up its caller context explicitly.

`--continuous-return` instead retains the actual allocation/ARM boundary state.
Its controlled caller is initialized before allocation; after ARM returns,
the real Saturn registers, flags, circular return stack and ARM SP survive the
catalog operation unchanged except for the explicitly proven PC/R0 repairs.
Execution resumes at the suspended interpreter dispatch, not its entry point.
After the Saturn return, ARM SP must match its boundary value and the pushed
object must still pass the exact TEMP-allocation query (or fail for stale-R0
controls). Both models pass all eight cursors and three modes: 48 additional
cases, for 304 total cases and 480 pre-write guard rejections. This closes the
state-reset gap in this controlled path. The initial caller and ARM leaf remain
test fixtures, and catalog mutation runs on the host at a suspended boundary;
it is not an installed SDK application performing the operation itself.

The address-adjust inspector describes D0/D1 immediate addition/subtraction
(`16n`, `17n`, `18n`, `1cn`) with signed deltas of 1..16. It reads only instruction
nibbles and preserves its output on errors. Execution wraps at 20 bits and
sets carry on overflow/underflow, clearing it otherwise. Consequently both
address-origin and carry facts need updating or invalidation. This descriptor
does not qualify an incoming pointer, resolve aliases or authorize wrapping
across mapping boundaries. Unit checks cover every opcode/immediate, each
truncated/unreadable/malformed nibble and output preservation. The maintained
`address_adjust.py` fixture verifies 1,024 cases per model against the original
interpreter: both registers, both signs, all immediates, eight initial addresses,
both incoming carry values, and unchanged surrounding state. Reports are in
`/work/oct28-address-adjust/{hp49gplus,hp50g}`. The 192 return cases also pass
using this decoder, including 96 five-step origin paths.

`hpclang_rpl_code_origins_adjust` applies the address-origin invalidation in
production code: every valid D0/D1 immediate adjustment clears all five address
tokens, preserving other slots. Invalid registers, zero/out-of-range deltas
and missing inputs fail before writes. Carry facts remain the caller's separate
obligation. The return fixture now calls this operation instead of clearing tags
in Python. The updated matrix in `/work/oct29-origin-adjust/matrix` passes all
304 return cases and 480 pre-write rejections with current source hashes;
sanitized origin/decoder unit tests and ARM compilation/static analysis pass.

## Native root masks and temporary allocations

Native mutation IO accepts an optional parallel `native_root_masks` array.
NULL retains whole-word address semantics; each explicit mask must be
`UINT32_MAX` or `0xfffff`. The latter declares a caller-proven low-20-bit
address and preserves the other bits during movement. Root visitors report the
masked address. Duplicate cell identities must have equal masks and move once;
distinct cells with equal addresses still move independently. Invalid masks or
conflicting duplicate descriptions fail before root callbacks or writes. Keep
root/mask arrays stable and disjoint from writable state. Catalog plans retain
full-word expected values, so high-bit changes still fail guards and overlapping
register repairs coalesce only when both expected and replacement words agree.
This interface carries proven addresses; it does not discover register roots.
The private launch descriptor has an RPL4 extension for these masks. Runtime
services read that field only after checking its version; RPL2/RPL3 descriptors
retain full-word semantics without accessing the extension. Port1 fences work
with RPL3 and RPL4, including the Port1 mutation entry. Whole-word-only paths
retain the earlier descriptor version and a NULL mask array. When bounded
execution analysis identifies an initial A/C register consumed as a jump target,
the HP49g+/HP50g launcher publishes RPL4 with low-20-bit register masks and
whole-word masks for its other roots. That path requires an RPL4-aware runtime;
an older embedded runtime cannot use the extended descriptor.

The production `hpclang_rpl_mutation_find_temp` query now supplies exact TEMP
payload-start lookup; the native return fixture delegates to it rather than
implementing its own allocation matcher. It validates the entire footer chain,
rejects interior/marker/footer addresses, and preserves the output on failure.
A matching newer block cannot mask a malformed or unreadable older footer.
It performs no native writes and proves only allocation bounds; stable mappings,
read-dependency guards, object parsing and execution-use proof remain separate.
The guarded variant, `hpclang_rpl_mutation_find_guarded_temp`, records every
chain-read dependency and preserves the output if recording fails. Partial
observations must be discarded on errors, including NOT_FOUND. The allocation
fixture now uses this production callback path for initial qualification before
building its catalog guards. Reports in `/work/oct29-guarded-temp-query/matrix`
pass 304 cases and 480 pre-write rejections. Unit checks reject every one of the
35 dependency callbacks and all 25 unreadable chain-metadata nibbles without
publishing an extent or performing a native write.

## Dispatch and continuation identity

The reproducible `tests/e2e/code-relocation/dispatch_prefix.py` check accepts
`--state`, `--model` and `--output`, with optional `--through-dispatch`. It compiles
the current C decoders and executes the original ARM Saturn interpreter. The
prefix mode checks entry `351cc` through the comparison boundary `351e8`:
128 controlled-entry cases and eight changed-code controls pass across both
models and both retained-predicate/standard-Stock snapshots. D0/D1 and P restore;
the temporary machine-stack slot contains the scalar type ID (including
address-like `90001`), then clears on pop while seven other slots survive.

The extended mode continues through the true/false branches, native Boolean
writeback and next RPL dispatch. Its 256 cases cover both initial carry values;
16 modified-code controls reject incorrect address restoration or true/false
constants. Only the expected Boolean stack slot may change outside CPU state;
the complete remaining native RAM is compared byte-for-byte. D0 advances five
nibbles to the next thread entry and the interpreter reaches its expected target.
The result binds ROM/RAM, decoder sources/headers, reader and driver hashes.
These are controlled entries after OS setup, with no IRQ, not an unrestricted
caller/startup proof or permission to relocate. The individual D0/D1 checks
retain 4,096 x48 comparisons and 128 saved-ROM instruction checks.

The internal `hpclang_rpl_dispatch_reference_visit_identified` binds a
caller-reviewed schema to exact handler/dependency nibble ranges before
emitting edges. At least one range contains the dispatch entry. Successful
reads of matched code and object fields become commit-guard dependencies;
code mismatches, malformed/unreadable input and callback errors reject without
object edges during identity checking. Expected bytes must be independently
reviewed, and the caller must establish full semantic/callee coverage and a
stable shared mapping. This is neither automatic ROM authentication nor proof
that a matching prefix makes an arbitrary RAM continuation safe.

ASan/UBSan reference tests cover disjoint ranges, byte changes before/after
capture, unavailable/invalid input, dependency failures and metadata bounds.
ARM compilation and static analysis pass. Four retained ROM identity windows
match across HP49g+/HP50g; all 768 single-nibble changes reject before edges.
These windows are inspection extents, not claimed complete handler bodies.
Evidence: `/work/oct28-dispatch-identity/results.json`, reproduced by
`research/oct28-dispatch-identity-native.py`.

Catalog/cache transactions can now revalidate read-only dependencies in
proven-disjoint mappings through the optional `catalog_repairs.guard_reader`.
Main-RAM guards always use the mutation IO; failures never fall back to the
external reader. This accepts ROM identity guards without permitting foreign
edits. Distinct mapping IDs must mean proven physical disjointness, and callers
retain exclusive mapping/data ownership through publication and return.
The internal repairs structure gained an optional final member; rebuild callers.

Twenty focused unit scenarios cover ROM and equal-address disjoint mappings,
changed bytes, unavailable/invalid reads, missing readers, bounds, wrong mapping
IDs and native-guard failures. Every rejection preserves RAM and register words
with zero writes. The full mutation suite passes ASan/UBSan; ARM runtime/caller
compilation, static analysis and the eight repaired-dispatch cases also pass.
This provides commit-time checking, not complete dependency discovery or a
Stock-GC interception mechanism. ARM artifacts: `/work/oct28-mapped-guards/`.

The maintained `dispatch_prefix.py` now uses that identity entry point before
each real interpreter dispatch, with fixed reviewed window bytes rather than
learning expected bytes from its input. All 896 prefix/full/DUP cases across
two models and both snapshot families pass, checking code and object dependency
coverage. All 44 changed-code cases reject with no edges for the mismatched
handler. A separate, explicitly bypassed run retains the 44 causal execution
controls; bypass is forbidden without an injected fault. These counts do not
extend the windows' semantic scope. Current reports and independent count/hash
audit: `/work/oct28-dispatch-identity-integrated/`.

With `--through-dispatch --duplicate-entry`, execution starts at `37258`:
DUP preserves the original stack-top object, consumes one existing stack slot,
and enters the embedded predicate. The C structural decoder's two wrapper
edges and single predicate edge agree with the actual interpreter entry; the
scalar type operand is never emitted as a pointer. Capacity values 1 and 16,
both carry inputs, all eight machine-stack cursors and all P values are covered.
Across both models and both snapshot families, 512 cases and 20 changed-code
controls pass, including a wrong stack-step control. Together with the existing
modes this gives 896 cases and 44 controls. The allocation/GC branch at exhausted
capacity is deliberately outside this result, and remains an open handler
obligation rather than permission for public relocation.

### Stack capacity and moved continuations

Inspection of both retained ROMs identifies the exhausted-capacity dependency:
`05f0f` calls `0679b`, `0613e`, and `067d2` before decrementing the replenished
capacity. The first/last routines save/restore D0, D1, B.A and D.A through
system slots `8076b`, `806f8`, `806f3`, and `80e9b`. The inspected `0613e`
prefix pops its return address into `80fad`, follows the chain rooted at
`806ee`, and writes six-nibble entries at `06184`. Consequently, setting the
synthetic test's capacity to zero is not a valid heap fixture. Exhaustion
coverage requires a coherent Stock heap and continuation roots, with movement
and write-set assertions. These inspection windows establish dependencies,
not complete handler extents or successful GC execution. Reproduction:
`research/oct28-dispatch-capacity-callees.py`; local artifacts:
`/work/oct28-dispatch-capacity-callees/windows.json` and per-model disassembly.

The maintained `tests/e2e/code-relocation/dispatch_capacity.py` runs the
original interpreter with the retained ten-predicate Stock fixture. Invoke it
with `--state <snapshot> --model hp49gplus|hp50g --output <directory>`;
add `--ram-interior` for the unsafe movable-entry contrast. Unicorn is required;
this is a local fixture test, not part of ordinary CI. Reports distinguish
`ROM continuation preserved` from `stale RAM continuation reproduced` and
record input, driver and native-reader hashes. Neither mode claims real
low-memory or public relocation acceptance. IRQs are disabled and caller
machine-stack frames cleared; no allocator or Saturn instruction is stubbed.

The ROM mode forces D.A=0, executes 12,205 Saturn instructions through collection
and DUP, and checks all 20 user values, the duplicated top, A.A/R1.A continuation,
D0 and machine-stack cursor. The return-stack boundary falls from 556530 to
554981; the user objects remain at their original addresses.

The RAM mode models a 32-nibble TEMP DOCSTR envelope with an explicit data-stack
root and a validated footer chain. Collection moves it from 556486 to 554937
and repairs that root, but leaves A.A/R1.A at 556501 instead of 554952. Both
models reproduce this while preserving the original 20 user values. Old payload
bytes remain readable, so reaching the next handler is insufficient proof.
This diagnoses an unsupported Stock execution fixture; it does not establish
a defect in hpclang's caller-proven register repairs for catalog transactions.
Those repairs do not intercept Stock collection. Public movable entries still
require a proven native launch convention or explicit continuation ownership
and repair/pinning. Latest four reports and final SRAM are retained under
`/work/oct28-dispatch-capacity-maintained/{rom,ram}/`.

`dispatch_repaired.py` consumes the RAM contrast SRAM via `--prepared-sram`,
plus `--state`, `--model` and `--output`. The current C catalog-grow transaction
checks both reviewed ROM windows through its mapped read-only guard channel,
then resumes original ROM at `3727d`. `dispatch_identity.py` supplies the same
fixed expected bytes to this test and the identity-bound interpreter test.
Both models reach the expected type comparison after a 16-nibble move when R1
is repaired (with or without A repair). Omitting R1, including repairing A
alone, yields an observed wrong dispatch after seven instructions, not timeout.
The restore instruction overwrites A from R1. Four positive and four negative
execution cases check register bits and the moved data root. Fourteen injected
ROM-read change/unavailable/invalid cases reject before any RAM/register write,
including faults at the final identity byte. Reports retain code/profile/input
hashes. This supplies caller provenance and stops before catalog publication or
Stock return; it is not complete discovery, public registration, or a Stock-GC
repair hook. Results: `/work/oct28-dispatch-repaired-guarded/<model>/results.json`.

## Branch inspection and stack roots

The internal `rpl-code` branch inspector handles caller-proven GOC/GONC,
GOTO/GOSUB, GOLONG/GOSUBL, absolute GOVLNG/GOSBVL and the GOYES operands of register, HST, ST, P and
A/C bit-test instruction boundaries. Its relocation planner
qualifies source and target mappings separately, preserves signed 2/3/4-nibble
displacements and 20-bit address wrap, and rejects split instructions, range
overflow or conversion into a conditional return. Cross-CODE calls are allowed:
the stored native `SETUP` program contains such calls, so an individual CODE
object is not a sufficient ownership boundary. Returned patches retain their
short operand width and old address. The shared reference-edit builder,
validator and RAM replay accept explicit widths of 1–5 nibbles, including mixed
code operands and object pointers. Duplicate identity includes width; overlap
and value bounds use each record's extent. Complete instruction guards and
ownership must remain valid through commit. Predicate operands are checked even
when they do not change. The read-only planner neither discovers all
instructions nor classifies opaque payloads or authorizes catalog movement.
Absolute transfers use five-nibble operands and do not change when only the
instruction moves; target relocation still requires independently qualified
mapping identity.
The PC-exchange inspector describes APCEX/CPCEX as two simultaneous effects:
the old A.A/C.A value supplies the jump target, and the next instruction address
replaces that register field. Its capture descriptor uses NEXT_PC origins;
target provenance and instruction mapping still require separate proof. It
does not push a return-stack cell. `pc_exchange.py` checks the descriptor against
original interpreter execution on both models, including preserved high register
bits, flags and stack state. This gate runs alongside incoming-carry tests in
Stock code-relocation CI. Indirect-transfer provenance and complete execution
coverage remain open.

`hpclang_stage_execution_roots()` follows the existing bounded return/call path
and PC=A/C, A/C=PC and APCEX/CPCEX. It tracks private register values separately
from their initial storage: a capture kills the old value's origin, while an
exchange consumes that value before replacing it. Only consumed original cells
are reported, once each. The walk stops at unknown instructions, invalid reads,
wrapping captures or its 64-instruction limit; inputs and unrelated high digits
remain unchanged. It supplies at most eight stack cells and two masked register
cells. This is partial execution-use discovery, not complete opaque/banked
provenance, operand relocation or public-library authorization. The maintained
`register_roots.py` checks all six register PC operations against original ROM
execution (288 cases/model); the host suite covers use/overwrite paths and faults.
With `--stage1-elf`, the same gate also executes the linked Thumb collector in
Unicorn, checking its actual ABI, root-cell identities, masks, untouched output
slots and input preservation. CI retains the code-relocation stage1 ELF for this
check. This isolates the collector; it does not execute the full stage1/MMU path.
Both host and linked-ARM tests exercise the full ten-root capacity across all
eight return-stack cursors, preserving mixed masks, root order and input values.
The private stack simulation clears each consumed slot like ROM, so a later
underflow cannot revisit a stale return address and invent a register use.
`return_underflow.py` compares nine-pop paths against ROM and the linked ARM
collector for all eight cursors; it stops at the unqualified zero continuation.

`pc_exchange_move.py` adds a controlled catalog-growth contrast using the pinned
Stock caller snapshot (`--state`, `--model`, `--output`). It executes APCEX/CPCEX
and a register return around an actual 16-nibble catalog move, both before and
after the exchange. Repairing the suspended PC and selected register preserves
the trace and unrelated CPU state; omitting either produces an observed stale
dispatch address. The test patches known caller instruction locations and
supplies their provenance explicitly. The launcher scanner must identify the
selected register and its mask from the guarded path before the move. Both four-nibble instruction identities
are guarded through transaction preflight. Changed or invalid values at every
instruction nibble reject without RAM or register writes. It neither discovers arbitrary callers
nor proves that all opaque references in the snapshot are safe to move.
