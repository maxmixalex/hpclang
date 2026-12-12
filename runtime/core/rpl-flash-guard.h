#ifndef HPCLANG_RPL_FLASH_GUARD_H
#define HPCLANG_RPL_FLASH_GUARD_H

#include "rpl-flash-write.h"

/* A new erase needs enough free Stock RAM for the next CONFIG copy.
 * The caller supplies the actual validated library allocation size. */
int hpclang_rpl_flash_guard_capacity(const struct hpclang_rpl_reader *reader,
                                     uint32_t library_bytes);

/* The caller pins the reviewed HP49g+/HP50g ROM, masks IRQ/FIQ and owns
 * both physical memory regions. first is a byte address in user Flash.
 * Check the window mappings, catalog and retained banked ACPTR encodings
 * before reclaiming the suffix. A match may refer to a stale RAM copy. */
int hpclang_rpl_flash_guard_suffix(const struct hpclang_rpl_flash_catalog *catalog,
                                   const volatile uint32_t *state, const volatile uint8_t *ram,
                                   const volatile uint8_t *flash, uint32_t first,
                                   uint32_t eram_switch);

#endif
