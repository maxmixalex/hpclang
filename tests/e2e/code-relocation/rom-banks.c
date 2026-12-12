#include <hpclang/bootstrap.h>
#include <hpclang/target.h>
#include <stdlib.h>
#include <string.h>
#include "rpl-port.h"
#include "rpl-stock-memory.h"
#include "rpl-stock-rom.h"
#include "rpl-stock-view.h"
#include "rpl-bank-plan.h"
#include "rpl-bank-target.h"
#include "irq.h"
#include "launch-services.h"

volatile uint32_t hpclang_rom_bank_evidence[4];
volatile uint32_t hpclang_rom_profile_evidence[4];
volatile uint32_t hpclang_bank_plan_evidence[4];
volatile uint32_t hpclang_bank_read_evidence[4];
volatile uint32_t hpclang_bank_target_evidence[4];
volatile uint32_t hpclang_bank_transition_evidence[4];
/* The relocation pass needs the heap after bank verification. Release
 * this scratch space before collecting live catalog references. */
struct bank_probe_storage
{
    union
    {
        struct hpclang_rpl_bank_workspace bank;
        struct hpclang_rpl_bank_target_workspace target;
        struct hpclang_rpl_bank_transition_workspace transition;
    } workspace;
    union
    {
        struct hpclang_rpl_bank_plan bank;
        struct hpclang_rpl_bank_target target;
    } planned;
    uint8_t native_before[0xc60];
    struct hpclang_rpl_bank_transition transition;
};
static struct bank_probe_storage *scratch;
/* A single Stock launch owns the catalog and its mappings across both probes.
 * Keep the reviewed Flash entries separate from the fixture's ERAM routine. */
static uint32_t stationary_entries[16];
static unsigned stationary_count;
static uint32_t fixture_eram_switch;

int hpclang_probe_known_switch(uint32_t entry)
{
    if (entry && entry == fixture_eram_switch)
        return 1;
    for (unsigned i = 0; i < stationary_count; ++i)
        if (stationary_entries[i] == entry)
            return 1;
    return 0;
}

static int mapped_probe(struct hpclang_rpl_stock_view *view)
{
    struct hpclang_rpl_stock_mapped_view mapped = {view, scratch->planned.bank.effects.map.pages};
    const uint32_t offsets[] = {0, 1, 4094, 4095};
    for (unsigned page = 0; page < 256; ++page) {
        uint32_t physical = scratch->planned.bank.effects.map.pages[page];
        for (unsigned j = 0; j < 4; ++j) {
            uint32_t offset = offsets[j];
            uint8_t value = 99, expected;
            int result = hpclang_rpl_stock_view_mapped(&mapped, page * 4096u + offset, &value);
            if (!(physical & 0x7ffu) && physical <= 0x13f800u) {
                if (!hpclang_rpl_stock_view_rom(view, physical * 2u + offset, &expected))
                    return 0x7016;
            } else if (!(physical & 0x7ffu) && physical >= 0x08000000u && physical <= 0x0807f800u) {
                uint8_t byte = view->sram[physical - 0x08000000u + offset / 2u];
                expected = (byte >> (4u * (offset & 1u))) & 15u;
            } else {
                if (result || value != 99)
                    return 0x7017;
                ++hpclang_bank_read_evidence[1];
                continue;
            }
            if (!result || value != expected)
                return 0x7018;
            ++hpclang_bank_read_evidence[0];
        }
    }
    ++hpclang_bank_read_evidence[2];
    return 0;
}

static int plan_observe(void *context, uint32_t mapping, uint32_t address, uint8_t value)
{
    (void)address;
    if (mapping < 1 || mapping > 4 || value > 15)
        return -73;
    ++*(unsigned *)context;
    return 0;
}

static uint32_t saved_word(unsigned at)
{
    return (uint32_t)scratch->native_before[at] | (uint32_t)scratch->native_before[at + 1] << 8 |
           (uint32_t)scratch->native_before[at + 2] << 16 |
           (uint32_t)scratch->native_before[at + 3] << 24;
}

/* Use the real suspended Saturn CPU, without seeding or repairing its state.
 * An unqualified launch context must reject and preserve the entire output.
 * Original-ROM execution comparisons live in the maintained bank_cpu gate. */
