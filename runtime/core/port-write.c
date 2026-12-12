#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include "rpl-port.h"
#include <hpclang/abi.h>
#include <hpclang/device.h>
#include <hpclang/port.h>
#include <hpclang/target.h>
#include "object-snapshot.h"
#include "launch-services.h"
#include "rpl-backup.h"
#include "rpl-reference.h"
#include "rpl-stack-view.h"
#include "rpl-port-mutation.h"
#include "rpl-stock-memory.h"
#include "rpl-stock-view.h"
#include "rpl-flash-record.h"
#include "saturn-view.h"
#include "stock-flash.h"
#include "runtime-stop.h"
#include "irq.h"
#include "rpl-stock-shift.h"
#include "rpl-toolbox.h"
#include "rpl-shift-ports.h"

static int snapshot_read(void *context, uint32_t offset, uint8_t *value)
{
    const struct hpclang_object *const *object = context;
    return hpclang_object_snapshot_read_nibble(*object, offset, value);
}

static int mutation_result(int result);
static int flash_result(int result);

/* Keep the family check visible to size-optimized callers. Otherwise a
 * dynamic port number can retain the entire Port 1 relocation path in a
 * Port 0-only HP48gII build even though validation rejects that path. */
#ifdef HPCLANG_COMPILED_MODEL
__attribute__((always_inline))
#endif
static inline int writable_port(uint32_t port)
{
    if (port > 2) {
        errno = EINVAL;
        return -1;
    }
    const struct hpclang_device_info *device = hpclang_device_info();
    const struct hpclang_boot_info *boot = hpclang_boot_info();
    if (!device || !boot || !boot->saturn_state ||
        (port > 0 && device->family != HPCLANG_FAMILY_HP4950) ||
        (device->family != HPCLANG_FAMILY_HP48 && device->family != HPCLANG_FAMILY_HP4950)) {
        errno = ENOSYS;
        return -1;
    }
    if (port == 0) {
        const struct hpclang_rpl_memory_bounds *bounds = hpclang_launch_rpl_bounds(boot);
        if (bounds && bounds->magic == HPCLANG_RPL_BOUNDS_PORT0_RESIDENT) {
            errno = ENOSYS;
            return -1;
        }
    }
    return 0;
}

static int write_flash_backup(const struct hpclang_rpl_reader *source, uint32_t value_span,
                              const uint8_t *name, uint32_t name_length, int replace)
{
    uint8_t *record = NULL;
    uint32_t bytes;
    int result =
        hpclang_rpl_flash_encode_backup(source, 0, value_span, name, name_length, &record, &bytes);
    if (result) {
        errno = result == HPCLANG_RPL_BACKUP_NOMEM       ? ENOMEM
                : result == HPCLANG_RPL_BACKUP_TOO_LARGE ? ENOSPC
                                                         : EILSEQ;
        return -1;
    }
    result = replace ? hpclang_stock_flash_replace_backup(record, bytes)
                     : hpclang_stock_flash_create_backup(record, bytes);
    free(record);
    return flash_result(result);
}

static int flash_result(int result)
{
    switch (result) {
    case HPCLANG_RPL_FLASH_WRITTEN:
        return 0;
    case HPCLANG_RPL_FLASH_EXISTS:
        errno = EEXIST;
        break;
    case HPCLANG_RPL_FLASH_NOT_FOUND:
        errno = ENOENT;
        break;
    case HPCLANG_RPL_FLASH_BUSY:
        errno = EBUSY;
        break;
    case HPCLANG_RPL_FLASH_NOMEM:
        errno = ENOMEM;
        break;
    case HPCLANG_RPL_FLASH_NOSPACE:
        errno = ENOSPC;
        break;
    case HPCLANG_RPL_FLASH_UNSUPPORTED:
        errno = ENOSYS;
        break;
    case HPCLANG_RPL_FLASH_FAILED:
        errno = EIO;
        break;
    default:
        errno = EILSEQ;
        break;
    }
    return -1;
}

/* Stack objects and the Stock bank selector may lie outside writable RAM. */
static int stock_reference_nibble(void *context, uint32_t address, uint8_t *value)
{
    (void)context;
    return hpclang_saturn_read_nibble(hpclang_saturn_address_make(address), value);
}

struct record_range
{
    uint32_t first, end;
};

static int saved_cpu_overlap(uint32_t first, uint32_t end)
{
    struct hpclang_rpl_stock_view view;
    int result = hpclang_rpl_stock_view_reader(&view);
    if (result)
        return result;
    const struct hpclang_rpl_reader state = {hpclang_rpl_stock_view_native, &view};
    return hpclang_rpl_stock_cpu_address_overlap(&state, first, end);
}

static int check_direct_root(void *context, uint32_t slot, uint32_t value)
{
    (void)slot;
    const struct record_range *range = context;
    return value >= range->first && value < range->end ? HPCLANG_RPL_MUTATION_BUSY
                                                       : HPCLANG_RPL_MUTATION_OK;
}

