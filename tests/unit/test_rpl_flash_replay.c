#include "rpl-flash-replay.h"
#include <assert.h>
#include <string.h>

enum
{
    FIRST = 0x140000,
    END = 0x200000,
    SLOT = 0x160105,
    SECTOR = 4096
};
static uint8_t flash[END - FIRST], original[END - FIRST];
static uint8_t desired[SECTOR], scratch[HPCLANG_RPL_FLASH_SECTOR_RECORD_BYTES];
static unsigned reads, programs, erases, fail_read, fail_program, erase_prefix;
static int erase_error, silent_program;
static uint16_t failed_program_bits, failed_erase_bits;
static int masked_erase;
static int publishing;
static uint32_t publication_slot = SLOT;
static uint32_t sector_address = FIRST, last_program;
static const uint8_t backup[] = {0x53, 0x3e, 0x00, 0x10, 0x62, 0x2b, 0x10, 0x03, 0x00, 0x08, 0x46,
                                 0x4c, 0x41, 0x53, 0x48, 0x4f, 0x4e, 0x45, 0x08, 0x14, 0x26, 0x90,
                                 0x00, 0x00, 0x87, 0x09, 0x11, 0x29, 0x00, 0xc8, 0xd1, 0xff};

static const uint8_t library[] = {0x53, 0x36, 0x00, 0x10, 0x40, 0x2b, 0x60, 0x02, 0x00, 0x01,
                                  0x58, 0x01, 0x7b, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                  0x00, 0x00, 0x00, 0xd0, 0xc5, 0xf2, 0xff, 0xff};

static int read16(void *context, uint32_t address, uint16_t *value)
{
    assert(context == flash && !(address & 1u) && address >= FIRST && address + 1 < END);
    if (++reads == fail_read)
        return 0;
    *value = (uint16_t)(flash[address - FIRST] | (uint16_t)flash[address - FIRST + 1] << 8u);
    return 1;
}

static int program16(void *context, uint32_t address, uint16_t value)
{
    assert(context == flash && !(address & 1u));
    if (publishing) {
        assert(address >= (publication_slot & ~1u) &&
               address < publication_slot + HPCLANG_RPL_FLASH_SECTOR_RECORD_BYTES);
        if (address == (publication_slot & ~1u))
            assert(!memcmp(flash + publication_slot - FIRST + 1,
                           original + publication_slot - FIRST + 1,
                           HPCLANG_RPL_FLASH_SECTOR_RECORD_BYTES - 1));
    } else {
        assert(address >= sector_address && address < sector_address + SECTOR);
        if (sector_address == FIRST && address == FIRST + 0x100) {
            /* Identity publication must follow independent body verification,
             * including when an earlier program silently did nothing. */
            assert(!memcmp(flash, desired, 0x100));
            assert(!memcmp(flash + 0x102, desired + 0x102, SECTOR - 0x102));
        }
    }
    ++programs;
    last_program = address;
    if (silent_program)
        return 1;
    uint32_t offset = address - FIRST;
    /* Select completed bit transitions independently of byte boundaries. */
    if (programs == fail_program) {
        uint16_t partial = (uint16_t)(value | (uint16_t)~failed_program_bits);
        flash[offset] &= (uint8_t)partial;
        flash[offset + 1] &= (uint8_t)(partial >> 8u);
        return 0;
    }
    flash[offset] &= (uint8_t)value;
    flash[offset + 1] &= (uint8_t)(value >> 8u);
    return 1;
}

static int erase(void *context, uint32_t address)
{
    assert(context == flash && address == sector_address);
    ++erases;
    if (masked_erase) {
        for (unsigned i = 0; i < SECTOR; i += 2) {
            flash[address - FIRST + i] |= (uint8_t)failed_erase_bits;
            flash[address - FIRST + i + 1] |= (uint8_t)(failed_erase_bits >> 8u);
        }
        return 0;
    }
    memset(flash + address - FIRST, 255, erase_prefix);
    return !erase_error;
}

static const struct hpclang_rpl_flash_replay_io io = {{flash, read16, program16, FIRST, END},
                                                      erase};

static void reset_counters(void)
{
    reads = programs = erases = fail_read = fail_program = 0;
    last_program = 0;
    erase_prefix = SECTOR;
    erase_error = silent_program = 0;
    failed_program_bits = 0x00ff;
    failed_erase_bits = 0;
    masked_erase = 0;
    /* Retry must reconstruct its entire image from durable Flash. */
    memset(scratch, 0xa5, sizeof scratch);
}

static void prepare(void)
{
    memcpy(flash, original, sizeof flash);
    reset_counters();
}

static int replay(void)
{
    int result = hpclang_rpl_flash_sector_replay(&io, SLOT, scratch, sizeof scratch);
    /* Journal and all unrelated sectors must survive every failure and retry. */
    assert(!memcmp(flash + SECTOR, original + SECTOR, sizeof flash - SECTOR));
    return result;
}

static void retry(void)
{
    reset_counters();
    assert(replay() == HPCLANG_RPL_FLASH_WRITTEN);
    assert(!memcmp(flash, desired, SECTOR));
    reset_counters();
    assert(replay() == HPCLANG_RPL_FLASH_WRITTEN);
    assert(!programs && !erases);
}

static void expected_replay_tests(void)
{
    uint8_t expected[HPCLANG_RPL_FLASH_SECTOR_RECORD_BYTES];
    memcpy(expected, original + SLOT - FIRST, sizeof expected);
    prepare();
    assert(hpclang_rpl_flash_sector_replay_expected(&io, SLOT, expected, sizeof expected, scratch,
                                                    sizeof scratch) == 0);
    assert(!memcmp(flash, desired, SECTOR));
    assert(!memcmp(flash + SECTOR, original + SECTOR, sizeof flash - SECTOR));
    assert(!memcmp(expected, original + SLOT - FIRST, sizeof expected));
    reset_counters();
    assert(hpclang_rpl_flash_sector_replay_expected(&io, SLOT, expected, sizeof expected, scratch,
                                                    sizeof scratch) == 0);
    assert(!programs && !erases);
    for (unsigned i = 0; i < sizeof expected; ++i) {
        prepare();
        expected[i] ^= 1;
        assert(hpclang_rpl_flash_sector_replay_expected(&io, SLOT, expected, sizeof expected,
                                                        scratch,
                                                        sizeof scratch) == HPCLANG_RPL_FLASH_DIRTY);
        assert(!programs && !erases && !memcmp(flash, original, sizeof flash));
        expected[i] ^= 1;
    }
    /* A replacement record may be perfectly CRC-valid but is still not the
     * snapshot this caller inspected. Do not silently adopt its new image. */
    uint8_t changed[SECTOR];
    memcpy(changed, desired, sizeof changed);
    changed[10] ^= 1;
    prepare();
    assert(!hpclang_rpl_flash_sector_encode(FIRST, END, SLOT, FIRST, changed, flash + SLOT - FIRST,
                                            sizeof expected));
    assert(hpclang_rpl_flash_sector_replay_expected(&io, SLOT, expected, sizeof expected, scratch,
                                                    sizeof scratch) == HPCLANG_RPL_FLASH_DIRTY);
    assert(!programs && !erases && !memcmp(flash, original, SECTOR));
    prepare();
    assert(hpclang_rpl_flash_sector_replay_expected(&io, SLOT, NULL, sizeof expected, scratch,
                                                    sizeof scratch) == HPCLANG_RPL_FLASH_INVALID);
    assert(hpclang_rpl_flash_sector_replay_expected(&io, SLOT, expected, sizeof expected - 1,
                                                    scratch,
                                                    sizeof scratch) == HPCLANG_RPL_FLASH_INVALID);
    assert(hpclang_rpl_flash_sector_replay_expected(&io, SLOT, scratch, sizeof scratch, scratch,
                                                    sizeof scratch) == HPCLANG_RPL_FLASH_INVALID);
    uint8_t buffers[2 * HPCLANG_RPL_FLASH_SECTOR_RECORD_BYTES];
    assert(hpclang_rpl_flash_sector_replay_expected(&io, SLOT, buffers, sizeof expected,
                                                    buffers + sizeof expected - 1,
                                                    sizeof scratch) == HPCLANG_RPL_FLASH_INVALID);
    assert(!reads && !programs && !erases);
    memcpy(buffers, expected, sizeof expected);
    assert(!hpclang_rpl_flash_sector_replay_expected(&io, SLOT, buffers, sizeof expected,
                                                     buffers + sizeof expected, sizeof scratch));
    assert(!memcmp(buffers, expected, sizeof expected));
    assert(!memcmp(flash, desired, SECTOR));
}