static int transition_probe(const struct hpclang_rpl_bank_sources *sources, uint32_t entry,
                            unsigned p, unsigned *observations)
{
    struct hpclang_rpl_bank_cpu_effects expected;
    uint32_t pending = saved_word(0xc24), actual_p = saved_word(0x95c);
    int status = hpclang_rpl_bank_cpu_predict(scratch->native_before + 0x90c,
                                              scratch->planned.bank.configuration, &expected);
    if (pending || actual_p != p)
        status = HPCLANG_RPL_SPAN_UNSUPPORTED;
    memset(&scratch->transition, 0xa5, sizeof scratch->transition);
    int result =
        hpclang_rpl_bank_transition_prepare(sources, entry, p, &scratch->workspace.transition,
                                            &scratch->transition, plan_observe, observations);
    if (result != status)
        return 0x7030;
    if (result) {
        const unsigned char *bytes = (const void *)&scratch->transition;
        for (unsigned i = 0; i < sizeof scratch->transition; ++i)
            if (bytes[i] != 0xa5)
                return 0x7031;
        ++hpclang_bank_transition_evidence[1];
    } else {
        if (scratch->transition.mapping.bank != scratch->planned.bank.bank ||
            scratch->transition.mapping.configuration != scratch->planned.bank.configuration ||
            memcmp(&scratch->transition.mapping.effects, &scratch->planned.bank.effects,
                   sizeof scratch->planned.bank.effects) ||
            scratch->transition.cpu.continuation != expected.continuation ||
            memcmp(scratch->transition.cpu.state, expected.state, sizeof expected.state))
            return 0x7032;
        ++hpclang_bank_transition_evidence[0];
    }
    hpclang_bank_transition_evidence[2] = actual_p;
    hpclang_bank_transition_evidence[3] = pending;
    return 0;
}

static int word(const struct hpclang_rpl_reader *reader, uint32_t at, unsigned width,
                uint32_t *value)
{
    if (at >= 0x100000u || width > 0x100000u - at)
        return 0;
    *value = 0;
    for (unsigned i = 0; i < width; ++i) {
        uint8_t nibble;
        if (!reader->read_nibble(reader->context, at + i, &nibble) || nibble > 15)
            return 0;
        *value |= (uint32_t)nibble << (4u * i);
    }
    return 1;
}

/* Stock 2.15 exposes Port 1 through a different switch from the Flash banks.
 * Match the HOME field to the catalog and the exact table inside its library. */
static int eram_table_probe(const struct hpclang_rpl_reader *saturn, uint32_t number,
                            unsigned table, const struct hpclang_rpl_reference *edge)
{
    struct hpclang_rpl_library_binding binding;
    uint32_t selector;
    if (!word(saturn, 0x26c39, 5, &selector) || selector != edge->auxiliary ||
        hpclang_rpl_library_lookup(saturn, 0x8611d, 0x100000 - 0x8611d, number, &binding) != 1 ||
        binding.bank_switch != selector || binding.address < 0x40000 || edge->target < 0x40000)
        return 0;
    struct hpclang_rpl_reader eram;
    const uint32_t header = binding.address - 0x40000, offset = edge->target - 0x40000;
    uint32_t limit = hpclang_launch_port1_limit(hpclang_boot_info());
    struct hpclang_rpl_port_entry entry;
    if (!hpclang_rpl_stock_port1_reader(&eram) ||
        hpclang_rpl_port_find(&eram, 0, limit, header, &entry) != 1 || entry.prologue != 0x2b40 ||
        entry.library_number != number || header != entry.address + 14 + 2 * entry.name_length)
        return 0;
    struct hpclang_rpl_library_attachment_targets targets;
    uint32_t end = entry.address + entry.span - 4; /* Exclude the trailing CRC. */
    uint32_t span;
    return hpclang_rpl_library_attachment_resolve(&eram, entry.address, end, header, number,
                                                  &targets) == 1 &&
           (targets.present & (1u << table)) &&
           offset == (table ? targets.messages : targets.hash) &&
           !hpclang_rpl_object_span(&eram, offset, end - offset, &span);
}