static int check_flash_record_references(const struct record_range *range)
{
    for (uint32_t bank = 0; bank < HPCLANG_RPL_PORT2_BANKS; ++bank) {
        struct hpclang_rpl_reader reader;
        if (!hpclang_rpl_stock_port2_reader(bank, &reader))
            return HPCLANG_RPL_SPAN_UNAVAILABLE;
        int result = hpclang_rpl_flash_record_overlap(&reader, range->first, range->end);
        if (result && result != HPCLANG_RPL_SPAN_UNSUPPORTED)
            return result;
    }
    /* Other library contents and retained deleted slots still need separate coverage. */
    return HPCLANG_RPL_SPAN_UNSUPPORTED;
}

struct record_preflight
{
    const struct hpclang_rpl_mutation_io *ram;
    const struct record_range *range;
    struct hpclang_rpl_stock_shift *shift;
    uint32_t toolbox_entry;
};

static int check_record_root(void *context, enum hpclang_rpl_root_source source, uint32_t slot,
                             uint32_t value)
{
    struct record_preflight *scan = context;
    if (source != HPCLANG_RPL_ROOT_LIBRARY_SWITCH) {
        /* The Port 0 boundary is published separately. It is allowed to
         * point at the first library. All other roots must be clear. */
        if (scan->range->first >= 0x80000u &&
            !(source == HPCLANG_RPL_ROOT_SYSTEM && slot == 0x80716u) &&
            value >= scan->range->first && value < scan->range->end)
            return HPCLANG_RPL_MUTATION_BUSY;
        return 0;
    }
    int result = hpclang_rpl_stock_shift_switch(scan->shift, value);
    return !result                                  ? 0
           : result == HPCLANG_RPL_SPAN_UNAVAILABLE ? HPCLANG_RPL_MUTATION_IO
                                                    : HPCLANG_RPL_MUTATION_UNSUPPORTED;
}

static int check_record_edge(void *context, const struct hpclang_rpl_reference *edge)
{
    struct record_preflight *scan = context;
    switch (edge->kind) {
    case HPCLANG_RPL_REFERENCE_INLINE:
    case HPCLANG_RPL_REFERENCE_COMPACT:
        return 0;
    case HPCLANG_RPL_REFERENCE_ROMP:
    case HPCLANG_RPL_REFERENCE_FLASHP:
        /* ID-based links remain stationary. Their bindings were checked
         * against the whole displaced range before this traversal. */
        return 0;
    case HPCLANG_RPL_REFERENCE_OPAQUE:
        return hpclang_rpl_toolbox_object(scan->ram, edge, scan->toolbox_entry);
    case HPCLANG_RPL_REFERENCE_EXECUTION:
        return hpclang_rpl_stock_shift_switch(scan->shift, edge->target);
    case HPCLANG_RPL_REFERENCE_DIRECT:
    case HPCLANG_RPL_REFERENCE_ATTACHMENT:
    case HPCLANG_RPL_REFERENCE_ACPTR:
        if (edge->target >= scan->range->first && edge->target < scan->range->end)
            return 1;
        return 0;
    default:
        return HPCLANG_RPL_SPAN_UNSUPPORTED;
    }
}

static int validate_ram_address(void *context, uint32_t address, uint8_t value)
{
    (void)context;
    (void)value;
    /* This walk only reads main RAM, before any record can move. */
    return address >= 0x80000u && address < 0x100000u ? 0 : HPCLANG_RPL_SPAN_BOUNDS;
}

static int check_existing_records(const struct hpclang_rpl_mutation_io *io,
                                  const struct record_range *range)
{
    struct record_preflight scan = {.ram = io, .range = range};
    int result = hpclang_rpl_stock_shift_begin(&scan.shift, io);
    if (result)
        return result;
    result = hpclang_rpl_mutation_visit_root_sources(io, check_record_root, &scan);
    if (!result)
        result = hpclang_rpl_shift_check_records(io, range->first, range->end, &scan.toolbox_entry);
    if (!result) {
        enum
        {
            nodes = 512
        };
        struct hpclang_rpl_reference_node *work = malloc(nodes * sizeof *work);
        if (!work)
            result = HPCLANG_RPL_MUTATION_NOMEM;
        else {
            int walked = hpclang_rpl_mutation_visit_home_temp_cache(
                io, work, nodes, 10000, check_record_edge, validate_ram_address, &scan);
            free(work);
            if (walked)
                result = walked == 1                              ? HPCLANG_RPL_MUTATION_BUSY
                         : walked == HPCLANG_RPL_SPAN_UNAVAILABLE ? HPCLANG_RPL_MUTATION_IO
                         : walked == HPCLANG_RPL_SPAN_MALFORMED ? HPCLANG_RPL_MUTATION_MALFORMED
                                                                : HPCLANG_RPL_MUTATION_UNSUPPORTED;
        }
    }
    hpclang_rpl_stock_shift_end(scan.shift);
    return result;
}

/* A size change displaces the libraries between the Port 0 boundary and
 * the edited record. Stock may have rediscovered a library since it was
 * stored. An ID in either the catalog or HOME must stay put, even if the
 * active copy actually lives in a different port. */