static void prepare_publication(void)
{
    prepare();
    publishing = 1;
    memset(flash + SLOT - FIRST, 255, HPCLANG_RPL_FLASH_SECTOR_RECORD_BYTES + 1);
}

static void check_publication(void)
{
    const unsigned offset = SLOT - FIRST, bytes = HPCLANG_RPL_FLASH_SECTOR_RECORD_BYTES;
    assert(!erases);
    assert(!memcmp(flash, original, offset));
    assert(flash[offset + bytes] == 255);
    assert(!memcmp(flash + offset + bytes + 1, original + offset + bytes + 1,
                   sizeof flash - offset - bytes - 1));
    if (flash[offset] == 0x7e)
        assert(!memcmp(flash + offset, original + offset, bytes));
    else
        assert(flash[offset] == 0xff || flash[offset] == 0xfe || flash[offset] == 0x7f);
}

static int publish(void)
{
    int result = hpclang_rpl_flash_publish_sector(&io.flash, SLOT, original + SLOT - FIRST,
                                                  HPCLANG_RPL_FLASH_SECTOR_RECORD_BYTES);
    check_publication();
    return result;
}

static int finish_publication(void)
{
    int result = hpclang_rpl_flash_finish_sector(&io.flash, SLOT, original + SLOT - FIRST,
                                                 HPCLANG_RPL_FLASH_SECTOR_RECORD_BYTES);
    check_publication();
    return result;
}

static void retry_publication(void)
{
    reset_counters();
    assert(finish_publication() == HPCLANG_RPL_FLASH_WRITTEN);
    assert(!memcmp(flash + SLOT - FIRST, original + SLOT - FIRST,
                   HPCLANG_RPL_FLASH_SECTOR_RECORD_BYTES));
    reset_counters();
    assert(finish_publication() == HPCLANG_RPL_FLASH_WRITTEN);
    assert(!programs && !erases);
}

static void publication_tests(void)
{
    prepare_publication();
    assert(publish() == HPCLANG_RPL_FLASH_WRITTEN);
    unsigned total_reads = reads, total_programs = programs;
    assert(total_programs > 0);
    publishing = 0;
    reset_counters();
    assert(hpclang_rpl_flash_sector_replay(&io, SLOT, scratch, sizeof scratch) ==
           HPCLANG_RPL_FLASH_WRITTEN);
    assert(!memcmp(flash, desired, SECTOR));
    for (unsigned cut = 1; cut <= total_reads; ++cut) {
        prepare_publication();
        fail_read = cut;
        int result = publish();
        assert(result == HPCLANG_RPL_FLASH_FAILED || result == HPCLANG_RPL_FLASH_DIRTY);
        if (result == HPCLANG_RPL_FLASH_FAILED)
            assert(!programs);
        retry_publication();
    }
    const uint16_t masks[] = {0, 0x00ff, 0xff00, 0x5555, 0xffff};
    for (unsigned cut = 1; cut <= total_programs; ++cut) {
        for (unsigned mask = 0; mask < sizeof masks / sizeof masks[0]; ++mask) {
            prepare_publication();
            fail_program = cut;
            failed_program_bits = masks[mask];
            assert(publish() == HPCLANG_RPL_FLASH_DIRTY);
            retry_publication();
        }
    }
    /* Occupation anywhere, including the next end marker, forbids all writes. */
    for (unsigned i = 0; i <= HPCLANG_RPL_FLASH_SECTOR_RECORD_BYTES; ++i) {
        prepare_publication();
        flash[SLOT - FIRST + i] = 0;
        assert(hpclang_rpl_flash_publish_sector(&io.flash, SLOT, original + SLOT - FIRST,
                                                HPCLANG_RPL_FLASH_SECTOR_RECORD_BYTES) ==
               HPCLANG_RPL_FLASH_OCCUPIED);
        assert(!programs && !erases);
    }
    prepare_publication();
    silent_program = 1;
    assert(publish() == HPCLANG_RPL_FLASH_DIRTY);
    assert(flash[SLOT - FIRST] == 255);
    retry_publication();
    publishing = 0;
}

static void partial_publication(void)
{
    prepare_publication();
    fail_program = 3;
    failed_program_bits = 0x5555;
    assert(publish() == HPCLANG_RPL_FLASH_DIRTY && flash[SLOT - FIRST] == 255);
    reset_counters();
}

