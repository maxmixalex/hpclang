#include <stddef.h>
#include <hpclang/abi.h>
#include <hpclang/target.h>
#include <hpclang/time.h>
#include "clock-internal.h"
#include "irq.h"
#include "stock-flash.h"
#include "rpl-stock-memory.h"

/* Exchanges L1[0:2] with the two descriptors, preserving dirty RAM and
 * invalidating Flash aliases. Caller must mask IRQ/FIQ and execute in RAM. */
void hpclang_flash_mapping_swap(uint32_t descriptors[2]);

/* Assembly MMIO also handles physical address zero without a C null dereference. */
uint16_t hpclang_flash_read16(void *context, uint32_t address);
void hpclang_flash_write16(void *context, uint32_t address, uint16_t value);

static uint32_t flash_time_us(void *context)
{
    (void)context;
    return (uint32_t)hpclang_time_monotonic_us_masked();
}

struct flash_owner
{
    uint32_t descriptors[2], irq;
};

static const struct hpclang_sst_bus bus = {0, hpclang_flash_read16, hpclang_flash_write16,
                                           flash_time_us};
static const struct hpclang_sst_region user_flash = {0x140000u, 0x200000u, 4096u};

static int open_flash(struct flash_owner *owner)
{
    const struct hpclang_boot_info *boot = hpclang_boot_info();
    if (!boot || !boot->saturn_state ||
        (boot->model != HPCLANG_MODEL_HP49GPLUS && boot->model != HPCLANG_MODEL_HP50G))
        return HPCLANG_SST_UNSUPPORTED;
    uint64_t now;
    if (hpclang_time_read_us(&now))
        return HPCLANG_SST_INVALID;

    owner->irq = hpclang_irq_save_disable();
    const volatile uint32_t *l1 = (const void *)(uintptr_t)0x07f00000u;
    for (uint32_t i = 0; i < 2; ++i) {
        uint32_t old = l1[i];
        if ((old & 0xfff00803u) != ((i << 20u) | 0x802u)) {
            hpclang_irq_restore(owner->irq);
            return HPCLANG_SST_UNSUPPORTED;
        }
        /* Keep the physical section/domain, grant user writes and clear C/B. */
        owner->descriptors[i] = (old & ~0xcu) | 0xc00u;
    }
    hpclang_flash_mapping_swap(owner->descriptors);
    return HPCLANG_SST_OK;
}

static void close_flash(struct flash_owner *owner)
{
    hpclang_flash_mapping_swap(owner->descriptors);
    hpclang_irq_restore(owner->irq);
}

int hpclang_stock_flash_identify(struct hpclang_sst_device *device)
{
    if (!device)
        return HPCLANG_SST_INVALID;
    *device = (struct hpclang_sst_device){0};
    struct flash_owner owner;
    int result = open_flash(&owner);
    if (result != HPCLANG_SST_OK)
        return result;
    result = hpclang_sst_identify(&bus, device);
    /* identify always exits query mode, including unsupported chips/CFI. */
    close_flash(&owner);
    return result;
}

static int open_writable_flash(struct flash_owner *owner)
{
    int result = open_flash(owner);
    if (result != HPCLANG_SST_OK)
        return result;
    struct hpclang_sst_device device;
    result = hpclang_sst_identify(&bus, &device);
    if (result == HPCLANG_SST_OK &&
        (device.bytes != user_flash.end || device.sector_bytes != user_flash.sector_bytes))
        result = HPCLANG_SST_UNSUPPORTED;
    if (result != HPCLANG_SST_OK)
        close_flash(owner);
    return result;
}

static int finish_command(int result, uint32_t address, uint16_t value, uint32_t bytes)
{
    if (result == HPCLANG_SST_BUSY) {
        /* F0 cannot abort SST programming/erasure. Retain exclusive RAM
         * execution until completion, then independently verify the data. */
        while (hpclang_sst_wait_ready(&bus, address, 100000u) == HPCLANG_SST_BUSY) {
        }
        result = HPCLANG_SST_OK;
        for (uint32_t offset = 0; offset < bytes; offset += 2u)
            if (hpclang_flash_read16(0, address + offset) != value)
                result = HPCLANG_SST_VERIFY;
    }
    return result;
}

static uint16_t packed_word(const uint8_t *data)
{
    return (uint16_t)((uint16_t)data[0] | (uint16_t)data[1] << 8u);
}

