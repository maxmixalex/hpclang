#ifndef HPCLANG_RPL_TOOLBOX_H
#define HPCLANG_RPL_TOOLBOX_H

#include "rpl-mutation.h"

/* Classify a complete OPAQUE object for a RAM catalog/cache shift on the
 * reviewed HP49g+/HP50g Stock and Launcher V3 path. Returns a span result.
 * The caller keeps the mapping and all observed contents stable through
 * commit and separately handles execution roots, bank switches and edits. */
int hpclang_rpl_toolbox_object(const struct hpclang_rpl_mutation_io *io,
                               const struct hpclang_rpl_reference *edge);

#endif
