#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include <hpclang/abi.h>
#include <hpclang/device.h>
#include <hpclang/port.h>
#include <hpclang/target.h>

#include "object-snapshot.h"
#include "rpl-port.h"
#include "rpl-stock-memory.h"
#include "saturn-view.h"
#include "launch-services.h"
#include "stock-flash.h"

int hpclang_port_query(uint32_t port, struct hpclang_port_info *info)
{
    if (port > 2 || !info || info->size < sizeof(*info) ||
        info->version != HPCLANG_PORT_INFO_VERSION) {
        errno = EINVAL;
        return -1;
    }
    const struct hpclang_device_info *device = hpclang_device_info();
    if (!device || device->model < HPCLANG_MODEL_HP39GPLUS || device->model > HPCLANG_MODEL_HP50G) {
        errno = ENOSYS;
        return -1;
    }
    struct hpclang_port_info result = {
        .size = info->size, .version = HPCLANG_PORT_INFO_VERSION, .port = port};
    if (device->model >= HPCLANG_MODEL_HP48GII &&
        (port == 0 || device->model != HPCLANG_MODEL_HP48GII)) {
        result.medium = port == 0   ? HPCLANG_PORT_MAIN_RAM
                        : port == 1 ? HPCLANG_PORT_EXTENDED_RAM
                                    : HPCLANG_PORT_FLASH;
        uint32_t reads =
            HPCLANG_PORT_ENUMERATE | HPCLANG_PORT_READ_BACKUP | HPCLANG_PORT_READ_LIBRARY;
        const uint32_t create = HPCLANG_PORT_CREATE_BACKUP | HPCLANG_PORT_CREATE_LIBRARY;
        const uint32_t edit = HPCLANG_PORT_REPLACE_BACKUP | HPCLANG_PORT_REMOVE_BACKUP |
                              HPCLANG_PORT_REPLACE_LIBRARY | HPCLANG_PORT_REMOVE_LIBRARY;
        const uint32_t attach = HPCLANG_PORT_ATTACH_LIBRARY | HPCLANG_PORT_DETACH_LIBRARY;
        result.implemented = reads | create | edit;
        if (port == 1)
            result.implemented |= HPCLANG_PORT_EDIT_NEW_RECORDS;
        result.implemented |= port == 2 ? HPCLANG_PORT_RECOVER : attach;
        const uint32_t catalog = HPCLANG_PORT_REGISTER_LIBRARY | HPCLANG_PORT_UNREGISTER_LIBRARY;
        if (port < 2 && device->model != HPCLANG_MODEL_HP48GII)
            result.implemented |= catalog;
        const struct hpclang_boot_info *boot = hpclang_boot_info();
        if (boot && boot->model == device->model && boot->saturn_state) {
            result.available = reads;
            const struct hpclang_rpl_memory_bounds *bounds =
                port < 2 ? hpclang_launch_rpl_bounds(boot) : NULL;
            if (port == 2 ||
                (port == 0 && bounds && bounds->magic != HPCLANG_RPL_BOUNDS_PORT0_RESIDENT))
                result.available = result.implemented;
            if (port == 1 && bounds && bounds->magic != HPCLANG_RPL_BOUNDS_PORT0_RESIDENT) {
                result.available |= attach | catalog;
                if ((bounds->magic == HPCLANG_RPL_BOUNDS_MAGIC ||
                     bounds->magic == HPCLANG_RPL_BOUNDS_MAGIC_V4 ||
                     bounds->magic == HPCLANG_RPL_BOUNDS_MAGIC_V5) &&
                    bounds->port1_limit <= HPCLANG_RPL_PORT1_NIBBLES) {
                    result.available |= create | HPCLANG_PORT_EDIT_NEW_RECORDS;
                    if (hpclang_launch_execution_pc(boot))
                        result.available |= edit;
                }
            }
            if ((result.available & catalog) && !hpclang_launch_execution_pc(boot))
                result.available &= ~catalog;
        }
    }
    *info = result;
    return 0;
}

