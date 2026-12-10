#ifndef HPCLANG_RUNTIME_RPL_PORT_MUTATION_H
#define HPCLANG_RUNTIME_RPL_PORT_MUTATION_H

#include "rpl-mutation.h"

/* Append to the ERAM chain without moving any existing record. limit is the
 * launcher-proven exclusive nibble boundary before its physical page pool.
 * Body/next-terminator write failure is IO: the old zero prologue still hides
 * the append, although unused bytes may have changed. Once prologue publication
 * is attempted, write failure is INCOMPLETE: retain ownership and do not resume
 * Stock or retry a possibly partially published record. Stable production RAM
 * callbacks must not fail after successful preflight. */
int hpclang_rpl_port1_create_backup(const struct hpclang_rpl_mutation_io *io, uint32_t limit,
                                    const uint8_t *packed, uint32_t span);
/* Same ownership/append contract for a library. Does not register or attach it;
 * duplicate library IDs are rejected independently of their title. */
int hpclang_rpl_port1_create_library(const struct hpclang_rpl_mutation_io *io, uint32_t limit,
                                     const uint8_t *packed, uint32_t span);

/* Read-only reference preflight. The callback must prove no live banked
 * reference targets [start,end), expressed as ERAM-relative nibble offsets.
 * Return a mutation result (OK, BUSY or a read/validation error). The inspected
 * native state and mappings must remain stable through the subsequent commit. */
struct hpclang_rpl_port1_guard
{
    int (*check)(void *context, uint32_t start, uint32_t end);
    void *context;
};

/* Check TEMP payloads and the object cache following the Stock library catalog
 * for references into the ERAM-relative range. A typed reference returns BUSY;
 * an opaque payload leaves coverage unresolved. Keep both mappings stable. */
int hpclang_rpl_port1_check_temp_cache(const struct hpclang_rpl_mutation_io *main_io,
                                       uint32_t first, uint32_t end);

/* Internal ERAM edits require the reference guard; absence is UNAVAILABLE.
 * A nibble-identical backup replacement leaves every reference valid and returns
 * without calling the guard or writing, even with a zero writable prefix.
 * An equal-size change requires ownership through the end of the target.
 * For changes, surviving backups, library configuration programs and the
 * proposed replacement backup are checked for references into
 * the invalidated range before writing. These routines do not relocate banked references. Libraries
 * after the target can move only when they consist of a header and CRC, optionally with an inline
 * array of message strings, and the guard covers the whole shifted tail (including catalog/HOME
 * references). The launcher ownership fence and append commit contract apply. Input/guard/preflight
 * failures do not write. Once the guarded commit begins, a backend read/write failure is
 * INCOMPLETE, not a preflight IO failure. Retain ownership and do not resume Stock or retry:
 * earlier writes may have changed the chain and the reference guard does not provide rollback. */
int hpclang_rpl_port1_replace_backup(const struct hpclang_rpl_mutation_io *io, uint32_t limit,
                                     const uint8_t *packed, uint32_t span,
                                     const struct hpclang_rpl_port1_guard *guard);
int hpclang_rpl_port1_remove_backup(const struct hpclang_rpl_mutation_io *io, uint32_t limit,
                                    const uint8_t *name, uint32_t name_length,
                                    const struct hpclang_rpl_port1_guard *guard);

/* Replace an owned, unregistered and unattached library with a
 * CRC-valid empty or string-message library of the same ID. The title may change length. */
int hpclang_rpl_port1_replace_library(const struct hpclang_rpl_mutation_io *io, uint32_t limit,
                                      uint32_t number, const uint8_t *packed, uint32_t span,
                                      const struct hpclang_rpl_port1_guard *guard);
/* Remove an owned library by 12-bit ID under the same range guard.
 * Caller owns the records and verifies the ID is neither registered nor attached. */
int hpclang_rpl_port1_remove_library(const struct hpclang_rpl_mutation_io *io, uint32_t limit,
                                     uint32_t number, const struct hpclang_rpl_port1_guard *guard);

/* Port0 create/replace/remove track native-root changes and Saturn write
 * attempts. Any subsequent failure is INCOMPLETE: keep ownership and never
 * retry or resume Stock. Errors before either effect retain their original
 * result. Root snapshot allocation can return NOMEM without modifying state.
 * This does not extend the supported reference coverage or provide rollback. */

/* Store a library record without registering or attaching it to the OS.
 * Existing record addresses remain stable; duplicate library IDs are rejected.
 * The caller owns stable packed input, as for backup creation below. */
int hpclang_rpl_port0_create_library(const struct hpclang_rpl_mutation_io *io,
                                     const uint8_t *packed, uint32_t span);

/* Prepend one validated packed backup without moving existing port objects.
 * Duplicate names are rejected. The input is owned ARM memory and must remain
 * stable. Uses the same preflight/commit I/O contract as USEROB mutation. */
int hpclang_rpl_port0_create_backup(const struct hpclang_rpl_mutation_io *io, const uint8_t *packed,
                                    uint32_t span);