static int target_probe(struct hpclang_rpl_stock_view *view,
                        const struct hpclang_rpl_bank_sources *sources, uint32_t eram_switch,
                        unsigned *observations)
{
    uint32_t home, prologue, count;
    const struct hpclang_rpl_reader *reader = sources->saturn;
    if (!word(reader, 0x80711, 5, &home) || home > 0xffff8u || !word(reader, home, 5, &prologue) ||
        prologue != 0x2a96 || !word(reader, home + 5, 3, &count) || count > 128 ||
        count > (0x100000u - home - 8u) / 13u)
        return 0x7020;
    unsigned eram_tables = 0;
    for (uint32_t i = 0; i < count; ++i) {
        for (unsigned table = 0; table < 2; ++table) {
            uint32_t wrapper;
            if (!word(reader, home + 8u + i * 13u + 3u + table * 5u, 5, &wrapper))
                return 0x7021;
            if (!wrapper)
                continue;
            if (!word(reader, wrapper, 5, &prologue))
                return 0x7022;
            if (prologue != 0x2baa)
                continue;
            struct hpclang_rpl_reference edge = {HPCLANG_RPL_REFERENCE_ACPTR, wrapper + 5, 0, 0, 0};
            if (wrapper > 0xffff1u || !word(reader, wrapper + 5, 5, &edge.target) ||
                !word(reader, wrapper + 10, 5, &edge.auxiliary))
                return 0x7023;
            if (!edge.auxiliary)
                continue;
            int result = hpclang_rpl_bank_target_prepare(
                view, sources, &edge, 4, &scratch->workspace.target, &scratch->planned.target,
                plan_observe, observations);
            if (edge.auxiliary == eram_switch) {
                uint32_t number;
                if (result != HPCLANG_RPL_SPAN_UNSUPPORTED ||
                    !word(reader, home + 8 + i * 13, 3, &number) ||
                    !eram_table_probe(reader, number, table, &edge))
                    return 0x7029;
                ++eram_tables;
                continue;
            }
            if (result)
                return 0x7024;
            struct hpclang_rpl_bank_target_view target_view = {view, &scratch->planned.target};
            const struct hpclang_rpl_reader payload = {hpclang_rpl_bank_target_read, &target_view};
            uint32_t span;
            if (hpclang_rpl_object_span(&payload, edge.target,
                                        scratch->planned.target.node.object.limit, &span) ||
                span != scratch->planned.target.node.object.limit)
                return 0x7025;
            uint8_t value = 99;
            if (hpclang_rpl_bank_target_read(&target_view, edge.target + span, &value) ||
                value != 99)
                return 0x7026;
            ++hpclang_bank_target_evidence[0];
            hpclang_bank_target_evidence[1] +=
                scratch->planned.target.plan.geometry.physical >= 0x140000u &&
                scratch->planned.target.plan.geometry.physical < 0x200000u;
            hpclang_bank_target_evidence[2] += span;
            edge.kind = HPCLANG_RPL_REFERENCE_EXECUTION;
            if (hpclang_rpl_bank_target_prepare(view, sources, &edge, 4, &scratch->workspace.target,
                                                &scratch->planned.target, plan_observe,
                                                observations) != HPCLANG_RPL_SPAN_UNSUPPORTED)
                return 0x7027;
            ++hpclang_bank_target_evidence[3];
        }
    }
    return hpclang_bank_target_evidence[0] && (hpclang_bank_target_evidence[1] || eram_tables) &&
                   hpclang_bank_target_evidence[0] == hpclang_bank_target_evidence[3]
               ? 0
               : 0x7028;
}

