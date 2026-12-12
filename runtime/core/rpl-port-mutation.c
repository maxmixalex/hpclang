#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "rpl-object-store.h"
#include "rpl-port.h"
#include "rpl-port-mutation.h"
#include "rpl-reference.h"

enum port0_operation
{
    PORT0_CREATE_BACKUP,
    PORT0_CREATE_LIBRARY,
    PORT0_REPLACE_BACKUP,
    PORT0_REPLACE_LIBRARY,
    PORT0_REMOVE
};
struct port0_remove_key
{
    const uint8_t *name;
    uint32_t name_length;
    const uint32_t *library_number;
};

static int port0_apply(const struct hpclang_rpl_mutation_io *io, enum port0_operation operation,
                       const uint8_t *packed, uint32_t span, const struct port0_remove_key *key);

struct packed_source
{
    const uint8_t *data;
    uint32_t span;
};

static int read_packed(void *context, uint32_t address, uint8_t *value)
{
    const struct packed_source *source = context;
    if (address >= source->span)
        return 0;
    *value = (source->data[address / 2u] >> ((address & 1u) * 4u)) & 15u;
    return 1;
}

static int parse_error(int result)
{
    return result == HPCLANG_RPL_SPAN_UNAVAILABLE   ? HPCLANG_RPL_MUTATION_IO
           : result == HPCLANG_RPL_SPAN_UNSUPPORTED ? HPCLANG_RPL_MUTATION_UNSUPPORTED
                                                    : HPCLANG_RPL_MUTATION_MALFORMED;
}

struct payload_reference_range
{
    struct hpclang_rpl_reader reader;
    uint32_t first, end;
    int unresolved;
};

static int check_payload_references(void *context, uint32_t address, uint32_t length)
{
    struct payload_reference_range *range = context;
    int result = hpclang_rpl_reference_payload_overlap(&range->reader, address, length,
                                                       range->first, range->end);
    if (result == HPCLANG_RPL_SPAN_UNSUPPORTED) {
        range->unresolved = 1;
        return HPCLANG_RPL_MUTATION_OK;
    }
    if (result < 0)
        return parse_error(result);
    return result ? HPCLANG_RPL_MUTATION_BUSY : HPCLANG_RPL_MUTATION_OK;
}

int hpclang_rpl_port1_check_temp_cache(const struct hpclang_rpl_mutation_io *main_io,
                                       uint32_t first, uint32_t end)
{
    if (!main_io)
        return HPCLANG_RPL_MUTATION_UNAVAILABLE;
    if (first >= end || end > 0x40000u)
        return HPCLANG_RPL_MUTATION_MALFORMED;
    struct payload_reference_range range = {
        {main_io->read_nibble, main_io->context}, 0x40000u + first, 0x40000u + end, 0};
    int result = hpclang_rpl_mutation_visit_temp(main_io, check_payload_references, &range);
    if (!result)
        result = hpclang_rpl_mutation_visit_cache(main_io, check_payload_references, &range);
    return !result && range.unresolved ? HPCLANG_RPL_MUTATION_UNSUPPORTED : result;
}

static int same_record(const struct hpclang_rpl_port_entry *a,
                       const struct hpclang_rpl_port_entry *b)
{
    return a->prologue == b->prologue &&
           (a->prologue == 0x02b40u
                ? a->library_number == b->library_number
                : a->name_length == b->name_length && !memcmp(a->name, b->name, a->name_length));
}

static int check_backup_edges(const struct hpclang_rpl_reader *reader, uint32_t source,
                              uint32_t location, uint32_t span, uint32_t first, uint32_t end);

/* Stock has not run since this space was free. Keep that allocation proof
 * only while every record appended to the suffix is self-contained. The
 * write backend clears it on the first write. Restore it after commit. */
static struct hpclang_rpl_port1_tail port1_append_tail(const struct hpclang_rpl_mutation_io *io,
                                                       const struct hpclang_rpl_reader *input,
                                                       const struct hpclang_rpl_port_entry *added,
                                                       uint32_t start)
{
    const struct hpclang_rpl_port1_tail *tail = io->port1_tail;
    if (!tail || (added->prologue == 0x02b40u
                      ? hpclang_rpl_library_data_movable(input, added) != 1
                      : check_backup_edges(input, 0, start, added->span, 0, 0x40000u) != 0))
        return (struct hpclang_rpl_port1_tail){0};
    uint32_t first = tail->end == start && tail->first < start ? tail->first : start;
    return (struct hpclang_rpl_port1_tail){first, start + added->span};
}

static int port1_append(const struct hpclang_rpl_mutation_io *io, uint32_t limit,
                        const uint8_t *packed, uint32_t span, uint32_t prologue)
{
    if (!io || !io->read_nibble || !io->write_nibble)
        return HPCLANG_RPL_MUTATION_UNAVAILABLE;
    if (!packed || span > 0xfffffu || limit > 0x40000u)
        return HPCLANG_RPL_MUTATION_MALFORMED;
    struct packed_source source = {packed, span};
    const struct hpclang_rpl_reader input = {read_packed, &source};
    struct hpclang_rpl_port_cursor input_cursor = {.end = span};
    struct hpclang_rpl_port_entry added;
    int result = hpclang_rpl_port_next(&input, &input_cursor, &added);
    if (result != 1 || added.prologue != prologue || added.span != span)
        return HPCLANG_RPL_MUTATION_MALFORMED;
    const struct hpclang_rpl_reader reader = {io->read_nibble, io->context};
    struct hpclang_rpl_port_cursor cursor = {0, 0x40000u, 0};
    struct hpclang_rpl_port_entry existing;
    while ((result = hpclang_rpl_port_next(&reader, &cursor, &existing)) > 0) {
        if (same_record(&existing, &added))
            return HPCLANG_RPL_MUTATION_EXISTS;
    }
    if (result < 0)
        return parse_error(result);
    uint32_t start = cursor.address;
    /* Keep the six-nibble terminator/padding expected by the native allocator. */
    if (start > limit || limit - start < span + 6u)
        return HPCLANG_RPL_MUTATION_NOSPACE;
    for (uint32_t i = 0; i < span + 6u; ++i) {
        uint8_t nibble;
        if (!io->read_nibble(io->context, start + i, &nibble))
            return HPCLANG_RPL_MUTATION_IO;
        if (nibble > 15u)
            return HPCLANG_RPL_MUTATION_MALFORMED;
    }
    struct hpclang_rpl_port1_tail next = port1_append_tail(io, &input, &added, start);
    /* Prepare the body and next terminator while the current terminator still
     * hides the append. The stable-mapping commit contract matches Port 0. */
    for (uint32_t i = 5; i < span + 6u; ++i) {
        uint8_t nibble = i < span ? (packed[i / 2u] >> (4u * (i & 1u))) & 15u : 0;
        if (!io->write_nibble(io->context, start + i, nibble))
            return HPCLANG_RPL_MUTATION_IO;
    }
    for (uint32_t i = 0; i < 5; ++i) {
        uint8_t nibble = (packed[i / 2u] >> (4u * (i & 1u))) & 15u;
        if (!io->write_nibble(io->context, start + i, nibble))
            return HPCLANG_RPL_MUTATION_INCOMPLETE;
    }
    if (io->port1_tail)
        *io->port1_tail = next;
    return HPCLANG_RPL_MUTATION_OK;
}

