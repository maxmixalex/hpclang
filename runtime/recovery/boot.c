#include <stddef.h>
#include "catalog.h"
#include "clock-internal.h"
#include "sst-flash.h"

void hpclang_flash_mapping_swap(uint32_t descriptors[2]);
uint16_t hpclang_flash_read16(void *context, uint32_t address);
void hpclang_flash_write16(void *context, uint32_t address, uint16_t value);

/* The packager fills both ELF symbols before the library leaves the build. */
const volatile uint32_t hpclang_recovery_library_id = UINT32_MAX;
_Alignas(4) const volatile uint8_t hpclang_recovery_identity[48] = "HPCROOT1";
static uint8_t image[HPCLANG_RPL_FLASH_SECTOR_BYTES];
static const struct hpclang_sst_region region = {0x140000u, 0x200000u, sizeof image};
static int attempted;
__thread int errno;

/* Callback addresses must be local to this position-independent image. */
static uint16_t read_word(void *context, uint32_t address)
{
    return hpclang_flash_read16(context, address);
}

static void write_word(void *context, uint32_t address, uint16_t value)
{
    hpclang_flash_write16(context, address, value);
}

static uint32_t clock_us(void *context)
{
    (void)context;
    return (uint32_t)hpclang_time_monotonic_us_masked();
}

static int read_flash(void *context, uint32_t address, uint16_t *value)
{
    if (address < region.first || address >= region.end || (address & 1u))
        return 0;
    *value = read_word(context, address);
    return 1;
}

static int settle(const struct hpclang_sst_bus *bus, uint32_t address, int status)
{
    while (status == HPCLANG_SST_BUSY)
        status = hpclang_sst_wait_ready(bus, address, 100000u);
    return status == HPCLANG_SST_OK;
}

static int program(void *context, uint32_t address, uint16_t value)
{
    attempted = 1;
    return settle(context, address,
                  hpclang_sst_program_word(context, &region, address, value, 1000u));
}

static int erase(void *context, uint32_t address)
{
    attempted = 1;
    return settle(context, address, hpclang_sst_erase_sector(context, &region, address, 100000u));
}

/* Entry owns the stack, BSS, IRQ mask and code copy. No Stock calls, HOME
 * variables or user stack cells are used. A clean or unprovisioned boot
 * returns without a single Flash program or sector erase. */
int admission(const uint32_t *map, uintptr_t first, uintptr_t end)
{
    const volatile uint32_t *l1 = (const void *)0x07f00000u;
    if (first < 0x08000000u || end > 0x08080000u || first >= end ||
        (l1[0x80] & 0xfff00803u) != 0x08000802u || (l1[0] & 0xfff00803u) != 0x802u ||
        (l1[1] & 0xfff00803u) != 0x100802u)
        return 1;

    uint32_t descriptors[2] = {(l1[0] & ~0xcu) | 0xc00u, (l1[1] & ~0xcu) | 0xc00u};
    hpclang_flash_mapping_swap(descriptors);
    /* Keep the bus local. A constant initializer would embed absolute code pointers. */
    struct hpclang_sst_bus bus = {descriptors, read_word, write_word, clock_us};
    struct hpclang_sst_device device;
    int restart = 0;
    if (hpclang_sst_identify(&bus, &device) == HPCLANG_SST_OK && device.bytes == region.end &&
        device.sector_bytes == region.sector_bytes) {
        const struct hpclang_rpl_reader reader = {recovery_nibble, (void *)map};
        const struct hpclang_rpl_flash_catalog catalog = recovery_catalog(&reader);
        uint8_t pin[sizeof hpclang_recovery_identity];
        for (unsigned i = 0; i < sizeof pin; ++i)
            pin[i] = hpclang_recovery_identity[i];
        const struct hpclang_rpl_flash_service service = {&catalog, hpclang_recovery_library_id,
                                                          pin, NULL};
        const struct hpclang_rpl_flash_replay_io io = {
            {&bus, read_flash, program, region.first, region.end}, erase};
        int result;
        do {
            result = hpclang_rpl_flash_service_resume(&io, &service, image, sizeof image);
        } while (attempted && result);
        /* A cut can occur after retirement, while the caller retries the
         * ordinary append or replacement. The verified root may also settle
         * those native tails. An inactive service cannot run this step. */
        if (!result) {
            restart = attempted;
            if (!hpclang_rpl_flash_prepare_write(&io.flash))
                restart = attempted;
        }
    }
    hpclang_flash_mapping_swap(descriptors);
    /* admission-entry restores the Stock stack and interrupts before it
     * asks Stock to rebuild the catalog from the restored allocations. */
    return restart ? 2 : 1;
}