static int check_port0_libraries(const struct hpclang_rpl_mutation_io *io, uint32_t first,
                                 uint32_t end, struct hpclang_rpl_banked_backup_view *backup)
{
    const struct hpclang_rpl_reader reader = {io->read_nibble, io->context};
    struct hpclang_rpl_port_cursor cursor = {first, 0x100000u, 0};
    struct hpclang_rpl_port_entry entry;
    while (cursor.address < end) {
        int result = hpclang_rpl_port_next(&reader, &cursor, &entry);
        if (result != 1 || cursor.address > end)
            return result == HPCLANG_RPL_SPAN_UNAVAILABLE ? HPCLANG_RPL_MUTATION_IO
                                                          : HPCLANG_RPL_MUTATION_MALFORMED;
        if (entry.prologue != 0x2b40u)
            continue;
        int state = hpclang_library_query(entry.library_number);
        if (state)
            return state > 0      ? HPCLANG_RPL_MUTATION_BUSY
                   : errno == EIO ? HPCLANG_RPL_MUTATION_IO
                                  : HPCLANG_RPL_MUTATION_MALFORMED;
    }
    int cpu = saved_cpu_overlap(first, end);
    if (cpu)
        return cpu > 0                               ? HPCLANG_RPL_MUTATION_BUSY
               : cpu == HPCLANG_RPL_SPAN_UNAVAILABLE ? HPCLANG_RPL_MUTATION_IO
                                                     : HPCLANG_RPL_MUTATION_UNSUPPORTED;
    const struct hpclang_rpl_reader stock = {stock_reference_nibble, NULL};
    int stack = hpclang_rpl_stack_reference_overlap(&stock, first, end,
                                                    hpclang_rpl_reference_composite_overlap);
    if (stack)
        return stack > 0                                ? HPCLANG_RPL_MUTATION_BUSY
               : stack == HPCLANG_RPL_STACK_UNAVAILABLE ? HPCLANG_RPL_MUTATION_IO
                                                        : HPCLANG_RPL_MUTATION_UNSUPPORTED;
    if (backup) {
        /* The incoming payload is outside all native stores. It, too,
         * must be free of references into the displaced range. */
        const struct hpclang_rpl_reader incoming = {hpclang_rpl_banked_backup_read, backup};
        int overlap =
            hpclang_rpl_reference_composite_overlap(&incoming, backup->native, 0x2b62u, first, end);
        if (overlap)
            return overlap > 0                               ? HPCLANG_RPL_MUTATION_BUSY
                   : overlap == HPCLANG_RPL_SPAN_UNAVAILABLE ? HPCLANG_RPL_MUTATION_IO
                   : overlap == HPCLANG_RPL_SPAN_UNSUPPORTED ? HPCLANG_RPL_MUTATION_UNSUPPORTED
                                                             : HPCLANG_RPL_MUTATION_MALFORMED;
    }
    /* Includes the stored records themselves. A library with unclassified
     * contents, code or absolute references cannot pass that walk. */
    const struct record_range range = {first, end};
    return check_existing_records(io, &range);
}

static uint32_t begin_port0_edit(struct hpclang_rpl_mutation_io *io)
{
    /* Only ordinary launchers provide the bank window and suspended
     * PrRUN state. A resident program can still edit backups in place. */
    if (hpclang_device_info()->family == HPCLANG_FAMILY_HP4950 &&
        hpclang_launch_has_port1_window(hpclang_launch_rpl_bounds(hpclang_boot_info())))
        io->check_port0_libraries = check_port0_libraries;
    return hpclang_irq_save_disable();
}