int hpclang_rpl_port1_create_backup(const struct hpclang_rpl_mutation_io *io, uint32_t limit,
                                    const uint8_t *packed, uint32_t span)
{
    return port1_append(io, limit, packed, span, 0x02b62u);
}

int hpclang_rpl_port1_create_library(const struct hpclang_rpl_mutation_io *io, uint32_t limit,
                                     const uint8_t *packed, uint32_t span)
{
    return port1_append(io, limit, packed, span, 0x02b40u);
}

static int check_backup_edges(const struct hpclang_rpl_reader *reader, uint32_t source,
                              uint32_t location, uint32_t span, uint32_t first, uint32_t end)
{
    struct hpclang_rpl_banked_backup_view view = {reader, 0x40000u + location, source, span};
    const struct hpclang_rpl_reader native = {hpclang_rpl_banked_backup_read, &view};
    int overlap = hpclang_rpl_reference_composite_overlap(&native, view.native, 0x2b62u,
                                                          0x40000u + first, 0x40000u + end);
    return overlap < 0 ? parse_error(overlap)
           : overlap   ? HPCLANG_RPL_MUTATION_BUSY
                       : HPCLANG_RPL_MUTATION_OK;
}

static int port1_edit(const struct hpclang_rpl_mutation_io *io, uint32_t limit, const uint8_t *name,
                      uint32_t name_length, const uint32_t *library_id, const uint8_t *packed,
                      uint32_t span, const struct hpclang_rpl_port1_guard *guard)
{
    if (!io || !io->read_nibble || !io->write_nibble || !guard || !guard->check)
        return HPCLANG_RPL_MUTATION_UNAVAILABLE;
    if (limit > 0x40000u || span > 0xfffffu || (!packed && span) || (!name && name_length) ||
        name_length > 255)
        return HPCLANG_RPL_MUTATION_MALFORMED;
    struct hpclang_rpl_port_entry replacement;
    struct packed_source source = {packed, span};
    const struct hpclang_rpl_reader input = {read_packed, &source};
    if (packed) {
        struct hpclang_rpl_port_cursor cursor = {.end = span};
        if (hpclang_rpl_port_next(&input, &cursor, &replacement) != 1 ||
            replacement.prologue != (library_id ? 0x02b40u : 0x02b62u) || replacement.span != span)
            return HPCLANG_RPL_MUTATION_MALFORMED;
        if (library_id && replacement.library_number != *library_id)
            return HPCLANG_RPL_MUTATION_MALFORMED;
        name = replacement.name;
        name_length = replacement.name_length;
    }
    const struct hpclang_rpl_reader reader = {io->read_nibble, io->context};
    struct hpclang_rpl_port_cursor cursor = {0, 0x40000u, 0};
    struct hpclang_rpl_port_entry entry, target = {0};
    int fixed_library = 0;
    int result;
    while ((result = hpclang_rpl_port_next(&reader, &cursor, &entry)) > 0) {
        int library = entry.prologue == 0x02b40u;
        int match = library ? library_id && entry.library_number == *library_id
                            : !library_id && entry.name_length == name_length &&
                                  (!name_length || !memcmp(entry.name, name, name_length));
        /* Only surviving records after a size-changing edit are relocated.
         * The target is discarded and the replacement was validated above. */
        if (library && target.span && span != target.span && !fixed_library) {
            int movable = hpclang_rpl_library_data_movable(&reader, &entry);
            if (movable < 0)
                return parse_error(movable);
            fixed_library = !movable;
        }
        if (match) {
            if (target.span)
                return HPCLANG_RPL_MUTATION_MALFORMED;
            target = entry;
        }
    }
    if (result < 0)
        return parse_error(result);
    if (!target.span)
        return HPCLANG_RPL_MUTATION_NOT_FOUND;
    if (fixed_library)
        return HPCLANG_RPL_MUTATION_UNSUPPORTED;
    uint32_t old_end = cursor.address;
    uint32_t new_end = old_end - target.span + span;
    int identical_record = packed && span == target.span;
    /* An in-place replacement touches only the target. Directory parsing
     * above has already validated the records that stay at their addresses. */
    uint32_t affected_end = target.address + span;
    if (span != target.span) {
        affected_end = (old_end > new_end ? old_end : new_end) + 6u;
        if (affected_end > limit)
            return HPCLANG_RPL_MUTATION_NOSPACE;
    }
    for (uint32_t address = target.address; address < affected_end; ++address) {
        uint8_t nibble;
        if (!io->read_nibble(io->context, address, &nibble))
            return HPCLANG_RPL_MUTATION_IO;
        if (nibble > 15u)
            return HPCLANG_RPL_MUTATION_MALFORMED;
        uint32_t offset = address - target.address;
        if (identical_record && offset < span &&
            nibble != ((packed[offset / 2u] >> (4u * (offset & 1u))) & 15u))
            identical_record = 0;
    }
    if (identical_record)
        return HPCLANG_RPL_MUTATION_OK;
    if (affected_end > limit)
        return HPCLANG_RPL_MUTATION_NOSPACE;
    if (packed && library_id) {
        int movable = hpclang_rpl_library_data_movable(&input, &replacement);
        if (movable != 1)
            return movable ? parse_error(movable) : HPCLANG_RPL_MUTATION_UNSUPPORTED;
    }
    uint32_t from = target.address + target.span;
    uint32_t to = target.address + span;
    /* Same-size replacement invalidates references to the old record only;
     * a size change also moves every following record, up to the terminator. */
    uint32_t invalid_end = to == from ? from : old_end;
    int coverage = guard->check(guard->context, target.address, invalid_end);
    if (coverage == HPCLANG_RPL_MUTATION_BUSY)
        return coverage;
    struct hpclang_rpl_port1_tail next = {0};
    if (io->port1_tail && io->port1_tail->end == old_end &&
        io->port1_tail->first <= target.address && io->port1_tail->first < new_end)
        next = (struct hpclang_rpl_port1_tail){io->port1_tail->first, new_end};
    if (io->port1_tail && io->port1_tail->end && io->port1_tail->end != old_end && !coverage)
        return HPCLANG_RPL_MUTATION_UNSUPPORTED;
    if (target.span != old_end) {
        int overlap = hpclang_rpl_port1_record_overlap(&reader, target.address, invalid_end);
        if (overlap > 0)
            return HPCLANG_RPL_MUTATION_BUSY;
        if (overlap < 0 && (!coverage || coverage == HPCLANG_RPL_MUTATION_UNSUPPORTED))
            coverage = parse_error(overlap);
    }
    if (coverage && coverage != HPCLANG_RPL_MUTATION_UNSUPPORTED)
        return coverage;
    if (packed && !library_id) {
        result = check_backup_edges(&input, 0, target.address, span, target.address, invalid_end);
        if (result)
            return result;
        if (next.end && check_backup_edges(&input, 0, target.address, span, 0, 0x40000u))
            next = (struct hpclang_rpl_port1_tail){0};
    }
    /* An unclassified source still blocks the edit, but a proven alias
     * in another backup can now report the more specific busy result. */
    if (coverage)
        return coverage;
    uint32_t tail = old_end - from + 6u;
    if (to != from) {
        for (uint32_t n = 0; n < tail; ++n) {
            uint32_t offset = to > from ? tail - n - 1u : n;
            uint8_t nibble;
            if (!io->read_nibble(io->context, from + offset, &nibble) ||
                !io->write_nibble(io->context, to + offset, nibble))
                return HPCLANG_RPL_MUTATION_INCOMPLETE;
        }
    }
    for (uint32_t n = 0; n < span; ++n) {
        uint8_t nibble = (packed[n / 2u] >> (4u * (n & 1u))) & 15u;
        if (!io->write_nibble(io->context, target.address + n, nibble))
            return HPCLANG_RPL_MUTATION_INCOMPLETE;
    }
    if (io->port1_tail)
        *io->port1_tail = next;
    return HPCLANG_RPL_MUTATION_OK;
}

