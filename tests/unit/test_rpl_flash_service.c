#include "rpl-flash-service.h"
#include "rpl-flash-guard.h"
#include "flash-installation-fixture.h"

enum
{
    SECTOR = HPCLANG_RPL_FLASH_SECTOR_BYTES,
    BANK = 0x20000,
    SERVICE_BANK = 5 * BANK,
    LOG = SERVICE_BANK + SECTOR,
    IMAGE = LOG + SECTOR,
    REQUEST = 130808
};
static unsigned erases, fail_erase;
static uint32_t trace[16];
static uint8_t scratch[SECTOR];

static int erase_sector(void *context, uint32_t at)
{
    assert(context == flash && at >= FIRST && at < END && !(at % SECTOR));
    assert(erases < sizeof trace / sizeof trace[0]);
    trace[erases++] = at;
    if (erases == fail_erase) {
        for (unsigned i = 0; i < SECTOR; ++i)
            flash[at - FIRST + i] |= (uint8_t)(i % 2 ? 0x55 : 0xaa);
        return 0;
    }
    memset(flash + at - FIRST, 0xff, SECTOR);
    return 1;
}

static const struct hpclang_rpl_reader reader = {read_catalog, catalog_data};
static const struct hpclang_rpl_flash_catalog catalog = {&reader, 120, 35, 0};
static int allow_reclaim(const struct hpclang_rpl_flash_catalog *source, uint32_t first,
                         uint32_t library_bytes)
{
    assert(source == &catalog && (!first || (first >= FIRST && first < END)));
    assert(library_bytes == ((vectors[0].span + 15u) & ~7u) / 2u);
    return 0;
}

static const struct hpclang_rpl_flash_service service = {&catalog, 1701, vectors[0].descriptor,
                                                         allow_reclaim};
static const struct hpclang_rpl_flash_replay_io io = {
    {flash, read_flash, program_flash, FIRST, END}, erase_sector};

static void reset(void)
{
    programs = erases = fail_program = fail_erase = 0;
    fail_address = UINT32_MAX;
    partial_program_mask = 0;
    memset(scratch, 0xa5, sizeof scratch);
}

static int resume(void)
{
    return hpclang_rpl_flash_service_resume(&io, &service, scratch, sizeof scratch);
}

static int make_room(void)
{
    return hpclang_rpl_flash_service_make_room(&io, &service, REQUEST, scratch, sizeof scratch);
}

static void prepare(void)
{
    reset();
    install(0, 5);
    /* Every bank except the first has live data. The first has a deleted
     * three-sector suffix with non-erased data in all three sectors. */
    memset(flash + 0x105, 0x31, 8232);
    hpclang_rpl_flash_record_header(flash + 0x105, 8232);
    flash[0x105] = 0;
    for (unsigned bank = 1; bank < 5; ++bank) {
        uint32_t bytes;
        uint8_t *record = batch_backup('A' + bank, 8, &bytes);
        memcpy(flash + bank * BANK + 0x105, record, bytes);
        free(record);
    }
}

static void enroll(void)
{
    prepare();
    assert(resume() == HPCLANG_RPL_FLASH_NOT_FOUND && !programs && !erases);
    assert(!hpclang_rpl_flash_service_enroll(&io.flash, &service));
    assert(programs && !erases);
    reset();
    assert(!resume() && !programs && !erases);
    assert(hpclang_rpl_flash_service_enroll(&io.flash, &service) == HPCLANG_RPL_FLASH_OCCUPIED);
    assert(!programs && !erases);
}

static void check_repaired(void)
{
    assert(!memcmp(flash, before, 0x105));
    for (unsigned i = 0x105; i < BANK; ++i)
        assert(flash[i] == 0xff);
    assert(!memcmp(flash + BANK, before + BANK, LOG - BANK));
    assert(!memcmp(flash + IMAGE + SECTOR, before + IMAGE + SECTOR, sizeof flash - IMAGE - SECTOR));
    reset();
    assert(!resume() && !programs && !erases);
}

static void success(void)
{
    enroll();
    memcpy(before, flash, sizeof before);
    uint32_t bytes;
    uint8_t *request = batch_backup('R', 130784, &bytes);
    assert(bytes == REQUEST);
    assert(hpclang_rpl_flash_create_owned(&io.flash, request, bytes, 0, NULL) ==
           HPCLANG_RPL_FLASH_NOSPACE);
    assert(!programs && !erases);
    assert(!make_room());
    assert(erases == 4 && trace[0] == FIRST + IMAGE && trace[1] == FIRST + 2 * SECTOR &&
           trace[2] == FIRST + SECTOR && trace[3] == FIRST && !flash[LOG]);
    check_repaired();
    assert(!hpclang_rpl_flash_create_owned(&io.flash, request, bytes, 0, NULL));
    assert(!memcmp(flash + 0x105, request, bytes));
    reset();
    assert(!resume() && !programs && !erases);
    assert(!memcmp(flash + 0x105, request, bytes));
    free(request);
}

