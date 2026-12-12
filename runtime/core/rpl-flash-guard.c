#include "rpl-flash-guard.h"

struct guard
{
    uint32_t first, selected, switches[14], eram;
};

static int field(const struct hpclang_rpl_reader *reader, uint32_t at, unsigned width,
                 uint32_t *value)
{
    uint32_t result = 0;
    for (unsigned i = 0; i < width; ++i) {
        uint8_t v;
        if (!reader->read_nibble(reader->context, at + i, &v) || v > 15)
            return 0;
        result |= (uint32_t)v << (4u * i);
    }
    *value = result;
    return 1;
}

int hpclang_rpl_flash_guard_capacity(const struct hpclang_rpl_reader *reader,
                                     uint32_t library_bytes)
{
    if (!reader || !reader->read_nibble || !library_bytes || library_bytes > 0x20000u)
        return HPCLANG_RPL_FLASH_INVALID;
    uint32_t returns, data, cells;
    if (!field(reader, 0x806f3u, 5, &returns) || !field(reader, 0x806f8u, 5, &data) ||
        !field(reader, 0x80e9bu, 5, &cells))
        return HPCLANG_RPL_FLASH_FAILED;
    if (returns < 0x80000u || data <= returns || cells * 5u > data - returns)
        return HPCLANG_RPL_FLASH_DIRTY;
    /* Stock counts free five-nibble cells. Use the complete library as
     * an upper bound for its fresh CODE copy, plus one sector of headroom
     * for the startup frames observed on the two supported ROMs. */
    uint32_t needed = 2u * (library_bytes + HPCLANG_RPL_FLASH_SECTOR_BYTES);
    return cells * 5u < needed ? HPCLANG_RPL_FLASH_NOMEM : 0;
}

static int reference(const struct guard *guard, uint32_t target, uint32_t selector)
{
    if (target < guard->first || target >= 0x80000u || !selector)
        return 0;
    if (selector == guard->selected)
        return HPCLANG_RPL_FLASH_BUSY;
    if (selector == guard->eram || selector == 0x22e83u || selector == 0x22e99u)
        return 0;
    for (unsigned i = 0; i < 14; ++i)
        if (selector == guard->switches[i])
            return 0;
    return HPCLANG_RPL_FLASH_UNSUPPORTED;
}

static uint32_t word(const volatile uint8_t *data, unsigned at)
{
    const volatile uint8_t *p = data + (at >> 1);
    uint32_t value = p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16;
    return (value >> (4u * (at & 1u))) & 0xfffffu;
}

/* A purged object may still be reached through a Stock pointer held in
 * another bank or an opaque container. Match both alignments of the
 * 15-nibble DOACPTR, including the switch, without following its payload.
 * Search all retained storage conservatively, even unused RAM. */
static int scan(const struct guard *guard, const volatile uint8_t *data, uint32_t bytes)
{
    for (uint32_t i = 0; i + 8u <= bytes; ++i) {
        const volatile uint8_t *p = data + i;
        uint8_t lead = *p;
        unsigned at;
        if (lead == 0xaau && p[1] == 0x2bu && !(p[2] & 15u))
            at = 5;
        else if ((lead >> 4) == 0xau && p[1] == 0xbau && p[2] == 0x02u)
            at = 6;
        else
            continue;
        int result = reference(guard, word(p, at), word(p, at + 5));
        if (result)
            return result;
    }
    return 0;
}

int hpclang_rpl_flash_guard_suffix(const struct hpclang_rpl_flash_catalog *catalog,
                                   const volatile uint32_t *state, const volatile uint8_t *ram,
                                   const volatile uint8_t *flash, uint32_t first,
                                   uint32_t eram_switch)
{
    if (!catalog || !catalog->reader || !catalog->reader->read_nibble || !state || !ram || !flash ||
        !eram_switch || first < 0x140000u || first >= 0x200000u || (first & 0x1ffffu) < 0x105u)
        return HPCLANG_RPL_FLASH_INVALID;
    uint32_t bank = first & ~0x1ffffu;
    for (unsigned i = 0; i < 256; ++i) {
        /* Read[] and Write[] each have a separate sentinel. Never erase
         * storage accessible directly from the suspended computation. */
        uint32_t read = state[i], write = state[257u + i];
        if ((read >= bank && read < bank + 0x20000u) || (write >= bank && write < bank + 0x20000u))
            return HPCLANG_RPL_FLASH_BUSY;
    }

    struct guard guard = {.first = 0x40000u + 2u * (first - bank), .eram = eram_switch};
    for (unsigned i = 0; i < 14; ++i)
        if (!field(catalog->reader, catalog->flash_table + 7u * i, 5, &guard.switches[i]) ||
            !guard.switches[i])
            return HPCLANG_RPL_FLASH_FAILED;
    guard.selected = guard.switches[bank / 0x20000u - 2u];

    uint32_t count;
    if (!field(catalog->reader, catalog->address, 3, &count) || count > 128u ||
        3u + 16u * count > catalog->nibbles)
        return HPCLANG_RPL_FLASH_DIRTY;
    for (uint32_t i = 0; i < count; ++i) {
        uint32_t at = catalog->address + 6u + 16u * i;
        uint32_t target, selector;
        if (!field(catalog->reader, at, 5, &target) ||
            !field(catalog->reader, at + 5u, 5, &selector))
            return HPCLANG_RPL_FLASH_FAILED;
        int result = reference(&guard, target, selector);
        if (result)
            return result;
    }
    int result = scan(&guard, ram, 0x80000u);
    if (result)
        return result;
    for (uint32_t at = 0x140000u; at < 0x200000u; at += 0x20000u) {
        uint32_t bytes = at == bank ? first - bank : 0x20000u;
        result = scan(&guard, flash + (at - 0x140000u), bytes);
        if (result)
            return result;
    }
    return 0;
}
