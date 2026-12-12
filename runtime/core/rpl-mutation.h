#ifndef HPCLANG_RUNTIME_RPL_MUTATION_H
#define HPCLANG_RUNTIME_RPL_MUTATION_H

#include <stdint.h>

#include "object-snapshot.h"
#include "rpl-object-span.h"
#include "rpl-reference.h"

#ifdef __cplusplus
extern "C"
{
#endif

    typedef int (*hpclang_rpl_write_nibble_fn)(void *context, uint32_t nibble_address,
                                               uint8_t value);

    /* ERAM-relative interval allocated from free space by this invocation.
     * A zero end means that there is no private suffix. */
    struct hpclang_rpl_port1_tail
    {
        uint32_t first, end;
    };

    struct hpclang_rpl_mutation_io
    {
        /* Production uses an invocation-local writable main-RAM view while
         * interrupts
         * remain masked. Callback backends must keep mappings and
         * contents stable except
         * for these writes; preflight is not rollback
         * for a backend that starts failing
         * after the commit has begun. */
        hpclang_rpl_read_nibble_fn read_nibble;
        hpclang_rpl_write_nibble_fn write_nibble;
        void *context;

        /*
         * Static fences computed by the launcher from hpclang-owned native pages.
         * TEMPOB/RSKTOP may grow only below temp_limit. DSKTOP may grow downward
         * only above user_limit.
         */
        uint32_t temp_limit;
        uint32_t user_limit;
        uint32_t stack_reserve_nibbles;
        /* Repeated ARM-side cell addresses are visited/relocated once.
         * Distinct cells holding equal values remain independent roots. */
        uint32_t **native_roots;
        uint32_t native_root_count;
        /* Optional classic ROM-part table: 3-nibble count, 16-nibble records.
         * Zero disables this model-specific source of native references. */
        uint32_t library_table;
        /* Model-validated nonoverlapping five-nibble display cells below SYSUPD.
         * Addresses, not pointer values; optional for synthetic backends. */
        const uint32_t *display_roots;
        uint32_t display_root_count;
        /* Optional parallel native-root masks: UINT32_MAX (whole word) or
         * 0xfffff (proven low-20-bit address, preserve remaining bits). NULL
         * retains whole-word semantics. Duplicate cells must use equal masks.
         * Caller proves address provenance; masks do not discover pointers.
         * Root/mask arrays must remain stable and disjoint from writable state. */
        const uint32_t *native_root_masks;
        /* Set only for an exclusive, invocation-local Port 1 mapping. */
        struct hpclang_rpl_port1_tail *port1_tail;
        /* Optional preflight for a Port 0 resize across a library. Prove
         * that the entire affected range contains movable records and no
         * library is active or pinned. An incoming backup is mapped at
         * its final address. Keep Stock suspended through commit. */
        int (*check_port0_libraries)(const struct hpclang_rpl_mutation_io *io, uint32_t first,
                                     uint32_t end, struct hpclang_rpl_banked_backup_view *backup);
    };

    enum hpclang_rpl_mutation_result
    {
        HPCLANG_RPL_MUTATION_OK = 0,
        HPCLANG_RPL_MUTATION_UNAVAILABLE = -1,
        HPCLANG_RPL_MUTATION_MALFORMED = -2,
        HPCLANG_RPL_MUTATION_NOSPACE = -3,
        HPCLANG_RPL_MUTATION_LEVEL = -4,
        HPCLANG_RPL_MUTATION_IO = -5,
        HPCLANG_RPL_MUTATION_BUSY = -6,
        HPCLANG_RPL_MUTATION_NOT_FOUND = -7,
        HPCLANG_RPL_MUTATION_DIRECTORY = -8,
        HPCLANG_RPL_MUTATION_UNSUPPORTED = -9,
        HPCLANG_RPL_MUTATION_EXISTS = -10,
        HPCLANG_RPL_MUTATION_NOT_DIRECTORY = -11,
        HPCLANG_RPL_MUTATION_NOT_EMPTY = -12,
        HPCLANG_RPL_MUTATION_NOMEM = -13,
        /* A guarded commit started and did not finish. Native/ARM state may be
         * partially changed; retain ownership, never resume Stock or retry. */
        HPCLANG_RPL_MUTATION_INCOMPLETE = -14
    };

    /* Read-only enumeration of the pointer cells already covered by native
     * relocation: launcher/CPU roots, stacks and supported Stock pointer tables.
     * slot is zero for an ARM-side launcher root. Values may be sentinels,
     * execution positions or metadata, not necessarily object beginnings.
     * HOME attachment fields and model-validated display cells are included.
     * Banked catalog entries and other object-body references need separate
     * traversal. Keep mappings stable and discard partial results on error. */
    typedef int (*hpclang_rpl_root_visit_fn)(void *context, uint32_t slot, uint32_t value);
    int hpclang_rpl_mutation_visit_roots(const struct hpclang_rpl_mutation_io *io,
                                         hpclang_rpl_root_visit_fn visit, void *context);

    enum hpclang_rpl_root_source
    {
        HPCLANG_RPL_ROOT_NATIVE,
        HPCLANG_RPL_ROOT_DATA_STACK,
        HPCLANG_RPL_ROOT_RETURN_STACK,
        HPCLANG_RPL_ROOT_TEMPENV,
        HPCLANG_RPL_ROOT_TOUCHTAB,
        HPCLANG_RPL_ROOT_VGER,
        HPCLANG_RPL_ROOT_SYSTEM,
        HPCLANG_RPL_ROOT_LIBRARY,
        HPCLANG_RPL_ROOT_DISPLAY,
        HPCLANG_RPL_ROOT_ATTACHMENT,
        HPCLANG_RPL_ROOT_LIBRARY_SWITCH
    };

    /* Return BUSY for a direct root in the half-open Saturn address range.
     * Complete the scan so malformed or unreadable later roots still fail.
     * Banked payloads and references inside objects need separate checks. */
    int hpclang_rpl_mutation_check_root_range(const struct hpclang_rpl_mutation_io *io,
                                              uint32_t start, uint32_t end);

    /* The same cells as visit_roots, with their source preserved. Source is
     * provenance, not a type assertion: system/support tables may mix metadata
     * and references, native roots may include saved execution positions, and
     * return-stack values need not point at object prologues. Library cells
     * tagged LIBRARY are main-RAM bindings only; enumerate banked payloads
     * separately. LIBRARY_SWITCH is the nonzero executable switch pointer in
     * the current mapping, before that function selects the payload bank.
     * No source is automatically safe to skip. Same read-only/error contract. */
    typedef int (*hpclang_rpl_root_source_visit_fn)(void *context,
                                                    enum hpclang_rpl_root_source source,
                                                    uint32_t slot, uint32_t value);
    int hpclang_rpl_mutation_visit_root_sources(const struct hpclang_rpl_mutation_io *io,
                                                hpclang_rpl_root_source_visit_fn visit,
                                                void *context);

    /* Report every valid native nibble read while enumerating the same roots,
     * including table heads, lengths and traversal metadata. Repeated reads may
     * repeat dependencies; the caller may coalesce them into bounded guards.
     * Both callbacks are read-only and return zero to continue. Any error
     * invalidates all partial roots/dependencies. No native write callback is
     * forwarded. Keep mappings, IO configuration and ARM-side native_roots
     * unchanged: those host values are not native nibble dependencies. Slot-zero
     * roots still appear through visit and need caller-owned lifetime/guards.
     * This supplies scan dependencies, not complete object-body references or
     * permission to relocate data. */
    typedef int (*hpclang_rpl_root_dependency_fn)(void *context, uint32_t address, uint8_t value);
    int hpclang_rpl_mutation_visit_guarded_roots(const struct hpclang_rpl_mutation_io *io,
                                                 hpclang_rpl_root_source_visit_fn visit,
                                                 hpclang_rpl_root_dependency_fn dependency,
                                                 void *context);

    /* Enumerate TEMP allocation payloads, newest first, after validating the
     * complete footer chain. Payloads can contain private execution data beyond
     * the first typed object's span; these are allocation bounds, not proof of
     * a single object. The callback is read-only and its nonzero result stops
     * traversal. Keep the native memory mapping stable throughout the call. */
    typedef int (*hpclang_rpl_temp_visit_fn)(void *context, uint32_t first, uint32_t nibbles);
    int hpclang_rpl_mutation_visit_temp(const struct hpclang_rpl_mutation_io *io,
                                        hpclang_rpl_temp_visit_fn visit, void *context);

    /* Visit each typed object between the catalog and TEMP in Stock main RAM.
     * The callback receives its address and exact span; keep the mapping stable. */
    int hpclang_rpl_mutation_visit_cache(const struct hpclang_rpl_mutation_io *io,
                                         hpclang_rpl_temp_visit_fn visit, void *context);

    /* Query an exact TEMP payload start after validating the complete chain.
     * Interior addresses, markers and footers return NOT_FOUND. The payload
     * extent is published only on success; errors leave it unchanged. No native
     * writes. Retain stable IO/mappings and guard read dependencies before a
     * later mutation. This proves allocation bounds, not object type, execution
     * provenance or permission to relocate. Output must not alias native state. */
    int hpclang_rpl_mutation_find_temp(const struct hpclang_rpl_mutation_io *io, uint32_t address,
                                       uint32_t *nibbles);

    /* TEMP traversal with observations for every valid nibble read, including
     * both geometry words, the sentinel and every allocation footer in both
     * validation/enumeration passes. Dependency errors propagate unchanged;
     * discard all partial observations/allocations on any failure. Payload
     * bytes are not read or classified. Keep mappings and IO stable, and guard
     * payload traversal separately. No native write callback is forwarded. */
    int hpclang_rpl_mutation_visit_guarded_temp(const struct hpclang_rpl_mutation_io *io,
                                                hpclang_rpl_temp_visit_fn visit,
                                                hpclang_rpl_root_dependency_fn dependency,
                                                void *context);

    /* Visit HOME, TEMP allocations and the objects in the Stock catalog cache.
     * Observe their bounds, TEMP footers, display alignment roots and object parser reads.
     * The node budget applies independently to HOME, each allocation and each cache object.
     * Hold the mapping stable; discard partial observations on any nonzero
     * return. Opaque and execution events require separate classification. */
    int hpclang_rpl_mutation_visit_home_temp_cache(const struct hpclang_rpl_mutation_io *io,
                                                   struct hpclang_rpl_reference_node *workspace,
                                                   uint32_t capacity, uint32_t budget,
                                                   hpclang_rpl_reference_visit_fn visit,
                                                   hpclang_rpl_reference_dependency_fn dependency,
                                                   void *context);

    /* Scratch for one main-RAM root and object scan. Initialize the edit and guard
     * builders before each attempt. The caller owns all buffers until commit.
     * On failure discard both batches; builder errors identify exhausted storage. Native roots are
     * updated by the catalog mover. */
    struct hpclang_rpl_ram_shift_scan
    {
        uint32_t first, end; /* end is read from Stock RSKTOP on each scan. */
        int32_t delta;
        struct hpclang_rpl_reference_edit_builder edits;
        struct hpclang_rpl_reference_guard_builder guards;
        hpclang_rpl_reference_visit_fn resolve;
        void *resolve_context;
    };
    /* Collect data edits for HOME, TEMP and the catalog cache. Resolve each
     * nonzero catalog switch as an EXECUTION edge, even for unattached libraries.
     * Resolver errors propagate unchanged. The scan does not establish coverage
     * of Stock execution state outside these objects and catalog entries. */
    int hpclang_rpl_mutation_collect_ram_shift(const struct hpclang_rpl_mutation_io *io,
                                               struct hpclang_rpl_ram_shift_scan *scan,
                                               struct hpclang_rpl_reference_node *workspace,
                                               uint32_t capacity, uint32_t budget);

    /* Exact lookup with every chain-read dependency observed as above. A
     * dependency callback failure propagates unchanged and preserves nibbles.
     * Discard partial dependencies on any failure, including NOT_FOUND; this
     * records inputs for later preflight, it does not itself retain ownership. */
    int hpclang_rpl_mutation_find_guarded_temp(const struct hpclang_rpl_mutation_io *io,
                                               uint32_t address, uint32_t *nibbles,
                                               hpclang_rpl_root_dependency_fn dependency,
                                               void *context);

    /* Bootstrap-only: turn the native page interval into a rooted opaque
     * TEMPOB block. Pin
     * the compact pre-existing TEMP prefix as well, so Stock
     * GC cannot move the block while
     * ARM executes from it. Extra roots are
     * pushed first, immediately below the incoming
     * data stack. */
    int hpclang_rpl_mutation_pin_arena(const struct hpclang_rpl_mutation_io *io, uint32_t first,
                                       uint32_t end, const uint32_t *extra_roots,
                                       uint32_t extra_count, uint32_t *pinned_cells);

    /*
     * Copy an owned ARM-side snapshot into a new Stock TEMPOB block and push its
     * pointer onto level 1. All expected logical failures are checked before the
     * first mutation. The snapshot is the source of truth across allocation; no
     * borrowed Saturn object address survives the allocation step.
     */
    int hpclang_rpl_mutation_push_snapshot(const struct hpclang_rpl_mutation_io *io,
                                           const struct hpclang_object *object);

    /* Drop count objects after validating the complete request. */
    int hpclang_rpl_mutation_drop(const struct hpclang_rpl_mutation_io *io, uint32_t count);

    /* Validate both levels and accounting before changing any pointer cell. */
    int hpclang_rpl_mutation_reorder(const struct hpclang_rpl_mutation_io *io, int nip);

    /* Push the immutable supported-entry Boolean reference without allocating. */
    int hpclang_rpl_mutation_push_boolean(const struct hpclang_rpl_mutation_io *io, int value);

    /* Return real 0/1 to a UserRPL condition without allocating a TEMPOB object.
     * Caller validates the HP49g+/HP50g Stock ROM real constants and owns the
     * captured RAM mapping throughout. Does not change the public Boolean ABI. */
    int hpclang_rpl_mutation_push_real_boolean(const struct hpclang_rpl_mutation_io *io, int value);

    /*
     * Allocate/copy first, then replace one existing pointer cell. A failure before
     * pointer commit leaves the visible stack unchanged; an unreferenced TEMPOB
     * block may remain for Stock garbage collection after an unexpected I/O fault.
     */
    int hpclang_rpl_mutation_replace(const struct hpclang_rpl_mutation_io *io, uint32_t level,
                                     const struct hpclang_object *object);

    /* Replace one exact-size native value, preserving old live references in
     * TEMPOB before overwrite. The caller validates namespace ownership and
     * maintains its enclosing metadata/checksum. Structural directory/library
     * objects must not be passed as ordinary values. */
    int hpclang_rpl_mutation_overwrite_value(const struct hpclang_rpl_mutation_io *io,
                                             uint32_t address, const struct hpclang_object *object);

    /*
     * Replace an existing non-directory USEROB object from an owned snapshot.
     * Same-size and size-changing writes both preserve live Stock references to
     * the old value through a bounded TEMPOB copy before the named object is
     * overwritten or resized.
     */
    int hpclang_rpl_mutation_store_replace(const struct hpclang_rpl_mutation_io *io,
                                           uint32_t directory, const uint8_t *name,
                                           uint32_t name_length,
                                           const struct hpclang_object *object);

    /*
     * Create one new classic-RPL directory entry. The complete new entry is
     * written into an unreachable USEROB gap first; the directory chain pointer is
     * the final visibility commit. Existing names return EXISTS.
     */
    int hpclang_rpl_mutation_store_create(const struct hpclang_rpl_mutation_io *io,
                                          uint32_t directory, const uint8_t *name,
                                          uint32_t name_length,
                                          const struct hpclang_object *object);

    /*
     * Remove one existing non-directory classic-RPL entry. Live references to the
     * object value are preserved through TEMPOB; references into the entry's
     * structural name/link prefix are rejected.
     */
    int hpclang_rpl_mutation_store_remove(const struct hpclang_rpl_mutation_io *io,
                                          uint32_t directory, const uint8_t *name,
                                          uint32_t name_length);

    /* Explicit directory removal, with cwd/ancestor rejection before writes. */
    int hpclang_rpl_mutation_store_rmdir(const struct hpclang_rpl_mutation_io *io,
                                         uint32_t directory, const uint8_t *name,
                                         uint32_t name_length, int recursive);

    /*
     * Internal USEROB geometry primitive for M7.3f.
     *
     * delta > 0 opens delta nibbles immediately before position by moving the
     * lower USEROB prefix toward lower addresses. delta < 0 removes -delta
     * nibbles immediately before position and closes the gap upward. All known
     * Stock pointer tables and classic-RPL directory relative links are validated
     * before mutation and relocated coherently. A contraction is rejected with
     * BUSY if any Stock-visible pointer still targets the removed interval.
     *
     * This does not create, encode, replace, or remove a named variable by itself;
     * higher-level store code owns the bytes placed into/opened from the gap.
     */
    /* Port-only geometry backend. Caller must validate the complete port chain,
     * record boundaries and library relocation safety before invoking this.
     * Live references into a contraction still return BUSY. */
    int hpclang_rpl_mutation_port0_shift_before(const struct hpclang_rpl_mutation_io *io,
                                                uint32_t position, int32_t delta);

    /* Same caller validation as above; preserve an entire removed record when
     * Stock retains references to it or any of its enclosed values. */
    int hpclang_rpl_mutation_port0_remove_record(const struct hpclang_rpl_mutation_io *io,
                                                 uint32_t address, uint32_t span);

    /* Caller checks for equality and validates both encodings and library movement.
     * Packed bytes must be owned ARM storage and remain stable throughout the transaction. */
    int hpclang_rpl_mutation_port0_replace_record(const struct hpclang_rpl_mutation_io *io,
                                                  uint32_t address, uint32_t old_span,
                                                  const uint8_t *packed, uint32_t new_span);

    int hpclang_rpl_mutation_userob_shift_before(const struct hpclang_rpl_mutation_io *io,
                                                 uint32_t position, int32_t delta);

    /* Insert a 13-nibble HOME record in library-number order, moving the earlier
     * HOME/stack prefix downward while leaving directory objects fixed. Both
     * pointer fields are caller-proven native references in the current mapping
     * (zero is allowed), translated if their target moves. Caller proves library
     * identity, field semantics and relocation safety, retaining mapping/IRQ
     * ownership. This does not register a library or run configuration code.
     * Existing IDs return EXISTS after reading the complete attachment prefix.
     * Publish count last; preflight errors make no writes; commit failure is
     * INCOMPLETE and forbids retry or Stock return, as with detachment below. */
    int hpclang_rpl_mutation_home_attach(const struct hpclang_rpl_mutation_io *io, uint32_t number,
                                         uint32_t first, uint32_t second);

    struct hpclang_rpl_library_attachment_targets;
    /* Check combined RAM demand and plan the HOME move before allocating wrappers. */
    int hpclang_rpl_port1_preflight_attachment(const struct hpclang_rpl_mutation_io *io,
                                               uint32_t number, unsigned missing_tables);
    /* Resolve both wrappers in one cache walk. On input, nonzero wrappers require an
     * exact cache object. On success, missing is a table mask and append is TEMPBOTTOM. */
    int
    hpclang_rpl_port1_find_cache_tables(const struct hpclang_rpl_mutation_io *io,
                                        const struct hpclang_rpl_library_attachment_targets *tables,
                                        uint32_t bank, uint32_t wrappers[2], unsigned *missing,
                                        uint32_t *append);
    /* Attach a registered Port 1 library using its resolved bank-local tables.
     * The caller keeps both mappings and the registration stable, owns each
     * supplied wrapper at a proven cache object boundary (zero discovers a
     * matching wrapper for a present table), and satisfies the HOME
     * relocation contract above. Verify object boundaries and both tables in one
     * cache walk before writing HOME. Absent tables require zero wrapper addresses. */
    int hpclang_rpl_port1_attach_cached(const struct hpclang_rpl_mutation_io *io, uint32_t number,
                                        const struct hpclang_rpl_library_attachment_targets *tables,
                                        uint32_t bank, uint32_t hash_wrapper,
                                        uint32_t message_wrapper);

    /* Internal HOME detachment: remove exactly one matching 13-nibble attachment
     * and publish its count last. Following directory objects keep their addresses;
     * HOME, stack cells and the earlier attachment prefix move upward by 13.
     * Caller retains mapping/IRQ ownership and proves relocation safety beyond
     * the root sources supplied by io. This does not unregister or free the
     * library, execute configuration code, or prove that it is no longer running.
     * Duplicate matching IDs are malformed. Preflight failures make no writes;
     * any commit failure is INCOMPLETE: retain ownership, no retry/Stock return. */
    int hpclang_rpl_mutation_home_detach(const struct hpclang_rpl_mutation_io *io, uint32_t number);

    /* Internal catalog geometry: open one 16-nibble record at position, moving
     * the catalog suffix, metadata, TEMP and RPL return stack upward. Caller
     * must validate the catalog and prove relocation safety of all object
     * contents, including opaque code/binary data and banked references. This
     * only relocates the root sources supplied by io; it is not registration.
     * On success the caller must fill the gap and publish the new catalog count
     * before restoring Stock execution. Mapping/IRQ ownership spans both steps.
     * Preflight failures make no writes; stable backend reads/writes are required
     * during commit, as for the other mutation primitives. */
    int hpclang_rpl_mutation_catalog_grow(const struct hpclang_rpl_mutation_io *io,
                                          uint32_t position);

    struct hpclang_rpl_reference_edit;
    struct hpclang_rpl_reference_guard;
    struct hpclang_rpl_reference_reader;
    /* Caller-proven Saturn address in the low 20 bits of an owned ARM word.
     * expected guards the entire word. The other 12 bits are preserved; a
     * register's separate high word is never accessed. This is not provenance
     * discovery: scalar registers and runtime-owned workspace are not roots. */
    struct hpclang_rpl_register_repair
    {
        uint32_t *word;
        uint32_t expected;
    };

    /* Explicit source-digit repair in an owned, aligned ARM word. expected
     * guards ALL 32 bits; value is the full replacement word and may differ
     * only within mask. The caller derives these edits from proven consumed
     * origins/replacements, not from treating the word itself as a pointer.
     * Normalize aliases to the same word pointer. Masks sharing a word merge
     * only with identical expected words and agreeing overlapping values. */
    struct hpclang_rpl_native_edit
    {
        uint32_t *word;
        uint32_t expected, value, mask;
    };

    struct hpclang_rpl_catalog_repairs
    {
        uint32_t main_mapping;
        const struct hpclang_rpl_reference_edit *edits;
        uint32_t edit_count;
        const struct hpclang_rpl_reference_guard *guards;
        uint32_t guard_count;
        const struct hpclang_rpl_register_repair *registers;
        uint32_t register_count;
        /* Optional reader for read-only guards in proven-disjoint mappings.
         * Main-RAM guards always use io, never this reader. */
        const struct hpclang_rpl_reference_reader *guard_reader;
        const struct hpclang_rpl_native_edit *native_edits;
        uint32_t native_edit_count;
    };

    /* Build the main-RAM object repairs for a catalog or cache move on a stable
     * mapping. Pass a zero-initialized output or a previous result of this call.
     * Replanning releases the old buffers. Any failure leaves the output empty.
     * Execution and opaque edges require a caller-supplied resolver returning a
     * span result. The planner returns mutation results, including IO for unreadable
     * objects and UNSUPPORTED for unresolved references. The caller separately
     * qualifies other mappings and execution state before committing. */
    int hpclang_rpl_mutation_plan_ram_repairs(const struct hpclang_rpl_mutation_io *io,
                                              uint32_t first, int32_t delta,
                                              hpclang_rpl_reference_visit_fn resolve, void *context,
                                              struct hpclang_rpl_catalog_repairs *repairs);
    void hpclang_rpl_mutation_free_ram_repairs(struct hpclang_rpl_catalog_repairs *repairs);

    /* Same geometry/ownership contract as catalog_grow. Merge caller-proven
     * object/code repairs with an immutable snapshot of native root repairs.
     * Exact duplicates and agreeing edits wholly contained in an earlier field
     * coalesce; conflicting or other partial overlaps reject before
     * writes, including conflicts with unchanged roots. Fields are ORIGINAL
     * pre-move addresses, wholly in main RAM; normalized mappings must equal
     * main_mapping. Other physical banks require separate transaction work.
     * Register words must be aligned, owned ARM storage outside moved memory
     * and input arrays. Their low 20 bits use the same main-RAM address mapping;
     * the caller proves that mapping and the continuation's address use. Exact
     * Explicit native source-digit edits obey the same ownership/exclusion
     * contract. They already contain the caller-proven replacement; they are
     * not shifted again. They may span several words using separate entries.
     * Shared-word edits and native roots merge only if expected full words
     * match and overlapping masks agree. Untouched bits remain unchanged.
     * Guards describe unchanged preconditions, not permissions to relocate.
     * Guards outside main_mapping require guard_reader; distinct identities
     * mean caller-proven physical disjointness, not unequal bank numbers.
     * This permits ROM handler identity checks but no writes to other mappings.
     * The reader must be read-only; keep all guarded mappings and bytes stable
     * from preflight through publication/return. No fallback reader may hide a
     * failed or changed main-RAM dependency.
     * Keep input arrays, ARM roots, mappings and memory stable throughout.
     * Allocates temporary ARM heap storage; allocation/preflight failure makes
     * no writes. INCOMPLETE distinguishes a commit failure from those preflight
     * errors: retain ownership, do not return to Stock or retry this non-replayable
     * geometry operation. Complete
     * reference coverage remains the caller's obligation; not public registration. */
    int
    hpclang_rpl_mutation_catalog_grow_repaired(const struct hpclang_rpl_mutation_io *io,
                                               uint32_t position,
                                               const struct hpclang_rpl_catalog_repairs *repairs);

    /* Remove one catalog cell and shift the following metadata, TEMP and return
     * stack down by 16 nibbles. Same caller-proven repairs/ownership and failure
     * contract as growth. Native roots or register repairs targeting the removed
     * cell return BUSY; supplied edit fields in that cell are invalid. Caller
     * proves detachment and absence of live library uses, validates the catalog,
     * then publishes the decremented count before restoring execution. This
     * does not free the library payload or discover its execution references. */
    int
    hpclang_rpl_mutation_catalog_shrink_repaired(const struct hpclang_rpl_mutation_io *io,
                                                 uint32_t position,
                                                 const struct hpclang_rpl_catalog_repairs *repairs);

    /* Internal metadata-cache DOACPTR storage. Same full reference, mapping/IRQ
     * ownership and INCOMPLETE contract as repaired catalog movement. Insert
     * only at the caller's expected TEMPBOTTOM; initialize all 15 nibbles before
     * publishing geometry. Remove only a caller-proven complete object within
     * [catalog end, TEMPBOTTOM), matching prologue, target and switch exactly.
     * Matching bytes do not prove an object boundary or ownership. The caller
     * proves both, detaches all uses, and supplies all surviving field repairs.
     * Roots into a removed object return BUSY. Neither operation changes the
     * catalog count or HOME attachments, invokes the switch, or grants public
     * registration authority. Target/switch are 20-bit Saturn coordinates. */
    /* Insert one or two library-table wrappers with a single arena move. */
    int hpclang_rpl_mutation_insert_cache_tables(const struct hpclang_rpl_mutation_io *io,
                                                 uint32_t position, const uint32_t *targets,
                                                 unsigned count, uint32_t bank,
                                                 const struct hpclang_rpl_catalog_repairs *repairs);
    int hpclang_rpl_mutation_cache_acptr_insert(const struct hpclang_rpl_mutation_io *io,
                                                uint32_t position, uint32_t target,
                                                uint32_t bank_switch,
                                                const struct hpclang_rpl_catalog_repairs *repairs);
    int hpclang_rpl_mutation_plan_cache_acptr(const struct hpclang_rpl_mutation_io *io,
                                              uint32_t target, uint32_t bank, uint32_t *position,
                                              int *cached);
    /* Reuse an existing banked table wrapper, or append at the planned position
     * with the supplied growth repairs. On success position identifies the wrapper. */
    int hpclang_rpl_mutation_ensure_cache_acptr(const struct hpclang_rpl_mutation_io *io,
                                                uint32_t *position, uint32_t target, uint32_t bank,
                                                const struct hpclang_rpl_catalog_repairs *repairs);
    int hpclang_rpl_mutation_cache_acptr_remove(const struct hpclang_rpl_mutation_io *io,
                                                uint32_t position, uint32_t target,
                                                uint32_t bank_switch,
                                                const struct hpclang_rpl_catalog_repairs *repairs);

#ifdef __cplusplus
}
#endif

#endif