int hpclang_rpl_port1_replace_backup(const struct hpclang_rpl_mutation_io *io, uint32_t limit,
                                     const uint8_t *packed, uint32_t span,
                                     const struct hpclang_rpl_port1_guard *guard)
{
    if (!packed)
        return HPCLANG_RPL_MUTATION_MALFORMED;
    return port1_edit(io, limit, NULL, 0, NULL, packed, span, guard);
}

int hpclang_rpl_port1_remove_backup(const struct hpclang_rpl_mutation_io *io, uint32_t limit,
                                    const uint8_t *name, uint32_t name_length,
                                    const struct hpclang_rpl_port1_guard *guard)
{
    return port1_edit(io, limit, name, name_length, NULL, NULL, 0, guard);
}

int hpclang_rpl_port1_replace_library(const struct hpclang_rpl_mutation_io *io, uint32_t limit,
                                      uint32_t number, const uint8_t *packed, uint32_t span,
                                      const struct hpclang_rpl_port1_guard *guard)
{
    if (!packed || number > 0xfffu)
        return HPCLANG_RPL_MUTATION_MALFORMED;
    return port1_edit(io, limit, NULL, 0, &number, packed, span, guard);
}

int hpclang_rpl_port1_remove_library(const struct hpclang_rpl_mutation_io *io, uint32_t limit,
                                     uint32_t number, const struct hpclang_rpl_port1_guard *guard)
{
    if (number > 0xfffu)
        return HPCLANG_RPL_MUTATION_MALFORMED;
    return port1_edit(io, limit, NULL, 0, &number, NULL, 0, guard);
}

static int port_start(const struct hpclang_rpl_mutation_io *io, uint32_t *start)
{
    *start = 0;
    for (uint32_t i = 0; i < 5; ++i) {
        uint8_t nibble;
        if (!io->read_nibble(io->context, 0x80716u + i, &nibble))
            return HPCLANG_RPL_MUTATION_IO;
        if (nibble > 15)
            return HPCLANG_RPL_MUTATION_MALFORMED;
        *start |= (uint32_t)nibble << (4u * i);
    }
    if (*start < 0x80000u || *start > 0xffffbu)
        return HPCLANG_RPL_MUTATION_MALFORMED;
    return HPCLANG_RPL_MUTATION_OK;
}

int hpclang_rpl_port0_shift_backups(const struct hpclang_rpl_mutation_io *io, uint32_t position,
                                    int32_t delta)
{
    if (!io || !io->read_nibble || !io->write_nibble)
        return HPCLANG_RPL_MUTATION_UNAVAILABLE;
    uint32_t start;
    int result = port_start(io, &start);
    if (result)
        return result;
    if (!delta || position < start || position > 0xffffbu)
        return HPCLANG_RPL_MUTATION_MALFORMED;
    uint32_t removed = delta < 0 ? (uint32_t)(-(int64_t)delta) : 0;
    if (removed > position - start)
        return HPCLANG_RPL_MUTATION_MALFORMED;
    uint32_t move_end = position - removed;
    const struct hpclang_rpl_reader reader = {io->read_nibble, io->context};
    struct hpclang_rpl_port_cursor cursor = {start, 0x100000u, 0};
    struct hpclang_rpl_port_entry entry;
    int position_found = position == start;
    int move_end_found = move_end == start;
    int library_affected = 0;
    while ((result = hpclang_rpl_port_next(&reader, &cursor, &entry)) > 0) {
        position_found |= entry.address + entry.span == position;
        move_end_found |= entry.address + entry.span == move_end;
        if (entry.prologue == 0x02b40u && entry.address < position)
            library_affected = 1;
    }
    if (result < 0)
        return parse_error(result);
    if (!position_found || !move_end_found)
        return HPCLANG_RPL_MUTATION_MALFORMED;
    if (library_affected)
        return HPCLANG_RPL_MUTATION_UNSUPPORTED;
    return hpclang_rpl_mutation_port0_shift_before(io, position, delta);
}

static int port0_data_library(const struct hpclang_rpl_reader *reader,
                              const struct hpclang_rpl_port_entry *entry)
{
    int movable = hpclang_rpl_library_data_movable(reader, entry);
    return movable == 1  ? HPCLANG_RPL_MUTATION_OK
           : movable < 0 ? parse_error(movable)
                         : HPCLANG_RPL_MUTATION_UNSUPPORTED;
}

/* Release the directory entries (including their 256-byte names) before the
 * mutation walks and relocates native references on the application stack. */
struct port0_extent
{
    uint32_t address, span, first_library;
};

