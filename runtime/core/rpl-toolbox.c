#include "rpl-toolbox.h"
#include "rpl-rom-profile.h"
#include <string.h>

/* Whole CODE objects from hp4950/SETUP.BIN, at nibble offsets 0x662, 0xa87,
 * 0x1041, 0x2a39, 0x36ed and 0x3af8 after the eight-byte transfer header.
 * Stock can keep multiple copies of the same program in TEMP. */
static const struct
{
    uint32_t nibbles;
    uint8_t digest[32];
} setup_code[] = {
    {973, {0x5f, 0x3a, 0xab, 0x2e, 0xbb, 0x7d, 0x66, 0x2d, 0xea, 0x5d, 0x55,
           0xc2, 0xae, 0xa6, 0xcf, 0xbf, 0x0f, 0xbc, 0xd6, 0x75, 0x88, 0xe0,
           0xbc, 0x69, 0xe1, 0x0a, 0xff, 0x50, 0xdb, 0x32, 0xb2, 0xbb}},
    {1419, {0x8a, 0x41, 0x54, 0x45, 0x57, 0x9b, 0x62, 0x63, 0x55, 0x88, 0x11,
            0x27, 0xfe, 0x76, 0x1d, 0xa1, 0x75, 0x17, 0x47, 0x49, 0xb7, 0xf7,
            0x55, 0x01, 0x75, 0x47, 0x2a, 0xbc, 0x10, 0x19, 0xad, 0x30}},
    {1124, {0x1a, 0x1c, 0x53, 0x8a, 0x8f, 0x4c, 0x9c, 0x03, 0x22, 0x5e, 0x79,
            0xc4, 0xab, 0xe3, 0x5d, 0xc3, 0xa6, 0xd5, 0xf7, 0x7c, 0x08, 0x6b,
            0xe8, 0xe0, 0x89, 0x02, 0x45, 0x8d, 0x27, 0xad, 0x8b, 0xd7}},
    {40, {0xb0, 0xf2, 0xa1, 0x4f, 0xac, 0x0d, 0x45, 0x0d, 0x36, 0x55, 0x91,
          0x52, 0x42, 0x88, 0xae, 0x18, 0xed, 0x37, 0xa5, 0x28, 0x79, 0x39,
          0xab, 0x53, 0x20, 0x36, 0x5a, 0x43, 0xd1, 0x3c, 0x14, 0xe7}},
    {985, {0xc7, 0xe1, 0xd0, 0x4e, 0xb1, 0xc6, 0x78, 0x54, 0xd0, 0x4d, 0x2e,
           0x03, 0x55, 0x1c, 0x9f, 0xee, 0x59, 0x61, 0x15, 0x07, 0x53, 0xaf,
           0x0c, 0xa5, 0x4b, 0xa9, 0xe1, 0xd3, 0xe2, 0xa2, 0xf3, 0xf6}},
    {179, {0x08, 0x9d, 0xa5, 0xa6, 0x04, 0xea, 0x97, 0x32, 0x85, 0x1b, 0xd3,
           0xa8, 0xd4, 0x02, 0xe6, 0xd0, 0x34, 0xf7, 0x28, 0xbd, 0xc1, 0x24,
           0x1a, 0xd7, 0x5f, 0x8c, 0x93, 0x1e, 0xff, 0xa9, 0x9a, 0x83}},
};

static int word(const struct hpclang_rpl_mutation_io *io, uint32_t at, unsigned width,
                uint32_t *value)
{
    uint32_t result = 0;
    for (unsigned i = 0; i < width; ++i) {
        uint8_t nibble;
        if (!io->read_nibble(io->context, at + i, &nibble))
            return HPCLANG_RPL_SPAN_UNAVAILABLE;
        if (nibble > 15)
            return HPCLANG_RPL_SPAN_MALFORMED;
        result |= (uint32_t)nibble << (4 * i);
    }
    *value = result;
    return 0;
}

struct code_reader
{
    const struct hpclang_rpl_mutation_io *io;
    uint32_t first, nibbles;
};

/* Pack low nibble first even at odd Saturn addresses. The high half of a
 * trailing odd nibble is zero, never part of the following object. */
static int read_code(void *context, uint32_t offset, uint8_t *bytes, uint32_t length)
{
    const struct code_reader *reader = context;
    for (uint32_t i = 0; i < length; ++i) {
        uint32_t pos = (offset + i) * 2, value;
        int result =
            word(reader->io, reader->first + pos, pos + 1 < reader->nibbles ? 2 : 1, &value);
        if (result)
            return result;
        bytes[i] = (uint8_t)value;
    }
    return 0;
}

