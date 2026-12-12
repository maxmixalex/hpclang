#include "rpl-flash-record.h"
#include "rpl-port.h"
#include <stdlib.h>
#include <string.h>

static uint32_t crc_byte(uint32_t crc, uint8_t value)
{
    crc ^= value;
    for (unsigned bit = 0; bit < 8; ++bit)
        crc = (crc >> 1u) ^ ((crc & 1u) ? UINT32_C(0xedb88320) : 0u);
    return crc;
}

uint32_t hpclang_rpl_flash_crc32(const uint8_t *data, uint32_t size)
{
    uint32_t crc = UINT32_MAX;
    for (uint32_t i = 0; i < size; ++i)
        crc = crc_byte(crc, data[i]);
    return ~crc;
}

static uint32_t intent_crc(const uint8_t *data)
{
    return hpclang_rpl_flash_crc32(data + 1, HPCLANG_RPL_FLASH_INTENT_BYTES - 5u);
}

static uint32_t read_le32(const uint8_t *data)
{
    return data[0] | (uint32_t)data[1] << 8u | (uint32_t)data[2] << 16u | (uint32_t)data[3] << 24u;
}

static void write_le32(uint8_t *data, uint32_t value)
{
    for (unsigned i = 0; i < 4; ++i)
        data[i] = (uint8_t)(value >> (i * 8u));
}

static int intent_allocation(uint32_t first, uint32_t end, uint32_t slot, uint32_t bytes)
{
    if (slot < first || slot >= end || bytes < 8u || (bytes & 1u))
        return 0;
    uint32_t offset = (slot - first) % 0x20000u;
    return offset >= 0x105u && bytes < 0x20000u - offset;
}

static int separate(uint32_t a, uint32_t a_bytes, uint32_t b, uint32_t b_bytes)
{
    return a + a_bytes <= b || b + b_bytes <= a;
}

static int creation_binding(uint32_t first, uint32_t end, uint32_t slot, const uint8_t *binding,
                            const uint8_t *name, uint32_t length)
{
    if (!binding || !name || !length || length > HPCLANG_RPL_FLASH_CREATION_NAME_BYTES ||
        (first & 0x1ffffu) || first > end || end - first != 6u * 0x20000u ||
        !intent_allocation(first, end, slot, HPCLANG_RPL_FLASH_CREATION_CLAIM_BYTES) ||
        memcmp(binding, "HPCMEM2", 8) || memcmp(binding + 8, "HPCROOT1", 8))
        return 0;
    for (uint32_t i = 0; i < length; ++i)
        if (name[i] < 33 || name[i] > 126)
            return 0;
    uint32_t span = read_le32(binding + 16), identity = read_le32(binding + 20);
    uint32_t capacity = read_le32(binding + 76), target = read_le32(binding + 68);
    if (span < 110u || span > 0x100004u || identity < 10u || identity > span - 100u ||
        capacity < 80u || capacity > (0x80000u - 10u) / 2u || (target & 4095u) || target < first ||
        target >= end || HPCLANG_RPL_FLASH_SECTOR_BYTES > end - target)
        return 0;
    const uint32_t slots[] = {read_le32(binding + 56), read_le32(binding + 60),
                              read_le32(binding + 64)};
    const uint32_t sizes[] = {((span + 15u) & ~7u) / 2u, HPCLANG_RPL_FLASH_SECTOR_RECORD_BYTES,
                              HPCLANG_RPL_FLASH_AUTHORITY_BYTES};
    if (!separate(slot, HPCLANG_RPL_FLASH_CREATION_CLAIM_BYTES, target,
                  HPCLANG_RPL_FLASH_SECTOR_BYTES))
        return 0;
    for (unsigned i = 0; i < 3; ++i) {
        if (!intent_allocation(first, end, slots[i], sizes[i]) ||
            !separate(slot, HPCLANG_RPL_FLASH_CREATION_CLAIM_BYTES, slots[i], sizes[i]) ||
            !separate(slots[i], sizes[i], target, HPCLANG_RPL_FLASH_SECTOR_BYTES))
            return 0;
        for (unsigned j = 0; j < i; ++j)
            if (!separate(slots[i], sizes[i], slots[j], sizes[j]))
                return 0;
    }
    return 1;
}

static uint32_t creation_crc(const uint8_t *data)
{
    uint32_t crc = UINT32_MAX;
    for (unsigned i = 0; i < HPCLANG_RPL_FLASH_CREATION_CLAIM_BYTES - 4u; ++i)
        if (i != 16u)
            crc = crc_byte(crc, data[i]);
    return ~crc;
}

/* Keep repeated copies behind a local call: Thumb size optimization otherwise
 * caches external memcpy's address through a GOT, unavailable in relocated roots. */