static __attribute__((noinline)) int find_port0_removal(const struct hpclang_rpl_mutation_io *io,
                                                        const struct port0_remove_key *key,
                                                        struct port0_extent *extent)
{
    if (!io || !io->read_nibble || !io->write_nibble)
        return HPCLANG_RPL_MUTATION_UNAVAILABLE;
    if ((!key->name && key->name_length) || key->name_length > 255 ||
        (key->library_number && *key->library_number > 0xfffu))
        return HPCLANG_RPL_MUTATION_MALFORMED;
    uint32_t start;
    int result = port_start(io, &start);
    if (result)
        return result;
    const struct hpclang_rpl_reader reader = {io->read_nibble, io->context};
    struct hpclang_rpl_port_cursor cursor = {start, 0x100000u, 0};
    struct hpclang_rpl_port_entry entry, target = {0};
    uint32_t first_library = 0x100000u;
    while ((result = hpclang_rpl_port_next(&reader, &cursor, &entry)) > 0) {
        if (entry.prologue == 0x02b40u && first_library == 0x100000u)
            first_library = entry.address;
        int match =
            key->library_number
                ? entry.prologue == 0x02b40u && entry.library_number == *key->library_number
                : entry.prologue == 0x02b62u && entry.name_length == key->name_length &&
                      (!key->name_length || !memcmp(entry.name, key->name, key->name_length));
        if (match) {
            if (target.span)
                return HPCLANG_RPL_MUTATION_MALFORMED;
            target = entry;
        }
    }
    if (result < 0)
        return parse_error(result);
    if (!target.span)
        return HPCLANG_RPL_MUTATION_NOT_FOUND;
    if (key->library_number) {
        result = port0_data_library(&reader, &target);
        if (result)
            return result;
    }
    *extent = (struct port0_extent){target.address, target.span, first_library};
    return HPCLANG_RPL_MUTATION_OK;
}

static int prepend_record(const struct hpclang_rpl_mutation_io *io, const uint8_t *packed,
                          uint32_t span, uint32_t prologue)
{
    if (!io || !io->read_nibble || !io->write_nibble)
        return HPCLANG_RPL_MUTATION_UNAVAILABLE;
    if (!packed || span > 0xfffffu)
        return HPCLANG_RPL_MUTATION_MALFORMED;
    struct packed_source source = {packed, span};
    const struct hpclang_rpl_reader input = {read_packed, &source};
    struct hpclang_rpl_port_cursor input_cursor = {.end = span};
    struct hpclang_rpl_port_entry added;
    int result = hpclang_rpl_port_next(&input, &input_cursor, &added);
    if (result != 1 || added.prologue != prologue || added.span != span)
        return HPCLANG_RPL_MUTATION_MALFORMED;
    uint32_t start;
    result = port_start(io, &start);
    if (result)
        return result;
    const struct hpclang_rpl_reader reader = {io->read_nibble, io->context};
    struct hpclang_rpl_port_cursor cursor = {start, 0x100000u, 0};
    struct hpclang_rpl_port_entry existing;
    while ((result = hpclang_rpl_port_next(&reader, &cursor, &existing)) > 0) {
        if (same_record(&existing, &added))
            return HPCLANG_RPL_MUTATION_EXISTS;
    }
    if (result < 0)
        return parse_error(result);
    uint32_t home, home_span;
    if (hpclang_rpl_store_home_object(&reader, &home) != HPCLANG_RPL_STORE_OK)
        return HPCLANG_RPL_MUTATION_MALFORMED;
    result = hpclang_rpl_object_span(&reader, home, 0x100000u - home, &home_span);
    if (result)
        return parse_error(result);
    if (home + home_span != start)
        return HPCLANG_RPL_MUTATION_MALFORMED;
    if (span > start - 0x80000u)
        return HPCLANG_RPL_MUTATION_NOSPACE;
    uint32_t destination = start - span;
    for (uint32_t i = 0; i < span; ++i) {
        uint8_t nibble;
        if (!io->read_nibble(io->context, destination + i, &nibble))
            return HPCLANG_RPL_MUTATION_IO;
    }
    result = hpclang_rpl_mutation_userob_shift_before(io, start, (int32_t)span);
    if (result)
        return result;
    for (uint32_t i = 0; i < span; ++i) {
        uint8_t nibble = (packed[i / 2u] >> ((i & 1u) * 4u)) & 15u;
        if (!io->write_nibble(io->context, destination + i, nibble))
            return HPCLANG_RPL_MUTATION_IO;
    }
    /* Publish only after the complete record is present. Existing port objects
     * and installed library addresses have not moved. */
    for (uint32_t i = 0; i < 5; ++i)
        if (!io->write_nibble(io->context, 0x80716u + i,
                              (uint8_t)((destination >> (4u * i)) & 15u)))
            return HPCLANG_RPL_MUTATION_IO;
    return HPCLANG_RPL_MUTATION_OK;
}

int hpclang_rpl_port0_create_backup(const struct hpclang_rpl_mutation_io *io, const uint8_t *packed,
                                    uint32_t span)
{
    return port0_apply(io, PORT0_CREATE_BACKUP, packed, span, NULL);
}

int hpclang_rpl_port0_create_library(const struct hpclang_rpl_mutation_io *io,
                                     const uint8_t *packed, uint32_t span)
{
    return port0_apply(io, PORT0_CREATE_LIBRARY, packed, span, NULL);
}

static __attribute__((noinline)) int
find_port0_replacement(const struct hpclang_rpl_mutation_io *io, const uint8_t *packed,
                       uint32_t span, uint32_t prologue, struct port0_extent *extent)
{
    if (!io || !io->read_nibble || !io->write_nibble)
        return HPCLANG_RPL_MUTATION_UNAVAILABLE;
    if (!packed || span > 0xfffffu)
        return HPCLANG_RPL_MUTATION_MALFORMED;
    struct packed_source source = {packed, span};
    const struct hpclang_rpl_reader input = {read_packed, &source};
    struct hpclang_rpl_port_cursor input_cursor = {.end = span};
    struct hpclang_rpl_port_entry replacement;
    int result = hpclang_rpl_port_next(&input, &input_cursor, &replacement);
    if (result != 1 || replacement.prologue != prologue || replacement.span != span)
        return HPCLANG_RPL_MUTATION_MALFORMED;
    uint32_t start;
    result = port_start(io, &start);
    if (result)
        return result;
    const struct hpclang_rpl_reader reader = {io->read_nibble, io->context};
    struct hpclang_rpl_port_cursor cursor = {start, 0x100000u, 0};
    struct hpclang_rpl_port_entry existing, target = {0};
    uint32_t first_library = 0x100000u;
    while ((result = hpclang_rpl_port_next(&reader, &cursor, &existing)) > 0) {
        if (existing.prologue == 0x02b40u && first_library == 0x100000u)
            first_library = existing.address;
        if (same_record(&existing, &replacement)) {
            if (target.span)
                return HPCLANG_RPL_MUTATION_MALFORMED;
            target = existing;
        }
    }
    if (result < 0)
        return parse_error(result);
    if (!target.span)
        return HPCLANG_RPL_MUTATION_NOT_FOUND;
    if (target.span == span) {
        uint32_t i = 0;
        for (; i < span; ++i) {
            uint8_t value;
            if (!io->read_nibble(io->context, target.address + i, &value))
                return HPCLANG_RPL_MUTATION_IO;
            if (value != ((packed[i / 2] >> (4 * (i & 1))) & 15))
                break;
        }
        if (i == span) {
            /* An exact reinstall needs no commit or relocation checks. */
            *extent = (struct port0_extent){0};
            return HPCLANG_RPL_MUTATION_OK;
        }
    }
    if (prologue == 0x02b40u) {
        result = port0_data_library(&input, &replacement);
        if (result)
            return result;
        result = port0_data_library(&reader, &target);
        if (result)
            return result;
    }
    *extent = (struct port0_extent){target.address, target.span, first_library};
    return HPCLANG_RPL_MUTATION_OK;
}