struct port_entry_metadata
{
    uint16_t library_number;
    uint8_t kind, name_length;
};

struct hpclang_port_iterator
{
    uint32_t count;
    uint32_t index;
    const uint8_t *next_name;
    struct port_entry_metadata entries[];
};

static int read_nibble(void *context, uint32_t address, uint8_t *value)
{
    (void)context;
    return hpclang_saturn_read_nibble(hpclang_saturn_address_make(address), value);
}

static int port_error(int result)
{
    errno = result == HPCLANG_RPL_SPAN_UNAVAILABLE   ? EIO
            : result == HPCLANG_RPL_SPAN_UNSUPPORTED ? ENOTSUP
                                                     : EILSEQ;
    return -1;
}

static int read_pointer(uint32_t address, uint32_t *pointer)
{
    uint32_t value = 0;
    for (uint32_t i = 0; i < 5; ++i) {
        uint8_t nibble;
        if (!read_nibble(NULL, address + i, &nibble))
            return port_error(HPCLANG_RPL_SPAN_UNAVAILABLE);
        if (nibble > 15)
            return port_error(HPCLANG_RPL_SPAN_MALFORMED);
        value |= (uint32_t)nibble << (4 * i);
    }
    *pointer = value;
    return 0;
}

static int library_context(void)
{
    const struct hpclang_device_info *device = hpclang_device_info();
    const struct hpclang_boot_info *boot = hpclang_boot_info();
    if (!device || !boot || boot->model != device->model || !boot->saturn_state ||
        device->model < HPCLANG_MODEL_HP48GII || device->model > HPCLANG_MODEL_HP50G) {
        errno = ENOSYS;
        return -1;
    }
    return 0;
}

int hpclang_library_query(uint32_t library_number)
{
    if (library_number > 0xfffu) {
        errno = EINVAL;
        return -1;
    }
    if (library_context())
        return -1;
    const struct hpclang_rpl_reader reader = {read_nibble, NULL};
    struct hpclang_rpl_library_binding binding;
    const uint32_t catalog = 0x8611du;
    int registered =
        hpclang_rpl_library_lookup(&reader, catalog, 0x100000u - catalog, library_number, &binding);
    if (registered < 0)
        return port_error(registered);
    uint32_t home;
    if (read_pointer(0x80711u, &home))
        return -1;
    int attached =
        hpclang_rpl_home_library_attached(&reader, home, 0x100000u - home, library_number);
    if (attached < 0)
        return port_error(attached);
    return (registered ? HPCLANG_LIBRARY_REGISTERED : 0) |
           (attached ? HPCLANG_LIBRARY_HOME_ATTACHED : 0);
}

/* Four 12-bit library IDs per byte, with two independent status bits per ID. */
struct library_inventory
{
    uint8_t flags[1024];
    unsigned count;
};

static int inventory_add(struct library_inventory *inventory, uint32_t id, unsigned flag)
{
    unsigned shift = 2 * (id % 4);
    uint8_t *byte = &inventory->flags[id / 4];
    unsigned existing = (*byte >> shift) & 3u;
    if (flag == HPCLANG_LIBRARY_REGISTERED && (existing & flag))
        return HPCLANG_RPL_SPAN_MALFORMED;
    if (!existing)
        inventory->count++;
    *byte |= flag << shift;
    return 0;
}

static int list_registered(void *context, uint32_t record, uint32_t id,
                           const struct hpclang_rpl_library_binding *binding)
{
    (void)record;
    (void)binding;
    return inventory_add(context, id, HPCLANG_LIBRARY_REGISTERED);
}

static int list_attached(void *context, uint32_t record, uint32_t id, uint32_t first,
                         uint32_t second)
{
    (void)record;
    (void)first;
    (void)second;
    return inventory_add(context, id, HPCLANG_LIBRARY_HOME_ATTACHED);
}

