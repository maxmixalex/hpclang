#ifndef HPCLANG_RPL_STOCK_SHIFT_H
#define HPCLANG_RPL_STOCK_SHIFT_H

#include <stdint.h>

struct hpclang_rpl_stock_shift;
struct hpclang_rpl_mutation_io;

/* Caller owns the Stock mapping, native state and selectors with IRQ/FIQ
 * masked from before begin through commit and end. Never reuse this snapshot
 * across Stock calls or changes to those inputs. Begin returns a mutation
 * result, publishing an owned context only on success. */
int hpclang_rpl_stock_shift_begin(struct hpclang_rpl_stock_shift **out,
                                  const struct hpclang_rpl_mutation_io *io);
/* Return a span result for a catalog/cache switch under this snapshot.
 * This checks RAM mapping preservation only, without executing the switch. */
int hpclang_rpl_stock_shift_switch(struct hpclang_rpl_stock_shift *shift, uint32_t entry);
void hpclang_rpl_stock_shift_end(struct hpclang_rpl_stock_shift *shift);

#endif