static void publication_resumption_tests(void)
{
    partial_publication();
    assert(finish_publication() == HPCLANG_RPL_FLASH_WRITTEN);
    unsigned total_reads = reads, total_programs = programs;
    assert(total_programs);
    for (unsigned cut = 1; cut <= total_reads; ++cut) {
        partial_publication();
        fail_read = cut;
        assert(finish_publication() == HPCLANG_RPL_FLASH_DIRTY);
        retry_publication();
    }
    for (unsigned cut = 1; cut <= total_programs; ++cut) {
        partial_publication();
        fail_program = cut;
        failed_program_bits = cut & 1u ? 0x5555 : 0xffff;
        assert(finish_publication() == HPCLANG_RPL_FLASH_DIRTY);
        retry_publication();
    }
    for (unsigned status = 0; status < 256; ++status) {
        prepare_publication();
        memcpy(flash + SLOT - FIRST, original + SLOT - FIRST,
               HPCLANG_RPL_FLASH_SECTOR_RECORD_BYTES);
        flash[SLOT - FIRST] = (uint8_t)status;
        int result = hpclang_rpl_flash_finish_sector(&io.flash, SLOT, original + SLOT - FIRST,
                                                     HPCLANG_RPL_FLASH_SECTOR_RECORD_BYTES);
        if (status == 0xff || status == 0x7f || status == 0xfe || status == 0x7e) {
            assert(result == 0 && flash[SLOT - FIRST] == 0x7e);
            check_publication();
        } else {
            assert(result == HPCLANG_RPL_FLASH_DIRTY && !programs && !erases);
        }
    }
    const uint8_t valid_statuses[] = {0xff, 0x7f, 0xfe, 0x7e};
    for (unsigned i = 0; i < sizeof valid_statuses; ++i) {
        prepare_publication();
        memcpy(flash + SLOT - FIRST, original + SLOT - FIRST,
               HPCLANG_RPL_FLASH_SECTOR_RECORD_BYTES);
        flash[SLOT - FIRST] = valid_statuses[i];
        flash[SLOT - FIRST + 1] &= (uint8_t)~2u; /* Cannot restore this required bit. */
        assert(hpclang_rpl_flash_finish_sector(&io.flash, SLOT, original + SLOT - FIRST,
                                               HPCLANG_RPL_FLASH_SECTOR_RECORD_BYTES) ==
               HPCLANG_RPL_FLASH_DIRTY);
        assert(!programs && !erases);
    }
    for (unsigned i = 1; i < sizeof valid_statuses; ++i) {
        partial_publication();
        flash[SLOT - FIRST] = valid_statuses[i];
        assert(hpclang_rpl_flash_finish_sector(&io.flash, SLOT, original + SLOT - FIRST,
                                               HPCLANG_RPL_FLASH_SECTOR_RECORD_BYTES) ==
               HPCLANG_RPL_FLASH_DIRTY);
        assert(!programs && !erases);
    }
    prepare_publication();
    assert(hpclang_rpl_flash_finish_sector(&io.flash, SLOT, original + SLOT - FIRST,
                                           HPCLANG_RPL_FLASH_SECTOR_RECORD_BYTES - 1) ==
           HPCLANG_RPL_FLASH_INVALID);
    assert(!reads && !programs && !erases);
    prepare_publication();
    flash[SLOT - FIRST + HPCLANG_RPL_FLASH_SECTOR_RECORD_BYTES] = 0x7e;
    assert(hpclang_rpl_flash_finish_sector(&io.flash, SLOT, original + SLOT - FIRST,
                                           HPCLANG_RPL_FLASH_SECTOR_RECORD_BYTES) ==
           HPCLANG_RPL_FLASH_DIRTY);
    assert(!programs && !erases);
    partial_publication();
    silent_program = 1;
    assert(finish_publication() == HPCLANG_RPL_FLASH_DIRTY);
    retry_publication();
    publishing = 0;
}

static void prepare_retirement(void)
{
    prepare();
    publishing = 1;
    memcpy(flash, desired, SECTOR);
}

static int retire(void)
{
    int result = hpclang_rpl_flash_retire_sector(&io.flash, SLOT, original + SLOT - FIRST,
                                                 HPCLANG_RPL_FLASH_SECTOR_RECORD_BYTES);
    assert(!erases && !memcmp(flash, desired, SECTOR));
    assert(!memcmp(flash + SECTOR, original + SECTOR, SLOT - FIRST - SECTOR));
    assert(!memcmp(flash + SLOT - FIRST + 1, original + SLOT - FIRST + 1,
                   sizeof flash - (SLOT - FIRST + 1)));
    return result;
}

static void retirement_tests(void)
{
    prepare_retirement();
    assert(retire() == HPCLANG_RPL_FLASH_WRITTEN);
    assert(!flash[SLOT - FIRST] && programs == 1);
    unsigned total_reads = reads;
    reset_counters();
    assert(retire() == HPCLANG_RPL_FLASH_WRITTEN && !programs);
    for (unsigned cut = 1; cut <= total_reads; ++cut) {
        prepare_retirement();
        fail_read = cut;
        assert(retire() == HPCLANG_RPL_FLASH_DIRTY);
        reset_counters();
        assert(retire() == HPCLANG_RPL_FLASH_WRITTEN);
    }
    prepare_retirement();
    fail_program = 1;
    assert(retire() == HPCLANG_RPL_FLASH_DIRTY);
    reset_counters();
    assert(retire() == HPCLANG_RPL_FLASH_WRITTEN);
    /* Every possible partial retirement status, not just a byte-boundary cut. */
    for (unsigned status = 0; status < 256; ++status) {
        prepare_retirement();
        flash[SLOT - FIRST] = (uint8_t)status;
        int result = retire();
        if ((status & 0x7e) == status) {
            assert(result == HPCLANG_RPL_FLASH_WRITTEN && !flash[SLOT - FIRST]);
        } else {
            assert(result == HPCLANG_RPL_FLASH_DIRTY && !programs);
        }
    }
    for (unsigned i = 1; i < HPCLANG_RPL_FLASH_SECTOR_RECORD_BYTES; ++i) {
        prepare_retirement();
        flash[SLOT - FIRST + i] ^= 1;
        assert(hpclang_rpl_flash_retire_sector(&io.flash, SLOT, original + SLOT - FIRST,
                                               HPCLANG_RPL_FLASH_SECTOR_RECORD_BYTES) ==
               HPCLANG_RPL_FLASH_DIRTY);
        assert(!programs && !erases && flash[SLOT - FIRST] == 0x7e);
    }
    for (unsigned i = 0; i < SECTOR; ++i) {
        prepare_retirement();
        flash[i] ^= 1;
        assert(hpclang_rpl_flash_retire_sector(&io.flash, SLOT, original + SLOT - FIRST,
                                               HPCLANG_RPL_FLASH_SECTOR_RECORD_BYTES) ==
               HPCLANG_RPL_FLASH_DIRTY);
        assert(!programs && !erases && flash[SLOT - FIRST] == 0x7e);
    }
    prepare_retirement();
    silent_program = 1;
    assert(retire() == HPCLANG_RPL_FLASH_DIRTY);
    publishing = 0;
}

static void prepare_discovery(void)
{
    reset_counters();
    memset(flash, 255, sizeof flash);
    flash[0x20100] = 0xf0;
    flash[0x20101] = 9;
}

static void discovery_image(uint32_t address)
{
    assert(!hpclang_rpl_flash_sector_encode(FIRST, END, address, FIRST, desired,
                                            flash + address - FIRST,
                                            HPCLANG_RPL_FLASH_SECTOR_RECORD_BYTES));
}