static int plan_probe(const struct hpclang_rpl_rom_profile *profile)
{
    struct hpclang_rpl_stock_view view;
    if (hpclang_rpl_stock_view_reader(&view))
        return 0x7010;
    const struct hpclang_rpl_reader saturn = {hpclang_rpl_stock_view_saturn, &view};
    const struct hpclang_rpl_reader native = {hpclang_rpl_stock_view_native, &view};
    const struct hpclang_rpl_reader rom = {hpclang_rpl_stock_view_rom, &view};
    const struct hpclang_rpl_bank_sources sources = {&saturn, &native, &rom, profile, 1,
                                                     2,       3,       0,    0x40000, 0x860cc};
    for (unsigned i = 0; i < sizeof scratch->native_before; ++i)
        scratch->native_before[i] = view.sram[view.state_offset + i];
    unsigned accepted = 0, rejected = 0, observations = 0;
    stationary_count = 0;
    for (unsigned index = 0; index < 18; ++index) {
        uint32_t entry = index == 16 ? 0x22e83u : 0x22e99u;
        if (index < 16) {
            entry = 0;
            for (unsigned j = 0; j < 5; ++j) {
                uint8_t value;
                if (!saturn.read_nibble(saturn.context, 0x26bbbu + index * 7u + j, &value))
                    return 0x7011;
                entry |= (uint32_t)value << (4u * j);
            }
        }
        int result =
            hpclang_rpl_bank_plan_prepare(&sources, entry, &scratch->workspace.bank,
                                          &scratch->planned.bank, plan_observe, &observations);
        if (index == 14 || index == 15) {
            if (result >= 0)
                return 0x7012;
            ++rejected;
        } else {
            uint32_t expected = index < 16 ? index : index == 16 ? 2u : 4u;
            if (result || scratch->planned.bank.bank != expected ||
                !scratch->planned.bank.geometry.bytes)
                return 0x7013;
            result = mapped_probe(&view);
            if (result)
                return result;
            result = transition_probe(&sources, entry, 0, &observations);
            if (result)
                return result;
            /* All catalog/cache growth and contraction on these ROMs stays
             * inside this arena, including later changes in the same launch. */
            if (hpclang_rpl_bank_check_ram_shift(&sources, entry, 0x8611d, 0x100000,
                                                 &scratch->workspace.transition, plan_observe,
                                                 &observations))
                return 0x701a;
            stationary_entries[stationary_count++] = entry;
            ++accepted;
        }
        if (index < 16) {
            result = hpclang_rpl_bank_plan_prepare_p(&sources, entry, 1, &scratch->workspace.bank,
                                                     &scratch->planned.bank, plan_observe,
                                                     &observations);
            if (result || scratch->planned.bank.bank != 2 ||
                scratch->planned.bank.program.selector != 0x860b8)
                return 0x7019;
            result = mapped_probe(&view);
            if (result)
                return result;
            result = transition_probe(&sources, entry, 1, &observations);
            if (result)
                return result;
            ++hpclang_bank_read_evidence[3];
        }
    }
    int result = target_probe(&view, &sources, profile->eram_switch, &observations);
    if (result)
        return result;
    for (unsigned i = 0; i < sizeof scratch->native_before; ++i)
        if (scratch->native_before[i] != view.sram[view.state_offset + i])
            return 0x7014;
    hpclang_bank_plan_evidence[0] = accepted;
    hpclang_bank_plan_evidence[1] = rejected;
    hpclang_bank_plan_evidence[2] = observations;
    hpclang_bank_plan_evidence[3] = sizeof scratch->native_before;
    return accepted == 16 && rejected == 2 && observations && hpclang_bank_read_evidence[0] &&
                   hpclang_bank_read_evidence[2] == 32 && hpclang_bank_read_evidence[3] == 16 &&
                   hpclang_bank_transition_evidence[0] + hpclang_bank_transition_evidence[1] == 32
               ? 0
               : 0x7015;
}