/* Replacement preserves references to the complete old backup in TEMP.
 * Size changes preceding any library use the backup-prefix movement path;
 * moving a preceding library still needs the separate library-aware path. */
int hpclang_rpl_port0_replace_backup(const struct hpclang_rpl_mutation_io *io,
                                     const uint8_t *packed, uint32_t span);

int hpclang_rpl_port0_replace_library(const struct hpclang_rpl_mutation_io *io,
                                      const uint8_t *packed, uint32_t span);

/* Internal backup-chain geometry. Validate the complete chain and whole-record
 * boundaries before moving a prefix. Libraries must remain at their original
 * addresses; a caller needing to move one requires the library-aware path.
 * Contraction returns BUSY for live references into removed records. */
int hpclang_rpl_port0_shift_backups(const struct hpclang_rpl_mutation_io *io, uint32_t position,
                                    int32_t delta);

/* Preserve the removed backup and enclosed values for live references.
 * Preceding libraries still require the separate library relocation path. */
int hpclang_rpl_port0_remove_backup(const struct hpclang_rpl_mutation_io *io, const uint8_t *name,
                                    uint32_t name_length);

int hpclang_rpl_port0_remove_library(const struct hpclang_rpl_mutation_io *io, uint32_t number);

struct hpclang_rpl_catalog_insertion;
struct hpclang_rpl_library_binding;
struct hpclang_rpl_library_registration;
/* Locate the current source and catalog slot before collecting relocation repairs.
 * NULL eram selects Port 0. Leave plan unchanged on failure. */
int hpclang_rpl_ram_library_plan_registration(const struct hpclang_rpl_mutation_io *io,
                                              const struct hpclang_rpl_reader *eram,
                                              uint32_t eram_limit, uint32_t number,
                                              struct hpclang_rpl_library_registration *plan);
/* Bind an existing Port 0 library to its catalog entry without executing its
 * configuration or attaching it to HOME. Re-read the actual Port 0 root and
 * complete source/catalog chains, then match the expected source geometry.
 * Port objects must lie above the catalog growth arena and remain stationary.
 * Caller retains exclusive mappings/IRQ ownership and supplies COMPLETE data
 * and execution repairs; this is not a public authorization boundary. Expected
 * plan and repair buffers must remain stable/disjoint from native writes.
 * Preflight errors do not write; INCOMPLETE requires retaining ownership and
 * halting, as for catalog_insert_repaired. No rollback or retry is promised. */
int hpclang_rpl_port0_register_library_repaired(
    const struct hpclang_rpl_mutation_io *io, uint32_t number,
    const struct hpclang_rpl_library_registration *expected,
    const struct hpclang_rpl_catalog_repairs *repairs);
/* Attach a registered, directly mapped Port 0 library using its current hash
 * and message table addresses. Caller retains mapping/IRQ ownership and
 * satisfies the HOME relocation contract. Configuration is not executed. */
int hpclang_rpl_port0_attach_library(const struct hpclang_rpl_mutation_io *io, uint32_t number);
/* Reuse a matching DOACPTR or append at the planned TEMPBOTTOM using the registered
 * library's bank-local table. Missing tables return NOT_FOUND before writes.
 * Caller owns both mappings and supplies cache-growth repairs; on success
 * position is the resolved wrapper address for attachment. Reuse does not
 * grant ownership for reclamation. */
enum hpclang_rpl_library_cache_table
{
    HPCLANG_RPL_LIBRARY_HASH_TABLE = 1,
    HPCLANG_RPL_LIBRARY_MESSAGE_TABLE = 2
};
/* Locate a registered table before collecting relocation repairs. On success
 * position identifies the existing wrapper (cached) or current append position.
 * NOT_FOUND means the registration or requested table is absent. A matching
 * wrapper alone does not grant authority to remove it. */
int hpclang_rpl_port1_plan_library_cache(const struct hpclang_rpl_mutation_io *io,
                                         const struct hpclang_rpl_reader *eram, uint32_t limit,
                                         uint32_t bank, uint32_t number,
                                         enum hpclang_rpl_library_cache_table table,
                                         uint32_t *position, int *cached);
int hpclang_rpl_port1_cache_library_table(const struct hpclang_rpl_mutation_io *io,
                                          const struct hpclang_rpl_reader *eram, uint32_t limit,
                                          uint32_t bank, uint32_t number,
                                          enum hpclang_rpl_library_cache_table table,
                                          uint32_t *position,
                                          const struct hpclang_rpl_catalog_repairs *repairs);
/* Remove an owned cache wrapper before unregistering its library. Position must
 * be a proven cache object boundary. Keep both mappings stable and supply all
 * shrink repairs as for cache_acptr_remove. Recheck the current library, table,
 * wrapper and roots before reclamation; a live root into the wrapper is BUSY. */