static void discovery_tests(void)
{
    uint32_t slot = 17, target = 19;
    prepare_discovery();
    assert(!hpclang_rpl_flash_find_sector(&io.flash, 0x160000, scratch, sizeof scratch, &slot,
                                          &target));
    assert(slot == 17 && target == 19);
    discovery_image(SLOT);
    /* The target bank need not be readable as an allocation chain yet. */
    memset(flash, 0, SECTOR);
    assert(hpclang_rpl_flash_find_sector(&io.flash, 0x160000, scratch, sizeof scratch, &slot,
                                         &target) == 1);
    assert(slot == SLOT && target == FIRST && !programs && !erases);
    slot = 17;
    target = 19;
    flash[0x20101] = 8;
    assert(hpclang_rpl_flash_find_sector(&io.flash, 0x160000, scratch, sizeof scratch, &slot,
                                         &target) == HPCLANG_RPL_FLASH_DIRTY);
    flash[0x20101] = 9;
    flash[0x3ffff] = 0;
    assert(hpclang_rpl_flash_find_sector(&io.flash, 0x160000, scratch, sizeof scratch, &slot,
                                         &target) == HPCLANG_RPL_FLASH_DIRTY);
    assert(slot == 17 && target == 19);
    flash[0x3ffff] = 255;
    discovery_image(SLOT + HPCLANG_RPL_FLASH_SECTOR_RECORD_BYTES);
    assert(hpclang_rpl_flash_find_sector(&io.flash, 0x160000, scratch, sizeof scratch, &slot,
                                         &target) == HPCLANG_RPL_FLASH_DIRTY);
    assert(slot == 17 && target == 19);

    /* A valid self-addressed capsule inside a deleted object's payload is not
     * a transaction. Discovery must follow the outer allocation's extent. */
    prepare_discovery();
    discovery_image(SLOT + 4);
    unsigned extent = (HPCLANG_RPL_FLASH_SECTOR_RECORD_BYTES + 8) * 2 - 2;
    flash[SLOT - FIRST] = 0;
    flash[SLOT - FIRST + 1] = (uint8_t)extent;
    flash[SLOT - FIRST + 2] = (uint8_t)(extent >> 8);
    flash[SLOT - FIRST + 3] = (uint8_t)(extent >> 16);
    assert(!hpclang_rpl_flash_find_sector(&io.flash, 0x160000, scratch, sizeof scratch, &slot,
                                          &target));
    assert(slot == 17 && target == 19);
    prepare_discovery();
    discovery_image(SLOT);
    flash[SLOT - FIRST + 25] ^= 1;
    assert(hpclang_rpl_flash_find_sector(&io.flash, 0x160000, scratch, sizeof scratch, &slot,
                                         &target) == HPCLANG_RPL_FLASH_DIRTY);
    discovery_image(SLOT);
    reset_counters();
    fail_read = 10;
    assert(hpclang_rpl_flash_find_sector(&io.flash, 0x160000, scratch, sizeof scratch, &slot,
                                         &target) == HPCLANG_RPL_FLASH_FAILED);
    assert(slot == 17 && target == 19 && !programs && !erases);
    prepare_discovery();
    memcpy(flash + SLOT - FIRST, backup, sizeof backup);
    discovery_image(SLOT + sizeof backup);
    assert(hpclang_rpl_flash_find_sector(&io.flash, 0x160000, scratch, sizeof scratch, &slot,
                                         &target) == 1);
    assert(slot == SLOT + sizeof backup && target == FIRST);
    slot = 17;
    target = 19;
    flash[SLOT - FIRST + 29] ^= 1; /* Bad live-object CRC before journal. */
    assert(hpclang_rpl_flash_find_sector(&io.flash, 0x160000, scratch, sizeof scratch, &slot,
                                         &target) == HPCLANG_RPL_FLASH_DIRTY);
    assert(slot == 17 && target == 19);
}

static void prepare_preflight(void)
{
    prepare_discovery();
    for (unsigned i = 0; i < 6; ++i) {
        flash[i * 0x20000 + 0x100] = 0xf0;
        flash[i * 0x20000 + 0x101] = (uint8_t)(8 + i);
    }
    memcpy(desired, flash, SECTOR);
}

static void preflight_tests(void)
{
    uint8_t workspace[2 * HPCLANG_RPL_FLASH_SECTOR_RECORD_BYTES];
    uint32_t slot = 17, target = 19;
    prepare_preflight();
    assert(!hpclang_rpl_flash_preflight_sector(&io.flash, workspace, sizeof workspace, &slot,
                                               &target));
    assert(slot == 17 && target == 19);
    memset(flash, 0, SECTOR);
    assert(hpclang_rpl_flash_preflight_sector(&io.flash, workspace, sizeof workspace, &slot,
                                              &target) == HPCLANG_RPL_FLASH_DIRTY);
    discovery_image(SLOT);
    memcpy(original, flash, sizeof flash);
    assert(hpclang_rpl_flash_preflight_sector(&io.flash, workspace, sizeof workspace, &slot,
                                              &target) == 1);
    assert(slot == SLOT && target == FIRST && !programs && !erases);
    assert(!memcmp(original, flash, sizeof flash));
    /* The discovered candidate can now be replayed and revalidated using the
     * same durable record, while the caller retains ownership. */
    assert(hpclang_rpl_flash_sector_replay(&io, slot, scratch, sizeof scratch) ==
           HPCLANG_RPL_FLASH_WRITTEN);
    assert(!memcmp(flash, desired, SECTOR));
    assert(hpclang_rpl_flash_preflight_sector(&io.flash, workspace, sizeof workspace, &slot,
                                              &target) == 1);

    publishing = 1;
    assert(hpclang_rpl_flash_retire_sector(&io.flash, slot, workspace,
                                           HPCLANG_RPL_FLASH_SECTOR_RECORD_BYTES) ==
           HPCLANG_RPL_FLASH_WRITTEN);
    publishing = 0;
    assert(!hpclang_rpl_flash_preflight_sector(&io.flash, workspace, sizeof workspace, &slot,
                                               &target));

    prepare_preflight();
    desired[0x100] = 0; /* CRC-valid image with wrong bank identity. */
    discovery_image(SLOT);
    slot = 17;
    target = 19;
    assert(hpclang_rpl_flash_preflight_sector(&io.flash, workspace, sizeof workspace, &slot,
                                              &target) == HPCLANG_RPL_FLASH_DIRTY);
    assert(slot == 17 && target == 19 && !programs && !erases);
    prepare_preflight();
    desired[0x105] = 0x53; /* CRC-valid capsule containing an invalid live object. */
    discovery_image(SLOT);
    assert(hpclang_rpl_flash_preflight_sector(&io.flash, workspace, sizeof workspace, &slot,
                                              &target) == HPCLANG_RPL_FLASH_DIRTY);
    prepare_preflight();
    discovery_image(SLOT);
    flash[SECTOR + 3] = 0; /* Damage in the target bank outside the image. */
    assert(hpclang_rpl_flash_preflight_sector(&io.flash, workspace, sizeof workspace, &slot,
                                              &target) == HPCLANG_RPL_FLASH_DIRTY);
    flash[SECTOR + 3] = 255;
    flash[0xa0100] = 0; /* An unrelated bank must also remain valid. */
    assert(hpclang_rpl_flash_preflight_sector(&io.flash, workspace, sizeof workspace, &slot,
                                              &target) == HPCLANG_RPL_FLASH_DIRTY);
    prepare_preflight();
    discovery_image(SLOT);
    discovery_image(0x180105); /* Conflicting journals in different banks. */
    assert(hpclang_rpl_flash_preflight_sector(&io.flash, workspace, sizeof workspace, &slot,
                                              &target) == HPCLANG_RPL_FLASH_DIRTY);
    assert(slot == 17 && target == 19 && !programs && !erases);
    prepare_preflight();
    discovery_image(SLOT);
    fail_read = 1;
    assert(hpclang_rpl_flash_preflight_sector(&io.flash, workspace, sizeof workspace, &slot,
                                              &target) == HPCLANG_RPL_FLASH_FAILED);
    assert(slot == 17 && target == 19 && !programs && !erases);
    assert(hpclang_rpl_flash_preflight_sector(&io.flash, workspace, sizeof workspace - 1, &slot,
                                              &target) == HPCLANG_RPL_FLASH_INVALID);
}