static void erase_cuts(void)
{
    for (unsigned cut = 1; cut <= 4; ++cut) {
        enroll();
        memcpy(before, flash, sizeof before);
        fail_erase = cut;
        assert(make_room() == (cut == 1 ? HPCLANG_RPL_FLASH_FAILED : HPCLANG_RPL_FLASH_DIRTY));
        reset();
        if (cut == 1) {
            assert(!resume() && !programs && !erases);
            assert(!memcmp(flash, before, LOG));
            assert(!make_room());
        } else {
            assert(!resume());
            assert(erases == 5 - cut);
        }
        check_repaired();
    }
}

static void programming_cuts(void)
{
    enroll();
    memcpy(before, flash, sizeof before);
    assert(!make_room());
    unsigned total = programs;
    /* Fail before acknowledgement, both without clearing bits and after the
     * chip performed the command. RAM is poisoned between invocations. */
    for (unsigned cut = 1; cut <= total; ++cut)
        for (unsigned ack = 0; ack < 2; ++ack) {
            memcpy(flash, before, sizeof flash);
            reset();
            fail_program = cut;
            partial_program_mask = ack ? UINT16_MAX : 0;
            int result = make_room();
            assert(result == HPCLANG_RPL_FLASH_FAILED || result == HPCLANG_RPL_FLASH_DIRTY);
            int pending = flash[LOG] != 0xff;
            if (!pending)
                assert(!memcmp(flash, before, LOG));
            reset();
            assert(!resume());
            if (!pending) {
                assert(!erases && !programs && !memcmp(flash, before, LOG));
                assert(!make_room());
            }
            check_repaired();
        }

    /* The target was verified before retirement. An interrupted close must
     * never erase a target that has since changed. */
    memcpy(flash, before, sizeof flash);
    reset();
    fail_program = total;
    partial_program_mask = 3;
    assert(make_room() == HPCLANG_RPL_FLASH_DIRTY && flash[LOG] == 0x7c);
    reset();
    flash[0x105] = 0;
    assert(resume() == HPCLANG_RPL_FLASH_DIRTY && !erases && !programs);
    flash[0x105] = 0xff;
    assert(!resume() && programs == 1 && !erases);
    check_repaired();
}

static void ownership(void)
{
    enroll();
    memcpy(before, flash, sizeof before);
    fail_erase = 3;
    assert(make_room() == HPCLANG_RPL_FLASH_DIRTY);
    assert(flash[LOG] == 0x7fu);
    reset();
    assert(make_room() == HPCLANG_RPL_FLASH_DIRTY);
    word(120, 0, 3);
    assert(resume() == HPCLANG_RPL_FLASH_NOT_FOUND);
    word(120, 1, 3);
    word(131, 0x12345 + 8 * 8, 5);
    assert(resume() == HPCLANG_RPL_FLASH_DIRTY);
    word(131, 0x12345 + 13 * 13, 5);
    word(7, 0x12345 + 13 * 13, 5);
    assert(resume() == HPCLANG_RPL_FLASH_DIRTY);
    word(7, 0x12345 + 1, 5);
    const unsigned changed[] = {SERVICE_BANK + 0x105,
                                SERVICE_BANK + 0x115,
                                LOG + 8,
                                LOG + 12,
                                LOG + 16,
                                LOG + 20,
                                LOG + 24,
                                LOG + 28,
                                LOG + 60,
                                LOG + 64,
                                IMAGE,
                                IMAGE + 0x112};
    for (unsigned i = 0; i < sizeof changed / sizeof *changed; ++i) {
        flash[changed[i]] ^= 1;
        assert(resume() < 0);
        flash[changed[i]] ^= 1;
    }
    /* A second publication, a moved log or a valid identity for another
     * installation must not grant authority over this interrupted erase. */
    memcpy(flash + LOG + 64, flash + LOG, 64);
    assert(resume() == HPCLANG_RPL_FLASH_DIRTY);
    memset(flash + LOG + 64, 0xff, 64);
    struct hpclang_rpl_flash_service wrong = service;
    wrong.identity = vectors[1].descriptor;
    assert(hpclang_rpl_flash_service_resume(&io, &wrong, scratch, sizeof scratch) ==
           HPCLANG_RPL_FLASH_DIRTY);
    assert(hpclang_rpl_flash_service_resume(&io, &service, scratch, sizeof scratch - 1u) ==
           HPCLANG_RPL_FLASH_INVALID);
    assert(!erases && !programs);
    assert(!resume());
    check_repaired();
}