static int check_port1_references(void *context, uint32_t first, uint32_t end)
{
    const struct hpclang_rpl_port1_tail *tail = context;
    struct hpclang_rpl_stock_memory memory;
    struct hpclang_rpl_mutation_io roots;
    if (!hpclang_rpl_stock_mutation_io(&roots, &memory))
        return HPCLANG_RPL_MUTATION_UNAVAILABLE;
    int payloads = hpclang_rpl_port1_check_temp_cache(&roots, first, end);
    if (payloads == HPCLANG_RPL_MUTATION_BUSY)
        return payloads;
    const struct hpclang_rpl_reader reader = {roots.read_nibble, roots.context};
    int home = hpclang_rpl_port1_home_value_overlap(&reader, first, end);
    if (home > 0)
        return HPCLANG_RPL_MUTATION_BUSY;
    int backups = hpclang_rpl_port0_record_overlap(&reader, 0x40000u + first, 0x40000u + end);
    if (backups > 0)
        return HPCLANG_RPL_MUTATION_BUSY;
    const struct hpclang_rpl_reader stock = {stock_reference_nibble, NULL};
    int tables = hpclang_rpl_port1_stock_directory_overlap(&stock, first, end);
    if (tables > 0)
        return HPCLANG_RPL_MUTATION_BUSY;
    int stack = hpclang_rpl_stack_reference_overlap(&stock, 0x40000u + first, 0x40000u + end,
                                                    hpclang_rpl_reference_composite_overlap);
    if (stack > 0)
        return HPCLANG_RPL_MUTATION_BUSY;
    struct record_range range = {0x40000u + first, 0x40000u + end};
    int direct = hpclang_rpl_mutation_visit_roots(&roots, check_direct_root, &range);
    if (direct == HPCLANG_RPL_MUTATION_BUSY)
        return direct;
    int cpu = saved_cpu_overlap(range.first, range.end);
    if (cpu > 0)
        return HPCLANG_RPL_MUTATION_BUSY;
    int flash = check_flash_record_references(&range);
    if (flash > 0)
        return HPCLANG_RPL_MUTATION_BUSY;
    if (payloads && payloads != HPCLANG_RPL_MUTATION_UNSUPPORTED)
        return payloads;
    if (home == HPCLANG_RPL_SPAN_UNAVAILABLE || backups == HPCLANG_RPL_SPAN_UNAVAILABLE ||
        tables == HPCLANG_RPL_SPAN_UNAVAILABLE || stack == HPCLANG_RPL_STACK_UNAVAILABLE ||
        cpu == HPCLANG_RPL_SPAN_UNAVAILABLE)
        return HPCLANG_RPL_MUTATION_IO;
    if ((home < 0 && home != HPCLANG_RPL_SPAN_UNSUPPORTED) ||
        (backups < 0 && backups != HPCLANG_RPL_SPAN_UNSUPPORTED) ||
        (tables < 0 && tables != HPCLANG_RPL_SPAN_UNSUPPORTED) ||
        (stack < 0 && stack != HPCLANG_RPL_SPAN_UNSUPPORTED) ||
        (cpu < 0 && cpu != HPCLANG_RPL_SPAN_UNSUPPORTED))
        return HPCLANG_RPL_MUTATION_MALFORMED;
    if (direct)
        return direct;
    if (flash == HPCLANG_RPL_SPAN_UNAVAILABLE)
        return HPCLANG_RPL_MUTATION_IO;
    if (flash < 0 && flash != HPCLANG_RPL_SPAN_UNSUPPORTED)
        return HPCLANG_RPL_MUTATION_MALFORMED;
    /* Pre-existing opaque code cannot own a live object in what was free
     * space at allocation. Stock stays suspended, and writes to other
     * native stores revoke the allocation before publishing new references.
     * Still reject every concrete alias and failed read above. */
    if (tail->first <= first && end <= tail->end)
        return HPCLANG_RPL_MUTATION_OK;
    /* A previous launch can have left live references in any native store.
     * Revisit opaque payloads with the actual ROM and launcher identity and
     * inspect retained Flash records, including those hidden by PURGE. */
    if (tables < 0 || stack < 0 || cpu < 0)
        return HPCLANG_RPL_MUTATION_UNSUPPORTED;
    return check_existing_records(&roots, &range);
}

static const struct hpclang_rpl_port1_guard port1_guard = {check_port1_references,
                                                           &hpclang_rpl_stock_port1_tail};

static int finish_ram_edit(uint32_t irq, int result)
{
    if (result == HPCLANG_RPL_MUTATION_INCOMPLETE)
        hpclang_runtime_stop();
    hpclang_irq_restore(irq);
    return result;
}

/* Only SDK operations can extend this launch's editable range. Raw
 * writers invalidate it and may use their own independent guard. */
static int port1_mutation_io(struct hpclang_rpl_mutation_io *io, uint32_t *limit)
{
    if (!hpclang_rpl_stock_port1_mutation_io(io, limit))
        return 0;
    io->port1_tail = &hpclang_rpl_stock_port1_tail;
    return 1;
}

static int write_backup(uint32_t port, const uint8_t *name, uint32_t name_length,
                        const struct hpclang_object *value, int replace)
{
    if ((!name && name_length) || name_length > 255 || !value) {
        errno = EINVAL;
        return -1;
    }
    if (writable_port(port))
        return -1;
    const struct hpclang_rpl_reader source = {snapshot_read, &value};
    if (port == 2)
        return write_flash_backup(&source, value->nibble_count, name, name_length, replace);
    uint8_t *packed = NULL;
    uint32_t span;
    int result = hpclang_rpl_backup_encode(&source, 0, value->nibble_count, name, name_length,
                                           &packed, &span);
    if (result) {
        errno = result == HPCLANG_RPL_BACKUP_NOMEM ? ENOMEM : EILSEQ;
        return -1;
    }
    struct hpclang_rpl_stock_memory memory;
    struct hpclang_rpl_mutation_io io;
    uint32_t limit;
    int available =
        port == 1 ? port1_mutation_io(&io, &limit) : hpclang_rpl_stock_mutation_io(&io, &memory);
    if (!available) {
        free(packed);
        errno = ENOSYS;
        return -1;
    }
    if (replace) {
        uint32_t irq = port == 1 ? hpclang_irq_save_disable() : begin_port0_edit(&io);
        result = port == 1
                     ? hpclang_rpl_port1_replace_backup(&io, limit, packed, span, &port1_guard)
                     : hpclang_rpl_port0_replace_backup(&io, packed, span);
        free(packed);
        return mutation_result(finish_ram_edit(irq, result));
    }
    result = port == 1 ? hpclang_rpl_port1_create_backup(&io, limit, packed, span)
                       : hpclang_rpl_port0_create_backup(&io, packed, span);
    free(packed);
    return mutation_result(result);
}

int hpclang_port_backup_create(uint32_t port, const uint8_t *name, uint32_t name_length,
                               const struct hpclang_object *value)
{
    return write_backup(port, name, name_length, value, 0);
}

