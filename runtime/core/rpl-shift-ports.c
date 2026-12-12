#include "rpl-shift-ports.h"
#include "rpl-port.h"
#include "rpl-rom-profile.h"
#include "rpl-stock-memory.h"
#include <string.h>

struct port_scan
{
    const struct hpclang_rpl_reader *reader;
    uint32_t first, end;
    int unresolved;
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
    stock_bytes = 0x19828
};

static int stock_bytes_read(void *context, uint32_t offset, uint8_t *bytes, uint32_t length)
{
    for (unsigned i = 0; i < length; ++i) {
        uint32_t value;
        if (read_field(context, first_slot + 2u * (offset + i), 2, &value))
            return HPCLANG_RPL_SPAN_UNAVAILABLE;
        bytes[i] = (uint8_t)value;
    }
    return 0;
}

/* The reviewed HP49g+/50g factory libraries 226, 227, 229 and ARMToolbox
 * 275 occupy Flash bytes [0x140105,0x15992d), including all slot headers.
 * A different prefix goes through the ordinary record checks. */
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
    static const uint8_t expected[32] = {0x9a, 0x94, 0x4c, 0xa4, 0x5f, 0x06, 0xb4, 0x00,
                                         0x6a, 0xf3, 0x14, 0xad, 0xc2, 0x11, 0xec, 0x67,
                                         0x0f, 0xf1, 0x3c, 0x4a, 0xc6, 0x1a, 0xe6, 0x2a,
                                         0xbd, 0xb1, 0x7b, 0xd9, 0xe4, 0x0b, 0x64, 0x44};
    uint8_t digest[32];
    if (hpclang_rpl_rom_digest(stock_bytes_read, reader, stock_bytes, digest))
        return HPCLANG_RPL_MUTATION_IO;
    if (!memcmp(digest, expected, sizeof digest))
        *start += 2u * stock_bytes;
    return 0;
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

static int check_chain(const struct hpclang_rpl_reader *reader,
                       struct hpclang_rpl_port_cursor cursor, int flash, struct port_scan *scan)
{
    struct hpclang_rpl_port_entry entry;
    scan->reader = reader;
    for (;;) {
        uint32_t before = cursor.address;
        int result = flash ? hpclang_rpl_flash_next(reader, &cursor, &entry)
                           : hpclang_rpl_port_next(reader, &cursor, &entry);
        if (result < 0)
            return result == HPCLANG_RPL_SPAN_UNAVAILABLE ? HPCLANG_RPL_MUTATION_IO
                                                          : HPCLANG_RPL_MUTATION_UNSUPPORTED;
        /* A skipped tombstone can retain a referenced payload. */
        if (flash && (result ? entry.address != before + 8u : cursor.address != before))
            scan->unresolved = 1;
        if (!result)
            return 0;
        if (entry.prologue == 0x2b40u) {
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

int hpclang_rpl_shift_check_ports(const struct hpclang_rpl_mutation_io *io, uint32_t first,
                                  int32_t delta)
{
    if (!io || !io->read_nibble)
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
    result = check_chain(&ram, (struct hpclang_rpl_port_cursor){port, 0x100000u, 0}, 0, &scan);
    if (result)
        return result;

    /* Parse all banked records at their Saturn addresses, including nested
     * directory entries whose traversal needs a separate HOME identity. */
    struct hpclang_rpl_reader source;
    struct hpclang_rpl_banked_backup_view view = {&source, 0x40000u, 0, 0x40000u};
    const struct hpclang_rpl_reader banked = {hpclang_rpl_banked_backup_read, &view};
    if (!hpclang_rpl_stock_port1_reader(&source))
        return HPCLANG_RPL_MUTATION_IO;
    result =
        check_chain(&banked, (struct hpclang_rpl_port_cursor){0x40000u, 0x80000u, 0}, 0, &scan);
    for (unsigned bank = 0; !result && bank < HPCLANG_RPL_PORT2_BANKS; ++bank) {
        if (!hpclang_rpl_stock_port2_reader(bank, &source))
            return HPCLANG_RPL_MUTATION_IO;
        uint32_t start;
        result = flash_start(&source, bank, &start);
        if (!result)
            result = check_chain(
                &banked, (struct hpclang_rpl_port_cursor){0x40000u + start, 0x80000u, 0}, 1, &scan);
    }
    return !result && scan.unresolved ? HPCLANG_RPL_MUTATION_UNSUPPORTED : result;
}
