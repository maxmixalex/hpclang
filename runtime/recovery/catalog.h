#ifndef HPCLANG_RECOVERY_CATALOG_H
#define HPCLANG_RECOVERY_CATALOG_H

#include "../core/rpl-flash-service.h"

/* The original HP49g+/HP50g catalogs live in main RAM. The switch table
 * uses ROM addresses. Never accept a reference into writable Flash here. */
static int recovery_nibble(void *context, uint32_t address, uint8_t *value)
{
    const volatile uint32_t *map = context;
    uintptr_t first = (uintptr_t)map;
    if ((first & 3u) || first < 0x08000000u || first > 0x08080000u - 256u * 4u ||
        address >= 0x100000u)
        return 0;
    uint32_t page = map[address >> 12];
    if ((page & 2047u) ||
        !(page <= 0x140000u - 2048u || (page >= 0x08000000u && page <= 0x08080000u - 2048u)))
        return 0;
    *value = (*(volatile uint8_t *)(uintptr_t)(page + ((address & 4095u) >> 1)) >>
              (4u * (address & 1u))) &
             15u;
    return 1;
}

static inline struct hpclang_rpl_flash_catalog
recovery_catalog(const struct hpclang_rpl_reader *reader)
{
    return (struct hpclang_rpl_flash_catalog){reader, 0x8611du, 3u + 128u * 16u, 0x26bbbu};
}

#endif