static void stale_journal_tests(void)
{
    uint8_t workspace[2 * HPCLANG_RPL_FLASH_SECTOR_RECORD_BYTES];
    uint32_t slot = 17, target = 19;
    prepare_preflight();
    discovery_image(SLOT);
    /* A later, valid allocation can fit entirely inside the journal's target.
     * Overlay validation sees the old empty tail, hiding the later object.
     * Neither a valid journal CRC nor exact journal-byte pinning proves that
     * replay is still authorized. Do not feed this result to the raw replayer. */
    memcpy(flash + 0x105, backup, sizeof backup);
    memcpy(original, flash, sizeof flash);
    assert(
        !hpclang_rpl_flash_find_sector(&io.flash, FIRST, scratch, sizeof scratch, &slot, &target));
    assert(hpclang_rpl_flash_preflight_sector(&io.flash, workspace, sizeof workspace, &slot,
                                              &target) == HPCLANG_RPL_FLASH_SECTOR_READY);
    assert(slot == SLOT && target == FIRST);
    assert(memcmp(flash, workspace + 24, SECTOR));
    assert(!programs && !erases && !memcmp(flash, original, sizeof flash));

    /* Public write preparation must not treat structural preflight as erase
     * authority, nor clean up an unowned sector journal as a failed append. */
    const uint8_t pending[] = {0x7e, 0x7c, 0x02};
    for (unsigned i = 0; i < sizeof pending; ++i) {
        flash[SLOT - FIRST] = pending[i];
        memcpy(original, flash, sizeof flash);
        reset_counters();
        assert(hpclang_rpl_flash_prepare_write(&io.flash) == HPCLANG_RPL_FLASH_DIRTY);
        assert(!programs && !erases && !memcmp(flash, original, sizeof flash));
    }
}

static void restart_retirement_tests(void)
{
    uint8_t workspace[2 * HPCLANG_RPL_FLASH_SECTOR_RECORD_BYTES];
    const uint8_t statuses[] = {0x02, 0x40, 0x7c};
    for (unsigned i = 0; i < sizeof statuses; ++i) {
        prepare_preflight();
        discovery_image(SLOT);
        memcpy(original, flash, sizeof flash);
        flash[SLOT - FIRST] = statuses[i];
        memset(workspace, 0xa5, sizeof workspace);
        uint32_t slot = 17, target = 19;
        assert(hpclang_rpl_flash_preflight_sector(&io.flash, workspace, sizeof workspace, &slot,
                                                  &target) == HPCLANG_RPL_FLASH_SECTOR_RETIRING);
        assert(slot == SLOT && target == FIRST && workspace[0] == 0x7e);
        assert(flash[SLOT - FIRST] == statuses[i] && !programs && !erases);
        /* A retirement cut never permits erasing/replaying the target. */
        assert(hpclang_rpl_flash_sector_replay(&io, SLOT, scratch, sizeof scratch) ==
               HPCLANG_RPL_FLASH_INVALID);
        assert(!programs && !erases);
        flash[0] ^= 1;
        slot = 17;
        target = 19;
        assert(hpclang_rpl_flash_preflight_sector(&io.flash, workspace, sizeof workspace, &slot,
                                                  &target) == HPCLANG_RPL_FLASH_DIRTY);
        assert(slot == 17 && target == 19 && !programs && !erases);
        flash[0] ^= 1;
        memset(workspace, 0, sizeof workspace);
        assert(hpclang_rpl_flash_preflight_sector(&io.flash, workspace, sizeof workspace, &slot,
                                                  &target) == HPCLANG_RPL_FLASH_SECTOR_RETIRING);
        publishing = 1;
        assert(hpclang_rpl_flash_retire_sector(&io.flash, slot, workspace,
                                               HPCLANG_RPL_FLASH_SECTOR_RECORD_BYTES) ==
               HPCLANG_RPL_FLASH_WRITTEN);
        publishing = 0;
        assert(!hpclang_rpl_flash_preflight_sector(&io.flash, workspace, sizeof workspace, &slot,
                                                   &target));
    }
}

static void non_header_sector_test(void)
{
    prepare();
    sector_address = FIRST + SECTOR;
    assert(!hpclang_rpl_flash_sector_encode(FIRST, END, SLOT, sector_address, desired,
                                            flash + SLOT - FIRST,
                                            HPCLANG_RPL_FLASH_SECTOR_RECORD_BYTES));
    uint8_t journal[HPCLANG_RPL_FLASH_SECTOR_RECORD_BYTES];
    memcpy(journal, flash + SLOT - FIRST, sizeof journal);
    assert(hpclang_rpl_flash_sector_replay(&io, SLOT, scratch, sizeof scratch) ==
           HPCLANG_RPL_FLASH_WRITTEN);
    assert(!memcmp(flash + SECTOR, desired, SECTOR));
    assert(!memcmp(flash, original, SECTOR));
    assert(!memcmp(flash + SLOT - FIRST, journal, sizeof journal));
    assert(last_program == sector_address + SECTOR - 2);
    reset_counters();
    assert(hpclang_rpl_flash_sector_replay(&io, SLOT, scratch, sizeof scratch) ==
           HPCLANG_RPL_FLASH_WRITTEN);
    assert(!erases && !programs);
    sector_address = FIRST;
}

static int bank_nibble(void *context, uint32_t at, uint8_t *value)
{
    assert(at < 0x40000u);
    *value = (((const uint8_t *)context)[at / 2] >> (4u * (at & 1u))) & 15u;
    return 1;
}