static int require_library_detached(const struct hpclang_rpl_mutation_io *io,
                                    const struct hpclang_rpl_reader *reader, uint32_t number)
{
    uint32_t home = 0;
    for (unsigned i = 0; i < 5; ++i) {
        uint8_t nibble;
        if (!io->read_nibble(io->context, 0x80711u + i, &nibble))
            return HPCLANG_RPL_MUTATION_IO;
        if (nibble > 15)
            return HPCLANG_RPL_MUTATION_MALFORMED;
        home |= (uint32_t)nibble << (4 * i);
    }
    int result = hpclang_rpl_home_library_attached(reader, home, 0x100000u - home, number);
    return result == 1 ? HPCLANG_RPL_MUTATION_BUSY : result ? parse_error(result) : 0;
}

int hpclang_rpl_ram_library_plan_unregistration(const struct hpclang_rpl_mutation_io *io,
                                                const struct hpclang_rpl_reader *eram,
                                                uint32_t limit, uint32_t bank, uint32_t number,
                                                struct hpclang_rpl_catalog_removal *plan)
{
    if (!io || !io->read_nibble || !plan || (eram && !eram->read_nibble))
        return HPCLANG_RPL_MUTATION_UNAVAILABLE;
    if (io->library_table < 0x80000u || io->library_table > 0xffffdu || number > 0xfffu ||
        (eram ? (!limit || limit > 0x40000u || !bank || bank > 0xfffffu) : bank != 0))
        return HPCLANG_RPL_MUTATION_MALFORMED;
    uint32_t first = 0;
    if (!eram) {
        int result = port_start(io, &first);
        if (result)
            return result;
        limit = 0x100000u;
    }
    const struct hpclang_rpl_reader reader = {io->read_nibble, io->context};
    struct hpclang_rpl_catalog_removal candidate;
    int result = hpclang_rpl_ram_library_removal_plan(
        eram ? eram : &reader, first, limit, bank, &reader, io->library_table,
        0x100000u - io->library_table, number, &candidate);
    if (result != 1)
        return result ? parse_error(result) : HPCLANG_RPL_MUTATION_NOT_FOUND;
    result = require_library_detached(io, &reader, number);
    if (!result)
        *plan = candidate;
    return result;
}

static int commit_catalog_removal(const struct hpclang_rpl_mutation_io *io,
                                  const struct hpclang_rpl_catalog_removal *plan,
                                  const struct hpclang_rpl_catalog_removal *expected,
                                  const struct hpclang_rpl_catalog_repairs *repairs)
{
    if (plan->slot != expected->slot || plan->end != expected->end ||
        plan->count != expected->count || plan->binding.address != expected->binding.address ||
        plan->binding.bank_switch != expected->binding.bank_switch ||
        plan->binding.flags != expected->binding.flags)
        return HPCLANG_RPL_MUTATION_MALFORMED;
    int result = hpclang_rpl_mutation_catalog_shrink_repaired(io, plan->slot, repairs);
    if (result)
        return result;
    for (unsigned nibble = 0; nibble < 3; ++nibble)
        if (!io->write_nibble(io->context, io->library_table + nibble,
                              ((plan->count - 1) >> (4 * nibble)) & 15))
            return HPCLANG_RPL_MUTATION_INCOMPLETE;
    return HPCLANG_RPL_MUTATION_OK;
}

int hpclang_rpl_catalog_remove_repaired(const struct hpclang_rpl_mutation_io *io, uint32_t number,
                                        const struct hpclang_rpl_catalog_removal *expected,
                                        const struct hpclang_rpl_catalog_repairs *repairs)
{
    if (!io || !io->read_nibble || !io->write_nibble || !expected)
        return HPCLANG_RPL_MUTATION_UNAVAILABLE;
    if (io->library_table < 0x80000u || io->library_table > 0xffffdu)
        return HPCLANG_RPL_MUTATION_MALFORMED;
    const struct hpclang_rpl_reader reader = {io->read_nibble, io->context};
    struct hpclang_rpl_catalog_removal plan;
    int result = hpclang_rpl_catalog_plan_remove(&reader, io->library_table,
                                                 0x100000u - io->library_table, number, &plan);
    if (result != 1)
        return result ? parse_error(result) : HPCLANG_RPL_MUTATION_NOT_FOUND;
    result = require_library_detached(io, &reader, number);
    return result ? result : commit_catalog_removal(io, &plan, expected, repairs);
}

int hpclang_rpl_ram_library_unregister_repaired(const struct hpclang_rpl_mutation_io *io,
                                                const struct hpclang_rpl_reader *eram,
                                                uint32_t limit, uint32_t bank_switch,
                                                uint32_t number,
                                                const struct hpclang_rpl_catalog_removal *expected,
                                                const struct hpclang_rpl_catalog_repairs *repairs)
{
    if (!io || !io->write_nibble || !expected)
        return HPCLANG_RPL_MUTATION_UNAVAILABLE;
    struct hpclang_rpl_catalog_removal plan;
    int result =
        hpclang_rpl_ram_library_plan_unregistration(io, eram, limit, bank_switch, number, &plan);
    return result ? result : commit_catalog_removal(io, &plan, expected, repairs);
}