__attribute__((noinline)) static void creation_copy(void *out, const void *in, uint32_t bytes)
{
    memcpy(out, in, bytes);
}

int hpclang_rpl_flash_creation_encode(uint32_t first, uint32_t end, uint32_t slot,
                                      const uint8_t binding[80], const uint8_t *name,
                                      uint32_t name_length, uint8_t *data, uint32_t capacity)
{
    if (!data || capacity < HPCLANG_RPL_FLASH_CREATION_CLAIM_BYTES ||
        !creation_binding(first, end, slot, binding, name, name_length))
        return HPCLANG_RPL_SPAN_MALFORMED;
    uint8_t record[HPCLANG_RPL_FLASH_CREATION_CLAIM_BYTES] = {0};
    write_le32(record, (2u * sizeof record - 2u) << 8u);
    creation_copy(record + 4, "HPCOWN1", 8);
    write_le32(record + 12, slot);
    record[16] = 0x7f;
    record[17] = (uint8_t)name_length;
    creation_copy(record + 20, binding, 80);
    creation_copy(record + 100, name, name_length);
    write_le32(record + sizeof record - 4u, creation_crc(record));
    creation_copy(data, record, sizeof record);
    return HPCLANG_RPL_SPAN_OK;
}

int hpclang_rpl_flash_creation_inspect(uint32_t first, uint32_t end, uint32_t slot,
                                       const uint8_t *data, uint32_t bytes,
                                       const uint8_t expected_binding[80],
                                       const uint8_t *expected_name, uint32_t name_length,
                                       enum hpclang_rpl_flash_creation_phase *phase)
{
    if (!phase || !data || bytes != HPCLANG_RPL_FLASH_CREATION_CLAIM_BYTES ||
        !creation_binding(first, end, slot, expected_binding, expected_name, name_length) ||
        read_le32(data) != (2u * bytes - 2u) << 8u || memcmp(data + 4, "HPCOWN1", 8) ||
        read_le32(data + 12) != slot || data[17] != name_length || data[18] || data[19] ||
        memcmp(data + 20, expected_binding, 80) || memcmp(data + 100, expected_name, name_length) ||
        read_le32(data + bytes - 4u) != creation_crc(data))
        return HPCLANG_RPL_SPAN_MALFORMED;
    for (uint32_t i = 100u + name_length; i < bytes - 4u; ++i)
        if (data[i])
            return HPCLANG_RPL_SPAN_MALFORMED;
    enum hpclang_rpl_flash_creation_phase value;
    if (data[16] == 0x7fu)
        value = HPCLANG_RPL_FLASH_CREATION_INTENT;
    else if (data[16] == 0x7eu)
        value = HPCLANG_RPL_FLASH_CREATION_CREATED;
    else if (data[16] & ~0x7eu)
        return HPCLANG_RPL_SPAN_MALFORMED;
    else
        value = data[16] ? HPCLANG_RPL_FLASH_CREATION_CLOSING : HPCLANG_RPL_FLASH_CREATION_CLOSED;
    *phase = value;
    return HPCLANG_RPL_SPAN_OK;
}

static int intent_bounds(uint32_t first, uint32_t end, uint32_t slot,
                         const struct hpclang_rpl_flash_intent *intent)
{
    return intent && !((first | end) & 1u) && first <= end && end - first == 6u * 0x20000u &&
           intent_allocation(first, end, slot, HPCLANG_RPL_FLASH_INTENT_BYTES) &&
           intent_allocation(first, end, intent->old_slot, intent->old_bytes) &&
           intent_allocation(first, end, intent->new_slot, intent->new_bytes) &&
           separate(slot, HPCLANG_RPL_FLASH_INTENT_BYTES, intent->old_slot, intent->old_bytes) &&
           separate(slot, HPCLANG_RPL_FLASH_INTENT_BYTES, intent->new_slot, intent->new_bytes) &&
           separate(intent->old_slot, intent->old_bytes, intent->new_slot, intent->new_bytes);
}