static void closed_ranges(void)
{
    const struct hpclang_rpl_flash_io readonly = {flash, read_flash, NULL, FIRST, END};
    const struct hpclang_rpl_flash_service_ranges invalid = {7, 8, 9, 10};
    struct hpclang_rpl_flash_service_ranges ranges = invalid;
    prepare();
    assert(hpclang_rpl_flash_service_ranges(&readonly, &service, &ranges) ==
           HPCLANG_RPL_FLASH_NOT_FOUND);
    assert(hpclang_rpl_flash_service_enroll(&readonly, &service) == HPCLANG_RPL_FLASH_INVALID);
    assert(!memcmp(&ranges, &invalid, sizeof invalid));
    enroll();
    assert(!hpclang_rpl_flash_service_ranges(&readonly, &service, &ranges));
    assert(ranges.library == FIRST + SERVICE_BANK + 0x105 &&
           ranges.library_bytes == ((vectors[0].span + 15u) & ~7u) / 2u &&
           ranges.pool == ranges.library + ranges.library_bytes &&
           ranges.pool + ranges.pool_bytes == FIRST + IMAGE + SECTOR + 1);
    const unsigned altered[] = {ranges.library - FIRST + 16u, ranges.pool - FIRST + 4u,
                                ranges.pool - FIRST + 32u, LOG};
    for (unsigned i = 0; i < sizeof altered / sizeof *altered; ++i) {
        ranges = invalid;
        flash[altered[i]] ^= 1;
        assert(hpclang_rpl_flash_service_ranges(&readonly, &service, &ranges) < 0);
        assert(!memcmp(&ranges, &invalid, sizeof invalid));
        flash[altered[i]] ^= 1;
    }
    assert(!programs && !erases);
    fail_erase = 2;
    assert(make_room() == HPCLANG_RPL_FLASH_DIRTY);
    reset();
    assert(hpclang_rpl_flash_service_ranges(&readonly, &service, &ranges) < 0);
    assert(!memcmp(&ranges, &invalid, sizeof invalid));
    assert(!programs && !erases);
    assert(!resume());
    assert(!hpclang_rpl_flash_service_ranges(&readonly, &service, &ranges));
}

static void separated_pool(void)
{
    /* Reproduce a fresh HP49g+/HP50g installation with less than two
     * sectors remaining directly after the library in the first bank. */
    reset();
    install(0, 0);
    uint32_t slot = 0x1e001, pad = slot - 0x105;
    uint32_t size = ((vectors[0].span + 15u) & ~7u) / 2u;
    memmove(flash + slot, flash + 0x105, size);
    memset(flash + 0x105, 0, pad);
    hpclang_rpl_flash_record_header(flash + 0x105, pad);
    flash[0x105] = 0;
    word(126, 0x40000 + 2 * (slot + 4) + 14 + 2 * vectors[0].data[5], 5);
    /* The final bank can already hold ARMToolbox. It must survive both
     * enrollment and a later save, even when it has append capacity. */
    const unsigned pool = 4 * BANK;
    uint32_t occupied;
    uint8_t *backup = batch_backup('T', 8, &occupied);
    memcpy(flash + SERVICE_BANK + 0x105, backup, occupied);
    free(backup);
    memcpy(before, flash, sizeof flash);
    hpclang_rpl_flash_record_header(flash + pool + 0x105, 16);
    flash[pool + 0x105] = 0;
    assert(hpclang_rpl_flash_service_enroll(&io.flash, &service) == HPCLANG_RPL_FLASH_OCCUPIED);
    assert(!programs && !erases);
    memcpy(flash, before, sizeof flash);
    assert(!hpclang_rpl_flash_service_enroll(&io.flash, &service));
    assert(!memcmp(flash, before, pool));
    assert(!memcmp(flash + SERVICE_BANK, before + SERVICE_BANK, BANK));
    assert(!flash[pool + 0x105]);
    reset();
    assert(!resume() && !erases && !programs);
    for (unsigned bank = 1; bank < 4; ++bank) {
        hpclang_rpl_flash_record_header(flash + bank * BANK + 0x105, 32);
        flash[bank * BANK + 0x105] = 0;
    }
    assert(!make_room() && !memcmp(flash, before, BANK));
    assert(!flash[pool + SECTOR] && flash[BANK + 0x105] == 0xff);
    assert(!memcmp(flash + SERVICE_BANK, before + SERVICE_BANK, BANK));
}