int hpclang_rpl_catalog_insert_repaired(const struct hpclang_rpl_mutation_io *io, uint32_t number,
                                        const struct hpclang_rpl_library_binding *binding,
                                        const struct hpclang_rpl_catalog_insertion *expected,
                                        const struct hpclang_rpl_catalog_repairs *repairs)
{
    if (!io || !io->read_nibble || !io->write_nibble || !binding || !expected)
        return HPCLANG_RPL_MUTATION_UNAVAILABLE;
    const struct hpclang_rpl_library_binding added = *binding;
    if (io->library_table < 0x80000 || io->library_table > 0xffffd || !added.address ||
        added.address > 0xfffff || added.bank_switch > 0xfffff || added.flags > 0xfff)
        return HPCLANG_RPL_MUTATION_MALFORMED;
    const struct hpclang_rpl_reader reader = {io->read_nibble, io->context};
    struct hpclang_rpl_catalog_insertion plan;
    int result = hpclang_rpl_catalog_plan_insert(&reader, io->library_table,
                                                 0x100000 - io->library_table, number, &plan);
    if (result != 1)
        return result ? parse_error(result) : HPCLANG_RPL_MUTATION_EXISTS;
    if (plan.slot != expected->slot || plan.end != expected->end || plan.count != expected->count)
        return HPCLANG_RPL_MUTATION_MALFORMED;
    result = hpclang_rpl_mutation_catalog_grow_repaired(io, plan.slot, repairs);
    if (result)
        return result;
    const uint32_t values[] = {number, added.address, added.bank_switch, added.flags,
                               plan.count + 1};
    const uint32_t widths[] = {3, 5, 5, 3, 3};
    uint32_t at = plan.slot;
    for (unsigned field = 0; field < 5; ++field) {
        if (field == 4)
            at = io->library_table;
        for (unsigned nibble = 0; nibble < widths[field]; ++nibble)
            if (!io->write_nibble(io->context, at++, (values[field] >> (4 * nibble)) & 15))
                return HPCLANG_RPL_MUTATION_INCOMPLETE;
    }
    return HPCLANG_RPL_MUTATION_OK;
}

int hpclang_rpl_ram_library_plan_registration(const struct hpclang_rpl_mutation_io *io,
                                              const struct hpclang_rpl_reader *eram,
                                              uint32_t eram_limit, uint32_t number,
                                              struct hpclang_rpl_library_registration *plan)
{
    if (!io || !io->read_nibble || !plan || (eram && !eram->read_nibble))
        return HPCLANG_RPL_MUTATION_UNAVAILABLE;
    if (eram && (!eram_limit || eram_limit > 0x40000u))
        return HPCLANG_RPL_MUTATION_MALFORMED;
    if (io->library_table < 0x80000u || io->library_table > 0xffffdu || number > 0xfffu)
        return HPCLANG_RPL_MUTATION_MALFORMED;
    uint32_t port = 0, arena_end = 0;
    for (unsigned i = 0; i < 5; ++i) {
        uint8_t a, b;
        if (!io->read_nibble(io->context, 0x80716u + i, &a) ||
            !io->read_nibble(io->context, 0x806f3u + i, &b))
            return HPCLANG_RPL_MUTATION_IO;
        if (a > 15 || b > 15)
            return HPCLANG_RPL_MUTATION_MALFORMED;
        port |= (uint32_t)a << (4 * i);
        arena_end |= (uint32_t)b << (4 * i);
    }
    /* A catalog record occupies 16 nibbles. Keep the entire destination
     * interval below the first stationary port record, including its header. */
    if (port < 0x80000u || arena_end < io->library_table || port < arena_end)
        return HPCLANG_RPL_MUTATION_MALFORMED;
    const struct hpclang_rpl_reader reader = {io->read_nibble, io->context};
    struct hpclang_rpl_library_registration candidate;
    int result = hpclang_rpl_library_registration_plan(
        eram ? eram : &reader, eram ? 0u : port, eram ? eram_limit : 0x100000u, &reader,
        io->library_table, 0x100000u - io->library_table, number, &candidate);
    if (result != 1)
        return result == 0   ? HPCLANG_RPL_MUTATION_NOT_FOUND
               : result == 2 ? HPCLANG_RPL_MUTATION_EXISTS
                             : parse_error(result);
    if (port - arena_end < 16u)
        return HPCLANG_RPL_MUTATION_NOSPACE;
    *plan = candidate;
    return HPCLANG_RPL_MUTATION_OK;
}

static int register_ram_library(const struct hpclang_rpl_mutation_io *io,
                                const struct hpclang_rpl_reader *eram, uint32_t eram_limit,
                                uint32_t eram_switch, uint32_t number,
                                const struct hpclang_rpl_library_registration *expected,
                                const struct hpclang_rpl_catalog_repairs *repairs)
{
    if (!io || !io->read_nibble || !io->write_nibble || !expected)
        return HPCLANG_RPL_MUTATION_UNAVAILABLE;
    struct hpclang_rpl_library_registration plan;
    int result = hpclang_rpl_ram_library_plan_registration(io, eram, eram_limit, number, &plan);
    if (result)
        return result;
    const struct hpclang_rpl_port_entry *a = &plan.source, *b = &expected->source;
    if (plan.header != expected->header || a->address != b->address || a->span != b->span ||
        a->prologue != b->prologue || a->value_address != b->value_address ||
        a->value_span != b->value_span || a->library_number != b->library_number ||
        a->name_length != b->name_length || memcmp(a->name, b->name, a->name_length) ||
        plan.insertion.slot != expected->insertion.slot ||
        plan.insertion.end != expected->insertion.end ||
        plan.insertion.count != expected->insertion.count)
        return HPCLANG_RPL_MUTATION_MALFORMED;
    /* Catalog growth moves neither Port 0 above the arena nor the ERAM bank. */
    const struct hpclang_rpl_library_binding binding = {plan.header + (eram ? 0x40000u : 0u),
                                                        eram_switch, 0};
    return hpclang_rpl_catalog_insert_repaired(io, number, &binding, &plan.insertion, repairs);
}

int hpclang_rpl_port0_attach_library(const struct hpclang_rpl_mutation_io *io, uint32_t number)
{
    if (!io || !io->read_nibble || !io->write_nibble)
        return HPCLANG_RPL_MUTATION_UNAVAILABLE;
    if (io->library_table < 0x80000u || io->library_table > 0xffffdu || number > 0xfffu)
        return HPCLANG_RPL_MUTATION_MALFORMED;
    uint32_t port;
    int result = port_start(io, &port);
    if (result)
        return result;
    const struct hpclang_rpl_reader reader = {io->read_nibble, io->context};
    struct hpclang_rpl_library_attachment_targets tables;
    result = hpclang_rpl_ram_library_attachment_targets(
        &reader, port, 0x100000u, 0, &reader, io->library_table, 0x100000u - io->library_table,
        number, &tables);
    if (result != 1)
        return result ? parse_error(result) : HPCLANG_RPL_MUTATION_NOT_FOUND;
    return hpclang_rpl_mutation_home_attach(io, number, tables.hash, tables.messages);
}

