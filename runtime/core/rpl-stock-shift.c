#include "rpl-stock-shift.h"
#include "rpl-bank-plan.h"
#include "launch-services.h"
#include "rpl-stock-view.h"
#include <hpclang/abi.h>
#include <hpclang/target.h>
#include <stdlib.h>

enum
{
    catalog_first = 0x8611d,
    populated_banks = 14,
    flash_entries = populated_banks + 2
};

struct hpclang_rpl_stock_shift
{
    uint32_t eram, entries[flash_entries];
    int results[flash_entries];
};

/* The caller keeps the three sources stable. No Saturn dependency may
 * itself move with the catalog or the cache. */
static int stationary(void *context, uint32_t mapping, uint32_t address, uint8_t value)
{
    (void)context;
    (void)value;
    return mapping == 1 && address >= catalog_first ? HPCLANG_RPL_SPAN_UNSUPPORTED : 0;
}

static int qualify_switches(struct hpclang_rpl_stock_shift *shift,
                            struct hpclang_rpl_bank_transition_workspace *workspace,
                            const struct hpclang_boot_info *boot)
{
    struct hpclang_rpl_stock_view view;
    int result = hpclang_rpl_stock_view_reader(&view);
    if (result)
        return result;
    const struct hpclang_rpl_rom_profile *profile;
    result = hpclang_rpl_rom_profile_identify(hpclang_rpl_stock_rom_read, &view.rom, boot->model,
                                              &profile);
    if (result)
        return result;

    /* Both reviewed images expose the fixed Saturn window at Flash byte
     * 0x60000. The digest alone does not establish the live Read[] mapping. */
    uint32_t physical;
    if (hpclang_rpl_stock_resolve_span((const uint32_t *)boot->saturn_state, 0, 0x40000u,
                                       &physical) ||
        physical != 0xc0000u)
        return HPCLANG_RPL_SPAN_UNSUPPORTED;
    const struct hpclang_rpl_reader saturn = {hpclang_rpl_stock_view_saturn, &view};
    const struct hpclang_rpl_reader native = {hpclang_rpl_stock_view_native, &view};
    const struct hpclang_rpl_reader rom = {hpclang_rpl_stock_view_rom, &view};
    /* The separate Stock ERAM routine switches the 0x40000..0x7ffff window. */
    result = hpclang_rpl_stock_eram_selector(&saturn, &shift->eram);
    if (result)
        return result;
    if (shift->eram != profile->eram_switch)
        return HPCLANG_RPL_SPAN_UNSUPPORTED;

    const struct hpclang_rpl_bank_sources sources = {&saturn, &native, &rom, profile, 1,
                                                     2,       3,       0,    0x40000, 0x860cc};
    /* Slots 14 and 15 have no backing Flash. The two reviewed aliases
     * must pass the same entry and exit checks as the table routines. */
    shift->entries[populated_banks] = 0x22e83u;
    shift->entries[populated_banks + 1] = 0x22e99u;
    for (unsigned i = 0; i < populated_banks; ++i) {
        uint32_t entry = 0;
        for (unsigned j = 0; j < 5; ++j) {
            uint8_t nibble;
            if (!hpclang_rpl_stock_view_saturn(&view, 0x26bbbu + 7u * i + j, &nibble))
                return HPCLANG_RPL_SPAN_UNAVAILABLE;
            entry |= (uint32_t)nibble << (4u * j);
        }
        shift->entries[i] = entry;
    }
    /* An unsupported entry only blocks edits that actually encounter it. */
    for (unsigned i = 0; i < flash_entries; ++i)
        shift->results[i] = hpclang_rpl_bank_check_ram_shift(
            &sources, shift->entries[i], catalog_first, 0x100000u, workspace, stationary, NULL);
    return 0;
}

int hpclang_rpl_stock_shift_begin(struct hpclang_rpl_stock_shift **out)
{
    if (!out)
        return HPCLANG_RPL_MUTATION_UNAVAILABLE;
    const struct hpclang_boot_info *boot = hpclang_boot_info();
    const uint32_t *pc = hpclang_launch_execution_pc(boot);
    const struct hpclang_rpl_memory_bounds *bounds = hpclang_launch_rpl_bounds(boot);
    /* Older frames can expose writable RAM without identifying the saved
     * continuation. Require the PC and the followed return in the repair set
     * alongside the private launcher value. Never infer the PC by position. */
    if (!pc || !bounds || !bounds->native_roots || bounds->native_root_count < 3)
        return HPCLANG_RPL_MUTATION_UNSUPPORTED;
    unsigned matches = 0;
    for (uint32_t i = 0; i < bounds->native_root_count; ++i)
        matches += bounds->native_roots[i] == pc &&
                   (!bounds->native_root_masks || bounds->native_root_masks[i] == UINT32_MAX);
    if (matches != 1)
        return HPCLANG_RPL_MUTATION_UNSUPPORTED;
    struct hpclang_rpl_stock_shift *shift = malloc(sizeof *shift);
    if (!shift)
        return HPCLANG_RPL_MUTATION_NOMEM;
    /* Release the large prediction workspace before the repair scan starts. */
    struct hpclang_rpl_bank_transition_workspace *workspace = malloc(sizeof *workspace);
    if (!workspace) {
        free(shift);
        return HPCLANG_RPL_MUTATION_NOMEM;
    }
    int result = qualify_switches(shift, workspace, boot);
    free(workspace);
    if (result) {
        free(shift);
        return result == HPCLANG_RPL_SPAN_UNAVAILABLE   ? HPCLANG_RPL_MUTATION_IO
               : result == HPCLANG_RPL_SPAN_UNSUPPORTED ? HPCLANG_RPL_MUTATION_UNSUPPORTED
                                                        : HPCLANG_RPL_MUTATION_MALFORMED;
    }
    *out = shift;
    return 0;
}

int hpclang_rpl_stock_shift_switch(struct hpclang_rpl_stock_shift *shift, uint32_t entry)
{
    if (!shift)
        return HPCLANG_RPL_SPAN_UNAVAILABLE;
    if (entry == shift->eram)
        return 0;
    for (unsigned i = 0; i < flash_entries; ++i)
        if (entry == shift->entries[i])
            return shift->results[i];
    return HPCLANG_RPL_SPAN_UNSUPPORTED;
}

void hpclang_rpl_stock_shift_end(struct hpclang_rpl_stock_shift *shift)
{
    free(shift);
}