int hpclang_library_list(struct hpclang_library_info *entries, uint32_t capacity)
{
    if (!entries && capacity) {
        errno = EINVAL;
        return -1;
    }
    if (library_context())
        return -1;
    uint32_t home;
    if (read_pointer(0x80711u, &home))
        return -1;
    struct library_inventory *inventory = calloc(1, sizeof(*inventory));
    if (!inventory) {
        errno = ENOMEM;
        return -1;
    }
    const struct hpclang_rpl_reader reader = {read_nibble, NULL};
    const uint32_t catalog = 0x8611du;
    int result = hpclang_rpl_catalog_visit(&reader, catalog, 0x100000u - catalog, list_registered,
                                           inventory);
    if (!result)
        result = hpclang_rpl_home_attachments_visit(&reader, home, 0x100000u - home, list_attached,
                                                    inventory);
    if (result) {
        free(inventory);
        return port_error(result);
    }
    unsigned count = inventory->count;
    if (entries && capacity < count) {
        free(inventory);
        errno = ENOSPC;
        return -1;
    }
    if (entries) {
        for (uint32_t id = 0; id < 4096; ++id) {
            unsigned flags = (inventory->flags[id / 4] >> (2 * (id % 4))) & 3;
            if (flags)
                *entries++ = (struct hpclang_library_info){id, flags};
        }
    }
    free(inventory);
    return count;
}

static int init_cursor(uint32_t port, struct hpclang_rpl_reader *reader,
                       struct hpclang_rpl_port_cursor *cursor)
{
    if (port > 2) {
        errno = EINVAL;
        return -1;
    }
    const struct hpclang_device_info *device = hpclang_device_info();
    const struct hpclang_boot_info *boot = hpclang_boot_info();
    if (!device || !boot || !boot->saturn_state ||
        (device->family != HPCLANG_FAMILY_HP48 && device->family != HPCLANG_FAMILY_HP4950)) {
        errno = ENOSYS;
        return -1;
    }
    if (port == 2) {
        if (device->family != HPCLANG_FAMILY_HP4950 || !hpclang_rpl_stock_port2_reader(0, reader)) {
            errno = ENOSYS;
            return -1;
        }
        *cursor = (struct hpclang_rpl_port_cursor){0x20au, HPCLANG_RPL_FLASH_BANK_NIBBLES, 0};
        return 0;
    }
    if (port == 1) {
        if (device->family != HPCLANG_FAMILY_HP4950 || !hpclang_rpl_stock_port1_reader(reader)) {
            errno = ENOSYS;
            return -1;
        }
        *cursor = (struct hpclang_rpl_port_cursor){0, HPCLANG_RPL_PORT1_NIBBLES, 0};
        return 0;
    }
    *reader = (struct hpclang_rpl_reader){read_nibble, NULL};
    uint32_t start;
    if (read_pointer(0x80716u, &start))
        return -1;
    /* Port 0 belongs to main RAM. Its terminating zero is model dependent. */
    if (start < 0x80000 || start > 0xffffb)
        return port_error(HPCLANG_RPL_SPAN_BOUNDS);
    *cursor = (struct hpclang_rpl_port_cursor){start, 0x100000, 0};
    return 0;
}

static int open_cursor(uint32_t port, struct hpclang_rpl_reader *reader,
                       struct hpclang_rpl_port_cursor *cursor)
{
    if (init_cursor(port, reader, cursor))
        return -1;
    if (port == 2) {
        int recovered = hpclang_stock_flash_recover_tails();
        if (recovered) {
            errno = recovered == HPCLANG_RPL_FLASH_UNSUPPORTED ? ENOSYS
                    : recovered == HPCLANG_RPL_FLASH_FAILED    ? EIO
                                                               : EILSEQ;
            return -1;
        }
    }
    return 0;
}

int hpclang_port_library_is_registered(uint32_t port, uint32_t library_number)
{
    if (port > 1 || library_number > 0xfffu) {
        errno = EINVAL;
        return -1;
    }
    if (library_context())
        return -1;
    struct hpclang_rpl_reader reader;
    struct hpclang_rpl_port_cursor cursor;
    if (init_cursor(port, &reader, &cursor))
        return -1;
    const struct hpclang_rpl_reader stock = {read_nibble, NULL};
    uint32_t bank = 0;
    if (port == 1) {
        int result = hpclang_rpl_stock_eram_selector(&stock, &bank);
        if (result)
            return port_error(result);
    }
    const uint32_t catalog = 0x8611du;
    int result =
        hpclang_rpl_ram_library_registered(&reader, cursor.address, cursor.end, bank, &stock,
                                           catalog, 0x100000u - catalog, library_number);
    return result < 0 ? port_error(result) : result;
}