static int port1_attachment_targets(const struct hpclang_rpl_mutation_io *io,
                                    const struct hpclang_rpl_reader *eram, uint32_t limit,
                                    uint32_t bank, uint32_t number,
                                    struct hpclang_rpl_library_attachment_targets *tables)
{
    if (!io || !io->read_nibble || !io->write_nibble || !eram || !eram->read_nibble)
        return HPCLANG_RPL_MUTATION_UNAVAILABLE;
    if (io->library_table < 0x80000u || io->library_table > 0xffffdu || !limit ||
        limit > 0x40000u || !bank || bank > 0xfffffu || number > 0xfffu)
        return HPCLANG_RPL_MUTATION_MALFORMED;
    const struct hpclang_rpl_reader catalog = {io->read_nibble, io->context};
    int result = hpclang_rpl_ram_library_attachment_targets(
        eram, 0, limit, bank, &catalog, io->library_table, 0x100000u - io->library_table, number,
        tables);
    if (result != 1)
        return result ? parse_error(result) : HPCLANG_RPL_MUTATION_NOT_FOUND;
    return HPCLANG_RPL_MUTATION_OK;
}

static int port1_cache_target(const struct hpclang_rpl_mutation_io *io,
                              const struct hpclang_rpl_reader *eram, uint32_t limit, uint32_t bank,
                              uint32_t number, enum hpclang_rpl_library_cache_table table,
                              uint32_t *target)
{
    if (table != HPCLANG_RPL_LIBRARY_HASH_TABLE && table != HPCLANG_RPL_LIBRARY_MESSAGE_TABLE)
        return HPCLANG_RPL_MUTATION_MALFORMED;
    struct hpclang_rpl_library_attachment_targets tables;
    int result = port1_attachment_targets(io, eram, limit, bank, number, &tables);
    if (result)
        return result;
    if (!(tables.present & table))
        return HPCLANG_RPL_MUTATION_NOT_FOUND;
    *target = 0x40000u + (table == HPCLANG_RPL_LIBRARY_HASH_TABLE ? tables.hash : tables.messages);
    return HPCLANG_RPL_MUTATION_OK;
}

int hpclang_rpl_port1_plan_library_cache(const struct hpclang_rpl_mutation_io *io,
                                         const struct hpclang_rpl_reader *eram, uint32_t limit,
                                         uint32_t bank, uint32_t number,
                                         enum hpclang_rpl_library_cache_table table,
                                         uint32_t *position, int *cached)
{
    uint32_t target;
    int result = port1_cache_target(io, eram, limit, bank, number, table, &target);
    if (result)
        return result;
    return hpclang_rpl_mutation_plan_cache_acptr(io, target, bank, position, cached);
}

int hpclang_rpl_port1_cache_library_table(const struct hpclang_rpl_mutation_io *io,
                                          const struct hpclang_rpl_reader *eram, uint32_t limit,
                                          uint32_t bank, uint32_t number,
                                          enum hpclang_rpl_library_cache_table table,
                                          uint32_t *position,
                                          const struct hpclang_rpl_catalog_repairs *repairs)
{
    uint32_t target;
    int result = port1_cache_target(io, eram, limit, bank, number, table, &target);
    if (result)
        return result;
    return hpclang_rpl_mutation_ensure_cache_acptr(io, position, target, bank, repairs);
}

int hpclang_rpl_port1_uncache_library_table(const struct hpclang_rpl_mutation_io *io,
                                            const struct hpclang_rpl_reader *eram, uint32_t limit,
                                            uint32_t bank, uint32_t number,
                                            enum hpclang_rpl_library_cache_table table,
                                            uint32_t position,
                                            const struct hpclang_rpl_catalog_repairs *repairs)
{
    uint32_t target;
    int result = port1_cache_target(io, eram, limit, bank, number, table, &target);
    if (result)
        return result;
    return hpclang_rpl_mutation_cache_acptr_remove(io, position, target, bank, repairs);
}

int hpclang_rpl_port1_attach_library(const struct hpclang_rpl_mutation_io *io,
                                     const struct hpclang_rpl_reader *eram, uint32_t limit,
                                     uint32_t bank, uint32_t number, uint32_t hash_wrapper,
                                     uint32_t message_wrapper)
{
    struct hpclang_rpl_library_attachment_targets tables;
    int result = port1_attachment_targets(io, eram, limit, bank, number, &tables);
    if (result)
        return result;
    return hpclang_rpl_port1_attach_cached(io, number, &tables, bank, hash_wrapper,
                                           message_wrapper);
}

int hpclang_rpl_port1_attach_library_repaired(const struct hpclang_rpl_mutation_io *io,
                                              const struct hpclang_rpl_reader *eram, uint32_t limit,
                                              uint32_t bank, uint32_t number,
                                              hpclang_rpl_cache_growth_plan_fn plan, void *context)
{
    struct hpclang_rpl_library_attachment_targets tables;
    int result = port1_attachment_targets(io, eram, limit, bank, number, &tables);
    if (result)
        return result;
    const struct hpclang_rpl_reader reader = {io->read_nibble, io->context};
    uint32_t home;
    result = hpclang_rpl_store_home_object(&reader, &home);
    if (result)
        return result == HPCLANG_RPL_STORE_UNAVAILABLE ? HPCLANG_RPL_MUTATION_IO
                                                       : HPCLANG_RPL_MUTATION_MALFORMED;
    result = hpclang_rpl_home_library_attached(&reader, home, 0x100000u - home, number);
    if (result)
        return result == 1 ? HPCLANG_RPL_MUTATION_EXISTS : parse_error(result);

    if (!plan)
        return hpclang_rpl_port1_attach_cached(io, number, &tables, bank, 0, 0);

    const uint32_t targets[] = {tables.hash, tables.messages};
    uint32_t wrappers[2] = {0}, missing[2], position = 0;
    unsigned pending, count = 0;
    result = hpclang_rpl_port1_find_cache_tables(io, &tables, bank, wrappers, &pending, &position);
    if (result)
        return result;
    if (!pending)
        return hpclang_rpl_mutation_home_attach(io, number, wrappers[0], wrappers[1]);
    for (unsigned i = 0; i < 2; ++i) {
        if (!(pending & (1u << i)))
            continue;
        uint32_t target = 0x40000u + targets[i];
        if (count && target == missing[0]) {
            wrappers[i] = position;
            continue;
        }
        wrappers[i] = position + 15u * count;
        missing[count++] = target;
    }
    result = hpclang_rpl_port1_preflight_attachment(io, number, count);
    if (result)
        return result;
    struct hpclang_rpl_catalog_repairs repairs = {0};
    result = plan(context, position, 15u * count, &repairs);
    if (result)
        return result;
    result = hpclang_rpl_mutation_insert_cache_tables(io, position, missing, count, bank, &repairs);
    if (result)
        return result;
    return hpclang_rpl_port1_attach_cached(io, number, &tables, bank, wrappers[0], wrappers[1]);
}