static void reclaim_published_sector_test(void)
{
    uint32_t journal = 17;
    const uint32_t live_end = 0x105u + sizeof library;
    prepare_preflight();
    memcpy(flash + 0x105, library, sizeof library);
    memcpy(flash + live_end, backup, sizeof backup);
    flash[live_end] = 0;
    assert(hpclang_rpl_flash_prepare_reclaim_sector(&io.flash, FIRST + SECTOR, scratch,
                                                    sizeof scratch,
                                                    &journal) == HPCLANG_RPL_FLASH_NOT_FOUND);
    assert(journal == 17 && !programs && !erases);
    /* The other bank already holds a library: its header and body stay intact. */
    memcpy(flash + SLOT - FIRST, library, sizeof library);
    assert(!hpclang_rpl_flash_prepare_reclaim_sector(&io.flash, FIRST, scratch, sizeof scratch,
                                                     &journal));
    assert(journal == SLOT + sizeof library && !programs && !erases);
    assert(!memcmp(flash + SLOT - FIRST, library, sizeof library));
    memset(flash + SLOT - FIRST, 255, sizeof library);
    assert(!hpclang_rpl_flash_prepare_reclaim_sector(&io.flash, FIRST, scratch, sizeof scratch,
                                                     &journal));
    assert(journal == SLOT && !programs && !erases);
    memcpy(desired, flash, live_end);
    memset(desired + live_end, 255, SECTOR - live_end);
    memcpy(original, flash, sizeof flash);
    memcpy(original + journal - FIRST, scratch, sizeof scratch);
    publishing = 1;
    assert(publish() == HPCLANG_RPL_FLASH_WRITTEN);
    publishing = 0;

    erase_error = 1;
    erase_prefix = 512;
    assert(replay() == HPCLANG_RPL_FLASH_DIRTY);
    /* The verifier starts again using only Flash and the six bank boundaries. */
    reset_counters();
    uint32_t slot = 0, target = 0;
    uint8_t workspace[2 * HPCLANG_RPL_FLASH_SECTOR_RECORD_BYTES];
    assert(hpclang_rpl_flash_preflight_sector(&io.flash, workspace, sizeof workspace, &slot,
                                              &target) == 1);
    assert(slot == SLOT && target == FIRST && !programs && !erases);
    assert(hpclang_rpl_flash_sector_replay_expected(&io, slot, workspace, sizeof scratch, scratch,
                                                    sizeof scratch) == HPCLANG_RPL_FLASH_WRITTEN);
    assert(!memcmp(flash, original, live_end));
    publishing = 1;
    assert(hpclang_rpl_flash_retire_sector(&io.flash, slot, workspace, sizeof scratch) ==
           HPCLANG_RPL_FLASH_WRITTEN);
    publishing = 0;
    assert(!hpclang_rpl_flash_preflight_sector(&io.flash, workspace, sizeof workspace, &slot,
                                               &target));
    assert(hpclang_rpl_flash_create_backup(&io.flash, backup, sizeof backup, &slot) ==
           HPCLANG_RPL_FLASH_WRITTEN);
    assert(slot == FIRST + live_end && !memcmp(flash + live_end, backup, sizeof backup));
    reset_counters();
    assert(!hpclang_rpl_flash_preflight_sector(&io.flash, workspace, sizeof workspace, &slot,
                                               &target));
    assert(!programs && !erases);
    assert(!memcmp(flash, original, live_end));
}

static int retire_word(void *context, uint32_t address, uint16_t value)
{
    uint32_t second = SLOT + HPCLANG_RPL_FLASH_SECTOR_RECORD_BYTES;
    assert(address == (SLOT & ~1u) || address == (second & ~1u));
    publication_slot = address == (SLOT & ~1u) ? SLOT : second;
    return program16(context, address, value);
}

static int batch_erase(void *context, uint32_t address)
{
    assert(address == FIRST || address == FIRST + SECTOR);
    if (address == FIRST) {
        for (unsigned i = SECTOR; i < 2u * SECTOR; ++i)
            assert(flash[i] == 255);
    }
    sector_address = address;
    return erase(context, address);
}