int hpclang_rpl_flash_intent_encode(uint32_t first, uint32_t end, uint32_t slot,
                                    const struct hpclang_rpl_flash_intent *intent, uint8_t *data,
                                    uint32_t capacity)
{
    if (!data || !intent || intent->library > 1u || capacity < HPCLANG_RPL_FLASH_INTENT_BYTES ||
        !intent_bounds(first, end, slot, intent))
        return HPCLANG_RPL_SPAN_MALFORMED;
    uint8_t encoded[HPCLANG_RPL_FLASH_INTENT_BYTES] = {0x7e, 0x56, 0, 0x20};
    memcpy(encoded + 4u, intent->library ? "HPCLIBR1" : "HPCREPL1", 8u);
    write_le32(encoded + 12u, slot);
    write_le32(encoded + 16u, intent->old_slot);
    write_le32(encoded + 20u, intent->new_slot);
    write_le32(encoded + 24u, intent->old_bytes);
    write_le32(encoded + 28u, intent->new_bytes);
    write_le32(encoded + 32u, intent->old_crc);
    write_le32(encoded + 36u, intent->new_crc);
    write_le32(encoded + 40u, intent_crc(encoded));
    memcpy(data, encoded, sizeof encoded);
    return HPCLANG_RPL_SPAN_OK;
}

int hpclang_rpl_flash_intent_decode(uint32_t first, uint32_t end, uint32_t slot,
                                    const uint8_t *data, uint32_t bytes,
                                    struct hpclang_rpl_flash_intent *intent,
                                    enum hpclang_rpl_flash_intent_phase *phase)
{
    if (!data || !intent || !phase || bytes != HPCLANG_RPL_FLASH_INTENT_BYTES || data[1] != 0x56u ||
        data[2] || data[3] != 0x20u || read_le32(data + 12u) != slot ||
        read_le32(data + 40u) != intent_crc(data))
        return HPCLANG_RPL_SPAN_MALFORMED;
    int library = !memcmp(data + 4u, "HPCLIBR1", 8u);
    if (!library && memcmp(data + 4u, "HPCREPL1", 8u))
        return HPCLANG_RPL_SPAN_MALFORMED;
    enum hpclang_rpl_flash_intent_phase decoded_phase;
    if (data[0] == 0xffu || data[0] == 0x7fu || data[0] == 0xfeu)
        decoded_phase = HPCLANG_RPL_FLASH_INTENT_UNPUBLISHED;
    else if (data[0] == 0x7eu)
        decoded_phase = HPCLANG_RPL_FLASH_INTENT_READY;
    else if (!data[0])
        decoded_phase = HPCLANG_RPL_FLASH_INTENT_RETIRED;
    else if (!(data[0] & ~0x7eu))
        decoded_phase = HPCLANG_RPL_FLASH_INTENT_RETIRING;
    else
        return HPCLANG_RPL_SPAN_MALFORMED;
    struct hpclang_rpl_flash_intent decoded = {read_le32(data + 16u),
                                               read_le32(data + 20u),
                                               read_le32(data + 24u),
                                               read_le32(data + 28u),
                                               read_le32(data + 32u),
                                               read_le32(data + 36u),
                                               library};
    if (!intent_bounds(first, end, slot, &decoded))
        return HPCLANG_RPL_SPAN_MALFORMED;
    *intent = decoded;
    *phase = decoded_phase;
    return HPCLANG_RPL_SPAN_OK;
}

int hpclang_rpl_flash_sector_bounds(uint32_t first, uint32_t end, uint32_t slot, uint32_t target)
{
    return !(first & 0x1ffffu) && first <= end && end - first == 6u * 0x20000u && target >= first &&
           target <= end - HPCLANG_RPL_FLASH_SECTOR_BYTES &&
           !(target & (HPCLANG_RPL_FLASH_SECTOR_BYTES - 1u)) &&
           intent_allocation(first, end, slot, HPCLANG_RPL_FLASH_SECTOR_RECORD_BYTES) &&
           separate(slot, HPCLANG_RPL_FLASH_SECTOR_RECORD_BYTES, target,
                    HPCLANG_RPL_FLASH_SECTOR_BYTES);
}

int hpclang_rpl_flash_batch_decode(uint32_t first, uint32_t end, const uint8_t *data,
                                   uint32_t bytes, struct hpclang_rpl_flash_batch *batch)
{
    if (!data || !batch || bytes != HPCLANG_RPL_FLASH_BATCH_BINDING_BYTES ||
        memcmp(data, "HPCBTCH1", 8))
        return HPCLANG_RPL_SPAN_MALFORMED;
    uint32_t crc = UINT32_MAX;
    for (uint32_t i = 0; i < bytes - 4; ++i)
        crc = crc_byte(crc, data[i]);
    if (~crc != read_le32(data + bytes - 4))
        return HPCLANG_RPL_SPAN_MALFORMED;
    uint32_t slot = read_le32(data + 8), count = read_le32(data + 12);
    const uint32_t sector = HPCLANG_RPL_FLASH_SECTOR_BYTES;
    uint32_t target = slot & ~(sector - 1u);
    if (!count || count > (0x20000u - (target & 0x1ffffu)) / sector || !(slot & 1u) ||
        !intent_allocation(first, end, slot, 8))
        return HPCLANG_RPL_SPAN_MALFORMED;
    struct hpclang_rpl_flash_batch decoded = {.append_slot = slot, .count = count};
    for (uint32_t i = 0; i < HPCLANG_RPL_FLASH_BATCH_MAX; ++i) {
        uint32_t journal = read_le32(data + 16 + 4 * i);
        if (i >= count) {
            if (journal)
                return HPCLANG_RPL_SPAN_MALFORMED;
            continue;
        }
        if (!(journal & 1u) || (journal >> 17) == (target >> 17) ||
            !hpclang_rpl_flash_sector_bounds(first, end, journal, target + i * sector) ||
            (i && journal < decoded.journals[i - 1] + HPCLANG_RPL_FLASH_SECTOR_RECORD_BYTES))
            return HPCLANG_RPL_SPAN_MALFORMED;
        decoded.journals[i] = journal;
    }
    *batch = decoded;
    return HPCLANG_RPL_SPAN_OK;
}