int hpclang_port1_append_offset(void)
{
    struct hpclang_rpl_reader reader;
    struct hpclang_rpl_port_cursor cursor;
    if (open_cursor(1, &reader, &cursor))
        return -1;
    struct hpclang_rpl_port_entry entry;
    int result;
    do {
        result = hpclang_rpl_port_next(&reader, &cursor, &entry);
    } while (result > 0);
    return result < 0 ? port_error(result) : (int)cursor.address;
}

int hpclang_port2_recover(void)
{
    struct hpclang_rpl_reader reader;
    struct hpclang_rpl_port_cursor cursor;
    return open_cursor(2, &reader, &cursor);
}

static int next_entry(uint32_t port, uint32_t *bank, struct hpclang_rpl_reader *reader,
                      struct hpclang_rpl_port_cursor *cursor, struct hpclang_rpl_port_entry *entry)
{
    if (port != 2)
        return hpclang_rpl_port_next(reader, cursor, entry);
    for (;;) {
        if (*bank >= HPCLANG_RPL_PORT2_BANKS)
            return 0;
        /* Check the native bank identity before interpreting any slots. */
        uint32_t header = 0;
        for (uint32_t i = 0; i < 4; ++i) {
            uint8_t nibble;
            if (!reader->read_nibble(reader->context, 0x200u + i, &nibble))
                return HPCLANG_RPL_SPAN_UNAVAILABLE;
            if (nibble > 15u)
                return HPCLANG_RPL_SPAN_MALFORMED;
            header |= (uint32_t)nibble << (4u * i);
        }
        if (header != (0xf0u | ((*bank + 8u) << 8u)))
            return HPCLANG_RPL_SPAN_MALFORMED;
        int result = hpclang_rpl_flash_next(reader, cursor, entry);
        if (result)
            return result;
        if (++*bank == HPCLANG_RPL_PORT2_BANKS)
            return 0;
        if (!hpclang_rpl_stock_port2_reader(*bank, reader))
            return HPCLANG_RPL_SPAN_UNAVAILABLE;
        *cursor = (struct hpclang_rpl_port_cursor){0x20au, HPCLANG_RPL_FLASH_BANK_NIBBLES, 0};
    }
}

struct hpclang_port_iterator *hpclang_port_iterator_open(uint32_t port)
{
    struct hpclang_rpl_port_cursor cursor;
    struct hpclang_rpl_reader reader;
    if (open_cursor(port, &reader, &cursor))
        return NULL;
    struct hpclang_rpl_port_entry native;
    size_t count = 0, name_bytes = 0;
    uint32_t bank = 0;
    int result;
    while ((result = next_entry(port, &bank, &reader, &cursor, &native)) > 0) {
        if (native.name_length > SIZE_MAX - name_bytes) {
            errno = ENOMEM;
            return NULL;
        }
        name_bytes += native.name_length;
        ++count;
    }
    if (result < 0) {
        port_error(result);
        return NULL;
    }
    if (name_bytes > SIZE_MAX - sizeof(struct hpclang_port_iterator) ||
        count > (SIZE_MAX - sizeof(struct hpclang_port_iterator) - name_bytes) /
                    sizeof(struct port_entry_metadata)) {
        errno = ENOMEM;
        return NULL;
    }
    struct hpclang_port_iterator *iterator =
        malloc(sizeof(*iterator) + count * sizeof(iterator->entries[0]) + name_bytes);
    if (!iterator) {
        errno = ENOMEM;
        return NULL;
    }
    iterator->count = (uint32_t)count;
    iterator->index = 0;
    bank = 0;
    if (init_cursor(port, &reader, &cursor)) {
        free(iterator);
        return NULL;
    }
    uint32_t index = 0;
    /* The raw names follow the fixed-size metadata in iteration order. */
    uint8_t *name = (uint8_t *)(iterator->entries + count);
    iterator->next_name = name;
    while ((result = next_entry(port, &bank, &reader, &cursor, &native)) > 0) {
        if (index == count || native.name_length > name_bytes)
            break;
        iterator->entries[index++] = (struct port_entry_metadata){
            .kind = native.prologue == 0x02b62 ? HPCLANG_PORT_BACKUP : HPCLANG_PORT_LIBRARY,
            .library_number = native.library_number,
            .name_length = native.name_length};
        memcpy(name, native.name, native.name_length);
        name += native.name_length;
        name_bytes -= native.name_length;
    }
    if (result != 0 || index != count || name_bytes) {
        free(iterator);
        if (result < 0)
            port_error(result);
        else
            errno = EBUSY;
        return NULL;
    }
    return iterator;
}