static void reuse(void)
{
    enroll();
    assert(!hpclang_rpl_flash_service_make_room(&io, &service, 16, scratch, sizeof scratch));
    assert(!programs && !erases);
    memset(flash + 0x105, 0xff, BANK - 0x105);
    /* Keep all old cells unchanged until the whole page is exhausted. */
    for (unsigned i = 0; i < 64; ++i) {
        flash[0x10] = (uint8_t)i;
        hpclang_rpl_flash_record_header(flash + 0x105, 40);
        flash[0x105] = 0;
        memcpy(before, flash, sizeof before);
        reset();
        assert(!make_room());
        assert(flash[0x10] == i && flash[LOG + i * 64] == 0);
        assert(!memcmp(flash + LOG, before + LOG, i * 64));
        assert(flash[0x105] == 0xff && erases == 2);
    }
    hpclang_rpl_flash_record_header(flash + 0x105, 40);
    flash[0x105] = 0;
    /* Start a second cycle. Interrupt the marker, log and image erases.
     * An old cell that happens to look published during a partial log
     * erase must never apply its image to the current bank. */
    flash[0x10] = 0xe3;
    memcpy(before, flash, sizeof before);
    for (unsigned cut = 1; cut <= 3; ++cut) {
        memcpy(flash, before, sizeof flash);
        reset();
        fail_erase = cut;
        assert(make_room() == HPCLANG_RPL_FLASH_FAILED);
        if (cut == 2) {
            memcpy(flash + LOG, before + LOG, 64);
            flash[LOG] = 0x7f;
        }
        reset();
        assert(!resume() && !memcmp(flash, before, LOG));
        reset();
        assert(!make_room() && !flash[LOG] && flash[0x10] == 0xe3);
        assert(flash[0x105] == 0xff && flash[LOG + 64] == 0xff);
        reset();
        assert(!resume() && !erases && !programs);
    }
    memcpy(flash, before, sizeof flash);
    reset();
    assert(!make_room() && erases == 4 && trace[0] == FIRST + IMAGE && trace[1] == FIRST + LOG &&
           trace[2] == FIRST + IMAGE && trace[3] == FIRST);
    assert(!flash[LOG] && flash[LOG + 64] == 0xff && flash[0x10] == 0xe3);
}

static void unenrollment(void)
{
    struct hpclang_rpl_flash_service_ranges ranges;
    const struct hpclang_rpl_flash_io readonly = {flash, read_flash, NULL, FIRST, END};
    prepare();
    assert(hpclang_rpl_flash_service_unenroll(&io.flash, &service) == HPCLANG_RPL_FLASH_NOT_FOUND);
    enroll();
    assert(hpclang_rpl_flash_service_unenroll(&readonly, &service) == HPCLANG_RPL_FLASH_INVALID);
    assert(!hpclang_rpl_flash_service_ranges(&readonly, &service, &ranges));
    unsigned status = ranges.pool - FIRST + 4u;
    struct hpclang_rpl_flash_service other = service;
    other.identity = vectors[1].descriptor;
    assert(hpclang_rpl_flash_service_unenroll(&io.flash, &other) == HPCLANG_RPL_FLASH_DIRTY);
    flash[status + 32] ^= 1;
    assert(hpclang_rpl_flash_service_unenroll(&io.flash, &service) == HPCLANG_RPL_FLASH_DIRTY);
    flash[status + 32] ^= 1;
    assert(!programs && !erases);

    fail_erase = 2;
    assert(make_room() == HPCLANG_RPL_FLASH_DIRTY);
    reset();
    assert(hpclang_rpl_flash_service_unenroll(&io.flash, &service) == HPCLANG_RPL_FLASH_BUSY);
    assert(!programs && !erases && !resume());
    reset();
    /* A native backup can still be mid-delete after an erase log closes. */
    flash[BANK + 0x105] = 0x02;
    assert(hpclang_rpl_flash_check_tails_idle(&readonly) == HPCLANG_RPL_FLASH_BUSY);
    assert(hpclang_rpl_flash_service_unenroll(&io.flash, &service) == HPCLANG_RPL_FLASH_BUSY);
    assert(!programs && !erases && flash[status] == 0x7f);
    assert(!hpclang_rpl_flash_recover_tails(&io.flash));
    assert(!hpclang_rpl_flash_check_tails_idle(&readonly));
    reset();

    /* An interrupted one-bit release leaves either the original enrollment
     * or a permanent tombstone. Neither path can erase or replay old data. */
    memcpy(before, flash, sizeof before);
    fail_program = 1;
    assert(hpclang_rpl_flash_service_unenroll(&io.flash, &service) == HPCLANG_RPL_FLASH_FAILED);
    assert(programs == 1 && !erases && !memcmp(flash, before, sizeof before));
    reset();
    assert(!resume() && !programs && !erases);
    fail_program = 1;
    partial_program_mask = 0xffff;
    assert(hpclang_rpl_flash_service_unenroll(&io.flash, &service) == HPCLANG_RPL_FLASH_FAILED);
    assert(programs == 1 && !erases && flash[status] == 0x3f);
    reset();
    assert(resume() == HPCLANG_RPL_FLASH_NOT_FOUND && !programs && !erases);
    memcpy(flash, before, sizeof before);
    assert(!hpclang_rpl_flash_service_unenroll(&io.flash, &service));
    before[status] = 0x3f;
    assert(programs == 1 && !erases && !memcmp(flash, before, sizeof before));
    reset();
    assert(hpclang_rpl_flash_service_unenroll(&io.flash, &service) == HPCLANG_RPL_FLASH_NOT_FOUND);
    assert(hpclang_rpl_flash_service_enroll(&io.flash, &service) == HPCLANG_RPL_FLASH_OCCUPIED);
    assert(resume() == HPCLANG_RPL_FLASH_NOT_FOUND && make_room() == HPCLANG_RPL_FLASH_NOT_FOUND);
    flash[status + 32] ^= 1;
    assert(resume() == HPCLANG_RPL_FLASH_DIRTY);
    assert(!programs && !erases);
}