static uint32_t sector_crc(const uint8_t *data)
{
    uint32_t crc = UINT32_MAX;
    for (uint32_t i = 1; i < HPCLANG_RPL_FLASH_SECTOR_RECORD_BYTES - 4u; ++i)
        crc = crc_byte(crc, data[i]);
    return ~crc;
}

int hpclang_rpl_flash_sector_encode(uint32_t first, uint32_t end, uint32_t slot, uint32_t target,
                                    const uint8_t *image, uint8_t *data, uint32_t capacity)
{
    if (!image || !data || capacity < HPCLANG_RPL_FLASH_SECTOR_RECORD_BYTES ||
        !hpclang_rpl_flash_sector_bounds(first, end, slot, target))
        return HPCLANG_RPL_SPAN_MALFORMED;
    memmove(data + 24u, image, HPCLANG_RPL_FLASH_SECTOR_BYTES);
    uint32_t extent = 2u * HPCLANG_RPL_FLASH_SECTOR_RECORD_BYTES - 2u;
    data[0] = 0x7eu;
    data[1] = (uint8_t)extent;
    data[2] = (uint8_t)(extent >> 8u);
    data[3] = (uint8_t)((extent >> 16u) | 0x30u);
    memcpy(data + 4u, "HPCSECT1", 8u);
    write_le32(data + 12u, slot);
    write_le32(data + 16u, target);
    write_le32(data + 20u, HPCLANG_RPL_FLASH_SECTOR_BYTES);
    write_le32(data + HPCLANG_RPL_FLASH_SECTOR_RECORD_BYTES - 4u, sector_crc(data));
    return HPCLANG_RPL_SPAN_OK;
}

static int valid_sector_header(uint32_t first, uint32_t end, uint32_t slot, const uint8_t *data)
{
    uint32_t extent = 2u * HPCLANG_RPL_FLASH_SECTOR_RECORD_BYTES - 2u;
    return (data[0] & 0x7eu) == data[0] && data[1] == (uint8_t)extent &&
           data[2] == (uint8_t)(extent >> 8u) && data[3] == (uint8_t)((extent >> 16u) | 0x30u) &&
           !memcmp(data + 4u, "HPCSECT1", 8u) && read_le32(data + 12u) == slot &&
           read_le32(data + 20u) == HPCLANG_RPL_FLASH_SECTOR_BYTES &&
           hpclang_rpl_flash_sector_bounds(first, end, slot, read_le32(data + 16u));
}

static enum hpclang_rpl_flash_sector_phase sector_phase(uint8_t status)
{
    return !status           ? HPCLANG_RPL_FLASH_SECTOR_RETIRED
           : status == 0x7eu ? HPCLANG_RPL_FLASH_SECTOR_READY
                             : HPCLANG_RPL_FLASH_SECTOR_RETIRING;
}

int hpclang_rpl_flash_sector_inspect(uint32_t first, uint32_t end, uint32_t slot,
                                     const uint8_t *data, uint32_t bytes, uint32_t *target,
                                     const uint8_t **image,
                                     enum hpclang_rpl_flash_sector_phase *phase)
{
    if (!data || !target || !image || !phase || bytes != HPCLANG_RPL_FLASH_SECTOR_RECORD_BYTES)
        return HPCLANG_RPL_SPAN_MALFORMED;
    uint32_t address = read_le32(data + 16u);
    if (!valid_sector_header(first, end, slot, data) ||
        read_le32(data + bytes - 4u) != sector_crc(data))
        return HPCLANG_RPL_SPAN_MALFORMED;
    *target = address;
    *image = data + 24u;
    *phase = sector_phase(data[0]);
    return HPCLANG_RPL_SPAN_OK;
}