static void reclaim_suffix_test(void)
{
    const struct hpclang_rpl_reader bank = {bank_nibble, flash};
    uint32_t live_end = 0x105u + sizeof backup;
    prepare_preflight();
    for (unsigned i = 0; i < 0x100; ++i)
        flash[i] = (uint8_t)i;
    /* Stock user bank 8 identity. */
    memcpy(flash + 0x100, "\xf0\x08\x00\x00\x00", 5);
    memcpy(flash + 0x105, backup, sizeof backup);
    assert(!hpclang_rpl_flash_reclaim_sector_image(&bank, 0, desired, sizeof desired));
    /* Deleted records cross the sector boundary. Plan both against intact Flash. */
    for (unsigned i = 0; i < 128; ++i) {
        unsigned at = live_end + i * sizeof backup;
        memcpy(flash + at, backup, sizeof backup);
        flash[at] = 0;
    }
    uint8_t continuation[SECTOR];
    assert(!hpclang_rpl_flash_reclaim_sector_image(&bank, 2 * SECTOR, continuation, SECTOR));
    assert(hpclang_rpl_flash_reclaim_sector_image(&bank, 1, continuation, SECTOR) ==
           HPCLANG_RPL_SPAN_MALFORMED);
    flash[0x1ffff] = 0;
    assert(hpclang_rpl_flash_reclaim_sector_image(&bank, 0, desired, SECTOR) ==
           HPCLANG_RPL_SPAN_MALFORMED);
    flash[0x1ffff] = 255;
    assert(hpclang_rpl_flash_reclaim_sector_image(&bank, SECTOR, continuation, SECTOR) == 1);
    for (unsigned i = 0; i < SECTOR; ++i)
        assert(continuation[i] == 255);
    assert(hpclang_rpl_flash_reclaim_sector_image(&bank, 0, desired, SECTOR) == 1);
    assert(!memcmp(desired, flash, live_end));
    for (unsigned i = live_end; i < SECTOR; ++i)
        assert(desired[i] == 255);
    assert(hpclang_rpl_flash_reclaim_range_image(&bank, 0, 2, continuation, SECTOR) == 1);
    assert(!memcmp(desired, continuation, SECTOR));
    assert(!hpclang_rpl_flash_reclaim_range_image(&bank, 0, 3, continuation, SECTOR));
    assert(hpclang_rpl_flash_reclaim_range_image(&bank, SECTOR, UINT32_MAX, continuation, SECTOR) ==
           HPCLANG_RPL_SPAN_MALFORMED);
    /* Publish every planned journal while the original bank is intact. */
    uint32_t slots[2];
    uint8_t journals[2][HPCLANG_RPL_FLASH_SECTOR_RECORD_BYTES];
    assert(!hpclang_rpl_flash_prepare_reclaim_sectors(&io.flash, FIRST, 2, (uint8_t *)journals,
                                                      sizeof journals, slots));
    assert(slots[0] == SLOT && slots[1] == SLOT + sizeof journals[0]);
    const struct hpclang_rpl_flash_batch published = {
        .append_slot = FIRST + live_end, .count = 2, .journals = {slots[0], slots[1]}};
    /* Configuration may run before the installing application has ever
     * made a request. Even a nearly written first body is not a commit. */
    reset_counters();
    assert(hpclang_rpl_flash_resume_published_batch(&io, &published, scratch, sizeof scratch) ==
           HPCLANG_RPL_FLASH_NOT_FOUND);
    memcpy(flash + SLOT - FIRST + 1, journals[0] + 1, sizeof journals[0] - 1);
    assert(hpclang_rpl_flash_resume_published_batch(&io, &published, scratch, sizeof scratch) ==
           HPCLANG_RPL_FLASH_NOT_FOUND);
    const uint8_t torn[] = {0x7f, 0xfe, 0x00, 0x53};
    for (unsigned i = 0; i < sizeof torn; ++i) {
        flash[SLOT - FIRST] = torn[i];
        assert(hpclang_rpl_flash_resume_published_batch(&io, &published, scratch, sizeof scratch) ==
               HPCLANG_RPL_FLASH_DIRTY);
    }
    assert(!erases && !programs);
    memset(flash + SLOT - FIRST, 0xff, sizeof journals[0]);
    memcpy(original, flash, sizeof flash);
    publishing = 1;
    for (unsigned i = 0; i < 2; ++i) {
        publication_slot = slots[i];
        memcpy(original + publication_slot - FIRST, journals[i], sizeof journals[i]);
        assert(!hpclang_rpl_flash_publish_sector(&io.flash, publication_slot, journals[i],
                                                 sizeof journals[i]));
    }
    publishing = 0;
    publication_slot = SLOT;
    assert(!memcmp(flash, original, sizeof flash));
    struct hpclang_rpl_flash_replay_io batch = io;
    batch.erase_sector = batch_erase;
    struct hpclang_rpl_flash_io readonly = batch.flash;
    readonly.program16 = NULL;
    reset_counters();
    int retiring = -1;
    assert(!hpclang_rpl_flash_reclaim_resume_phase(&readonly, FIRST, slots, 2, scratch,
                                                   sizeof scratch, &retiring) &&
           !retiring);
    /* The first close cannot be skipped. A later closed journal alongside
     * a READY first record is not a replayable transaction. */
    flash[slots[1] - FIRST] = 0;
    assert(hpclang_rpl_flash_complete_reclaim_sectors(&batch, FIRST, slots, 2, scratch,
                                                      sizeof scratch) == HPCLANG_RPL_FLASH_DIRTY);
    retiring = -1;
    assert(hpclang_rpl_flash_reclaim_resume_phase(&readonly, FIRST, slots, 2, scratch,
                                                  sizeof scratch,
                                                  &retiring) == HPCLANG_RPL_FLASH_DIRTY);
    assert(retiring == -1 && !programs && !erases);
    flash[slots[1] - FIRST] = 0x7eu;
    flash[slots[0] - FIRST + 24] ^= 1;
    assert(hpclang_rpl_flash_complete_reclaim_sectors(&batch, FIRST, slots, 2, scratch,
                                                      sizeof scratch) == HPCLANG_RPL_FLASH_DIRTY);
    assert(hpclang_rpl_flash_replay_reclaim_sectors(&batch, FIRST, slots, 2, scratch,
                                                    sizeof scratch) == HPCLANG_RPL_FLASH_DIRTY);
    retiring = -1;
    assert(hpclang_rpl_flash_reclaim_resume_phase(&readonly, FIRST, slots, 2, scratch,
                                                  sizeof scratch,
                                                  &retiring) == HPCLANG_RPL_FLASH_DIRTY);
    assert(retiring == -1 && !programs && !erases);
    flash[slots[0] - FIRST + 24] ^= 1;
    /* Interrupt the first sector after the continuation was erased. */
    fail_program = 1;
    assert(hpclang_rpl_flash_resume_reclaim_sectors(&batch, FIRST, slots, 2, scratch,
                                                    sizeof scratch) == HPCLANG_RPL_FLASH_DIRTY);
    assert(erases == 2);
    reset_counters();
    assert(hpclang_rpl_flash_verify_reclaim_sectors(&readonly, FIRST, slots, 2, scratch,
                                                    sizeof scratch) == HPCLANG_RPL_FLASH_DIRTY);
    assert(!programs && !erases);
    assert(!hpclang_rpl_flash_replay_reclaim_sectors(&batch, FIRST, slots, 2, scratch,
                                                     sizeof scratch));
    assert(erases == 1 && !memcmp(flash, desired, SECTOR));
    reset_counters();
    assert(!hpclang_rpl_flash_verify_reclaim_sectors(&readonly, FIRST, slots, 2, scratch,
                                                     sizeof scratch));
    flash[2 * SECTOR - 1] ^= 1;
    assert(hpclang_rpl_flash_verify_reclaim_sectors(&readonly, FIRST, slots, 2, scratch,
                                                    sizeof scratch) == HPCLANG_RPL_FLASH_DIRTY);
    flash[2 * SECTOR - 1] ^= 1;
    assert(!hpclang_rpl_flash_replay_reclaim_sectors(&batch, FIRST, slots, 2, scratch,
                                                     sizeof scratch));
    assert(!erases && !programs &&
           !memcmp(flash + 2 * SECTOR, original + 2 * SECTOR, sizeof flash - 2 * SECTOR));
    struct hpclang_rpl_flash_io retirement = batch.flash;
    retirement.program16 = retire_word;
    flash[2 * SECTOR - 1] ^= 1;
    assert(hpclang_rpl_flash_retire_reclaim_sectors(&retirement, FIRST, slots, 2, scratch,
                                                    sizeof scratch) == HPCLANG_RPL_FLASH_DIRTY);
    assert(!programs && !erases);
    flash[2 * SECTOR - 1] ^= 1;
    publishing = 1;
    fail_program = 2;
    failed_program_bits = 0x0202u;
    assert(hpclang_rpl_flash_retire_reclaim_sectors(&retirement, FIRST, slots, 2, scratch,
                                                    sizeof scratch) == HPCLANG_RPL_FLASH_DIRTY);
    assert(!flash[slots[0] - FIRST] && flash[slots[1] - FIRST] == 0x7cu);
    const struct hpclang_rpl_flash_replay_io resume = {retirement, batch_erase};
    flash[2 * SECTOR - 1] ^= 1;
    reset_counters();
    assert(hpclang_rpl_flash_resume_reclaim_sectors(&resume, FIRST, slots, 2, scratch,
                                                    sizeof scratch) == HPCLANG_RPL_FLASH_DIRTY);
    assert(!erases && !programs && flash[slots[1] - FIRST] == 0x7cu);
    assert(hpclang_rpl_flash_reclaim_resume_phase(&readonly, FIRST, slots, 2, scratch,
                                                  sizeof scratch,
                                                  &retiring) == HPCLANG_RPL_FLASH_DIRTY);
    assert(retiring == -1);
    flash[2 * SECTOR - 1] ^= 1;
    assert(!hpclang_rpl_flash_reclaim_resume_phase(&readonly, FIRST, slots, 2, scratch,
                                                   sizeof scratch, &retiring) &&
           retiring);

    reset_counters();
    assert(!hpclang_rpl_flash_complete_reclaim_sectors(&resume, FIRST, slots, 2, scratch,
                                                       sizeof scratch));
    assert(programs == 1 && !erases && !flash[slots[1] - FIRST]);
    unsigned completion_reads = reads;
    reset_counters();
    retiring = -1;
    assert(!hpclang_rpl_flash_reclaim_resume_phase(&readonly, FIRST, slots, 2, scratch,
                                                   sizeof scratch, &retiring) &&
           retiring);
    unsigned verified_reads = reads;
    /* Complete reads the staging marker, then reads and verifies the one
     * pending status halfword. The batch preflight covers both sector images. */
    assert(completion_reads == verified_reads + 3);
    reset_counters();
    assert(!hpclang_rpl_flash_resume_reclaim_sectors(&resume, FIRST, slots, 2, scratch,
                                                     sizeof scratch));
    assert(reads == verified_reads && !programs && !erases);
    /* Closed journals still have to match their images and their targets. */
    const uint32_t damaged[] = {slots[1] - FIRST + 24u, 2u * SECTOR - 1u};
    for (unsigned i = 0; i < sizeof damaged / sizeof *damaged; ++i) {
        flash[damaged[i]] ^= 1;
        assert(hpclang_rpl_flash_resume_reclaim_sectors(&resume, FIRST, slots, 2, scratch,
                                                        sizeof scratch) == HPCLANG_RPL_FLASH_DIRTY);
        assert(!programs && !erases);
        flash[damaged[i]] ^= 1;
    }

    publishing = 0;
    publication_slot = SLOT;
    sector_address = FIRST;
    uint32_t allocated;
    assert(!hpclang_rpl_flash_create_library(&io.flash, library, sizeof library, &allocated));
    assert(allocated == FIRST + live_end && !memcmp(flash + live_end, library, sizeof library));
    /* A later startup sees the completed batch after the caller has reused
     * its space. Only the immutable donor records still belong to this batch. */
    reset_counters();
    assert(!hpclang_rpl_flash_complete_reclaim_sectors(&resume, FIRST, slots, 2, scratch,
                                                       sizeof scratch));
    assert(!hpclang_rpl_flash_resume_published_batch(&resume, &published, scratch, sizeof scratch));
    assert(!erases && !programs && !memcmp(flash + live_end, library, sizeof library));
    flash[slots[0] - FIRST + 24] ^= 1;
    assert(hpclang_rpl_flash_complete_reclaim_sectors(&resume, FIRST, slots, 2, scratch,
                                                      sizeof scratch) == HPCLANG_RPL_FLASH_DIRTY);
    assert(!erases && !programs);
    memcpy(flash, original, sizeof flash);
    const uint32_t second_slot = slots[1];
    reset_counters();
    erase_error = 1;
    erase_prefix = 512;
    assert(replay() == HPCLANG_RPL_FLASH_DIRTY);
    retry();
    sector_address = FIRST + SECTOR;
    reset_counters();
    assert(hpclang_rpl_flash_sector_replay(&io, second_slot, scratch, sizeof scratch) ==
           HPCLANG_RPL_FLASH_WRITTEN);
    struct hpclang_rpl_flash_space tail;
    assert(!hpclang_rpl_flash_tail(&bank, 0x20au, 0x40000u, &tail));
    assert(tail.address == 2 * live_end && !memcmp(flash, original, live_end));
    sector_address = FIRST;
    /* Reuse the released address for a distinct CRC-valid native library. */
    assert(hpclang_rpl_flash_append(&io.flash, FIRST + live_end, library, sizeof library) ==
           HPCLANG_RPL_FLASH_WRITTEN);
    assert(!memcmp(flash + live_end, library, sizeof library));
    assert(!hpclang_rpl_flash_tail(&bank, 0x20au, 0x40000u, &tail));
    assert(tail.address == 2 * (live_end + sizeof library));
}