int hpclang_stock_flash_program(uint32_t address, const uint8_t *data, uint32_t bytes)
{
    if (!data || !bytes || ((address | bytes) & 1u) || address < user_flash.first ||
        address >= user_flash.end || bytes > user_flash.end - address)
        return HPCLANG_SST_INVALID;
    struct flash_owner owner;
    int result = open_writable_flash(&owner);
    if (result != HPCLANG_SST_OK)
        return result;
    for (uint32_t offset = 0; offset < bytes; offset += 2u) {
        uint16_t value = packed_word(data + offset);
        if ((hpclang_flash_read16(0, address + offset) & value) != value) {
            result = HPCLANG_SST_NEEDS_ERASE;
            goto done;
        }
    }
    hpclang_rpl_stock_port1_tail.end = 0;
    for (uint32_t offset = 0; offset < bytes; offset += 2u) {
        uint16_t value = packed_word(data + offset);
        result = hpclang_sst_program_word(&bus, &user_flash, address + offset, value, 1000u);
        result = finish_command(result, address + offset, value, 2u);
        if (result != HPCLANG_SST_OK)
            break;
    }
done:
    close_flash(&owner);
    return result;
}

int hpclang_stock_flash_program_word(uint32_t address, uint16_t value)
{
    const uint8_t data[2] = {(uint8_t)value, (uint8_t)(value >> 8u)};
    return hpclang_stock_flash_program(address, data, sizeof(data));
}

int hpclang_stock_flash_erase_sector(uint32_t address)
{
    if (address < user_flash.first || address >= user_flash.end ||
        (address & (user_flash.sector_bytes - 1u)))
        return HPCLANG_SST_INVALID;
    struct flash_owner owner;
    int result = open_writable_flash(&owner);
    if (result != HPCLANG_SST_OK)
        return result;
    hpclang_rpl_stock_port1_tail.end = 0;
    result = hpclang_sst_erase_sector(&bus, &user_flash, address, 100000u);
    result = finish_command(result, address, UINT16_MAX, user_flash.sector_bytes);
    close_flash(&owner);
    return result;
}

static int append_read(void *context, uint32_t address, uint16_t *value)
{
    *value = hpclang_flash_read16(context, address);
    return 1;
}

static int append_program(void *context, uint32_t address, uint16_t value)
{
    (void)context;
    hpclang_rpl_stock_port1_tail.end = 0;
    int result = hpclang_sst_program_word(&bus, &user_flash, address, value, 1000u);
    return finish_command(result, address, value, 2u) == HPCLANG_SST_OK;
}

#ifdef HPCLANG_FLASH_RECOVERY
#include <errno.h>
#include <stdlib.h>
#include <hpclang/port.h>
#include "hpclang-recovery-binding.h"
#include "../recovery/catalog.h"

#include "rpl-flash-guard.h"
#include "rpl-shift-ports.h"
#include "rpl-rom-profile.h"
#include "rpl-stock-rom.h"

int hpclang_stock_flash_service_ranges(struct hpclang_rpl_flash_service_ranges *ranges)
{
    const struct hpclang_boot_info *boot = hpclang_boot_info();
    const volatile uint32_t *l1 = (const void *)0x07f00000u;
    if (!boot || !boot->saturn_state ||
        (boot->model != HPCLANG_MODEL_HP49GPLUS && boot->model != HPCLANG_MODEL_HP50G) ||
        (l1[0x80] & 0xfff00803u) != 0x08000802u || (l1[0] & 0xfff00803u) != 0x802u ||
        (l1[1] & 0xfff00803u) != 0x100802u)
        return HPCLANG_RPL_FLASH_UNSUPPORTED;
    const struct hpclang_rpl_reader reader = {recovery_nibble,
                                              (void *)(uintptr_t)boot->saturn_state};
    const struct hpclang_rpl_flash_catalog catalog = recovery_catalog(&reader);
    const struct hpclang_rpl_flash_service service = {&catalog, HPCLANG_RECOVERY_NUMBER,
                                                      hpclang_recovery_pin, NULL};
    const struct hpclang_rpl_flash_io io = {NULL, append_read, NULL, user_flash.first,
                                            user_flash.end};
    return hpclang_rpl_flash_service_ranges(&io, &service, ranges);
}

