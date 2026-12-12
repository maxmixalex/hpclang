#ifndef HPCLANG_RPL_FLASH_SERVICE_H
#define HPCLANG_RPL_FLASH_SERVICE_H

#include "rpl-flash-replay.h"
#include "rpl-recovery-identity.h"

/* Pinned by the installed package or its matching application build. The
 * live Stock catalog is a separate input and must remain stable. */
struct hpclang_rpl_flash_service
{
    const struct hpclang_rpl_flash_catalog *catalog;
    uint32_t number;
    const uint8_t *identity; /* HPCLANG_RPL_RECOVERY_IDENTITY_BYTES */
    /* Required before publication. A zero first address means enrollment
     * or direct write. Otherwise also check references into the suffix to erase.
     * Stock startup can only finish an existing operation. */
    int (*check)(const struct hpclang_rpl_flash_catalog *, uint32_t first, uint32_t library_bytes);
};

/* The closed service has no Saturn pointers into user RAM. Only the two
 * verified allocations may be omitted from a RAM relocation scan. */
struct hpclang_rpl_flash_service_ranges
{
    uint32_t library, library_bytes, pool, pool_bytes;
};

int hpclang_rpl_flash_service_ranges(const struct hpclang_rpl_flash_io *io,
                                     const struct hpclang_rpl_flash_service *service,
                                     struct hpclang_rpl_flash_service_ranges *ranges);

/* Explicit enrollment only. Claim an entirely erased native tail immediately
 * after the registered sealed library or at the start of a fixed fallback
 * bank when the adjacent extent cannot fit. Never adopt or overwrite an existing
 * object. A failed enrollment can strand an inert slot but cannot arm a replay. */
int hpclang_rpl_flash_service_enroll(const struct hpclang_rpl_flash_io *io,
                                     const struct hpclang_rpl_flash_service *service);

/* Retire a matching enrollment only if no sector or native write needs
 * repair. Keep the allocation occupied. No erase or implicit replay. */
int hpclang_rpl_flash_service_unenroll(const struct hpclang_rpl_flash_io *io,
                                       const struct hpclang_rpl_flash_service *service);

/* Reacquire the installed root before examining its log. On publication a
 * single transaction owns the target suffix until verified retirement. A
 * closed log never overlays a subsequently reused target. Caller supplies
 * one disjoint sector of scratch RAM and holds exclusive Flash mapping and
 * execution ownership. Do not release a partially repaired bank on DIRTY. */
int hpclang_rpl_flash_service_resume(const struct hpclang_rpl_flash_replay_io *io,
                                     const struct hpclang_rpl_flash_service *service,
                                     uint8_t *scratch, uint32_t capacity);

/* As for resume. Only use after a validated write ran out of space while
 * holding the mapping. Caller must exclude live references to the deleted
 * suffix. A successful call frees space, never synthesizes a lost request. */
int hpclang_rpl_flash_service_make_room(const struct hpclang_rpl_flash_replay_io *io,
                                        const struct hpclang_rpl_flash_service *service,
                                        uint32_t bytes, uint8_t *scratch, uint32_t capacity);

/* Enrolled write path. The caller owns the complete mapping and input
 * throughout. The service check must exclude references from the first
 * byte to reclaim, including the old backup in a final-record rewrite.
 * Retain control until an attempted publication has settled. */
int hpclang_rpl_flash_service_write_owned(const struct hpclang_rpl_flash_replay_io *io,
                                          const struct hpclang_rpl_flash_service *service,
                                          const uint8_t *record, uint32_t bytes, int library,
                                          int replace, uint8_t *scratch, uint32_t capacity);

#endif
