#ifndef HPCLANG_TEST_FLASH_INSTALLATION_FIXTURE_H
#define HPCLANG_TEST_FLASH_INSTALLATION_FIXTURE_H

#include "rpl-recovery-installation.h"
#include "recovery-identity-vectors.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>

enum
{
    FIRST = 0x140000,
    END = 0x200000
};
static uint8_t flash[END - FIRST], before[END - FIRST], catalog_data[160];
static uint32_t fail_address, flash_reads;
static const uint8_t *fail_after_staging;
static uint8_t fail_after_staging_expected = 0xa5;
static unsigned programs, fail_program;
static uint16_t partial_program_mask;
static int program_flash(void *context, uint32_t at, uint16_t value)
{
    assert(context == flash && !(at & 1) && at >= FIRST && at + 1 < END);
    unsigned offset = at - FIRST;
    uint16_t old = flash[offset] | (uint16_t)flash[offset + 1] << 8;
    assert((old & value) == value);
    if (++programs == fail_program) {
        uint16_t partial = old & (value | (uint16_t)~partial_program_mask);
        flash[offset] = partial;
        flash[offset + 1] = partial >> 8;
        return 0;
    }
    flash[offset] = value;
    flash[offset + 1] = value >> 8;
    return 1;
}
static int read_flash(void *context, uint32_t at, uint16_t *value)
{
    assert(context == flash && !(at & 1) && at >= FIRST && at + 1 < END);
    ++flash_reads;
    if (at == fail_address ||
        (fail_after_staging && *fail_after_staging != fail_after_staging_expected))
        return 0;
    *value = flash[at - FIRST] | (uint16_t)flash[at - FIRST + 1] << 8;
    return 1;
}
static int read_catalog(void *context, uint32_t at, uint8_t *value)
{
    assert(context == catalog_data);
    if (at >= sizeof catalog_data)
        return 0;
    *value = catalog_data[at];
    return 1;
}
static void word(unsigned at, unsigned value, unsigned count)
{
    for (unsigned i = 0; i < count; ++i)
        catalog_data[at + i] = (value >> (4 * i)) & 15;
}
static void install(unsigned v, unsigned bank)
{
    memset(flash, 255, sizeof flash);
    fail_address = UINT32_MAX;
    for (unsigned i = 0; i < 6; ++i) {
        flash[i * 0x20000 + 0x100] = 0xf0;
        flash[i * 0x20000 + 0x101] = i + 8;
    }
    unsigned slot = bank * 0x20000 + 0x105;
    unsigned bytes = ((vectors[v].span + 15) & ~7u) / 2;
    flash[slot] = 0x53;
    unsigned extent = 2 * bytes - 2;
    flash[slot + 1] = extent;
    flash[slot + 2] = extent >> 8;
    flash[slot + 3] = 0x10 | (extent >> 16);
    memcpy(flash + slot + 4, vectors[v].data, (vectors[v].span + 1) / 2);
    memset(catalog_data, 0, sizeof catalog_data);
    for (unsigned i = 0; i < 16; ++i)
        word(i * 7, 0x12345 + i * i, 5);
    unsigned name_length = vectors[v].data[5];
    word(120, 1, 3);
    word(123, 1701, 3);
    word(126, 0x40000 + 2 * (0x105 + 4) + 14 + 2 * name_length, 5);
    word(131, 0x12345 + (bank + 8) * (bank + 8), 5);
}
static int string_value(void *context, uint32_t at, uint8_t *value)
{
    uint32_t span = *(uint32_t *)context;
    if (at >= span)
        return 0;
    *value = at < 5    ? (0x2a2cu >> (4 * at)) & 15u
             : at < 10 ? ((span - 5) >> (4 * (at - 5))) & 15u
                       : 0;
    return 1;
}

static uint8_t *batch_backup(uint8_t name, uint32_t length, uint32_t *bytes)
{
    uint32_t span = 10 + 2 * length;
    const struct hpclang_rpl_reader value = {string_value, &span};
    uint8_t *record;
    assert(!hpclang_rpl_flash_encode_backup(&value, 0, span, &name, 1, &record, bytes));
    return record;
}

#endif