static int service_check(const struct hpclang_rpl_flash_catalog *catalog, uint32_t first,
                         uint32_t library_bytes)
{
    const struct hpclang_boot_info *boot = hpclang_boot_info();
    const uint32_t *map = (const uint32_t *)(uintptr_t)boot->saturn_state;
    struct hpclang_rpl_stock_rom rom;
    const struct hpclang_rpl_rom_profile *profile;
    uint32_t physical;
    const volatile uint32_t *l1 = (const void *)0x07f00000u;
    if ((l1[0x80] & 0xfff00803u) != 0x08000802u || boot->saturn_state < 0x08000000u ||
        boot->saturn_state > 0x08080000u - 0xc60u || (boot->saturn_state & 3u) ||
        hpclang_rpl_stock_resolve_span(map, 0, 0x40000u, &physical) || physical != 0xc0000u ||
        hpclang_rpl_stock_rom_reader(&rom) ||
        hpclang_rpl_rom_profile_identify(hpclang_rpl_stock_rom_read, &rom, boot->model, &profile))
        return HPCLANG_RPL_FLASH_UNSUPPORTED;
    int result = hpclang_rpl_flash_guard_capacity(catalog->reader, library_bytes);
    if (result)
        return result;
    result = hpclang_rpl_startup_check_ports(catalog->reader, HPCLANG_RECOVERY_NUMBER);
    if (result)
        return result == HPCLANG_RPL_MUTATION_BUSY ? HPCLANG_RPL_FLASH_BUSY
               : result == HPCLANG_RPL_MUTATION_IO ? HPCLANG_RPL_FLASH_FAILED
                                                   : HPCLANG_RPL_FLASH_UNSUPPORTED;
    /* A direct write can tear before the old status or intent closes,
     * causing the same restart as an interrupted erase. */
    if (!first)
        return 0;
    return hpclang_rpl_flash_guard_suffix(catalog, map, (const void *)0x08000000u,
                                          (const void *)0x140000u, first, profile->eram_switch);
}

static int service_erase(void *context, uint32_t address)
{
    (void)context;
    hpclang_rpl_stock_port1_tail.end = 0;
    int result = hpclang_sst_erase_sector(&bus, &user_flash, address, 100000u);
    return finish_command(result, address, UINT16_MAX, user_flash.sector_bytes) == HPCLANG_SST_OK;
}

enum service_action
{
    service_write,
    service_enroll,
    service_unenroll
};

/* One lease covers selection, any replay, physical reclamation and retry.
 * Allocate before disabling interrupts. All application data is in RAM. */
static int service_request(const uint8_t *record, uint32_t bytes, int library, int replace,
                           enum service_action action)
{
    uint8_t *scratch = action == service_write ? malloc(HPCLANG_RPL_FLASH_SECTOR_BYTES) : NULL;
    if (action == service_write && !scratch)
        return HPCLANG_RPL_FLASH_NOMEM;
    struct flash_owner owner;
    int result = open_writable_flash(&owner);
    if (result == HPCLANG_SST_OK) {
        const struct hpclang_rpl_reader reader = {
            recovery_nibble, (void *)(uintptr_t)hpclang_boot_info()->saturn_state};
        const struct hpclang_rpl_flash_catalog catalog = recovery_catalog(&reader);
        const struct hpclang_rpl_flash_service service = {&catalog, HPCLANG_RECOVERY_NUMBER,
                                                          hpclang_recovery_pin, service_check};
        const struct hpclang_rpl_flash_replay_io io = {
            {NULL, append_read, append_program, user_flash.first, user_flash.end}, service_erase};
        if (action == service_enroll)
            result = hpclang_rpl_flash_service_enroll(&io.flash, &service);
        else if (action == service_unenroll)
            result = hpclang_rpl_flash_service_unenroll(&io.flash, &service);
        else
            result = hpclang_rpl_flash_service_write_owned(&io, &service, record, bytes, library,
                                                           replace, scratch,
                                                           HPCLANG_RPL_FLASH_SECTOR_BYTES);
        close_flash(&owner);
    } else {
        result = result == HPCLANG_SST_UNSUPPORTED ? HPCLANG_RPL_FLASH_UNSUPPORTED
                                                   : HPCLANG_RPL_FLASH_FAILED;
    }
    free(scratch);
    return result;
}