int hpclang_rpl_flash_sector_inspect_reader(uint32_t first, uint32_t end, uint32_t slot,
                                            const struct hpclang_rpl_reader *reader,
                                            uint32_t address,
                                            struct hpclang_rpl_flash_sector_descriptor *descriptor)
{
    const uint32_t bytes = HPCLANG_RPL_FLASH_SECTOR_RECORD_BYTES;
    if (!reader || !reader->read_nibble || !descriptor || address >= 0x100000u ||
        bytes > (0x100000u - address) / 2u)
        return HPCLANG_RPL_SPAN_MALFORMED;
    uint8_t header[24];
    uint32_t crc = UINT32_MAX, stored = 0;
    for (uint32_t i = 0; i < bytes; ++i) {
        uint8_t low, high;
        if (!reader->read_nibble(reader->context, address + 2u * i, &low) ||
            !reader->read_nibble(reader->context, address + 2u * i + 1u, &high))
            return HPCLANG_RPL_SPAN_UNAVAILABLE;
        if (low > 15u || high > 15u)
            return HPCLANG_RPL_SPAN_MALFORMED;
        uint8_t value = (uint8_t)(low | high << 4u);
        if (i < sizeof header)
            header[i] = value;
        if (i && i < bytes - 4u)
            crc = crc_byte(crc, value);
        if (i >= bytes - 4u)
            stored |= (uint32_t)value << (8u * (i - (bytes - 4u)));
    }
    if (stored != ~crc || !valid_sector_header(first, end, slot, header))
        return HPCLANG_RPL_SPAN_MALFORMED;
    *descriptor = (struct hpclang_rpl_flash_sector_descriptor){read_le32(header + 16u), stored,
                                                               sector_phase(header[0])};
    return HPCLANG_RPL_SPAN_OK;
}

int hpclang_rpl_flash_sector_decode(uint32_t first, uint32_t end, uint32_t slot,
                                    const uint8_t *data, uint32_t bytes, uint32_t *target,
                                    const uint8_t **image)
{
    if (!data || bytes != HPCLANG_RPL_FLASH_SECTOR_RECORD_BYTES || data[0] != 0x7eu)
        return HPCLANG_RPL_SPAN_MALFORMED;
    enum hpclang_rpl_flash_sector_phase phase;
    return hpclang_rpl_flash_sector_inspect(first, end, slot, data, bytes, target, image, &phase);
}

static uint32_t authority_crc(const uint8_t *data)
{
    uint32_t crc = UINT32_MAX;
    for (uint32_t i = 1; i < HPCLANG_RPL_FLASH_AUTHORITY_BYTES - 4u; ++i)
        crc = crc_byte(crc, data[i]);
    return ~crc;
}

static int authority_bounds(uint32_t first, uint32_t end, uint32_t slot, uint32_t journal_slot,
                            uint32_t target)
{
    return intent_allocation(first, end, slot, HPCLANG_RPL_FLASH_AUTHORITY_BYTES) &&
           separate(slot, HPCLANG_RPL_FLASH_AUTHORITY_BYTES, journal_slot,
                    HPCLANG_RPL_FLASH_SECTOR_RECORD_BYTES) &&
           separate(slot, HPCLANG_RPL_FLASH_AUTHORITY_BYTES, target,
                    HPCLANG_RPL_FLASH_SECTOR_BYTES);
}

int hpclang_rpl_flash_authority_encode(uint32_t first, uint32_t end, uint32_t slot,
                                       uint32_t journal_slot, const uint8_t *journal,
                                       uint32_t journal_bytes, uint8_t *data, uint32_t capacity)
{
    uint32_t target;
    const uint8_t *image;
    if (!data || capacity < HPCLANG_RPL_FLASH_AUTHORITY_BYTES ||
        hpclang_rpl_flash_sector_decode(first, end, journal_slot, journal, journal_bytes, &target,
                                        &image) != HPCLANG_RPL_SPAN_OK ||
        !authority_bounds(first, end, slot, journal_slot, target))
        return HPCLANG_RPL_SPAN_MALFORMED;
    uint8_t encoded[HPCLANG_RPL_FLASH_AUTHORITY_BYTES] = {0x7e, 0x3e, 0, 0x40};
    memcpy(encoded + 4u, "HPCAUTH1", 8u);
    write_le32(encoded + 12u, slot);
    write_le32(encoded + 16u, journal_slot);
    write_le32(encoded + 20u, target);
    write_le32(encoded + 24u, sector_crc(journal));
    write_le32(encoded + 28u, authority_crc(encoded));
    memcpy(data, encoded, sizeof encoded);
    return HPCLANG_RPL_SPAN_OK;
}