int hpclang_rpl_port0_register_library_repaired(
    const struct hpclang_rpl_mutation_io *io, uint32_t number,
    const struct hpclang_rpl_library_registration *expected,
    const struct hpclang_rpl_catalog_repairs *repairs)
{
    return register_ram_library(io, NULL, 0, 0, number, expected, repairs);
}

int hpclang_rpl_port1_register_library_repaired(
    const struct hpclang_rpl_mutation_io *io, const struct hpclang_rpl_reader *eram,
    uint32_t eram_limit, uint32_t eram_switch, uint32_t number,
    const struct hpclang_rpl_library_registration *expected,
    const struct hpclang_rpl_catalog_repairs *repairs)
{
    if (!eram || !eram->read_nibble)
        return HPCLANG_RPL_MUTATION_UNAVAILABLE;
    if (!eram_limit || eram_limit > 0x40000u || !eram_switch || eram_switch > 0xfffffu)
        return HPCLANG_RPL_MUTATION_MALFORMED;
    return register_ram_library(io, eram, eram_limit, eram_switch, number, expected, repairs);
}

struct port0_commit_observer
{
    const struct hpclang_rpl_mutation_io *source;
    int attempted;
};

static int port0_observed_read(void *context, uint32_t at, uint8_t *value)
{
    const struct port0_commit_observer *observer = context;
    return observer->source->read_nibble(observer->source->context, at, value);
}

static int port0_observed_write(void *context, uint32_t at, uint8_t value)
{
    struct port0_commit_observer *observer = context;
    observer->attempted = 1;
    return observer->source->write_nibble(observer->source->context, at, value);
}

/* Find the record before entering the reference walk. This releases the
 * directory parsing frames and leaves only the bounds needed for commit. */
static int edit_port0_record(const struct hpclang_rpl_mutation_io *io,
                             enum port0_operation operation, const uint8_t *packed, uint32_t span,
                             const struct port0_remove_key *key)
{
    struct port0_extent extent;
    int result;
    if (operation == PORT0_REMOVE)
        result = find_port0_removal(io, key, &extent);
    else
        result = find_port0_replacement(
            io, packed, span, operation == PORT0_REPLACE_LIBRARY ? 0x02b40u : 0x02b62u, &extent);
    if (result || !extent.span)
        return result;
    if (span != extent.span && extent.first_library < extent.address) {
        if (!io->check_port0_libraries)
            return HPCLANG_RPL_MUTATION_UNSUPPORTED;
        uint32_t end = extent.address + extent.span;
        if (span > end || end - span < 0x80000u)
            return HPCLANG_RPL_MUTATION_NOSPACE;
        struct packed_source source = {packed, span};
        const struct hpclang_rpl_reader input = {read_packed, &source};
        struct hpclang_rpl_banked_backup_view view = {&input, end - span, 0, span};
        result = io->check_port0_libraries(io, extent.first_library, extent.address,
                                           operation == PORT0_REPLACE_BACKUP ? &view : NULL);
        if (result)
            return result;
    }
    if (operation == PORT0_REMOVE)
        return hpclang_rpl_mutation_port0_remove_record(io, extent.address, extent.span);
    return hpclang_rpl_mutation_port0_replace_record(io, extent.address, extent.span, packed, span);
}

static int port0_apply(const struct hpclang_rpl_mutation_io *io, enum port0_operation operation,
                       const uint8_t *packed, uint32_t span, const struct port0_remove_key *key)
{
    if (!io || !io->read_nibble || !io->write_nibble ||
        (io->native_root_count && !io->native_roots))
        return HPCLANG_RPL_MUTATION_UNAVAILABLE;
    const uint32_t count = io->native_root_count;
    size_t bytes = (size_t)count * sizeof(uint32_t);
    if (bytes / sizeof(uint32_t) != count)
        return HPCLANG_RPL_MUTATION_NOMEM;
    for (uint32_t i = 0; i < count; ++i)
        if (!io->native_roots[i])
            return HPCLANG_RPL_MUTATION_MALFORMED;
    uint32_t *roots = bytes ? malloc(bytes) : NULL;
    if (bytes && !roots)
        return HPCLANG_RPL_MUTATION_NOMEM;
    for (uint32_t i = 0; i < count; ++i)
        roots[i] = *io->native_roots[i];
    struct port0_commit_observer observer = {io, 0};
    struct hpclang_rpl_mutation_io observed = *io;
    observed.read_nibble = port0_observed_read;
    observed.write_nibble = port0_observed_write;
    observed.context = &observer;
    int result;
    if (operation == PORT0_CREATE_LIBRARY || operation == PORT0_CREATE_BACKUP)
        result = prepend_record(&observed, packed, span,
                                operation == PORT0_CREATE_LIBRARY ? 0x02b40u : 0x02b62u);
    else
        result = edit_port0_record(&observed, operation, packed, span, key);
    /* Native roots can change before the first Saturn write. Both are commit
     * effects; neither may be hidden behind a recoverable preflight error. */
    int changed = observer.attempted;
    for (uint32_t i = 0; i < count; ++i)
        changed |= roots[i] != *io->native_roots[i];
    free(roots);
    return result && changed ? HPCLANG_RPL_MUTATION_INCOMPLETE : result;
}

int hpclang_rpl_port0_replace_backup(const struct hpclang_rpl_mutation_io *io,
                                     const uint8_t *packed, uint32_t span)
{
    return port0_apply(io, PORT0_REPLACE_BACKUP, packed, span, NULL);
}

int hpclang_rpl_port0_replace_library(const struct hpclang_rpl_mutation_io *io,
                                      const uint8_t *packed, uint32_t span)
{
    return port0_apply(io, PORT0_REPLACE_LIBRARY, packed, span, NULL);
}

int hpclang_rpl_port0_remove_backup(const struct hpclang_rpl_mutation_io *io, const uint8_t *name,
                                    uint32_t name_length)
{
    const struct port0_remove_key key = {.name = name, .name_length = name_length};
    return port0_apply(io, PORT0_REMOVE, NULL, 0, &key);
}

int hpclang_rpl_port0_remove_library(const struct hpclang_rpl_mutation_io *io, uint32_t number)
{
    const struct port0_remove_key key = {.library_number = &number};
    return port0_apply(io, PORT0_REMOVE, NULL, 0, &key);
}