static int enrollment_request(enum service_action action)
{
    int result = service_request(NULL, 0, 0, 0, action);
    if (!result)
        return 0;
    errno = result == HPCLANG_RPL_FLASH_OCCUPIED      ? EEXIST
            : result == HPCLANG_RPL_FLASH_BUSY        ? EBUSY
            : result == HPCLANG_RPL_FLASH_NOMEM       ? ENOMEM
            : result == HPCLANG_RPL_FLASH_NOSPACE     ? ENOSPC
            : result == HPCLANG_RPL_FLASH_NOT_FOUND   ? ENOENT
            : result == HPCLANG_RPL_FLASH_UNSUPPORTED ? ENOSYS
            : result == HPCLANG_RPL_FLASH_FAILED      ? EIO
                                                      : EILSEQ;
    return -1;
}

int hpclang_port2_enroll(void)
{
    return enrollment_request(service_enroll);
}

int hpclang_port2_unenroll(void)
{
    return enrollment_request(service_unenroll);
}
#endif

int hpclang_stock_flash_append(uint32_t address, const uint8_t *record, uint32_t bytes)
{
    if (address < user_flash.first || address >= user_flash.end || (address & 0x1ffffu) < 0x105u)
        return HPCLANG_RPL_FLASH_INVALID;
    struct flash_owner owner;
    int result = open_writable_flash(&owner);
    if (result != HPCLANG_SST_OK)
        return result == HPCLANG_SST_UNSUPPORTED ? HPCLANG_RPL_FLASH_UNSUPPORTED
                                                 : HPCLANG_RPL_FLASH_FAILED;
    uint32_t bank = address & ~0x1ffffu;
    const struct hpclang_rpl_flash_io io = {0, append_read, append_program, bank + 0x104u,
                                            bank + 0x20000u};
    result = hpclang_rpl_flash_append(&io, address, record, bytes);
    close_flash(&owner);
    return result;
}

int hpclang_stock_flash_recover_tail(uint32_t bank_index)
{
    if (bank_index >= 6u)
        return HPCLANG_RPL_FLASH_INVALID;
    struct flash_owner owner;
    int result = open_writable_flash(&owner);
    if (result != HPCLANG_SST_OK)
        return result == HPCLANG_SST_UNSUPPORTED ? HPCLANG_RPL_FLASH_UNSUPPORTED
                                                 : HPCLANG_RPL_FLASH_DIRTY;
    uint32_t bank = user_flash.first + bank_index * 0x20000u;
    const struct hpclang_rpl_flash_io io = {0, append_read, append_program, bank + 0x104u,
                                            bank + 0x20000u};
    if (hpclang_flash_read16(0, bank + 0x100u) != (0xf0u | ((bank_index + 8u) << 8u)))
        result = HPCLANG_RPL_FLASH_DIRTY;
    else
        result = hpclang_rpl_flash_recover_tail(&io, bank + 0x105u, bank + 0x20000u);
    close_flash(&owner);
    return result;
}

int hpclang_stock_flash_recover_tails(void)
{
    struct flash_owner owner;
    int result = open_writable_flash(&owner);
    if (result != HPCLANG_SST_OK)
        return result == HPCLANG_SST_UNSUPPORTED ? HPCLANG_RPL_FLASH_UNSUPPORTED
                                                 : HPCLANG_RPL_FLASH_DIRTY;
    const struct hpclang_rpl_flash_io io = {0, append_read, append_program, user_flash.first,
                                            user_flash.end};
    result = hpclang_rpl_flash_prepare_write(&io);
    close_flash(&owner);
    return result;
}

int hpclang_stock_flash_finish_commit(uint32_t address, const uint8_t *record, uint32_t bytes)
{
    if (address < user_flash.first || address >= user_flash.end || (address & 0x1ffffu) < 0x105u)
        return HPCLANG_RPL_FLASH_INVALID;
    struct flash_owner owner;
    int result = open_writable_flash(&owner);
    if (result != HPCLANG_SST_OK)
        return result == HPCLANG_SST_UNSUPPORTED ? HPCLANG_RPL_FLASH_UNSUPPORTED
                                                 : HPCLANG_RPL_FLASH_DIRTY;
    uint32_t bank = address & ~0x1ffffu;
    const struct hpclang_rpl_flash_io io = {0, append_read, append_program, bank + 0x104u,
                                            bank + 0x20000u};
    result = hpclang_rpl_flash_finish_commit(&io, address, record, bytes);
    close_flash(&owner);
    return result;
}