struct hpclang_object *hpclang_port_library_import(const uint8_t *packed, uint32_t nibble_count)
{
    if (!packed) {
        errno = EINVAL;
        return NULL;
    }
    if (nibble_count < 5 || nibble_count > 0x100000u) {
        errno = EILSEQ;
        return NULL;
    }
    size_t bytes = (nibble_count + 1u) / 2u;
    struct hpclang_object *object = malloc(sizeof(*object) + bytes);
    if (!object) {
        errno = ENOMEM;
        return NULL;
    }
    object->kind = HPCLANG_OBJECT_LIBRARY;
    object->native_prologue = 0x02b40u;
    object->nibble_count = nibble_count;
    memcpy(object->data, packed, bytes);
    if (nibble_count & 1u)
        object->data[bytes - 1] &= 0x0fu;
    if (hpclang_port_library_number(object) < 0) {
        free(object);
        errno = EILSEQ;
        return NULL;
    }
    return object;
}

struct hpclang_object *hpclang_port_library_import_file(const uint8_t *data, size_t bytes)
{
    if (!data) {
        errno = EINVAL;
        return NULL;
    }
    if (bytes < 8 + 5 || memcmp(data, "HPHP49-C", 8)) {
        errno = EILSEQ;
        return NULL;
    }
    const uint8_t *packed = data + 8;
    /* The DOLIB size word starts at nibble five and excludes the prologue. */
    uint32_t span =
        5u + ((packed[2] >> 4) | ((uint32_t)packed[3] << 4) | ((uint32_t)packed[4] << 12));
    if (bytes - 8 != (span + 1u) / 2u || ((span & 1u) && (data[bytes - 1u] & 0xf0u))) {
        errno = EILSEQ;
        return NULL;
    }
    return hpclang_port_library_import(packed, span);
}

static int library_entry(const struct hpclang_object *library, struct hpclang_rpl_port_entry *entry)
{
    if (!library || library->kind != HPCLANG_OBJECT_LIBRARY) {
        errno = EINVAL;
        return -1;
    }
    const struct hpclang_rpl_reader reader = {snapshot_read, &library};
    struct hpclang_rpl_port_cursor cursor = {.end = library->nibble_count};
    if (hpclang_rpl_port_next(&reader, &cursor, entry) != 1 || entry->prologue != 0x02b40u ||
        entry->span != library->nibble_count) {
        errno = EILSEQ;
        return -1;
    }
    return 0;
}

int hpclang_port_library_number(const struct hpclang_object *library)
{
    struct hpclang_rpl_port_entry entry;
    return library_entry(library, &entry) ? -1 : (int)entry.library_number;
}

int hpclang_port_library_title(const struct hpclang_object *library, uint8_t *title,
                               size_t capacity)
{
    if (!title && capacity) {
        errno = EINVAL;
        return -1;
    }
    struct hpclang_rpl_port_entry entry;
    if (library_entry(library, &entry))
        return -1;
    if (title) {
        if (capacity < entry.name_length) {
            errno = ENOBUFS;
            return -1;
        }
        memcpy(title, entry.name, entry.name_length);
    }
    return (int)entry.name_length;
}

static int export_library(const struct hpclang_object *library, uint8_t *packed, size_t capacity,
                          int transfer_file)
{
    if (!packed && capacity) {
        errno = EINVAL;
        return -1;
    }
    if (hpclang_port_library_number(library) < 0)
        return -1;
    uint32_t nibbles = library->nibble_count;
    size_t bytes = (nibbles + 1u) / 2u;
    size_t total = bytes + (transfer_file ? 8u : 0u);
    if (packed) {
        if (capacity < total) {
            errno = ENOBUFS;
            return -1;
        }
        if (transfer_file) {
            memcpy(packed, "HPHP49-C", 8);
            packed += 8;
        }
        memcpy(packed, library->data, bytes);
        if (nibbles & 1u)
            packed[bytes - 1] &= 0x0fu;
    }
    return transfer_file ? (int)total : (int)nibbles;
}

int hpclang_port_library_export(const struct hpclang_object *library, uint8_t *packed,
                                size_t capacity)
{
    return export_library(library, packed, capacity, 0);
}

int hpclang_port_library_export_file(const struct hpclang_object *library, uint8_t *data,
                                     size_t capacity)
{
    return export_library(library, data, capacity, 1);
}

static int write_flash_library(const struct hpclang_object *library, int replace)
{
    const struct hpclang_rpl_reader reader = {snapshot_read, &library};
    uint8_t *record = NULL;
    uint32_t bytes;
    int result =
        hpclang_rpl_flash_library_record(&reader, 0, library->nibble_count, &record, &bytes);
    if (result) {
        errno = result == HPCLANG_RPL_BACKUP_NOMEM  ? ENOMEM
                : result == HPCLANG_RPL_SPAN_BOUNDS ? ENOSPC
                                                    : EILSEQ;
        return -1;
    }
    result = replace ? hpclang_stock_flash_replace_library(record, bytes)
                     : hpclang_stock_flash_create_library(record, bytes);
    free(record);
    return flash_result(result);
}

int hpclang_port_library_create(uint32_t port, const struct hpclang_object *library)
{
    if (!library || library->kind != HPCLANG_OBJECT_LIBRARY) {
        errno = EINVAL;
        return -1;
    }
    if (writable_port(port))
        return -1;
    if (port == 2)
        return write_flash_library(library, 0);
    struct hpclang_rpl_stock_memory memory;
    struct hpclang_rpl_mutation_io io;
    uint32_t limit;
    int available =
        port == 1 ? port1_mutation_io(&io, &limit) : hpclang_rpl_stock_mutation_io(&io, &memory);
    if (!available) {
        errno = ENOSYS;
        return -1;
    }
    return mutation_result(
        port == 1
            ? hpclang_rpl_port1_create_library(&io, limit, library->data, library->nibble_count)
            : hpclang_rpl_port0_create_library(&io, library->data, library->nibble_count));
}