static int check_digest(const struct hpclang_rpl_mutation_io *io, uint32_t at, uint32_t nibbles,
                        const uint8_t expected[32])
{
    struct code_reader reader = {io, at, nibbles};
    uint8_t digest[32];
    int result = hpclang_rpl_rom_digest(read_code, &reader, (nibbles + 1) / 2, digest);
    if (result)
        return result;
    return memcmp(digest, expected, sizeof digest) ? HPCLANG_RPL_SPAN_UNSUPPORTED : 0;
}

static int check_code(const struct hpclang_rpl_mutation_io *io, uint32_t at, uint32_t nibbles)
{
    for (unsigned i = 0; i < sizeof setup_code / sizeof setup_code[0]; ++i) {
        if (nibbles != setup_code[i].nibbles)
            continue;
        return check_digest(io, at, nibbles, setup_code[i].digest);
    }
    return HPCLANG_RPL_SPAN_UNSUPPORTED;
}

static int check_descriptor(const struct hpclang_rpl_mutation_io *io, uint32_t at,
                            uint32_t toolbox_entry)
{
    /* V3 PrLNK has already consumed these ARM values. The descriptor's
     * Saturn object address, when live, remains a separate launcher root.
     * The old and current wrappers reserve one and fifteen stack blocks. */
    uint32_t fields[5];
    for (unsigned i = 0; i < 5; ++i) {
        int result = word(io, at + 10 + 8 * i, 8, &fields[i]);
        if (result)
            return result;
    }
    uint32_t request = fields[0], base = fields[1], nibbles = fields[2];
    if ((request != 0x01c00000 && request != 0x0fc00000) || base != fields[3] || (base & 3) ||
        base < 0x08000000 || base >= 0x08080000 || !nibbles || (nibbles & 1) ||
        nibbles / 2 > 0x08080000 - base || !toolbox_entry || fields[4] != toolbox_entry)
        return HPCLANG_RPL_SPAN_UNSUPPORTED;
    return 0;
}

static int check_temp(const struct hpclang_rpl_mutation_io *io, uint32_t at, uint32_t nibbles)
{
    uint32_t value;
    int result = hpclang_rpl_mutation_find_temp(io, at, &value);
    if (result == HPCLANG_RPL_MUTATION_IO || result == HPCLANG_RPL_MUTATION_UNAVAILABLE)
        return HPCLANG_RPL_SPAN_UNAVAILABLE;
    if (result == HPCLANG_RPL_MUTATION_NOT_FOUND)
        return HPCLANG_RPL_SPAN_UNSUPPORTED;
    if (result)
        return HPCLANG_RPL_SPAN_MALFORMED;
    if (value != nibbles)
        return HPCLANG_RPL_SPAN_UNSUPPORTED;
    return 0;
}

static int check_binary(const struct hpclang_rpl_mutation_io *io, uint32_t at, uint32_t nibbles,
                        uint32_t toolbox_entry)
{
    uint32_t value;
    if (nibbles == 14) {
        /* Stock's observed UserKeys.CRC has a four-nibble value. */
        int result = word(io, at + 10, 4, &value);
        if (result)
            return result;
        return value == 0x75e6 ? 0 : HPCLANG_RPL_SPAN_UNSUPPORTED;
    }
    if (nibbles != 50 && nibbles != 798)
        return HPCLANG_RPL_SPAN_UNSUPPORTED;
    int result = check_temp(io, at, nibbles);
    if (result)
        return result;
    if (nibbles == 50)
        return check_descriptor(io, at, toolbox_entry);

    /* Native GC preserves the contents of the leeway scratch buffer. Its
     * SYSUPD root moves with the allocation and is repaired by the caller. */
    result = word(io, 0x8078e, 5, &value);
    if (result)
        return result;
    return value == at ? 0 : HPCLANG_RPL_SPAN_UNSUPPORTED;
}

