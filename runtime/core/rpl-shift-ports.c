#include "rpl-shift-ports.h"
#include "rpl-port.h"
#include "rpl-flash-record.h"
#include "rpl-rom-profile.h"
#include "rpl-stock-memory.h"
#include <string.h>
#ifdef HPCLANG_FLASH_RECOVERY
#include "stock-flash.h"
#endif

struct port_scan
{
    const struct hpclang_rpl_reader *reader;
    uint32_t first, end;
    uint32_t toolbox_entry;
    int unresolved;
    uint32_t recovery_number, found_recovery;
#ifdef HPCLANG_FLASH_RECOVERY
    struct hpclang_rpl_flash_service_ranges service;
#endif
};

static int read_field(const struct hpclang_rpl_reader *reader, uint32_t at, unsigned width,
                      uint32_t *out)
{
    uint32_t field = 0;
    for (unsigned i = 0; i < width; ++i) {
        uint8_t nibble;
        if (!reader->read_nibble(reader->context, at + i, &nibble))
            return HPCLANG_RPL_MUTATION_IO;
        if (nibble > 15)
            return HPCLANG_RPL_MUTATION_MALFORMED;
        field |= (uint32_t)nibble << (4u * i);
    }
    *out = field;
    return 0;
}

enum
{
    first_slot = 0x20a,
    factory_bytes = 0x17d70,
    toolbox_bytes = 0x1ab8,
    toolbox_entry_offset = 0x1887
};

struct flash_slice
{
    const struct hpclang_rpl_reader *reader;
    uint32_t first;
};

static int stock_bytes_read(void *context, uint32_t offset, uint8_t *bytes, uint32_t length)
{
    const struct flash_slice *slice = context;
    for (unsigned i = 0; i < length; ++i) {
        uint32_t value;
        if (read_field(slice->reader, slice->first + 2u * (offset + i), 2, &value))
            return HPCLANG_RPL_SPAN_UNAVAILABLE;
        bytes[i] = (uint8_t)value;
    }
    return 0;
}

/* These three Stock libraries (226, 227, 229) precede the user's
 * records. ARMToolbox can be installed later, at a different slot. */
static int flash_start(struct hpclang_rpl_reader *reader, unsigned bank, uint32_t *start)
{
    uint32_t header;
    int result = read_field(reader, 0x200u, 4, &header);
    if (result)
        return result;
    if (header != (0xf0u | ((bank + 8u) << 8u)))
        return HPCLANG_RPL_MUTATION_MALFORMED;
    *start = first_slot;
    if (bank)
        return 0;
    static const uint8_t expected[32] = {0x8a, 0x55, 0x98, 0xa7, 0x2d, 0xe6, 0xb3, 0x9d,
                                         0x3e, 0x38, 0xf5, 0x7e, 0x7a, 0xf1, 0xb9, 0xd5,
                                         0x00, 0x59, 0x42, 0xca, 0xb3, 0x81, 0x7f, 0xb4,
                                         0xf5, 0x90, 0x9d, 0x90, 0x19, 0x03, 0x87, 0x6e};
    uint8_t digest[32];
    struct flash_slice prefix = {reader, first_slot};
    if (hpclang_rpl_rom_digest(stock_bytes_read, &prefix, factory_bytes, digest))
        return HPCLANG_RPL_MUTATION_IO;
    if (!memcmp(digest, expected, sizeof digest))
        *start += 2u * factory_bytes;
    return 0;
}

/* Match the complete live slot, including status and length. Retain the
 * physical address of the reviewed ARM entry for the PrLNK descriptor. */
static int match_toolbox(struct port_scan *scan, unsigned bank, uint32_t slot)
{
    static const uint8_t expected[32] = {0x62, 0x5b, 0xb7, 0x70, 0x95, 0x2f, 0x86, 0xd3,
                                         0xce, 0x05, 0xad, 0x09, 0xed, 0x2f, 0xd0, 0x7c,
                                         0x08, 0x8f, 0xeb, 0x0e, 0x66, 0x12, 0x6e, 0x9d,
                                         0xfb, 0x45, 0x30, 0xf4, 0x86, 0x40, 0x43, 0x67};
    uint8_t digest[32];
    struct flash_slice body = {scan->reader, slot};
    if (hpclang_rpl_rom_digest(stock_bytes_read, &body, toolbox_bytes, digest))
        return HPCLANG_RPL_SPAN_UNAVAILABLE;
    if (memcmp(digest, expected, sizeof digest))
        return 0;
    if (scan->toolbox_entry)
        return HPCLANG_RPL_SPAN_UNSUPPORTED;
    scan->toolbox_entry =
        0x140000u + bank * 0x20000u + (slot - 0x40000u) / 2u + toolbox_entry_offset;
    return 1;
}