int hpclang_rpl_flash_authority_inspect(uint32_t first, uint32_t end, uint32_t slot,
                                        const uint8_t *data, uint32_t bytes, uint32_t journal_slot,
                                        const uint8_t *journal, uint32_t journal_bytes,
                                        enum hpclang_rpl_flash_authority_phase *phase)
{
    uint32_t target;
    const uint8_t *image;
    enum hpclang_rpl_flash_sector_phase journal_phase;
    if (hpclang_rpl_flash_sector_inspect(first, end, journal_slot, journal, journal_bytes, &target,
                                         &image, &journal_phase) != HPCLANG_RPL_SPAN_OK)
        return HPCLANG_RPL_SPAN_MALFORMED;
    const struct hpclang_rpl_flash_sector_descriptor descriptor = {
        target, read_le32(journal + journal_bytes - 4u), journal_phase};
    return hpclang_rpl_flash_authority_inspect_descriptor(first, end, slot, data, bytes,
                                                          journal_slot, &descriptor, phase);
}

int hpclang_rpl_flash_authority_inspect_descriptor(
    uint32_t first, uint32_t end, uint32_t slot, const uint8_t *data, uint32_t bytes,
    uint32_t journal_slot, const struct hpclang_rpl_flash_sector_descriptor *journal,
    enum hpclang_rpl_flash_authority_phase *phase)
{
    if (!data || !phase || !journal || journal->phase < HPCLANG_RPL_FLASH_SECTOR_READY ||
        journal->phase > HPCLANG_RPL_FLASH_SECTOR_RETIRED ||
        !hpclang_rpl_flash_sector_bounds(first, end, journal_slot, journal->target) ||
        bytes != HPCLANG_RPL_FLASH_AUTHORITY_BYTES || data[1] != 0x3eu || data[2] ||
        data[3] != 0x40u || memcmp(data + 4u, "HPCAUTH1", 8u) || read_le32(data + 12u) != slot ||
        read_le32(data + 16u) != journal_slot || read_le32(data + 28u) != authority_crc(data) ||
        read_le32(data + 20u) != journal->target || read_le32(data + 24u) != journal->crc ||
        !authority_bounds(first, end, slot, journal_slot, journal->target))
        return HPCLANG_RPL_SPAN_MALFORMED;
    enum hpclang_rpl_flash_authority_phase decoded;
    if (data[0] == 0xffu || data[0] == 0x7fu || data[0] == 0xfeu)
        decoded = HPCLANG_RPL_FLASH_AUTHORITY_UNPUBLISHED;
    else if (data[0] == 0x7eu)
        decoded = HPCLANG_RPL_FLASH_AUTHORITY_ARMED;
    else if (!data[0])
        decoded = HPCLANG_RPL_FLASH_AUTHORITY_CLOSED;
    else if (!(data[0] & ~0x7eu))
        decoded = HPCLANG_RPL_FLASH_AUTHORITY_CLOSING;
    else
        return HPCLANG_RPL_SPAN_MALFORMED;
    *phase = decoded;
    return HPCLANG_RPL_SPAN_OK;
}

int hpclang_rpl_flash_record_crc(const struct hpclang_rpl_reader *reader, uint32_t address,
                                 uint32_t bytes, uint32_t *crc)
{
    if (!reader || !reader->read_nibble || !crc || !bytes || address >= 0x100000u ||
        bytes > (0x100000u - address) / 2u)
        return HPCLANG_RPL_SPAN_MALFORMED;
    uint32_t result = UINT32_MAX;
    for (uint32_t i = 1; i < bytes; ++i) {
        uint8_t low, high;
        if (!reader->read_nibble(reader->context, address + i * 2u, &low) ||
            !reader->read_nibble(reader->context, address + i * 2u + 1u, &high))
            return HPCLANG_RPL_SPAN_UNAVAILABLE;
        if (low > 15u || high > 15u)
            return HPCLANG_RPL_SPAN_MALFORMED;
        result = crc_byte(result, (uint8_t)(low | high << 4u));
    }
    *crc = ~result;
    return HPCLANG_RPL_SPAN_OK;
}