int hpclang_port_iterator_read(struct hpclang_port_iterator *iterator,
                               struct hpclang_port_entry *entry)
{
    if (!iterator || !entry || entry->size < sizeof(*entry) ||
        entry->version != HPCLANG_PORT_ENTRY_VERSION) {
        errno = EINVAL;
        return -1;
    }
    if (iterator->index == iterator->count)
        return 0;
    const struct port_entry_metadata *metadata = &iterator->entries[iterator->index++];
    *entry = (struct hpclang_port_entry){.size = entry->size,
                                         .version = HPCLANG_PORT_ENTRY_VERSION,
                                         .kind = metadata->kind,
                                         .library_number = metadata->library_number,
                                         .name_length = metadata->name_length};
    memcpy(entry->name, iterator->next_name, metadata->name_length);
    iterator->next_name += metadata->name_length;
    return 1;
}

void hpclang_port_iterator_close(struct hpclang_port_iterator *iterator)
{
    free(iterator);
}

struct hpclang_object *hpclang_port_backup_get(uint32_t port, const uint8_t *name,
                                               uint32_t name_length)
{
    if ((!name && name_length) || name_length >= HPCLANG_PORT_NAME_CAPACITY) {
        errno = EINVAL;
        return NULL;
    }
    struct hpclang_rpl_port_cursor cursor;
    struct hpclang_rpl_reader reader;
    if (open_cursor(port, &reader, &cursor))
        return NULL;
    struct hpclang_rpl_port_entry entry;
    int result;
    uint32_t bank = 0;
    while ((result = next_entry(port, &bank, &reader, &cursor, &entry)) > 0) {
        if (entry.prologue != 0x02b62 || entry.name_length != name_length ||
            (name_length && memcmp(entry.name, name, name_length)))
            continue;
        struct hpclang_object *object = NULL;
        if (hpclang_object_snapshot_copy_embedded(&reader, entry.value_address, entry.value_span,
                                                  &object))
            return NULL;
        return object;
    }
    if (result < 0)
        port_error(result);
    else
        errno = ENOENT;
    return NULL;
}

struct hpclang_object *hpclang_port_library_get(uint32_t port, uint32_t library_number)
{
    if (library_number > 0xfff) {
        errno = EINVAL;
        return NULL;
    }
    struct hpclang_rpl_port_cursor cursor;
    struct hpclang_rpl_reader reader;
    if (open_cursor(port, &reader, &cursor))
        return NULL;
    struct hpclang_rpl_port_entry entry;
    int result;
    uint32_t bank = 0;
    while ((result = next_entry(port, &bank, &reader, &cursor, &entry)) > 0) {
        if (entry.prologue != 0x02b40 || entry.library_number != library_number)
            continue;
        struct hpclang_object *object = NULL;
        if (hpclang_object_snapshot_copy(&reader, entry.value_address, entry.value_span, &object))
            return NULL;
        return object;
    }
    if (result < 0)
        port_error(result);
    else
        errno = ENOENT;
    return NULL;
}