static int check_edge(void *context, const struct hpclang_rpl_reference *edge)
{
    struct port_scan *scan = context;
    switch (edge->kind) {
    case HPCLANG_RPL_REFERENCE_INLINE:
    case HPCLANG_RPL_REFERENCE_COMPACT:
        return 0;
    case HPCLANG_RPL_REFERENCE_DIRECT:
    case HPCLANG_RPL_REFERENCE_ACPTR:
    case HPCLANG_RPL_REFERENCE_EXECUTION:
    case HPCLANG_RPL_REFERENCE_ATTACHMENT:
        if (edge->target >= scan->first && edge->target < scan->end)
            return 1;
        break;
    default:
        break;
    }
    /* Keep looking for a definite pin after an unresolved edge. */
    scan->unresolved = 1;
    return 0;
}

static int check_object(struct port_scan *scan, uint32_t address, uint32_t limit)
{
    struct hpclang_rpl_reference_node work[32];
    const struct hpclang_rpl_reference_node root = {address, limit, 0};
    return hpclang_rpl_reference_visit_nested(scan->reader, &root, work, 32, 128, check_edge, scan);
}

static int check_program(void *context, enum hpclang_rpl_library_reference_kind kind,
                         uint32_t field, uint32_t target, uint32_t limit)
{
    (void)kind;
    (void)field;
    /* The library is already unresolved. Still report a known reference
     * inside a configuration or export, even after another opaque program. */
    return check_object(context, target, limit) == 1;
}

/* A closed Flash replacement intent contains physical byte offsets, never
 * Saturn object references. Unlike a purged backup its payload is not RPL.
 * Validate the exact envelope, location, checksum and phase before skipping. */
static int skip_retired_intent(const struct hpclang_rpl_reader *reader, unsigned bank,
                               struct hpclang_rpl_port_cursor *cursor)
{
    uint32_t slot = cursor->address;
    if ((slot & 1u) || cursor->end - slot < 2u * HPCLANG_RPL_FLASH_INTENT_BYTES)
        return 0;
    uint32_t header;
    int result = read_field(reader, slot, 8, &header);
    if (result)
        return result;
    if ((header & 0xf00000ffu) != 0x20000000u)
        return 0;
    uint8_t bytes[HPCLANG_RPL_FLASH_INTENT_BYTES];
    struct flash_slice slice = {reader, slot};
    if (stock_bytes_read(&slice, 0, bytes, sizeof bytes))
        return HPCLANG_RPL_MUTATION_IO;
    struct hpclang_rpl_flash_intent intent;
    enum hpclang_rpl_flash_intent_phase phase;
    uint32_t address = 0x140000u + bank * 0x20000u + (slot - 0x40000u) / 2u;
    if (hpclang_rpl_flash_intent_decode(0x140000u, 0x200000u, address, bytes, sizeof bytes, &intent,
                                        &phase) ||
        phase != HPCLANG_RPL_FLASH_INTENT_RETIRED)
        return HPCLANG_RPL_MUTATION_UNSUPPORTED;
    cursor->address += 2u * sizeof bytes;
    return 1;
}

/* A Stock restart rebuilds the catalog from the ports. Include inactive
 * stored libraries that are absent from the current RAM catalog and ignore
 * tombstones. An earlier CONFIG could see a torn bank or run twice. */
