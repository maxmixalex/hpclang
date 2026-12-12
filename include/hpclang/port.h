#ifndef HPCLANG_PORT_H
#define HPCLANG_PORT_H

#include <stdint.h>
#include <hpclang/object.h>

#ifdef __cplusplus
extern "C"
{
#endif

#define HPCLANG_PORT_ENTRY_VERSION 1u
#define HPCLANG_PORT_NAME_CAPACITY 256u
#define HPCLANG_PORT_INFO_VERSION 1u

    enum hpclang_port_medium
    {
        HPCLANG_PORT_ABSENT = 0,
        HPCLANG_PORT_MAIN_RAM = 1,
        HPCLANG_PORT_EXTENDED_RAM = 2,
        HPCLANG_PORT_FLASH = 3
    };

    enum hpclang_port_operation
    {
        HPCLANG_PORT_ENUMERATE = 1u << 0,
        HPCLANG_PORT_READ_BACKUP = 1u << 1,
        HPCLANG_PORT_READ_LIBRARY = 1u << 2,
        HPCLANG_PORT_CREATE_BACKUP = 1u << 3,
        HPCLANG_PORT_REPLACE_BACKUP = 1u << 4,
        HPCLANG_PORT_REMOVE_BACKUP = 1u << 5,
        HPCLANG_PORT_CREATE_LIBRARY = 1u << 6,
        HPCLANG_PORT_RECOVER = 1u << 7,
        HPCLANG_PORT_REMOVE_LIBRARY = 1u << 8,
        HPCLANG_PORT_REPLACE_LIBRARY = 1u << 9,
        HPCLANG_PORT_ATTACH_LIBRARY = 1u << 10,
        HPCLANG_PORT_DETACH_LIBRARY = 1u << 11,
        /* Port 1 replace/remove for self-contained backups and inactive data
         * libraries appended during this launch. Perform edits before writing
         * Stock main RAM or Flash, appending opaque records, or returning.
         * The separate REPLACE and REMOVE bits cover existing records. */
        HPCLANG_PORT_EDIT_NEW_RECORDS = 1u << 12,
        HPCLANG_PORT_REGISTER_LIBRARY = 1u << 13,
        HPCLANG_PORT_UNREGISTER_LIBRARY = 1u << 14
    };

    struct hpclang_port_info
    {
        uint32_t size;
        uint32_t version;
        uint32_t port;
        uint32_t medium;
        uint32_t implemented;
        uint32_t available;
    };

    /* Set size/version before querying. medium describes the native model;
     * implemented lists SDK operations, available additionally checks launch
     * context and required ownership bounds. No hardware access/allocation.
     * Availability does not promise a valid live mapping, free space or safe
     * relocation of every object. Each operation still reports its own errors.
     * A known absent port succeeds with ABSENT and zero operation masks.
     * Unknown models return ENOSYS; invalid index/descriptor returns EINVAL.
     * Failure preserves output; success preserves errno and the caller's size.
     */
    int hpclang_port_query(uint32_t port, struct hpclang_port_info *info);

    enum hpclang_port_entry_kind
    {
        HPCLANG_PORT_BACKUP = 1,
        HPCLANG_PORT_LIBRARY = 2
    };

    struct hpclang_port_iterator;

    struct hpclang_port_entry
    {
        uint32_t size;
        uint32_t version;
        uint32_t kind;
        uint32_t library_number;
        uint32_t name_length;
        uint8_t name[HPCLANG_PORT_NAME_CAPACITY];
    };

    /* Snapshot port metadata. Names/titles are raw calculator bytes, not UTF-8.
     * Libraries are identified by number, backups by exact name. No native
     * addresses are retained by the iterator. Currently classic Stock Port 0
     * and HP49g+/HP50g Stock Port 1/2 reads are implemented; other valid
     * ports/contexts return ENOSYS. This does not
     * imply that the calculator lacks those ports. Indices above 2 return EINVAL.
     * Opening Port 2 reads/enumeration first recovers recognized interrupted
     * Flash writes and replacement intents. This may write recovery metadata;
     * unknown corruption fails before writes. Existing owned snapshots remain
     * valid. Capability queries and reads of an already-open iterator do not
     * initiate recovery. This is not a calculator power-on hook.
     */
    struct hpclang_port_iterator *hpclang_port_iterator_open(uint32_t port);
    /* Initialize entry.size and entry.version. Returns 1/0/-1 for entry/end/error. */
    int hpclang_port_iterator_read(struct hpclang_port_iterator *iterator,
                                   struct hpclang_port_entry *entry);
    void hpclang_port_iterator_close(struct hpclang_port_iterator *iterator);

    /* Return the current Port 1 directory terminator offset in nibbles (zero for
     * an empty port). For packaging tools that need the native append position
     * on HP49g+/HP50g. This read-only snapshot does not reserve space. Returns
     * -1 with ENOSYS for unsupported contexts, EIO on read failure, ENOTSUP
     * for unsupported record encodings or EILSEQ for an invalid directory. */
    int hpclang_port1_append_offset(void);

    /* Copy the value enclosed in a named backup into an owned object. The caller
     * releases it with hpclang_object_release(). Missing names return ENOENT;
     * malformed encodings return EILSEQ, unreadable mappings EIO. */
    struct hpclang_object *hpclang_port_backup_get(uint32_t port, const uint8_t *name,
                                                   uint32_t name_length);

    enum hpclang_library_state
    {
        HPCLANG_LIBRARY_REGISTERED = 1,
        HPCLANG_LIBRARY_HOME_ATTACHED = 2
    };

    /* Inspect the classic Stock catalog and HOME by 12-bit ID. Returns the
     * combined state flags, zero if neither contains the ID, or -1 with
     * EINVAL (ID), ENOSYS (context), EIO (read) or EILSEQ (invalid encoding).
     * Port contents, including banked payloads, are never accessed. */
    int hpclang_library_query(uint32_t library_number);

    /* Return 1 if the catalog points to this RAM port's library, 0 for a
     * missing record, missing registration, or different binding. Port 0 is
     * available on classic Stock and Port 1 on HP49g+/HP50g. Returns -1
     * with EINVAL for invalid port/ID, ENOSYS for unavailable context,
     * ENOTSUP for unknown encoding/selector, EIO or EILSEQ for read/data errors. */
    int hpclang_port_library_is_registered(uint32_t port, uint32_t library_number);

    /* On supported HP49g+/HP50g Stock launches, add an existing Port 0 or
     * Port 1 library to the native catalog. The change is visible immediately.
     * Does not run configuration code or attach to HOME. Returns 0 on success,
     * -1 with errno on failure. ENOENT means no stored copy, EEXIST an
     * occupied ID. Relocation can fail with ENOTSUP (unrecognized ROM,
     * launcher or references), EBUSY (live reference), ENOMEM or ENOSPC. */
    int hpclang_port_library_register(uint32_t port, uint32_t library_number);

    /* Remove the matching catalog binding, preserving the stored object.
     * Detach from HOME first. Port 1 releases unused cached table pointers
     * before removing the binding. Live references can return EBUSY. If a
     * later step fails, a future attachment can rebuild released pointers.
     * Stock may rediscover the stored library during a catalog rebuild.
     * The active ARMToolbox is reserved. */
    int hpclang_port_library_unregister(uint32_t port, uint32_t library_number);

    /* Attach a registered RAM library to HOME. Port 1 reuses cached hash
     * and message wrappers. Creating missing wrappers requires the same
     * relocation checks as registration. A missing binding gives ENOENT.
     * An existing HOME attachment gives EEXIST before allocating wrappers. */
    int hpclang_port_library_attach(uint32_t port, uint32_t library_number);

    /* Detach a registered Port 0 or Port 1 library from HOME, preserving its catalog
     * binding and stored object. ENOENT means the binding or attachment is
     * absent. Other port/context errors follow hpclang_port_library_attach. */
    int hpclang_port_library_detach(uint32_t port, uint32_t library_number);

    struct hpclang_library_info
    {
        uint16_t number;
        uint16_t flags; /* HPCLANG_LIBRARY_REGISTERED and/or HPCLANG_LIBRARY_HOME_ATTACHED */
    };

    /* List distinct classic Stock library IDs in ascending order with their status flags.
     * (NULL, 0) returns the required entry count. Otherwise return the count copied,
     * or -1 with ENOSPC if capacity is too small. On error the array is unchanged.
     * A null array with nonzero capacity is EINVAL. Uses about 1 KiB of temporary heap
     * (ENOMEM on failure). Context and native read errors match hpclang_library_query. */
    int hpclang_library_list(struct hpclang_library_info *entries, uint32_t capacity);

    /* Import one packed classic DOLIB payload (low nibble first, without a
     * transfer-file header). The input contains ceil(nibble_count / 2) bytes.
     * Returns an owned copy after validating the native record and CRC.
     * Failure returns NULL with EINVAL for invalid arguments, EILSEQ for an
     * invalid record or length, or ENOMEM. No calculator context is required. */
    struct hpclang_object *hpclang_port_library_import(const uint8_t *packed,
                                                       uint32_t nibble_count);

    /* Import a complete HPHP49-C transfer file containing one library from
     * memory. Length is in bytes, including the eight-byte header. An odd
     * payload has one zero padding nibble. Returns an owned snapshot with
     * the same validation and failure conventions as the packed importer. */
    struct hpclang_object *hpclang_port_library_import_file(const uint8_t *data, size_t bytes);

    /* Export a library snapshot in the packed format accepted by import. Returns the
     * nibble count, including for a size query (NULL, 0). Capacity is in bytes.
     * The unused high nibble of the last byte is zero. On failure the buffer
     * is unchanged: EINVAL for invalid arguments, EILSEQ for a malformed library
     * and ENOBUFS for insufficient capacity. No calculator context is required. */
    int hpclang_port_library_export(const struct hpclang_object *library, uint8_t *packed,
                                    size_t capacity);

    /* Write a complete HPHP49-C transfer file to memory. Returns the byte
     * count including the header, also for a size query (NULL, 0). Capacity
     * is in bytes. Errors and buffer preservation match the packed exporter. */
    int hpclang_port_library_export_file(const struct hpclang_object *library, uint8_t *data,
                                         size_t capacity);

    /* Read the embedded 12-bit ID of an owned library snapshot without opening
     * a port. Returns -1 with EINVAL for a null or non-library object, or
     * EILSEQ for an invalid record, length or CRC. */
    int hpclang_port_library_number(const struct hpclang_object *library);

    /* Return the title length in calculator bytes, or -1 on error. Pass NULL, 0
     * to query the length. A supplied buffer receives exactly that many bytes,
     * without a string terminator. ENOBUFS leaves a short buffer unchanged.
     * A null buffer with nonzero capacity is EINVAL. Snapshot validation and
     * errors match hpclang_port_library_number. */
    int hpclang_port_library_title(const struct hpclang_object *library, uint8_t *title,
                                   size_t capacity);

    /* Copy a complete library encoding by its 12-bit native library number.
     * This does not attach, install or execute the library. */
    struct hpclang_object *hpclang_port_library_get(uint32_t port, uint32_t library_number);

    /* Store a complete owned library snapshot in classic Stock Port 0 or
     * HP49g+/HP50g Stock Port 1/2. Port 1 requires launcher-proven ERAM ownership
     * bounds and appends without relocating existing records. Its
     * embedded library number identifies it; an existing number in that port
     * returns EEXIST. This does not register, attach or execute the library.
     * Existing port records keep their addresses. Invalid encoding/CRC returns
     * EILSEQ, insufficient native space ENOSPC, and a non-library value EINVAL.
     * Port 2 validates all banks before appending. Enrolled builds can first
     * reclaim a deleted suffix under the same rules as backup creation.
     * Other valid contexts return ENOSYS. The caller retains its snapshot.
     * Port 0 create/replace/remove stop on failure after a native-root change
     * or Saturn write attempt; root snapshot allocation failure returns ENOMEM.
     * An unexpected Port 1 backend failure during record publication stops the
     * runtime with ownership retained; it does not return a recoverable error.
     */
    int hpclang_port_library_create(uint32_t port, const struct hpclang_object *library);

    /* Remove an inactive data library by ID from classic Stock Port 0, or
     * logically remove a library from HP49g+/HP50g Stock Port 2. On Port 0,
     * only supported HP49g+/HP50g launches can move other inactive data
     * libraries. Active IDs and known references block movement (EBUSY).
     * Unsupported tables or movement return ENOTSUP. Port 0 resident
     * launchers cannot edit their own storage. For either port the native
     * catalog and HOME attachment table must both be clear for this
     * ID (EBUSY even if the ID is registered in another port). In Flash the
     * payload stays at its original address. An absent inactive ID
     * returns ENOENT, invalid IDs EINVAL, unsupported ports ENOSYS.
     * This operation preserves other records and does not reclaim Flash.
     * On HP49g+/HP50g Port 1 the same active-ID and missing-ID checks apply.
     * HPCLANG_PORT_REMOVE_LIBRARY covers existing inactive data libraries.
     * Unknown references or unsupported programs give ENOTSUP. */
    int hpclang_port_library_remove(uint32_t port, uint32_t library_number);

    /* Replace an existing library by its embedded ID. Classic Stock Port 0
     * accepts inactive data libraries, including a trailing configuration program
     * made up of inline characters, strings, or standard/extended real and complex
     * literals. Size changes follow the Port 0 removal rules for displaced
     * libraries. HP49g+/HP50g Port 2 uses
     * Flash. The title may change. Registered or HOME-attached IDs return EBUSY. Missing IDs return
     * ENOENT, insufficient erased space for both allocations ENOSPC. In Flash the journal resolves
     * interrupted writes. The old bytes remain until a later eligible reclamation.
     * Stock Port 0 and HP49g+/HP50g Port 1/2
     * accept an identical inactive library without allocating a replacement. On Port 1,
     * HPCLANG_PORT_REPLACE_LIBRARY covers existing data libraries. Known references give
     * EBUSY and insufficient coverage gives ENOTSUP. The caller retains the snapshot. */
    int hpclang_port_library_replace(uint32_t port, const struct hpclang_object *library);

    /* Explicitly finish recognized interrupted Port 2 writes on HP49g+/HP50g.
     * A clean port returns success without programming Flash. Returns 0 or -1
     * with ENOSYS (unsupported context), EILSEQ (invalid Flash state) or EIO
     * (I/O failure). Runs synchronously and performs no sector reclamation. */
    int hpclang_port2_recover(void);

#ifdef HPCLANG_FLASH_RECOVERY
    /* Claim a blank tail after installing this application's matching recovery
     * library in Port 2 and restarting Stock. Run once on HP49g+/HP50g.
     * Returns 0 or -1 with EEXIST for an occupied tail (including a prior
     * enrollment), ENOENT for no registered library, EBUSY for an earlier
     * conflicting CONFIG, ENOMEM for insufficient Stock RAM, ENOSPC for
     * insufficient Flash, ENOSYS for unsupported hardware, EIO or EILSEQ
     * for invalid state.
     * Never use EEXIST as evidence that an enrollment is valid.
     * Enrolled creates and replacements need one 4096-byte scratch buffer
     * in addition to the input. Before publishing a new record, even in
     * erased space, Stock must have room for the recovery library plus
     * 4 KiB (ENOMEM). A conflicting earlier CONFIG or a reference into a
     * region to reclaim gives EBUSY. No suitable space gives ENOSPC. */
    int hpclang_port2_enroll(void);

    /* Permanently disable this enrollment once all writes have settled.
     * This does not remove the library, erase the reservation or free space.
     * A later enroll cannot reuse the occupied slot. Returns 0 or -1 with
     * ENOENT for no active enrollment, EBUSY for pending recovery, ENOSYS
     * for unsupported hardware, EIO for I/O failure or EILSEQ for inconsistent
     * state. On an I/O failure the single-bit release may already be durable. */
    int hpclang_port2_unenroll(void);
#endif

    /* Port 2 access first recovers validated interrupted backups and marked
     * incomplete tails under the same exclusive Flash ownership. Recovery may
     * remain committed even if the requested operation then reports EEXIST,
     * ENOENT or ENOSPC. Unknown corruption and partial libraries are rejected;
     * duplicate replacements are resolved only with a validated durable intent.
     * Reads and enumeration use the same recovery;
     * library creation and all backup mutations also recover before writing. */

    /* Create a new named backup from an owned snapshot. An existing exact name
     * returns EEXIST; insufficient native space returns ENOSPC. Existing port
     * objects remain at their original addresses. Supports classic Stock Port 0
     * and HP49g+/HP50g Stock Port 1/2. Port 1 requires a launcher-provided ERAM
     * ownership boundary; older launchers without it return ENOSYS. A Port 1
     * backend failure before publication returns EIO; a partially published
     * record stops the runtime without cleanup or Stock return. Port 2 uses
     * erased tail space by default. Programs built with hpclang_target_flash_recovery
     * require the matching enrollment. They can also reclaim deleted suffixes
     * outside the library and reservation banks for creates and replacements.
     * Unrecoverable existing Flash data is rejected before writing. Returned
     * Flash IO errors leave the attempted slot absent/deleted; permanently busy or
     * unrepairable hardware retains RAM execution instead of resuming Stock.
     * Enrolled writes can return ENOMEM for a missing 4 KiB scratch buffer
     * or insufficient free Stock RAM, and EBUSY for an earlier CONFIG.
     * Startup recovery requires the enrolled library and enough RAM to run
     * its CONFIG. Check the stored value after an interruption. */
    int hpclang_port_backup_create(uint32_t port, const uint8_t *name, uint32_t name_length,
                                   const struct hpclang_object *value);

    /* Replace an existing backup; missing names return ENOENT. Live
     * calculator references retain the old value on Port 0 and HP49g+/HP50g
     * Stock Port 2. Port 1/2 accept an identical encoded backup without a new
     * allocation. HPCLANG_PORT_REPLACE_BACKUP on Port 1 covers self-contained
     * backups from Stock and earlier launches. Known references from launcher roots, saved Saturn
     * address or return registers, the user stack, TEMP, HOME, the library catalog
     * or other stored objects return EBUSY when they point into a changed or
     * displaced record. Unresolved references give ENOTSUP. On Port 0 a
     * size change or removal can move inactive libraries under the same
     * restrictions as hpclang_port_library_remove.
     * Port 2 normally reserves a 44-byte intent plus the new backup. It
     * writes the intent and new value before marking the old one deleted.
     * With the opt-in service, a final live backup can also be replaced
     * together with any preceding deleted run. The new allocation and end
     * marker must fit in the first reclaimed sector. Other live records
     * stay in place. ENOSPC leaves the old value intact. After interruption,
     * recovery resolves the write to its old or new value. Permanent
     * hardware failure retains RAM execution as with creation.
     * Replacement never creates a missing backup. */
    int hpclang_port_backup_replace(uint32_t port, const uint8_t *name, uint32_t name_length,
                                    const struct hpclang_object *value);
    /* Remove an existing backup; missing names return ENOENT. Supports Port 0
     * and HP49g+/HP50g Stock Port 1/2. On Port 1, HPCLANG_PORT_REMOVE_BACKUP
     * covers existing records with the same reference checks as replacement.
     * Port 0 preserves live references as above.
     * After recovery, Port 2 validates the entire port and clears the selected
     * status: payload and native references stay put; no space is reclaimed.
     * Duplicate matching names or malformed banks return EILSEQ before the
     * requested deletion. An
     * uncertain status write is completed before return; permanent hardware
     * failure retains ownership/RAM execution as with Flash creation. This is
     * not a power-loss guarantee. Owned snapshots remain valid after removal. */
    int hpclang_port_backup_remove(uint32_t port, const uint8_t *name, uint32_t name_length);

#ifdef __cplusplus
}
#endif
#endif