static int editable_library(uint32_t port, uint32_t library_number, uint32_t operation)
{
    if (library_number > 0xfffu || port > 2) {
        errno = EINVAL;
        return -1;
    }
    /* Earlier launchers can still edit this invocation's new records. */
    if (port == 1)
        operation |= HPCLANG_PORT_EDIT_NEW_RECORDS;
    struct hpclang_port_info info = {.size = sizeof info, .version = HPCLANG_PORT_INFO_VERSION};
    if (hpclang_port_query(port, &info))
        return -1;
    if (!(info.available & operation)) {
        errno = ENOSYS;
        return -1;
    }
    int state = hpclang_library_query(library_number);
    if (state < 0)
        return -1;
    if (state) {
        errno = EBUSY;
        return -1;
    }
    return 0;
}

int hpclang_port_library_replace(uint32_t port, const struct hpclang_object *library)
{
    int number = hpclang_port_library_number(library);
    if (number < 0 || editable_library(port, (uint32_t)number, HPCLANG_PORT_REPLACE_LIBRARY))
        return -1;
    if (port == 2)
        return write_flash_library(library, 1);
    if (port == 1) {
        struct hpclang_rpl_mutation_io eram;
        uint32_t limit;
        if (!port1_mutation_io(&eram, &limit)) {
            errno = ENOSYS;
            return -1;
        }
        uint32_t irq = hpclang_irq_save_disable();
        return mutation_result(finish_ram_edit(
            irq, hpclang_rpl_port1_replace_library(&eram, limit, (uint32_t)number, library->data,
                                                   library->nibble_count, &port1_guard)));
    }
    struct hpclang_rpl_stock_memory memory;
    struct hpclang_rpl_mutation_io io;
    if (!hpclang_rpl_stock_mutation_io(&io, &memory)) {
        errno = ENOSYS;
        return -1;
    }
    uint32_t irq = begin_port0_edit(&io);
    return mutation_result(finish_ram_edit(
        irq, hpclang_rpl_port0_replace_library(&io, library->data, library->nibble_count)));
}

struct catalog_change
{
    const struct hpclang_rpl_mutation_io *io;
    struct hpclang_rpl_stock_shift *shift;
    uint32_t toolbox_entry;
    struct hpclang_rpl_catalog_repairs repairs;
};

static int resolve_catalog_edge(void *context, const struct hpclang_rpl_reference *edge)
{
    struct catalog_change *change = context;
    if (edge->kind == HPCLANG_RPL_REFERENCE_EXECUTION)
        return hpclang_rpl_stock_shift_switch(change->shift, edge->target);
    if (edge->kind == HPCLANG_RPL_REFERENCE_OPAQUE)
        return hpclang_rpl_toolbox_object(change->io, edge, change->toolbox_entry);
    return HPCLANG_RPL_SPAN_UNSUPPORTED;
}

/* Stock remains suspended and the same IRQ owner holds every mapping through
 * the final catalog or HOME publication. Only a resize needs this work. */
static int plan_catalog_change(struct catalog_change *change, uint32_t first, int32_t delta)
{
    int result = hpclang_rpl_stock_shift_begin(&change->shift, change->io);
    if (!result)
        result = hpclang_rpl_shift_check_ports(change->io, first, delta, &change->toolbox_entry);
    if (!result)
        result = hpclang_rpl_mutation_plan_ram_repairs(
            change->io, first, delta, resolve_catalog_edge, change, &change->repairs);
    return result;
}

static void release_catalog_plan(struct catalog_change *change)
{
    hpclang_rpl_mutation_free_ram_repairs(&change->repairs);
    hpclang_rpl_stock_shift_end(change->shift);
    change->shift = NULL;
}

/* Unregistering a detached Port 1 library can leave a bank pointer in
 * Stock's object cache. That pointer would correctly block later replacement
 * or removal. Resolve the wrapper while the original binding still proves
 * both its table and its bank. Each shrink must also prove the cache object
 * boundary and the absence of live references into the wrapper itself. */