static int check_startup_chain(const struct hpclang_rpl_reader *reader,
                               struct hpclang_rpl_port_cursor cursor, int bank,
                               struct port_scan *scan)
{
    scan->reader = reader;
    struct hpclang_rpl_port_entry entry;
    for (;;) {
        int result = bank < 0 ? hpclang_rpl_port_next(reader, &cursor, &entry)
                              : hpclang_rpl_flash_next(reader, &cursor, &entry);
        if (result < 0)
            return result == HPCLANG_RPL_SPAN_UNAVAILABLE ? HPCLANG_RPL_MUTATION_IO
                                                          : HPCLANG_RPL_MUTATION_UNSUPPORTED;
        if (!result)
            return 0;
        if (entry.prologue != 0x2b40u)
            continue;
        if (entry.library_number == scan->recovery_number) {
            if (bank < 0 || scan->found_recovery)
                return HPCLANG_RPL_MUTATION_BUSY;
            scan->found_recovery = 1;
            continue;
        }
        if (entry.library_number > scan->recovery_number)
            continue;
        uint32_t target, header = entry.address + 14u + 2u * entry.name_length;
        result =
            hpclang_rpl_library_configuration(reader, entry.address, entry.address + entry.span,
                                              header, entry.library_number, &target);
        if (result < 0)
            return result == HPCLANG_RPL_SPAN_UNAVAILABLE ? HPCLANG_RPL_MUTATION_IO
                                                          : HPCLANG_RPL_MUTATION_UNSUPPORTED;
        if (!result)
            continue;
        /* The backed Flash reader has already skipped the digest-verified
         * factory prefix. Accept the supported launcher by full-slot digest. */
        if (bank >= 0 && entry.library_number == 275 && !(entry.address & 1u) &&
            cursor.address - entry.address + 8u == 2u * toolbox_bytes) {
            result = match_toolbox(scan, (unsigned)bank, entry.address - 8u);
            if (result == 1)
                continue;
            if (result == HPCLANG_RPL_SPAN_UNAVAILABLE)
                return HPCLANG_RPL_MUTATION_IO;
        }
        return HPCLANG_RPL_MUTATION_BUSY;
    }
}

static int check_chain(const struct hpclang_rpl_reader *reader,
                       struct hpclang_rpl_port_cursor cursor, int bank, struct port_scan *scan)
{
    struct hpclang_rpl_port_entry entry;
    scan->reader = reader;
    for (;;) {
        if (bank >= 0) {
#ifdef HPCLANG_FLASH_RECOVERY
            /* Never infer ownership from a title, number or hidden status.
             * A verified closed log has no active copy of a RAM reference. */
            if (!(cursor.address & 1u) && cursor.address < cursor.end) {
                uint32_t at =
                    0x140000u + (unsigned)bank * 0x20000u + (cursor.address - 0x40000u) / 2u;
                uint32_t bytes = at == scan->service.library ? scan->service.library_bytes
                                 : at == scan->service.pool  ? scan->service.pool_bytes
                                                             : 0;
                if (bytes && bytes <= (cursor.end - cursor.address) / 2u) {
                    cursor.address += 2u * bytes;
                    continue;
                }
            }
#endif
            int skipped = skip_retired_intent(reader, (unsigned)bank, &cursor);
            if (skipped < 0)
                return skipped;
            if (skipped)
                continue;
        }
        uint32_t slot = cursor.address;
        int result = bank >= 0 ? hpclang_rpl_flash_next_retained(reader, &cursor, &entry)
                               : hpclang_rpl_port_next(reader, &cursor, &entry);
        if (result < 0)
            return result == HPCLANG_RPL_SPAN_UNAVAILABLE ? HPCLANG_RPL_MUTATION_IO
                                                          : HPCLANG_RPL_MUTATION_UNSUPPORTED;
        if (!result)
            return 0;
        if (entry.prologue == 0x2b40u) {
            if (bank >= 0 && entry.library_number == 275 && !(slot & 1u) &&
                cursor.address - slot == 2u * toolbox_bytes) {
                result = match_toolbox(scan, (unsigned)bank, slot);
                if (result == 1)
                    continue;
                if (result < 0)
                    return result == HPCLANG_RPL_SPAN_UNAVAILABLE
                               ? HPCLANG_RPL_MUTATION_IO
                               : HPCLANG_RPL_MUTATION_UNSUPPORTED;
            }
            result = hpclang_rpl_library_data_movable(reader, &entry);
            if (result == 1)
                continue;
            scan->unresolved = 1;
            if (!result)
                result = hpclang_rpl_library_visit_programs(reader, &entry, check_program, scan);
        } else
            result = check_object(scan, entry.value_address, entry.value_span);
        if (result == 1)
            return HPCLANG_RPL_MUTATION_BUSY;
        if (result == HPCLANG_RPL_SPAN_UNAVAILABLE)
            return HPCLANG_RPL_MUTATION_IO;
        if (result)
            scan->unresolved = 1;
    }
}

/* Startup checks only the live library headers. Keep the reference walker
 * out of the link when a resident client never relocates RAM records. */
typedef int (*chain_fn)(const struct hpclang_rpl_reader *, struct hpclang_rpl_port_cursor, int,
                        struct port_scan *);