int main(void)
{
    reclaim_published_sector_test();
    reclaim_suffix_test();
    for (unsigned i = 0; i < sizeof original; ++i)
        original[i] = (uint8_t)(i * 31u + 11u);
    for (unsigned i = 0; i < SECTOR; ++i)
        desired[i] = (uint8_t)(i * 73u);
    /* Include erased words: these must not need programming. */
    memset(desired + 128, 255, 128);
    assert(!hpclang_rpl_flash_sector_encode(FIRST, END, SLOT, FIRST, desired,
                                            original + SLOT - FIRST,
                                            HPCLANG_RPL_FLASH_SECTOR_RECORD_BYTES));
    prepare();
    assert(replay() == HPCLANG_RPL_FLASH_WRITTEN);
    unsigned total_reads = reads, total_programs = programs;
    assert(erases == 1 && total_programs == (SECTOR - 128) / 2);
    assert(last_program == FIRST + 0x100);
    retry();

    /* Cut every read, including initial journal reads, post-erase blank checks
     * and final verification. Resume with no surviving scratch state. */
    for (unsigned cut = 1; cut <= total_reads; ++cut) {
        prepare();
        fail_read = cut;
        assert(replay() == HPCLANG_RPL_FLASH_DIRTY);
        retry();
    }
    for (unsigned cut = 1; cut <= total_programs; ++cut) {
        prepare();
        fail_program = cut;
        assert(replay() == HPCLANG_RPL_FLASH_DIRTY);
        retry();
    }
    for (unsigned cut = 0; cut <= SECTOR; ++cut) {
        prepare();
        erase_prefix = cut;
        erase_error = 1;
        assert(replay() == HPCLANG_RPL_FLASH_DIRTY);
        assert(!programs);
        retry();
    }
    /* Single completed/missing bits plus interleaved masks. Exercise early
     * body writes, a middle write and the final identity publication. */
    const unsigned positions[] = {1, total_programs / 2, total_programs};
    for (unsigned pattern = 0; pattern < 36; ++pattern) {
        uint16_t mask = pattern < 16    ? (uint16_t)(1u << pattern)
                        : pattern < 32  ? (uint16_t)~(1u << (pattern - 16))
                        : pattern == 32 ? 0
                        : pattern == 33 ? UINT16_MAX
                        : pattern == 34 ? 0x5555
                                        : 0xaaaa;
        for (unsigned i = 0; i < sizeof positions / sizeof positions[0]; ++i) {
            prepare();
            fail_program = positions[i];
            failed_program_bits = mask;
            assert(replay() == HPCLANG_RPL_FLASH_DIRTY);
            retry();
        }
        prepare();
        masked_erase = 1;
        failed_erase_bits = mask;
        assert(replay() == HPCLANG_RPL_FLASH_DIRTY);
        assert(!programs);
        retry();
    }
    prepare();
    erase_prefix = SECTOR - 1;
    assert(replay() == HPCLANG_RPL_FLASH_DIRTY);
    assert(!programs);
    retry();
    prepare();
    silent_program = 1;
    assert(replay() == HPCLANG_RPL_FLASH_DIRTY);
    retry();

    /* No invalid or unpublished journal authorizes an erase. */
    for (unsigned i = 0; i < HPCLANG_RPL_FLASH_SECTOR_RECORD_BYTES; ++i) {
        prepare();
        flash[SLOT - FIRST + i] ^= 1;
        assert(hpclang_rpl_flash_sector_replay(&io, SLOT, scratch, sizeof scratch) ==
               HPCLANG_RPL_FLASH_INVALID);
        assert(!erases && !programs && !memcmp(flash, original, SECTOR));
    }
    for (unsigned status = 0; status < 256; ++status) {
        if (status == 0x7e)
            continue;
        prepare();
        flash[SLOT - FIRST] = (uint8_t)status;
        assert(hpclang_rpl_flash_sector_replay(&io, SLOT, scratch, sizeof scratch) ==
               HPCLANG_RPL_FLASH_INVALID);
        assert(!erases && !programs);
    }
    prepare();
    assert(hpclang_rpl_flash_sector_replay(&io, SLOT, scratch, sizeof scratch - 1) ==
           HPCLANG_RPL_FLASH_INVALID);
    assert(!reads && !programs && !erases);
    expected_replay_tests();
    non_header_sector_test();
    publication_tests();
    publication_resumption_tests();
    retirement_tests();
    discovery_tests();
    preflight_tests();
    stale_journal_tests();
    restart_retirement_tests();
    return 0;
}