static void enrollment_cuts(void)
{
    prepare();
    memcpy(before, flash, sizeof before);
    assert(!hpclang_rpl_flash_service_enroll(&io.flash, &service));
    unsigned total = programs;
    for (unsigned cut = 1; cut <= total; ++cut) {
        memcpy(flash, before, sizeof flash);
        reset();
        fail_program = cut;
        partial_program_mask = 0x5555;
        assert(hpclang_rpl_flash_service_enroll(&io.flash, &service) == HPCLANG_RPL_FLASH_DIRTY);
        assert(!memcmp(flash, before, SERVICE_BANK + 0x105));
        reset();
        int result = resume();
        assert(result == HPCLANG_RPL_FLASH_NOT_FOUND || result == HPCLANG_RPL_FLASH_DIRTY);
        assert(!erases && !programs);
        assert(!hpclang_rpl_flash_recover_tails(&io.flash));
        assert(!memcmp(flash, before, SERVICE_BANK + 0x105));
        reset();
        assert(resume() < 0 && !erases && !programs);
    }
}

static int write_record(const uint8_t *record, uint32_t bytes, int replace)
{
    return hpclang_rpl_flash_service_write_owned(&io, &service, record, bytes, 0, replace, scratch,
                                                 sizeof scratch);
}

static int block_publication(const struct hpclang_rpl_flash_catalog *source, uint32_t first,
                             uint32_t library_bytes)
{
    assert(source == &catalog && !first);
    assert(library_bytes == ((vectors[0].span + 15u) & ~7u) / 2u);
    return HPCLANG_RPL_FLASH_BUSY;
}

static void incoming_configuration(void)
{
    /* Library 1024, title X. Only the second version contains CONFIG, an
     * empty program. Stock can see it before the old copy is retired. */
    static const uint8_t plain[] = {0x53, 0x36, 0x00, 0x10, 0x40, 0x2b, 0x60, 0x02, 0x00, 0x01,
                                    0x58, 0x01, 0x00, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                    0x00, 0x00, 0x00, 0x60, 0x11, 0xfd, 0xff, 0xff};
    static const uint8_t configured[] = {0x53, 0x3e, 0x00, 0x10, 0x40, 0x2b, 0x00, 0x03,
                                         0x00, 0x01, 0x58, 0x01, 0x00, 0x04, 0x00, 0x00,
                                         0x00, 0x00, 0x00, 0x00, 0x00, 0x05, 0x00, 0xd0,
                                         0xd9, 0x02, 0x2b, 0x31, 0x00, 0x75, 0xf2, 0xff};
    enroll();
    assert(!hpclang_rpl_flash_service_write_owned(&io, &service, plain, sizeof plain, 1, 0, scratch,
                                                  sizeof scratch));
    reset();
    memcpy(before, flash, sizeof before);
    assert(hpclang_rpl_flash_service_write_owned(&io, &service, configured, sizeof configured, 1, 1,
                                                 scratch,
                                                 sizeof scratch) == HPCLANG_RPL_FLASH_BUSY);
    assert(!programs && !erases && !memcmp(before, flash, sizeof before));
    /* Confirm the input is valid in the ordinary, unenrolled writer. */
    struct hpclang_rpl_flash_replacement transaction;
    assert(
        !hpclang_rpl_flash_replace_library(&io.flash, configured, sizeof configured, &transaction));
    assert(programs && !erases);
}

static void direct_publication(void)
{
    /* A standard append and a replacement can both require recovery on
     * restart. Test admission with ample space and no erase in either case. */
    struct hpclang_rpl_flash_service guarded = service;
    guarded.check = block_publication;
    prepare();
    memcpy(before, flash, sizeof before);
    assert(hpclang_rpl_flash_service_enroll(&io.flash, &guarded) == HPCLANG_RPL_FLASH_BUSY);
    guarded.check = NULL;
    assert(hpclang_rpl_flash_service_enroll(&io.flash, &guarded) == HPCLANG_RPL_FLASH_UNSUPPORTED);
    assert(!programs && !erases && !memcmp(before, flash, sizeof before));

    enroll();
    guarded.check = block_publication;
    assert(hpclang_rpl_flash_service_enroll(&io.flash, &guarded) == HPCLANG_RPL_FLASH_OCCUPIED);
    memcpy(before, flash, sizeof before);
    uint32_t bytes;
    uint8_t *request = batch_backup('R', 24, &bytes);
    assert(hpclang_rpl_flash_service_write_owned(&io, &guarded, request, bytes, 0, 0, scratch,
                                                 sizeof scratch) == HPCLANG_RPL_FLASH_BUSY);
    assert(hpclang_rpl_flash_service_write_owned(&io, &guarded, request, bytes, 0, 1, scratch,
                                                 sizeof scratch) == HPCLANG_RPL_FLASH_NOT_FOUND);
    free(request);
    request = batch_backup('B', 24, &bytes);
    assert(hpclang_rpl_flash_service_write_owned(&io, &guarded, request, bytes, 0, 1, scratch,
                                                 sizeof scratch) == HPCLANG_RPL_FLASH_BUSY);
    assert(hpclang_rpl_flash_service_write_owned(&io, &guarded, request, bytes, 0, 0, scratch,
                                                 sizeof scratch) == HPCLANG_RPL_FLASH_EXISTS);
    guarded.check = NULL;
    assert(hpclang_rpl_flash_service_write_owned(&io, &guarded, request, bytes, 0, 1, scratch,
                                                 sizeof scratch) == HPCLANG_RPL_FLASH_UNSUPPORTED);
    assert(!programs && !erases && !memcmp(before, flash, sizeof before));
    assert(!write_record(request, bytes, 1) && programs && !erases);
    reset();
    guarded.check = block_publication;
    assert(!hpclang_rpl_flash_service_write_owned(&io, &guarded, request, bytes, 0, 1, scratch,
                                                  sizeof scratch));
    assert(!programs && !erases);
    free(request);
}