/* Identify the reviewed immutable image before using its layout locations. */
static int rom_banks_probe(uint32_t *eram_switch)
{
    const struct hpclang_boot_info *boot = hpclang_boot_info();
    if (!boot || (boot->model != HPCLANG_MODEL_HP49GPLUS && boot->model != HPCLANG_MODEL_HP50G))
        return 0x7001;
    struct hpclang_rpl_stock_rom rom;
    const struct hpclang_rpl_rom_profile *profile;
    if (hpclang_rpl_stock_rom_reader(&rom))
        return 0x700d;
    if (hpclang_rpl_rom_profile_identify(hpclang_rpl_stock_rom_read, &rom, boot->model, &profile))
        return 0x700e;
    hpclang_rom_profile_evidence[0] = profile->model;
    hpclang_rom_profile_evidence[1] = profile->immutable_bytes;
    hpclang_rom_profile_evidence[2] = profile->geometry_operands;
    hpclang_rom_profile_evidence[3] = profile->geometry_bases;
    uintptr_t state = boot->saturn_state;
    if (state < 0x08000000u || state > 0x08080000u - profile->geometry_bases - 64u || (state & 3u))
        return 0x7002;
    const volatile uint32_t *l1 = (void *)0x07f00000u;
    if ((l1[0] & 0xfff00803u) != 0x802u)
        return 0x7003;
    const volatile uint32_t *locations = (void *)(uintptr_t)profile->geometry_operands;
    uint32_t count_at = locations[0], directory = locations[1];
    if (!count_at || count_at >= profile->flash_bytes || directory != count_at + 1u)
        return 0x7004;
    uint32_t count = *(const volatile uint8_t *)(uintptr_t)count_at;
    if (count != 14 || count > profile->flash_bytes - directory)
        return 0x7005;
    uint8_t sizes[16];
    uint32_t bases[16], saved_map[64];
    const volatile uint32_t *native_bases = (void *)(state + profile->geometry_bases);
    const volatile uint32_t *read_map = (void *)state;
    for (unsigned i = 0; i < count; ++i)
        sizes[i] = *(const volatile uint8_t *)(uintptr_t)(directory + i);
    for (unsigned i = 0; i < 16; ++i)
        bases[i] = native_bases[i];
    for (unsigned i = 0; i < 64; ++i)
        saved_map[i] = read_map[0x40 + i];
    unsigned tested = 0, samples = 0;
    for (unsigned index = 0; index < 16; ++index) {
        struct hpclang_rpl_rom_bank bank = {0xdead, 0xbeef};
        int result = hpclang_rpl_rom_bank_layout(sizes, count, directory, profile->flash_bytes,
                                                 bases, index, &bank);
        if (index >= count) {
            if (result || bank.physical != 0xdead || bank.bytes != 0xbeef)
                return 0x7006;
            continue;
        }
        struct hpclang_rpl_stock_rom_bank memory;
        struct hpclang_rpl_reader reader;
        if (result != 1 || !hpclang_rpl_stock_rom_bank_reader(&memory, &reader, &bank))
            return 0x7007;
        if (bank.bytes != (index ? 0x20000u : 0x18000u))
            return 0x7008;
        const volatile uint8_t *physical = (void *)(uintptr_t)bank.physical;
        for (uint32_t page = 0; page < bank.bytes; page += 0x800u) {
            const uint32_t positions[] = {page * 2u, page * 2u + 1u, (page + 0x800u) * 2u - 2u,
                                          (page + 0x800u) * 2u - 1u};
            for (unsigned i = 0; i < 4; ++i) {
                uint32_t at = positions[i];
                uint8_t value;
                if (!reader.read_nibble(reader.context, 0x40000u + at, &value) ||
                    value != ((physical[at / 2u] >> (4u * (at & 1u))) & 15u))
                    return 0x7009;
                ++samples;
            }
        }
        const uint32_t outside[] = {0x3ffffu, 0x40000u + bank.bytes * 2u, 0x80000u};
        for (unsigned i = 0; i < 3; ++i) {
            uint8_t value = 99;
            if (reader.read_nibble(reader.context, outside[i], &value) || value != 99)
                return 0x700a;
        }
        ++tested;
    }
    for (unsigned i = 0; i < 64; ++i)
        if (read_map[0x40 + i] != saved_map[i])
            return 0x700b;
    hpclang_rom_bank_evidence[0] = tested;
    hpclang_rom_bank_evidence[1] = samples;
    hpclang_rom_bank_evidence[2] = l1[0];
    hpclang_rom_bank_evidence[3] = l1[1];
    if (tested != 14 || samples != 3520)
        return 0x700c;
    scratch = malloc(sizeof *scratch);
    if (!scratch)
        return 0x700d;
    int result = plan_probe(profile);
    free(scratch);
    scratch = NULL;
    if (!result) {
        fixture_eram_switch = profile->eram_switch;
        *eram_switch = profile->eram_switch;
    }
    return result;
}

int hpclang_call_roots_probe(uint32_t eram_switch);

int hpclang_banked_call_probe(void)
{
    /* Keep the reviewed switches and the call using them in one snapshot. */
    uint32_t eram_switch;
    uint32_t irq = hpclang_irq_save_disable();
    int result = rom_banks_probe(&eram_switch);
    if (!result)
        result = hpclang_call_roots_probe(eram_switch);
    stationary_count = 0;
    fixture_eram_switch = 0;
    hpclang_irq_restore(irq);
    return result;
}