static int visit_ports(const struct hpclang_rpl_reader *ram, uint32_t port, struct port_scan *scan,
                       chain_fn visit)
{
    int result = visit(ram, (struct hpclang_rpl_port_cursor){port, 0x100000u, 0}, -1, scan);
    scan->reader = NULL;
    if (result)
        return result;

    /* Parse all banked records at their Saturn addresses, including nested
     * directory entries whose traversal needs a separate HOME identity. */
    struct hpclang_rpl_reader source;
    struct hpclang_rpl_banked_backup_view view = {&source, 0x40000u, 0, 0x40000u};
    const struct hpclang_rpl_reader banked = {hpclang_rpl_banked_backup_read, &view};
    if (!hpclang_rpl_stock_port1_reader(&source))
        return HPCLANG_RPL_MUTATION_IO;
    result = visit(&banked, (struct hpclang_rpl_port_cursor){0x40000u, 0x80000u, 0}, -1, scan);
    for (unsigned bank = 0; !result && bank < HPCLANG_RPL_PORT2_BANKS; ++bank) {
        if (!hpclang_rpl_stock_port2_reader(bank, &source)) {
            result = HPCLANG_RPL_MUTATION_IO;
            break;
        }
        uint32_t start;
        result = flash_start(&source, bank, &start);
        if (!result)
            result = visit(&banked, (struct hpclang_rpl_port_cursor){0x40000u + start, 0x80000u, 0},
                           (int)bank, scan);
    }
    /* The visitor only borrows the stack-local bank mapping during traversal. */
    scan->reader = NULL;
    return result;
}

static int check_ports(const struct hpclang_rpl_reader *ram, uint32_t port, struct port_scan scan,
                       uint32_t *toolbox_entry)
{
#ifdef HPCLANG_FLASH_RECOVERY
    /* Failure leaves both ranges empty, retaining ordinary reference checks. */
    (void)hpclang_stock_flash_service_ranges(&scan.service);
#endif
    int result = visit_ports(ram, port, &scan, check_chain);
    if (!result && scan.unresolved)
        return HPCLANG_RPL_MUTATION_UNSUPPORTED;
    if (!result)
        *toolbox_entry = scan.toolbox_entry;
    return result;
}

int hpclang_rpl_shift_check_ports(const struct hpclang_rpl_mutation_io *io, uint32_t first,
                                  int32_t delta, uint32_t *toolbox_entry)
{
    if (!io || !io->read_nibble || !toolbox_entry)
        return HPCLANG_RPL_MUTATION_UNAVAILABLE;
    const struct hpclang_rpl_reader ram = {io->read_nibble, io->context};
    struct port_scan scan = {.first = first};
    uint32_t port;
    int result = read_field(&ram, 0x806f3u, 5, &scan.end);
    if (!result)
        result = read_field(&ram, 0x80716u, 5, &port);
    if (result)
        return result;
    if (!delta || first < 0x80000u || first >= scan.end || (int64_t)first + delta < 0x80000 ||
        port < scan.end || (int64_t)scan.end + delta > port || port > 0xffffbu)
        return HPCLANG_RPL_MUTATION_MALFORMED;
    if (delta < 0)
        scan.first = (uint32_t)((int64_t)first + delta);
    return check_ports(&ram, port, scan, toolbox_entry);
}

int hpclang_rpl_shift_check_records(const struct hpclang_rpl_mutation_io *io, uint32_t first,
                                    uint32_t end, uint32_t *toolbox_entry)
{
    if (!io || !io->read_nibble || !toolbox_entry)
        return HPCLANG_RPL_MUTATION_UNAVAILABLE;
    const struct hpclang_rpl_reader ram = {io->read_nibble, io->context};
    uint32_t port;
    int result = read_field(&ram, 0x80716u, 5, &port);
    if (result)
        return result;
    if (first >= end || port < 0x80000u || port > 0xffffbu ||
        !((first >= 0x40000u && end <= 0x80000u) || (first >= port && end <= 0xffffbu)))
        return HPCLANG_RPL_MUTATION_MALFORMED;
    return check_ports(&ram, port, (struct port_scan){.first = first, .end = end}, toolbox_entry);
}

int hpclang_rpl_startup_check_ports(const struct hpclang_rpl_reader *ram, uint32_t number)
{
    if (!ram || !ram->read_nibble || number < 769 || number > 1791)
        return HPCLANG_RPL_MUTATION_UNSUPPORTED;
    uint32_t port;
    int result = read_field(ram, 0x80716u, 5, &port);
    if (result)
        return result;
    if (port < 0x80000u || port > 0xffffbu)
        return HPCLANG_RPL_MUTATION_MALFORMED;
    struct port_scan scan = {.recovery_number = number};
    return visit_ports(ram, port, &scan, check_startup_chain);
}