static void automatic_writes(void)
{
    uint32_t bytes;
    uint8_t *request = batch_backup('R', 130784, &bytes);
    assert(bytes == REQUEST);
    enroll();
    assert(write_record(request, bytes, 1) == HPCLANG_RPL_FLASH_NOT_FOUND);
    assert(write_record(request, bytes - 4, 0) == HPCLANG_RPL_FLASH_INVALID);
    assert(!programs && !erases);
    assert(!write_record(request, bytes, 0));
    assert(!memcmp(flash + 0x105, request, bytes));
    assert(erases == 4 && !flash[LOG]);
    reset();
    assert(write_record(request, bytes, 0) == HPCLANG_RPL_FLASH_EXISTS);
    assert(!write_record(request, bytes, 1));
    assert(!programs && !erases);
    free(request);

    request = batch_backup('B', 130784, &bytes);
    enroll();
    assert(write_record(request, bytes, 0) == HPCLANG_RPL_FLASH_EXISTS);
    assert(!programs && !erases);
    assert(!write_record(request, bytes, 1));
    assert(!memcmp(flash + 0x105, request, bytes));
    assert(erases == 4 && !flash[BANK + 0x105]);
    reset();
    assert(!resume() && !erases && !programs);
    free(request);

    enroll();
    request = batch_backup('D', 24, &bytes);
    assert(!write_record(request, bytes, 1));
    assert(programs && !erases && flash[LOG] == 0xff);
    free(request);
}

/* Fill an entire tail with a live backup except for a final optional
 * tombstone. No bank has enough direct space even for the intent. */
static void fill(unsigned start, unsigned end, uint8_t name, unsigned deleted)
{
    uint32_t bytes;
    unsigned size = (end - start - 1u) & ~3u;
    uint8_t *record = batch_backup(name, size - deleted - 24u, &bytes);
    assert(bytes == size - deleted);
    memcpy(flash + start, record, bytes);
    free(record);
    if (deleted) {
        hpclang_rpl_flash_record_header(flash + start + bytes, deleted);
        flash[start + bytes] = 0;
    }
}

static void split_intent(void)
{
    uint32_t bytes;
    uint8_t *request = batch_backup('B', 130784, &bytes);
    for (unsigned extra = 0; extra <= 1; ++extra) {
        enroll();
        fill(IMAGE + SECTOR + 1u, sizeof flash, 'Y', 0);
        /* Keep the small B so that this really replaces a different value. */
        fill(BANK + 0x105 + 32u, 2u * BANK, 'Z', 0);
        for (unsigned bank = 2; bank < 5; ++bank)
            fill(bank * BANK + 0x105, (bank + 1u) * BANK, 'A' + bank, bank == 3 && extra ? 64 : 0);
        memcpy(before, flash, sizeof before);
        if (!extra) {
            assert(write_record(request, bytes, 1) == HPCLANG_RPL_FLASH_NOSPACE);
            assert(!erases && !programs && !memcmp(flash, before, sizeof before));
        } else {
            assert(!write_record(request, bytes, 1));
            assert(!memcmp(flash + 0x105, request, bytes));
            assert(!flash[BANK + 0x105] && !flash[LOG] && !flash[LOG + 64]);
            reset();
            assert(!resume() && !erases && !programs);
        }
    }
    free(request);
}

static uint8_t ram[0x80000];
static uint32_t mapping[514];

static int check_references(const struct hpclang_rpl_flash_catalog *source, uint32_t first,
                            uint32_t library_bytes)
{
    assert(library_bytes);
    if (!first)
        return 0;
    return hpclang_rpl_flash_guard_suffix(source, mapping, ram, flash, first, 0x22801u);
}