int hpclang_rpl_flash_discard_plan(const struct hpclang_rpl_reader *reader, uint32_t first,
                                   uint32_t end, struct hpclang_rpl_flash_discard *plan)
{
    if (!reader || !reader->read_nibble || !plan || ((first | end) & 1u))
        return HPCLANG_RPL_SPAN_MALFORMED;
    struct hpclang_rpl_port_cursor cursor = {first, end, 0};
    struct hpclang_rpl_port_entry entry;
    int result;
    while ((result = hpclang_rpl_flash_next(reader, &cursor, &entry)) > 0) {
    }
    if (result)
        return result;
    if (cursor.address & 1u)
        return HPCLANG_RPL_SPAN_MALFORMED;
    uint32_t available = end - cursor.address, last = 0, mask = 0;
    for (uint32_t offset = 0; offset < available; ++offset) {
        uint8_t nibble;
        if (!reader->read_nibble(reader->context, cursor.address + offset, &nibble))
            return HPCLANG_RPL_SPAN_UNAVAILABLE;
        if (nibble > 15u)
            return HPCLANG_RPL_SPAN_MALFORMED;
        if (nibble != 15u)
            last = offset + 1u;
        if (offset >= 2u && offset < 7u)
            mask |= (uint32_t)nibble << ((offset - 2u) * 4u);
    }
    if (!last)
        return 0;
    if (available < 18u)
        return HPCLANG_RPL_SPAN_BOUNDS;
    /* Native deleted slots require extent >= 11. Preserve the erased end
     * byte and round the slot, including status, to a whole halfword. */
    uint32_t extent = (((last < 13u ? 13u : last) + 3u) & ~3u) - 2u;
    for (; extent <= available - 4u; extent += 4u) {
        if ((extent & mask) == extent) {
            *plan = (struct hpclang_rpl_flash_discard){cursor.address, extent};
            return 1;
        }
    }
    return HPCLANG_RPL_SPAN_MALFORMED;
}

static int scan_tail(const struct hpclang_rpl_reader *reader, uint32_t first, uint32_t end,
                     struct hpclang_rpl_flash_space *space, int deleted_suffix)
{
    if (!reader || !reader->read_nibble || !space || ((first | end) & 1u))
        return HPCLANG_RPL_SPAN_MALFORMED;
    struct hpclang_rpl_port_cursor cursor = {first, end, 0};
    struct hpclang_rpl_port_entry entry;
    uint32_t last_live_end = first;
    int result;
    while ((result = hpclang_rpl_flash_next(reader, &cursor, &entry)) > 0) {
        last_live_end = cursor.address;
    }
    if (result)
        return result;
    if (cursor.address & 1u)
        return HPCLANG_RPL_SPAN_MALFORMED;
    for (uint32_t at = cursor.address; at < end; ++at) {
        uint8_t nibble;
        if (!reader->read_nibble(reader->context, at, &nibble))
            return HPCLANG_RPL_SPAN_UNAVAILABLE;
        if (nibble != 15u)
            return HPCLANG_RPL_SPAN_MALFORMED;
    }
    if (deleted_suffix) {
        *space = (struct hpclang_rpl_flash_space){last_live_end, cursor.address - last_live_end};
        return HPCLANG_RPL_SPAN_OK;
    }
    *space = (struct hpclang_rpl_flash_space){cursor.address, (end - cursor.address - 2u) & ~3u};
    return HPCLANG_RPL_SPAN_OK;
}

int hpclang_rpl_flash_tail(const struct hpclang_rpl_reader *reader, uint32_t first, uint32_t end,
                           struct hpclang_rpl_flash_space *space)
{
    return scan_tail(reader, first, end, space, 0);
}

int hpclang_rpl_flash_deleted_suffix(const struct hpclang_rpl_reader *reader, uint32_t first,
                                     uint32_t end, struct hpclang_rpl_flash_space *space)
{
    return scan_tail(reader, first, end, space, 1);
}

int hpclang_rpl_flash_reclaim_range_image(const struct hpclang_rpl_reader *reader,
                                          uint32_t sector_offset, uint32_t count, uint8_t *image,
                                          uint32_t bytes)
{
    if (!image || bytes != HPCLANG_RPL_FLASH_SECTOR_BYTES || sector_offset >= 0x20000u ||
        sector_offset % bytes || !count || count > (0x20000u - sector_offset) / bytes)
        return HPCLANG_RPL_SPAN_MALFORMED;
    struct hpclang_rpl_flash_space suffix;
    int result = hpclang_rpl_flash_deleted_suffix(reader, 0x20au, 0x40000u, &suffix);
    if (result)
        return result;
    if (!suffix.nibbles || suffix.address >= 2u * (sector_offset + bytes) ||
        suffix.address + suffix.nibbles <= 2u * (sector_offset + (count - 1u) * bytes))
        return 0;
    if (suffix.address & 1u)
        return HPCLANG_RPL_SPAN_MALFORMED;
    /* Everything after the suffix has already been verified erased. */
    uint32_t first = suffix.address / 2u;
    uint32_t keep = first > sector_offset ? first - sector_offset : 0;
    for (uint32_t i = 0; i < keep; ++i) {
        uint32_t at = 2u * (sector_offset + i);
        uint8_t low, high;
        if (!reader->read_nibble(reader->context, at, &low) ||
            !reader->read_nibble(reader->context, at + 1u, &high))
            return HPCLANG_RPL_SPAN_UNAVAILABLE;
        if (low > 15u || high > 15u)
            return HPCLANG_RPL_SPAN_MALFORMED;
        image[i] = (uint8_t)(low | high << 4u);
    }
    memset(image + keep, 255, bytes - keep);
    return 1;
}