static int release_library_tables(struct catalog_change *change,
                                  const struct hpclang_rpl_reader *source, uint32_t limit,
                                  uint32_t bank, uint32_t number, uint32_t slot)
{
    const enum hpclang_rpl_library_cache_table tables[] = {HPCLANG_RPL_LIBRARY_HASH_TABLE,
                                                           HPCLANG_RPL_LIBRARY_MESSAGE_TABLE};
    uint32_t positions[2] = {0};
    for (unsigned i = 0; i < 2; ++i) {
        uint32_t position;
        int cached;
        int result = hpclang_rpl_port1_plan_library_cache(change->io, source, limit, bank, number,
                                                          tables[i], &position, &cached);
        if (result == HPCLANG_RPL_MUTATION_NOT_FOUND || (!result && !cached))
            continue;
        if (result)
            return result;
        result = hpclang_rpl_mutation_check_root_range(change->io, position, position + 15u);
        if (result)
            return result;
        positions[i] = position;
    }
    if (!positions[0] && !positions[1])
        return HPCLANG_RPL_MUTATION_OK;
    /* The catalog shrink checks these native roots at commit. Check them
     * here too, before removing any wrapper from a pinned catalog entry. */
    int result = hpclang_rpl_mutation_check_root_range(change->io, slot, slot + 16u);
    if (result)
        return result;
    /* Remove the higher address first. The lower position stays valid,
     * and two fields sharing a wrapper only need one contraction. */
    while (positions[0] || positions[1]) {
        unsigned i = positions[1] > positions[0];
        uint32_t position = positions[i];
        if (positions[0] == positions[1])
            positions[1] = 0;
        positions[i] = 0;
        release_catalog_plan(change);
        result = plan_catalog_change(change, position + 15u, -15);
        if (!result)
            result = hpclang_rpl_port1_uncache_library_table(
                change->io, source, limit, bank, number, tables[i], position, &change->repairs);
        if (result)
            return result;
    }
    /* The catalog is below the cache. Its slot is stable, but the initial
     * plan cannot be reused after moving the surviving objects. */
    release_catalog_plan(change);
    return plan_catalog_change(change, slot + 16u, -16);
}

static int plan_cache_growth(void *context, uint32_t first, uint32_t width,
                             struct hpclang_rpl_catalog_repairs *repairs)
{
    struct catalog_change *change = context;
    int result = plan_catalog_change(change, first, (int32_t)width);
    if (!result)
        *repairs = change->repairs;
    return result;
}

enum catalog_operation
{
    REGISTER,
    UNREGISTER,
    ATTACH_ERAM
};

static int update_catalog(struct catalog_change *change, uint32_t port, uint32_t number,
                          enum catalog_operation operation)
{
    const struct hpclang_rpl_mutation_io *io = change->io;
    struct hpclang_rpl_reader eram;
    const struct hpclang_rpl_reader *source = port ? &eram : NULL;
    const uint32_t limit = HPCLANG_RPL_PORT1_NIBBLES;
    uint32_t bank = 0;
    int result;
    if (port) {
        if (!hpclang_rpl_stock_port1_reader(&eram))
            return HPCLANG_RPL_MUTATION_UNAVAILABLE;
        const struct hpclang_rpl_reader stock = {stock_reference_nibble, NULL};
        result = hpclang_rpl_stock_eram_selector(&stock, &bank);
        if (result)
            return result == HPCLANG_RPL_SPAN_UNAVAILABLE   ? HPCLANG_RPL_MUTATION_IO
                   : result == HPCLANG_RPL_SPAN_UNSUPPORTED ? HPCLANG_RPL_MUTATION_UNSUPPORTED
                                                            : HPCLANG_RPL_MUTATION_MALFORMED;
    }
    if (operation == ATTACH_ERAM)
        return hpclang_rpl_port1_attach_library_repaired(io, source, limit, bank, number,
                                                         plan_cache_growth, change);
    if (operation == UNREGISTER) {
        /* The suspended launcher still needs its own library on return. */
        if (number == 275)
            return HPCLANG_RPL_MUTATION_BUSY;
        struct hpclang_rpl_catalog_removal plan;
        result =
            hpclang_rpl_ram_library_plan_unregistration(io, source, limit, bank, number, &plan);
        if (!result)
            result = plan_catalog_change(change, plan.slot + 16u, -16);
        if (!result && port)
            result = release_library_tables(change, source, limit, bank, number, plan.slot);
        if (result)
            return result;
        return hpclang_rpl_ram_library_unregister_repaired(io, source, limit, bank, number, &plan,
                                                           &change->repairs);
    }
    struct hpclang_rpl_library_registration plan;
    result = hpclang_rpl_ram_library_plan_registration(io, source, limit, number, &plan);
    if (!result)
        result = plan_catalog_change(change, plan.insertion.slot, 16);
    if (result)
        return result;
    if (port)
        return hpclang_rpl_port1_register_library_repaired(io, source, limit, bank, number, &plan,
                                                           &change->repairs);
    return hpclang_rpl_port0_register_library_repaired(io, number, &plan, &change->repairs);
}

static int change_catalog(uint32_t port, uint32_t number, enum catalog_operation operation)
{
    if (port > 2 || number > 0xfffu) {
        errno = EINVAL;
        return -1;
    }
    if (port == 2) {
        errno = ENOTSUP;
        return -1;
    }
    if (writable_port(0) || writable_port(1))
        return -1;
    uint32_t irq = hpclang_irq_save_disable();
    struct hpclang_rpl_stock_memory memory;
    struct hpclang_rpl_mutation_io io;
    struct catalog_change change = {.io = &io};
    int result = hpclang_rpl_stock_mutation_io(&io, &memory)
                     ? update_catalog(&change, port, number, operation)
                     : HPCLANG_RPL_MUTATION_UNAVAILABLE;
    if (result == HPCLANG_RPL_MUTATION_INCOMPLETE)
        hpclang_runtime_stop();
    release_catalog_plan(&change);
    hpclang_irq_restore(irq);
    return mutation_result(result);
}