int hpclang_rpl_toolbox_object(const struct hpclang_rpl_mutation_io *io,
                               const struct hpclang_rpl_reference *edge, uint32_t toolbox_entry)
{
    if (!io || !io->read_nibble || !edge)
        return HPCLANG_RPL_SPAN_UNAVAILABLE;
    if (edge->kind != HPCLANG_RPL_REFERENCE_OPAQUE ||
        (edge->auxiliary != 0x2dcc && edge->auxiliary != 0x2a4e))
        return HPCLANG_RPL_SPAN_UNSUPPORTED;
    uint32_t at = edge->target, nibbles = edge->extent;
    if (at != edge->field || nibbles < 10)
        return HPCLANG_RPL_SPAN_MALFORMED;
    if (at < 0x80000 || at >= 0x100000 || nibbles > 0x100000 - at)
        return HPCLANG_RPL_SPAN_BOUNDS;
    uint32_t prologue, length;
    int result = word(io, at, 5, &prologue);
    if (!result)
        result = word(io, at + 5, 5, &length);
    if (result)
        return result;
    if (prologue != edge->auxiliary || length != nibbles - 5)
        return HPCLANG_RPL_SPAN_UNSUPPORTED;
    return prologue == 0x2dcc ? check_code(io, at, nibbles)
                              : check_binary(io, at, nibbles, toolbox_entry);
}

/* The reviewed PrRUN cache contains ROMPTR 275:4, its complete DOCOL,
 * the inline 1124-nibble CODE and SEMI. For the digest, prepend the
 * 11 ROMPTR nibbles to 1164 nibbles at SETUP.BIN payload offset 0x101e.
 * Pack low nibble first and zero the last high nibble. The offsets name the
 * post-ARMSYS RTN, the destination of that RTN and the saved RPL stream.
 * Establish ownership from the entry frame before comparing any bytes.
 * Lower stack words can contain ordinary numbers and are never searched. */
int hpclang_rpl_toolbox_caller(const struct hpclang_rpl_mutation_io *io, const uint32_t *pc,
                               const uint32_t *cpu)
{
    enum
    {
        extent = 1175,
        resume = 627,
        caller = 176,
        stream = 1170
    };
    static const uint8_t expected[32] = {0x59, 0x76, 0xcd, 0x18, 0xe2, 0x8b, 0xc2, 0x6e,
                                         0xf9, 0x76, 0x02, 0xac, 0x63, 0xbf, 0x35, 0xd7,
                                         0xa1, 0x77, 0x17, 0xec, 0xad, 0x0c, 0x78, 0x34,
                                         0x5f, 0x5d, 0x52, 0x46, 0x0a, 0x69, 0xd8, 0x5d};
    if (!io || !io->read_nibble || !pc || !cpu || !io->native_roots || io->native_root_count != 3 ||
        cpu[0x998 / 4] >= 8)
        return HPCLANG_RPL_SPAN_UNSUPPORTED;
    const uint32_t *top = cpu + 0x978 / 4 + ((cpu[0x998 / 4] + 7u) & 7u);
    const uint32_t *descriptor = NULL;
    unsigned seen_pc = 0, seen_top = 0;
    for (unsigned i = 0; i < 3; ++i) {
        const uint32_t *root = io->native_roots[i];
        if (!root || (io->native_root_masks && io->native_root_masks[i] != UINT32_MAX))
            return HPCLANG_RPL_SPAN_UNSUPPORTED;
        if (root == pc)
            ++seen_pc;
        else if (root == top)
            ++seen_top;
        else
            descriptor = root;
    }
    if (seen_pc != 1 || seen_top != 1 || !descriptor || *pc < 0x80000u + resume ||
        *pc > 0x100000u - extent + resume)
        return HPCLANG_RPL_SPAN_UNSUPPORTED;

    uint32_t command = *pc - resume, ip;
    if (*top != command + caller)
        return HPCLANG_RPL_SPAN_UNSUPPORTED;
    int result = word(io, 0x8076b, 5, &ip);
    if (result || ip != command + stream)
        return result ? result : HPCLANG_RPL_SPAN_UNSUPPORTED;
    result = check_temp(io, command, extent);
    if (result)
        return result;
    result = check_digest(io, command, extent, expected);
    if (result)
        return result;
    /* The separate port scan validates the physical helper against the
     * installed library. Here the hidden TEMP object must match saved C. */
    struct hpclang_rpl_reference edge = {.kind = HPCLANG_RPL_REFERENCE_OPAQUE,
                                         .auxiliary = 0x2a4e,
                                         .field = *descriptor,
                                         .target = *descriptor,
                                         .extent = 50};
    return hpclang_rpl_toolbox_object(io, &edge, cpu[0x91c / 4]);
}