int hpclang_rpl_flash_reclaim_sector_image(const struct hpclang_rpl_reader *reader,
                                           uint32_t sector_offset, uint8_t *image, uint32_t bytes)
{
    return hpclang_rpl_flash_reclaim_range_image(reader, sector_offset, 1, image, bytes);
}

int hpclang_rpl_flash_allocation_find(const struct hpclang_rpl_reader *reader, uint32_t first,
                                      uint32_t end, uint32_t target,
                                      struct hpclang_rpl_flash_allocation *allocation)
{
    if (!allocation)
        return HPCLANG_RPL_SPAN_MALFORMED;
    if (target >= 0x100000u)
        return HPCLANG_RPL_SPAN_BOUNDS;
    struct hpclang_rpl_flash_space tail;
    int result = hpclang_rpl_flash_tail(reader, first, end, &tail);
    if (result)
        return result;
    if (target < first || target >= tail.address)
        return 0;
    for (uint32_t at = first; at < tail.address;) {
        uint32_t header = 0;
        for (unsigned i = 0; i < 7; ++i) {
            uint8_t nibble;
            if (!reader->read_nibble(reader->context, at + i, &nibble))
                return HPCLANG_RPL_SPAN_UNAVAILABLE;
            if (nibble > 15)
                return HPCLANG_RPL_SPAN_MALFORMED;
            header |= (uint32_t)nibble << (4 * i);
        }
        uint32_t status = header & 255, extent = header >> 8;
        if ((status != 0 && status != 0x53) || extent < 11)
            return HPCLANG_RPL_SPAN_MALFORMED;
        if (tail.address - at < 2 || extent > tail.address - at - 2)
            return HPCLANG_RPL_SPAN_BOUNDS;
        uint32_t nibbles = extent + 2;
        if (target - at < nibbles) {
            *allocation = (struct hpclang_rpl_flash_allocation){at, nibbles, status == 0};
            return 1;
        }
        at += nibbles;
    }
    return 0;
}

static int encode_record(const struct hpclang_rpl_reader *reader, uint32_t address, uint32_t span,
                         uint32_t prologue, uint8_t **record, uint32_t *bytes)
{
    if (!record || !bytes)
        return HPCLANG_RPL_SPAN_MALFORMED;
    uint32_t count = hpclang_rpl_flash_record_bytes(span);
    if (!count || address >= 0x100000u || span > 0x100000u - address)
        return HPCLANG_RPL_SPAN_BOUNDS;
    struct hpclang_rpl_port_cursor cursor = {address, address + span, 0};
    struct hpclang_rpl_port_entry view;
    int result = hpclang_rpl_port_next(reader, &cursor, &view);
    if (result < 0)
        return result;
    if (result != 1 || view.prologue != prologue || view.span != span)
        return HPCLANG_RPL_SPAN_MALFORMED;
    uint8_t *data = malloc(count);
    if (!data)
        return HPCLANG_RPL_BACKUP_NOMEM;
    memset(data, 0xff, count);
    hpclang_rpl_flash_record_header(data, count);
    for (uint32_t i = 0; i < span; ++i) {
        uint8_t nibble;
        if (!reader->read_nibble(reader->context, address + i, &nibble)) {
            free(data);
            return HPCLANG_RPL_SPAN_UNAVAILABLE;
        }
        if (nibble > 15u) {
            free(data);
            return HPCLANG_RPL_SPAN_MALFORMED;
        }
        uint32_t at = i + 8u;
        uint32_t shift = (at & 1u) * 4u;
        data[at / 2u] = (uint8_t)((data[at / 2u] & ~(15u << shift)) | (nibble << shift));
    }
    *record = data;
    *bytes = count;
    return HPCLANG_RPL_SPAN_OK;
}

int hpclang_rpl_flash_backup_record(const struct hpclang_rpl_reader *reader, uint32_t address,
                                    uint32_t span, uint8_t **record, uint32_t *bytes)
{
    return encode_record(reader, address, span, 0x02b62u, record, bytes);
}

int hpclang_rpl_flash_library_record(const struct hpclang_rpl_reader *reader, uint32_t address,
                                     uint32_t span, uint8_t **record, uint32_t *bytes)
{
    return encode_record(reader, address, span, 0x02b40u, record, bytes);
}