int hpclang_rpl_port1_uncache_library_table(const struct hpclang_rpl_mutation_io *io,
                                            const struct hpclang_rpl_reader *eram, uint32_t limit,
                                            uint32_t bank, uint32_t number,
                                            enum hpclang_rpl_library_cache_table table,
                                            uint32_t position,
                                            const struct hpclang_rpl_catalog_repairs *repairs);
/* Plan a single cache growth of 15 or 30 nibbles. The callback leaves Stock
 * unchanged and keeps repair buffers valid until attach returns. The caller
 * owns both mappings. Completed wrappers can be reused if HOME attach fails. */
typedef int (*hpclang_rpl_cache_growth_plan_fn)(void *context, uint32_t position, uint32_t width,
                                                struct hpclang_rpl_catalog_repairs *repairs);
int hpclang_rpl_port1_attach_library_repaired(const struct hpclang_rpl_mutation_io *io,
                                              const struct hpclang_rpl_reader *eram, uint32_t limit,
                                              uint32_t bank, uint32_t number,
                                              hpclang_rpl_cache_growth_plan_fn plan, void *context);

/* Attach a registered Port 1 library through existing cache wrappers. Hold both
 * mappings, IRQ ownership and the wrappers stable through HOME relocation.
 * An absent table requires zero. For a present table, zero requests lookup by
 * target and bank in the current cache. Configuration is not executed. */
int hpclang_rpl_port1_attach_library(const struct hpclang_rpl_mutation_io *io,
                                     const struct hpclang_rpl_reader *eram, uint32_t limit,
                                     uint32_t bank, uint32_t number, uint32_t hash_wrapper,
                                     uint32_t message_wrapper);
/* Same repair, ownership and failure contract as Port 0. The caller supplies
 * a stationary, independently qualified ERAM reader in zero-based nibble
 * coordinates, its exclusive bound, and the ROM-proven ERAM switch entry.
 * The catalog uses the library header in the native 0x40000 bank window. */
int hpclang_rpl_port1_register_library_repaired(
    const struct hpclang_rpl_mutation_io *io, const struct hpclang_rpl_reader *eram,
    uint32_t eram_limit, uint32_t eram_switch, uint32_t number,
    const struct hpclang_rpl_library_registration *expected,
    const struct hpclang_rpl_catalog_repairs *repairs);
/* Internal catalog commit, not public registration authorization. Revalidate
 * the strictly ordered catalog and the expected insertion plan before writes.
 * binding uses FINAL post-move coordinates, independently proven by the caller;
 * its payload, bank selector, flags and execution safety are not inferred here.
 * Caller supplies complete reference repairs and retains mapping/IRQ ownership
 * through growth, record publication and count publication (last). Input objects
 * and backend remain stable throughout. No callbacks/configuration are executed.
 * Preflight errors do not write. Any failure after growth starts is INCOMPLETE:
 * retain ownership, do not resume Stock or retry this non-replayable operation. */
int hpclang_rpl_catalog_insert_repaired(const struct hpclang_rpl_mutation_io *io, uint32_t number,
                                        const struct hpclang_rpl_library_binding *binding,
                                        const struct hpclang_rpl_catalog_insertion *expected,
                                        const struct hpclang_rpl_catalog_repairs *repairs);

struct hpclang_rpl_catalog_removal;
/* Plan against the current Port 0 root (NULL eram, bank zero) or the supplied
 * ERAM mapping. Check HOME before collecting repairs; publish only on success. */
int hpclang_rpl_ram_library_plan_unregistration(const struct hpclang_rpl_mutation_io *io,
                                                const struct hpclang_rpl_reader *eram,
                                                uint32_t limit, uint32_t bank, uint32_t number,
                                                struct hpclang_rpl_catalog_removal *plan);
/* Recheck the stored Port 0/1 library and its catalog binding at commit.
 * Caller retains both mappings, proves the source bounds, and supplies the
 * same ownership, liveness and repair guarantees as catalog_remove_repaired. */
int hpclang_rpl_ram_library_unregister_repaired(const struct hpclang_rpl_mutation_io *io,
                                                const struct hpclang_rpl_reader *eram,
                                                uint32_t limit, uint32_t bank_switch,
                                                uint32_t number,
                                                const struct hpclang_rpl_catalog_removal *expected,
                                                const struct hpclang_rpl_catalog_repairs *repairs);
/* Internal unregister commit. Caller proves the library is detached and unused
 * and supplies all relocation repairs. Revalidate the complete ordered catalog
 * and exact expected binding before contraction. Validate the entire HOME
 * attachment prefix and reject a matching ID as BUSY before writes; this does
 * not establish complete execution liveness. Publish count last. No payload
 * deletion or configuration execution. Ownership and INCOMPLETE handling match
 * insert_repaired; a partial commit must not be retried or resumed in Stock. */
int hpclang_rpl_catalog_remove_repaired(const struct hpclang_rpl_mutation_io *io, uint32_t number,
                                        const struct hpclang_rpl_catalog_removal *expected,
                                        const struct hpclang_rpl_catalog_repairs *repairs);

#endif