static void put_pointer(uint8_t *data, unsigned odd, uint32_t address, uint32_t selector)
{
    uint64_t packed = ((uint64_t)selector << 40 | (uint64_t)address << 20 | 0x2baau) << (4u * odd);
    for (unsigned i = 0; i < 8; ++i)
        data[i] = (uint8_t)(packed >> (8u * i));
}

/* Put a live allocation at the end of a bank, after the obsolete copies.
 * There is no direct space even for a normal replacement intent. */
static void history(uint32_t first, uint32_t end, uint8_t name)
{
    uint32_t bytes;
    uint8_t *record = batch_backup(name, 8, &bytes);
    uint32_t deleted = ((end - first - 1u) & ~3u) - bytes;
    assert(deleted >= 4 && first + deleted + bytes < end);
    hpclang_rpl_flash_record_header(flash + first, deleted);
    flash[first] = 0;
    memcpy(flash + first + deleted, record, bytes);
    free(record);
}

enum
{
    compact_at = 0x125
};

static void full_backup_tail(void)
{
    enroll();
    for (unsigned bank = 1; bank < 5; ++bank)
        history(bank * BANK + 0x105, (bank + 1u) * BANK, 'A' + bank);
    history(IMAGE + SECTOR + 1u, sizeof flash, 'Y');
    uint32_t bytes;
    uint8_t *record = batch_backup('P', 8, &bytes);
    assert(0x105 + bytes == compact_at);
    memcpy(flash + 0x105, record, bytes);
    free(record);
    history(compact_at, BANK, 'N');
    memcpy(before, flash, sizeof before);
}

static void check_compacted(const uint8_t *request, uint32_t bytes)
{
    assert(!memcmp(before, flash, compact_at));
    assert(!memcmp(flash + compact_at, request, bytes));
    for (unsigned at = compact_at + bytes; at < BANK; ++at)
        assert(flash[at] == 0xff);
    assert(!memcmp(flash + BANK, before + BANK, LOG - BANK));
    assert(!memcmp(flash + IMAGE + SECTOR, before + IMAGE + SECTOR, sizeof flash - IMAGE - SECTOR));
    assert(!flash[LOG] && !memcmp(flash + IMAGE, flash, SECTOR));
    reset();
    assert(!resume() && !write_record(request, bytes, 1));
    assert(!programs && !erases);
}

static void rewrite_last_backup(void)
{
    full_backup_tail();
    uint32_t bytes;
    /* Do not displace a later live object, touch the service bank, or
     * reserve the last image byte used to disarm a rotating log. */
    const uint8_t names[] = {'P', 'Y', 'N'};
    for (unsigned i = 0; i < sizeof names; ++i) {
        uint8_t *refused = batch_backup(names[i], i == 2 ? SECTOR - compact_at : 44u, &bytes);
        assert(write_record(refused, bytes, 1) == HPCLANG_RPL_FLASH_NOSPACE);
        assert(!programs && !erases && !memcmp(before, flash, sizeof before));
        free(refused);
    }
    uint8_t *request = batch_backup('N', 44, &bytes);
    assert(write_record(request, bytes, 0) == HPCLANG_RPL_FLASH_EXISTS);
    struct hpclang_rpl_flash_service guarded = service;
    guarded.check = check_references;
    /* A reference inside the reclaimed run but before the new end marker
     * must also block publication. */
    put_pointer(ram, 0, 0x40000 + 2 * compact_at, 0x12345 + 8 * 8);
    assert(hpclang_rpl_flash_service_write_owned(&io, &guarded, request, bytes, 0, 1, scratch,
                                                 sizeof scratch) == HPCLANG_RPL_FLASH_BUSY);
    assert(!programs && !erases && !memcmp(before, flash, sizeof before));
    memset(ram, 0, 8);
    assert(!hpclang_rpl_flash_service_write_owned(&io, &guarded, request, bytes, 0, 1, scratch,
                                                  sizeof scratch));
    check_compacted(request, bytes);

    /* Reconstruct a cut after saving the complete sector but before
     * publishing the log cell. Even a valid staged image owns nothing. */
    memcpy(flash, before, LOG);
    flash[LOG] = 0xff;
    assert(!resume() && !erases && !programs && !memcmp(before, flash, LOG));
    flash[LOG] = 0x7f;
    flash[IMAGE + compact_at + 12] ^= 1;
    assert(resume() == HPCLANG_RPL_FLASH_DIRTY && !erases && !programs);
    flash[IMAGE + compact_at + 12] ^= 1;

    /* Lose power while erasing the old value, then again while restoring
     * the shared first sector. A fresh resume owns no previous RAM. */
    fail_erase = 1;
    assert(resume() == HPCLANG_RPL_FLASH_DIRTY && trace[0] == FIRST + BANK - SECTOR);
    reset();
    fail_program = 2;
    partial_program_mask = 0x5555;
    assert(resume() == HPCLANG_RPL_FLASH_DIRTY && programs == 2);
    reset();
    assert(!resume());
    check_compacted(request, bytes);
    free(request);
}