static int open_prepared_flash(struct flash_owner *owner)
{
    int result = open_writable_flash(owner);
    if (result != HPCLANG_SST_OK)
        return result == HPCLANG_SST_UNSUPPORTED ? HPCLANG_RPL_FLASH_UNSUPPORTED
                                                 : HPCLANG_RPL_FLASH_FAILED;
    const struct hpclang_rpl_flash_io io = {0, append_read, append_program, user_flash.first,
                                            user_flash.end};
    result = hpclang_rpl_flash_prepare_write(&io);
    if (result != HPCLANG_RPL_FLASH_WRITTEN)
        close_flash(owner);
    return result;
}

static int create_record(const uint8_t *record, uint32_t bytes, int library)
{
#ifdef HPCLANG_FLASH_RECOVERY
    return service_request(record, bytes, library, 0, service_write);
#else
    struct flash_owner owner;
    int result = open_writable_flash(&owner);
    if (result != HPCLANG_SST_OK)
        return result == HPCLANG_SST_UNSUPPORTED ? HPCLANG_RPL_FLASH_UNSUPPORTED
                                                 : HPCLANG_RPL_FLASH_FAILED;
    const struct hpclang_rpl_flash_io io = {0, append_read, append_program, user_flash.first,
                                            user_flash.end};
    result = hpclang_rpl_flash_create_owned(&io, record, bytes, library, NULL);
    close_flash(&owner);
    return result;
#endif
}

int hpclang_stock_flash_create_backup(const uint8_t *record, uint32_t bytes)
{
    return create_record(record, bytes, 0);
}

int hpclang_stock_flash_create_library(const uint8_t *record, uint32_t bytes)
{
    return create_record(record, bytes, 1);
}

static int remove_record(const uint8_t *name, uint32_t name_length, const uint32_t *library)
{
    struct flash_owner owner;
    int result = open_prepared_flash(&owner);
    if (result != HPCLANG_RPL_FLASH_WRITTEN)
        return result;
    const struct hpclang_rpl_flash_io io = {0, append_read, append_program, user_flash.first,
                                            user_flash.end};
    uint32_t attempted = UINT32_MAX;
    result = library ? hpclang_rpl_flash_remove_library(&io, *library, &attempted)
                     : hpclang_rpl_flash_remove_backup(&io, name, name_length, &attempted);
    if (result == HPCLANG_RPL_FLASH_DIRTY && attempted != UINT32_MAX) {
        /* Preserve payload and mapping ownership until the native tombstone
         * is verified. Never resume Stock with a partial status byte. */
        while (hpclang_rpl_flash_finish_remove(&io, attempted) != HPCLANG_RPL_FLASH_WRITTEN) {
        }
        result = HPCLANG_RPL_FLASH_WRITTEN;
    }
    close_flash(&owner);
    return result;
}

int hpclang_stock_flash_remove_backup(const uint8_t *name, uint32_t name_length)
{
    return remove_record(name, name_length, NULL);
}

int hpclang_stock_flash_remove_library(uint32_t number)
{
    return remove_record(NULL, 0, &number);
}

static int replace_record(const uint8_t *record, uint32_t bytes, int library)
{
#ifdef HPCLANG_FLASH_RECOVERY
    return service_request(record, bytes, library, 1, service_write);
#else
    struct flash_owner owner;
    int result = open_prepared_flash(&owner);
    if (result != HPCLANG_RPL_FLASH_WRITTEN)
        return result;
    const struct hpclang_rpl_flash_io io = {0, append_read, append_program, user_flash.first,
                                            user_flash.end};
    struct hpclang_rpl_flash_replacement transaction = {UINT32_MAX, UINT32_MAX, 0};
    result = library ? hpclang_rpl_flash_replace_library(&io, record, bytes, &transaction)
                     : hpclang_rpl_flash_replace_backup(&io, record, bytes, &transaction);
    if (result == HPCLANG_RPL_FLASH_DIRTY && transaction.new_slot != UINT32_MAX) {
        /* Retain the mapping until durable recovery establishes the outcome,
         * including publication that succeeded without an acknowledgement. */
        do {
            result = hpclang_rpl_flash_finish_replace(&io, &transaction);
        } while (result == HPCLANG_RPL_FLASH_DIRTY);
    }
    close_flash(&owner);
    return result;
#endif
}

int hpclang_stock_flash_replace_backup(const uint8_t *record, uint32_t bytes)
{
    return replace_record(record, bytes, 0);
}

int hpclang_stock_flash_replace_library(const uint8_t *record, uint32_t bytes)
{
    return replace_record(record, bytes, 1);
}
