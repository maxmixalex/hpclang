#ifndef HPCLANG_RPL_TOOLBOX_H
#define HPCLANG_RPL_TOOLBOX_H

#include "rpl-mutation.h"

/* Classify a complete OPAQUE object for a RAM catalog/cache shift on the
 * reviewed HP49g+/HP50g Stock and Launcher V3 path. Returns a span result.
 * toolbox_entry is the verified physical PrLNK code address, or zero.
 * The caller keeps the mapping and all observed contents stable through
 * commit and separately handles execution roots, bank switches and edits. */
int hpclang_rpl_toolbox_object(const struct hpclang_rpl_mutation_io *io,
                               const struct hpclang_rpl_reference *edge, uint32_t toolbox_entry);

/* Match the named saved PC, the consumed machine-stack cell, the RPL
 * stream and the private launcher object to the reviewed PrRUN command.
 * Caller qualifies the Stock state layout and retains exclusive access. */
int hpclang_rpl_toolbox_caller(const struct hpclang_rpl_mutation_io *io, const uint32_t *pc,
                               const uint32_t *cpu);

#endif