static int read_memory(void *context, uint32_t at, uint8_t *nibble)
{
    if (at < 0x80000u || at >= 0x100000u)
        return 0;
    const uint8_t *bytes = context;
    *nibble = (bytes[(at - 0x80000u) >> 1] >> (4 * (at & 1))) & 15;
    return 1;
}

static void memory_word(uint32_t at, uint32_t value)
{
    for (unsigned i = 0; i < 5; ++i) {
        unsigned shift = 4u * ((at + i) & 1u);
        uint8_t *p = ram + ((at + i - 0x80000u) >> 1);
        *p = (uint8_t)((*p & ~(15u << shift)) | ((value >> (4 * i) & 15u) << shift));
    }
}

static void capacity(void)
{
    const struct hpclang_rpl_reader memory = {read_memory, ram};
    uint32_t bytes = 30012, cells = (2u * (bytes + SECTOR) + 4u) / 5u;
    memory_word(0x806f3u, 0x90000u);
    memory_word(0x806f8u, 0x90000u + 5u * cells);
    memory_word(0x80e9bu, cells - 1u);
    assert(hpclang_rpl_flash_guard_capacity(&memory, bytes) == HPCLANG_RPL_FLASH_NOMEM);
    memory_word(0x80e9bu, cells);
    assert(!hpclang_rpl_flash_guard_capacity(&memory, bytes));
    memory_word(0x80e9bu, cells + 1u);
    assert(hpclang_rpl_flash_guard_capacity(&memory, bytes) == HPCLANG_RPL_FLASH_DIRTY);
    assert(hpclang_rpl_flash_guard_capacity(&reader, bytes) == HPCLANG_RPL_FLASH_FAILED);
    memset(ram, 0, sizeof ram);
}

static void references(void)
{
    enroll();
    const uint32_t first = FIRST + 0x105, selector = 0x12345 + 8 * 8;
    assert(!check_references(&catalog, first, 30012));
    for (unsigned i = 0; i < 2; ++i) {
        unsigned at = i ? sizeof ram - 8 : 0;
        put_pointer(ram + at, i, 0x4020a, selector);
        assert(check_references(&catalog, first, 30012) == HPCLANG_RPL_FLASH_BUSY);
        put_pointer(ram + at, i, 0x40209, selector);
        assert(!check_references(&catalog, first, 30012));
        put_pointer(ram + at, i, 0x4020a, selector + 17);
        assert(!check_references(&catalog, first, 30012));
        put_pointer(ram + at, i, 0x4020a, 0x789abu);
        assert(check_references(&catalog, first, 30012) == HPCLANG_RPL_FLASH_UNSUPPORTED);
        memset(ram + at, 0, 8);
        unsigned page = i * 257u + 64;
        mapping[page] = FIRST + 0x800u;
        assert(check_references(&catalog, first, 30012) == HPCLANG_RPL_FLASH_BUSY);
        mapping[page] = FIRST + BANK;
        assert(!check_references(&catalog, first, 30012));
        mapping[page] = 0;
    }
    word(131, selector, 5);
    assert(check_references(&catalog, first, 30012) == HPCLANG_RPL_FLASH_BUSY);
    word(131, 0x12345 + 13 * 13, 5);
    put_pointer(flash + 0x200, 0, 0x4020a, selector);
    assert(!check_references(&catalog, first, 30012));
    put_pointer(flash + BANK + 0x200, 1, 0x7ffff, selector);
    assert(check_references(&catalog, first, 30012) == HPCLANG_RPL_FLASH_BUSY);

    enroll();
    put_pointer(ram, 1, 0x4022c, selector);
    struct hpclang_rpl_flash_service guarded = service;
    guarded.check = check_references;
    memcpy(before, flash, sizeof before);
    uint32_t bytes;
    uint8_t *request = batch_backup('R', 130784, &bytes);
    assert(hpclang_rpl_flash_service_write_owned(&io, &guarded, request, bytes, 0, 0, scratch,
                                                 sizeof scratch) == HPCLANG_RPL_FLASH_BUSY);
    assert(!programs && !erases && !memcmp(flash, before, sizeof before));
    guarded.check = NULL;
    assert(hpclang_rpl_flash_service_make_room(&io, &guarded, bytes, scratch, sizeof scratch) ==
           HPCLANG_RPL_FLASH_UNSUPPORTED);
    assert(!programs && !erases);
    memset(ram, 0, 8);
    guarded.check = check_references;
    assert(!hpclang_rpl_flash_service_write_owned(&io, &guarded, request, bytes, 0, 0, scratch,
                                                  sizeof scratch));
    assert(!memcmp(flash + 0x105, request, bytes));
    free(request);
}

int main(void)
{
    capacity();
    references();
    direct_publication();
    incoming_configuration();
    automatic_writes();
    rewrite_last_backup();
    split_intent();
    enrollment_cuts();
    unenrollment();
    programming_cuts();
    ownership();
    closed_ranges();
    separated_pool();
    reuse();
    success();
    erase_cuts();
    return 0;
}
