#ifndef HPCLANG_RPL_FLASH_OPERATIONS_H
#define HPCLANG_RPL_FLASH_OPERATIONS_H

#include "rpl-flash-replay.h"

/* Internal primitives for the authenticated recovery paths. The caller owns
 * the mapped chip, all affected sectors and the supplied image throughout. */
int hpclang_rpl_flash_restore_suffix(const struct hpclang_rpl_flash_replay_io *io, uint32_t target,
                                     uint32_t count, const uint8_t *image, int verify_only);

/* Find the unique catalog entry and its live allocation without reading any
 * other bank. This is needed before the recovery overlay can be constructed.
 * Full namespace and content validation is still required before mutation. */
int hpclang_rpl_flash_find_root(const struct hpclang_rpl_flash_io *io,
                                const struct hpclang_rpl_flash_catalog *catalog, uint32_t number,
                                uint32_t *slot, uint32_t *bytes);

/* An enrolled direct write may still need Stock to finish an interrupted
 * record or intent. Run admission once a mutation is known to be necessary,
 * before publishing anything. An unchanged replacement remains read-only. */
struct hpclang_rpl_flash_admission
{
    const struct hpclang_rpl_flash_catalog *catalog;
    uint32_t number, library_bytes;
    int (*check)(const struct hpclang_rpl_flash_catalog *, uint32_t first, uint32_t library_bytes);
};

int hpclang_rpl_flash_write_enrolled(const struct hpclang_rpl_flash_io *io, const uint8_t *record,
                                     uint32_t bytes, int library, int replace,
                                     const struct hpclang_rpl_flash_admission *admission);

/* Called only after ordinary placement failed for a validated write.
 * Exclude both the installed library and its log from erasure. */
int hpclang_rpl_flash_plan_reserved_suffix(const struct hpclang_rpl_flash_io *io, uint32_t bytes,
                                           uint32_t root_bank, uint32_t service_bank, int replace,
                                           struct hpclang_rpl_flash_append_space *space);

/* Full-media replacement only. Find a unique final live backup and the
 * deleted run immediately before it. The caller must guard the entire run,
 * exclude both recovery banks and publish the new value in the saved image. */
int hpclang_rpl_flash_plan_tail_backup(const struct hpclang_rpl_flash_io *io, const uint8_t *record,
                                       uint32_t bytes,
                                       struct hpclang_rpl_flash_append_space *space);

int hpclang_rpl_flash_read_bytes(const struct hpclang_rpl_flash_io *io, uint32_t address,
                                 uint8_t *data, uint32_t bytes);
int hpclang_rpl_flash_program_byte(const struct hpclang_rpl_flash_io *io, uint32_t at,
                                   uint8_t byte);

#endif