int hpclang_port_library_register(uint32_t port, uint32_t library_number)
{
    return change_catalog(port, library_number, REGISTER);
}

int hpclang_port_library_unregister(uint32_t port, uint32_t library_number)
{
    return change_catalog(port, library_number, UNREGISTER);
}

static int set_library_attachment(uint32_t port, uint32_t library_number, int attach)
{
    if (port > 2 || library_number > 0xfffu) {
        errno = EINVAL;
        return -1;
    }
    if (port == 2) {
        errno = ENOTSUP;
        return -1;
    }
    if (attach && port == 1)
        return change_catalog(port, library_number, ATTACH_ERAM);
    /* The HOME attachment record lives in main RAM for both RAM ports. */
    if (writable_port(0))
        return -1;
    struct hpclang_rpl_stock_memory memory;
    struct hpclang_rpl_mutation_io io;
    if (!hpclang_rpl_stock_mutation_io(&io, &memory)) {
        errno = ENOSYS;
        return -1;
    }
    if (attach)
        return mutation_result(hpclang_rpl_port0_attach_library(&io, library_number));
    int registered = hpclang_port_library_is_registered(port, library_number);
    if (registered < 0)
        return -1;
    if (!registered) {
        errno = ENOENT;
        return -1;
    }
    return mutation_result(hpclang_rpl_mutation_home_detach(&io, library_number));
}

int hpclang_port_library_attach(uint32_t port, uint32_t library_number)
{
    return set_library_attachment(port, library_number, 1);
}

int hpclang_port_library_detach(uint32_t port, uint32_t library_number)
{
    return set_library_attachment(port, library_number, 0);
}

int hpclang_port_library_remove(uint32_t port, uint32_t library_number)
{
    if (editable_library(port, library_number, HPCLANG_PORT_REMOVE_LIBRARY))
        return -1;
    if (port == 2)
        return flash_result(hpclang_stock_flash_remove_library(library_number));
    if (port == 1) {
        struct hpclang_rpl_mutation_io eram;
        uint32_t limit;
        if (!port1_mutation_io(&eram, &limit)) {
            errno = ENOSYS;
            return -1;
        }
        uint32_t irq = hpclang_irq_save_disable();
        return mutation_result(finish_ram_edit(
            irq, hpclang_rpl_port1_remove_library(&eram, limit, library_number, &port1_guard)));
    }
    struct hpclang_rpl_stock_memory memory;
    struct hpclang_rpl_mutation_io io;
    if (!hpclang_rpl_stock_mutation_io(&io, &memory)) {
        errno = ENOSYS;
        return -1;
    }
    uint32_t irq = begin_port0_edit(&io);
    return mutation_result(
        finish_ram_edit(irq, hpclang_rpl_port0_remove_library(&io, library_number)));
}

int hpclang_port_backup_replace(uint32_t port, const uint8_t *name, uint32_t name_length,
                                const struct hpclang_object *value)
{
    return write_backup(port, name, name_length, value, 1);
}

int hpclang_port_backup_remove(uint32_t port, const uint8_t *name, uint32_t name_length)
{
    if ((!name && name_length) || name_length > 255) {
        errno = EINVAL;
        return -1;
    }
    if (writable_port(port))
        return -1;
    if (port == 2)
        return flash_result(hpclang_stock_flash_remove_backup(name, name_length));
    struct hpclang_rpl_stock_memory memory;
    struct hpclang_rpl_mutation_io io;
    if (port == 1) {
        uint32_t limit;
        if (!port1_mutation_io(&io, &limit)) {
            errno = ENOSYS;
            return -1;
        }
        uint32_t irq = hpclang_irq_save_disable();
        return mutation_result(finish_ram_edit(
            irq, hpclang_rpl_port1_remove_backup(&io, limit, name, name_length, &port1_guard)));
    }
    if (!hpclang_rpl_stock_mutation_io(&io, &memory)) {
        errno = ENOSYS;
        return -1;
    }
    uint32_t irq = begin_port0_edit(&io);
    return mutation_result(
        finish_ram_edit(irq, hpclang_rpl_port0_remove_backup(&io, name, name_length)));
}

static int mutation_result(int result)
{
    switch (result) {
    case HPCLANG_RPL_MUTATION_OK:
        return 0;
    case HPCLANG_RPL_MUTATION_INCOMPLETE:
        hpclang_runtime_stop();
    case HPCLANG_RPL_MUTATION_EXISTS:
        errno = EEXIST;
        break;
    case HPCLANG_RPL_MUTATION_NOT_FOUND:
        errno = ENOENT;
        break;
    case HPCLANG_RPL_MUTATION_NOMEM:
        errno = ENOMEM;
        break;
    case HPCLANG_RPL_MUTATION_NOSPACE:
        errno = ENOSPC;
        break;
    case HPCLANG_RPL_MUTATION_IO:
        errno = EIO;
        break;
    case HPCLANG_RPL_MUTATION_UNAVAILABLE:
        errno = ENOSYS;
        break;
    case HPCLANG_RPL_MUTATION_UNSUPPORTED:
        errno = ENOTSUP;
        break;
    case HPCLANG_RPL_MUTATION_BUSY:
        errno = EBUSY;
        break;
    default:
        errno = EILSEQ;
        break;
    }
    return -1;
}
