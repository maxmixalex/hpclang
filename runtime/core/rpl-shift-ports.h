#ifndef HPCLANG_RPL_SHIFT_PORTS_H
#define HPCLANG_RPL_SHIFT_PORTS_H

#include <stdint.h>

struct hpclang_rpl_mutation_io;
struct hpclang_rpl_reader;

/* Read-only preflight under the caller's exclusive, ROM-qualified Stock
 * mapping. Port records cannot participate in main-RAM pointer repairs.
 * On shrink, first names the first survivor after the removed interval.
 * Both checks report the physical ARMToolbox entry or zero if absent.
 * Returns a mutation result. Keep all three ports stable through commit. */
int hpclang_rpl_shift_check_ports(const struct hpclang_rpl_mutation_io *io, uint32_t first,
                                  int32_t delta, uint32_t *toolbox_entry);

/* Same exclusive snapshot, invalidating a record range in Port 0 or
 * the banked ERAM window. Use Saturn addresses for both bounds. */
int hpclang_rpl_shift_check_records(const struct hpclang_rpl_mutation_io *io, uint32_t first,
                                    uint32_t end, uint32_t *toolbox_entry);

/* Check all three stored port chains for earlier CONFIG programs and
 * conflicting recovery IDs. The caller separately verifies the recovery
 * installation. Hold the same mappings and exclude other writers. */
int hpclang_rpl_startup_check_ports(const struct hpclang_rpl_reader *ram, uint32_t number);

#endif
