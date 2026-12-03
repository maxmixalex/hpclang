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
#include "rpl-port-mutation.h"
#include "rpl-stock-memory.h"
#include "rpl-flash-record.h"
#include "stock-flash.h"
#include "runtime-stop.h"

static int snapshot_read(void *context, uint32_t offset, uint8_t *value)
{
    const struct hpclang_object *const *object = context;
    return hpclang_object_snapshot_read_nibble(*object, offset, value);
}

static int mutation_result(int result);
static int flash_result(int result);

static int writable_port(uint32_t port, int allow_extended)
{
    if (port > 2) {
        errno = EINVAL;
        return -1;
    }
    const struct hpclang_device_info *device = hpclang_device_info();
    const struct hpclang_boot_info *boot = hpclang_boot_info();
    if (!device || !boot || !boot->saturn_state ||
        (port > 0 && (!allow_extended || device->family != HPCLANG_FAMILY_HP4950)) ||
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

static int write_backup(uint32_t port, const uint8_t *name, uint32_t name_length,
                        const struct hpclang_object *value, int replace)
{
    if ((!name && name_length) || name_length > 255 || !value) {
        errno = EINVAL;
        return -1;
    }
    if (writable_port(port, !replace || port == 2))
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
    int available = port == 1 ? hpclang_rpl_stock_port1_mutation_io(&io, &limit)
                              : hpclang_rpl_stock_mutation_io(&io, &memory);
    if (!available) {
        free(packed);
        errno = ENOSYS;
        return -1;
    }
    result = port == 1 ? hpclang_rpl_port1_create_backup(&io, limit, packed, span)
             : replace ? hpclang_rpl_port0_replace_backup(&io, packed, span)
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

int hpclang_port_library_number(const struct hpclang_object *library)
{
    if (!library || library->kind != HPCLANG_OBJECT_LIBRARY) {
        errno = EINVAL;
        return -1;
    }
    const struct hpclang_rpl_reader reader = {snapshot_read, &library};
    struct hpclang_rpl_port_cursor cursor = {.end = library->nibble_count};
    struct hpclang_rpl_port_entry entry;
    if (hpclang_rpl_port_next(&reader, &cursor, &entry) != 1 || entry.prologue != 0x02b40u ||
        entry.span != library->nibble_count) {
        errno = EILSEQ;
        return -1;
    }
    return (int)entry.library_number;
}

int hpclang_port_library_export(const struct hpclang_object *library, uint8_t *packed,
                                size_t capacity)
{
    if (!packed && capacity) {
        errno = EINVAL;
        return -1;
    }
    if (hpclang_port_library_number(library) < 0)
        return -1;
    uint32_t nibbles = library->nibble_count;
    if (packed) {
        size_t bytes = (nibbles + 1u) / 2u;
        if (capacity < bytes) {
            errno = ENOBUFS;
            return -1;
        }
        memcpy(packed, library->data, bytes);
        if (nibbles & 1u)
            packed[bytes - 1] &= 0x0fu;
    }
    return (int)nibbles;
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
    if (writable_port(port, 1))
        return -1;
    if (port == 2)
        return write_flash_library(library, 0);
    struct hpclang_rpl_stock_memory memory;
    struct hpclang_rpl_mutation_io io;
    uint32_t limit;
    int available = port == 1 ? hpclang_rpl_stock_port1_mutation_io(&io, &limit)
                              : hpclang_rpl_stock_mutation_io(&io, &memory);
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
    if (port == 1) {
        errno = ENOSYS;
        return -1;
    }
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
    struct hpclang_rpl_stock_memory memory;
    struct hpclang_rpl_mutation_io io;
    if (!hpclang_rpl_stock_mutation_io(&io, &memory)) {
        errno = ENOSYS;
        return -1;
    }
    return mutation_result(
        hpclang_rpl_port0_replace_library(&io, library->data, library->nibble_count));
}

int hpclang_port_library_remove(uint32_t port, uint32_t library_number)
{
    if (editable_library(port, library_number, HPCLANG_PORT_REMOVE_LIBRARY))
        return -1;
    if (port == 2)
        return flash_result(hpclang_stock_flash_remove_library(library_number));
    struct hpclang_rpl_stock_memory memory;
    struct hpclang_rpl_mutation_io io;
    if (!hpclang_rpl_stock_mutation_io(&io, &memory)) {
        errno = ENOSYS;
        return -1;
    }
    return mutation_result(hpclang_rpl_port0_remove_library(&io, library_number));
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
    if (writable_port(port, port == 2))
        return -1;
    if (port == 2)
        return flash_result(hpclang_stock_flash_remove_backup(name, name_length));
    struct hpclang_rpl_stock_memory memory;
    struct hpclang_rpl_mutation_io io;
    if (!hpclang_rpl_stock_mutation_io(&io, &memory)) {
        errno = ENOSYS;
        return -1;
    }
    return mutation_result(hpclang_rpl_port0_remove_backup(&io, name, name_length));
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
