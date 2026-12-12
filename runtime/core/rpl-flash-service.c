#include "rpl-flash-service.h"
#include "rpl-flash-operations.h"
#include "rpl-recovery-installation.h"
#include <string.h>

enum
{
    sector = HPCLANG_RPL_FLASH_SECTOR_BYTES,
    bank_size = 0x20000u,
    header_bytes = 80u,
    cell_bytes = 64u,
    published = 0x7fu,
    released = 0x3fu
};

/* One hidden native allocation contains the enrollment header, alignment
 * padding, a write-once log, and a single reusable image. No erase operation
 * on the image can change the enrollment or an earlier log entry. */
struct area
{
    uint32_t library, library_bytes, first, log, image, end;
};

struct operation
{
    uint32_t cell, slot, count, checksum;
    uint8_t status;
};

static uint32_t get32(const uint8_t *p)
{
    return p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

static void put32(uint8_t *p, uint32_t value)
{
    for (unsigned i = 0; i < 4; ++i)
        p[i] = (uint8_t)(value >> (8u * i));
}

static int blank(const uint8_t *data, uint32_t bytes)
{
    for (uint32_t i = 0; i < bytes; ++i)
        if (data[i] != 0xffu)
            return 0;
    return 1;
}

static int layout(const struct hpclang_rpl_flash_io *io,
                  const struct hpclang_rpl_flash_service *service, struct area *area)
{
    if (!service || !service->identity || !io)
        return HPCLANG_RPL_FLASH_INVALID;
    uint32_t library, bytes;
    int result =
        hpclang_rpl_flash_find_root(io, service->catalog, service->number, &library, &bytes);
    if (result)
        return result;
    uint32_t first = library + bytes;
    uint32_t bank = library & ~(bank_size - 1u);
    uint32_t log = (first + header_bytes + sector - 1u) & ~(sector - 1u);
    /* On a fresh Stock system the firmware libraries leave only about
     * 32 KiB in bank zero before installing this library. If the aligned
     * pool cannot fit, use the penultimate bank. ARMToolbox normally
     * occupies the last one. Derive the slot only from these coordinates:
     * neither erased bytes nor a signature search can redirect replay. */
    if (log + 2u * sector + 3u >= bank + bank_size) {
        bank =
            bank == io->end - 2u * bank_size ? io->end - 3u * bank_size : io->end - 2u * bank_size;
        first = bank + 0x105u;
        log = bank + sector;
    }
    uint32_t length = (log - first + 2u * sector + 3u) & ~3u;
    *area = (struct area){library, bytes, first, log, log + sector, first + length};
    return 0;
}

static void encode_header(const struct area *area, const struct hpclang_rpl_flash_service *service,
                          uint8_t header[header_bytes])
{
    memset(header, 0, header_bytes);
    put32(header, (2u * (area->end - area->first) - 2u) << 8);
    header[4] = published;
    memcpy(header + 5, "HPCPOOL1", 8);
    put32(header + 16, area->library);
    put32(header + 20, area->first);
    put32(header + 24, service->number);
    memcpy(header + 28, service->identity, HPCLANG_RPL_RECOVERY_IDENTITY_BYTES);
    put32(header + 76, hpclang_rpl_flash_crc32(header, 76));
}

static int verify_root(const struct hpclang_rpl_flash_io *io,
                       const struct hpclang_rpl_flash_service *service, const struct area *area)
{
    uint32_t actual;
    int result = hpclang_rpl_recovery_installation_match(io, service->number, service->catalog,
                                                         service->identity, &actual);
    if (result)
        return result;
    return actual == area->library ? 0 : HPCLANG_RPL_FLASH_DIRTY;
}

static int write_bytes(const struct hpclang_rpl_flash_io *io, uint32_t first, const uint8_t *data,
                       uint32_t size)
{
    for (uint32_t i = 0; i < size; ++i)
        if (!hpclang_rpl_flash_program_byte(io, first + i, data[i]))
            return HPCLANG_RPL_FLASH_DIRTY;
    return 0;
}

int hpclang_rpl_flash_service_enroll(const struct hpclang_rpl_flash_io *io,
                                     const struct hpclang_rpl_flash_service *service)
{
    if (!io || !io->program16)
        return HPCLANG_RPL_FLASH_INVALID;
    struct area area;
    int result = layout(io, service, &area);
    if (result)
        return result;
    result = verify_root(io, service, &area);
    if (result)
        return result;
    /* verify_root checked allocation membership and every erased tail.
     * An existing record at the exact next address is always a conflict. */
    uint8_t status;
    if (!hpclang_rpl_flash_read_bytes(io, area.first, &status, 1u))
        return HPCLANG_RPL_FLASH_FAILED;
    if (status != 0xffu)
        return HPCLANG_RPL_FLASH_OCCUPIED;
    /* The reservation cannot be recycled. Check that Stock can run
     * recovery before consuming it, just as for a new record. */
    if (!service->check)
        return HPCLANG_RPL_FLASH_UNSUPPORTED;
    result = service->check(service->catalog, 0, area.library_bytes);
    if (result)
        return result;
    uint8_t header[header_bytes];
    encode_header(&area, service, header);
    /* An erased allocation byte hides all body cuts. Clear bit zero first so
     * publication can never tear into the native live status 53. Only the
     * final single-bit transition at +4 enables the recovery service. */
    if (write_bytes(io, area.first + 1u, header + 1, 3u) ||
        write_bytes(io, area.first + 5u, header + 5, header_bytes - 5u) ||
        !hpclang_rpl_flash_program_byte(io, area.first, 0xfeu) ||
        !hpclang_rpl_flash_program_byte(io, area.first, 0u) ||
        !hpclang_rpl_flash_program_byte(io, area.first + 4u, published))
        return HPCLANG_RPL_FLASH_DIRTY;
    return 0;
}

static int open_area(const struct hpclang_rpl_flash_io *io,
                     const struct hpclang_rpl_flash_service *service, struct area *area)
{
    int result = layout(io, service, area);
    if (result)
        return result;
    uint8_t actual[header_bytes], expected[header_bytes];
    if (!hpclang_rpl_flash_read_bytes(io, area->first, actual, sizeof actual))
        return HPCLANG_RPL_FLASH_FAILED;
    if (actual[0] == 0xffu || actual[4] == 0xffu)
        return HPCLANG_RPL_FLASH_NOT_FOUND;
    encode_header(area, service, expected);
    /* Release only clears a single status bit. The CRC and every other
     * byte must still match the original immutable enrollment. */
    if (actual[4] == released)
        expected[4] = released;
    if (memcmp(actual, expected, sizeof actual))
        return HPCLANG_RPL_FLASH_DIRTY;
    return actual[4] == released ? HPCLANG_RPL_FLASH_NOT_FOUND : 0;
}

static int valid_range(const struct hpclang_rpl_flash_io *io, const struct area *area,
                       uint32_t slot, uint32_t count)
{
    uint32_t bank = slot & ~(bank_size - 1u);
    return slot >= io->first && slot < io->end && slot - bank >= 0x105u &&
           bank != (area->first & ~(bank_size - 1u)) &&
           bank != (area->library & ~(bank_size - 1u)) && count &&
           count <= (bank_size - ((slot - bank) & ~(sector - 1u))) / sector;
}

/* An interrupted preparation with FF status owns no target and consumes
 * only its log cell. A partly cleared retirement status permits verification
 * and closure only. A published cell must be the last nonblank cell. */
static int scan_log(const struct hpclang_rpl_flash_io *io,
                    const struct hpclang_rpl_flash_service *service, const struct area *area,
                    struct operation *op)
{
    *op = (struct operation){.cell = area->image};
    for (uint32_t at = area->log; at < area->image; at += cell_bytes) {
        uint8_t data[cell_bytes];
        if (!hpclang_rpl_flash_read_bytes(io, at, data, sizeof data))
            return HPCLANG_RPL_FLASH_FAILED;
        if (blank(data, sizeof data)) {
            if (op->cell == area->image)
                op->cell = at;
            continue;
        }
        if (op->cell != area->image)
            return HPCLANG_RPL_FLASH_DIRTY;
        if (data[0] == 0xffu)
            continue;
        uint32_t slot = get32(data + 16), count = get32(data + 20);
        if (data[0] > published || memcmp(data + 1, "HPCOP01", 7) || get32(data + 8) != at ||
            get32(data + 12) != area->library || !valid_range(io, area, slot, count) ||
            memcmp(data + 28, service->identity + 16, 32) ||
            get32(data + 60) != hpclang_rpl_flash_crc32(data + 1, 59))
            return HPCLANG_RPL_FLASH_DIRTY;
        if (data[0])
            *op = (struct operation){at, slot, count, get32(data + 24), data[0]};
    }
    return 0;
}

static int closed_ranges(const struct hpclang_rpl_flash_io *io,
                         const struct hpclang_rpl_flash_service *service,
                         struct hpclang_rpl_flash_service_ranges *ranges, int releasing)
{
    if (!ranges)
        return HPCLANG_RPL_FLASH_INVALID;
    struct area area;
    int result = open_area(io, service, &area);
    struct operation op;
    if (!result)
        result = scan_log(io, service, &area, &op);
    if (result)
        return result;
    if (op.status)
        return HPCLANG_RPL_FLASH_BUSY;
    /* A closed erase log can still be followed by an interrupted retry.
     * Report it as pending before verifying the intact native namespace. */
    if (releasing)
        result = hpclang_rpl_flash_check_tails_idle(io);
    if (!result)
        result = verify_root(io, service, &area);
    if (result)
        return result;
    *ranges = (struct hpclang_rpl_flash_service_ranges){area.library, area.library_bytes,
                                                        area.first, area.end - area.first};
    return 0;
}

int hpclang_rpl_flash_service_ranges(const struct hpclang_rpl_flash_io *io,
                                     const struct hpclang_rpl_flash_service *service,
                                     struct hpclang_rpl_flash_service_ranges *ranges)
{
    return closed_ranges(io, service, ranges, 0);
}

int hpclang_rpl_flash_service_unenroll(const struct hpclang_rpl_flash_io *io,
                                       const struct hpclang_rpl_flash_service *service)
{
    if (!io || !io->program16)
        return HPCLANG_RPL_FLASH_INVALID;
    struct hpclang_rpl_flash_service_ranges ranges;
    int result = closed_ranges(io, service, &ranges, 1);
    if (result)
        return result;
    return hpclang_rpl_flash_program_byte(io, ranges.pool + 4u, released)
               ? HPCLANG_RPL_FLASH_WRITTEN
               : HPCLANG_RPL_FLASH_FAILED;
}

struct overlay
{
    const struct hpclang_rpl_flash_io *flash;
    const uint8_t *image;
    uint32_t target, end;
};

static int restored_word(void *context, uint32_t address, uint16_t *value)
{
    const struct overlay *view = context;
    if (address < view->target || address >= view->end)
        return view->flash->read16(view->flash->context, address, value);
    uint32_t offset = address - view->target;
    *value = offset < sector
                 ? (uint16_t)(view->image[offset] | (uint16_t)view->image[offset + 1u] << 8)
                 : UINT16_MAX;
    return 1;
}

static int check_image(const struct hpclang_rpl_flash_io *flash,
                       const struct hpclang_rpl_flash_service *service, const struct area *area,
                       uint32_t target, uint32_t count, const uint8_t *image)
{
    struct overlay view = {flash, image, target, target + count * sector};
    const struct hpclang_rpl_flash_io restored = {&view, restored_word, NULL, flash->first,
                                                  flash->end};
    return verify_root(&restored, service, area);
}

static int finish(const struct hpclang_rpl_flash_replay_io *io,
                  const struct hpclang_rpl_flash_service *service, const struct area *area,
                  const struct operation *op, uint8_t *image)
{
    if (!hpclang_rpl_flash_read_bytes(&io->flash, area->image, image, sector))
        return HPCLANG_RPL_FLASH_FAILED;
    uint32_t target = op->slot & ~(sector - 1u);
    uint32_t keep = op->slot - target;
    if (hpclang_rpl_flash_crc32(image, sector) != op->checksum ||
        !blank(image + keep, sector - keep))
        return HPCLANG_RPL_FLASH_DIRTY;
    /* The damaged target may not even have a valid bank identity. Require a
     * complete restored catalog and allocation scan before the first erase. */
    if (check_image(&io->flash, service, area, target, op->count, image))
        return HPCLANG_RPL_FLASH_DIRTY;
    if (hpclang_rpl_flash_restore_suffix(io, target, op->count, image, op->status != published) ||
        !hpclang_rpl_flash_program_byte(&io->flash, op->cell, 0))
        return HPCLANG_RPL_FLASH_DIRTY;
    return 0;
}

/* A valid sector image always has at least its last byte erased. After
 * every cell has been consumed and no transaction remains, use that byte
 * and an exact copy of the binding to disarm the entire old log. The marker
 * remains intact through any cut while erasing the log. Before publishing
 * another cell we must write and verify a new image, clearing the marker. */
static int rotate(const struct hpclang_rpl_flash_replay_io *io,
                  const struct hpclang_rpl_flash_service *service, const struct area *area,
                  uint8_t *scratch, int begin)
{
    uint8_t token[header_bytes + 8u];
    memcpy(token, "HPCROLL1", 8);
    encode_header(area, service, token + 8);
    if (begin) {
        memset(scratch, 0xff, sector);
        memcpy(scratch, token, sizeof token);
        scratch[sector - 1u] = 0;
        if (hpclang_rpl_flash_restore_suffix(io, area->image, 1, scratch, 0))
            return HPCLANG_RPL_FLASH_FAILED;
    } else {
        uint8_t last;
        if (!hpclang_rpl_flash_read_bytes(&io->flash, area->image + sector - 1u, &last, 1u))
            return HPCLANG_RPL_FLASH_FAILED;
        if (last)
            return 0;
        if (!hpclang_rpl_flash_read_bytes(&io->flash, area->image, scratch, sector))
            return HPCLANG_RPL_FLASH_FAILED;
        /* An interrupted scratch erase after the log became blank can
         * leave a partial token. It conveys no authority. */
        if (memcmp(scratch, token, sizeof token) ||
            !blank(scratch + sizeof token, sector - sizeof token - 1u))
            return 0;
        int result = verify_root(&io->flash, service, area);
        if (result)
            return result;
    }
    memset(scratch, 0xff, sector);
    return hpclang_rpl_flash_restore_suffix(io, area->log, 1, scratch, 0) ? HPCLANG_RPL_FLASH_FAILED
                                                                          : 0;
}

static int inspect(const struct hpclang_rpl_flash_replay_io *io,
                   const struct hpclang_rpl_flash_service *service, struct area *area,
                   struct operation *op, uint8_t *scratch, uint32_t capacity)
{
    if (!io || !io->flash.program16 || !io->erase_sector || !scratch || capacity < sector)
        return HPCLANG_RPL_FLASH_INVALID;
    int result = open_area(&io->flash, service, area);
    if (result)
        return result;
    result = rotate(io, service, area, scratch, 0);
    return result ? result : scan_log(&io->flash, service, area, op);
}

int hpclang_rpl_flash_service_resume(const struct hpclang_rpl_flash_replay_io *io,
                                     const struct hpclang_rpl_flash_service *service,
                                     uint8_t *scratch, uint32_t capacity)
{
    struct area area;
    struct operation op;
    int result = inspect(io, service, &area, &op, scratch, capacity);
    if (result)
        return result;
    if (!op.status)
        return hpclang_rpl_recovery_verify_pin(&io->flash, area.library, service->identity);
    return finish(io, service, &area, &op, scratch);
}

static int make_room(const struct hpclang_rpl_flash_replay_io *io,
                     const struct hpclang_rpl_flash_service *service, uint32_t bytes, int replace,
                     uint8_t *scratch, uint32_t capacity, int owned, const uint8_t *backup)
{
    struct area area;
    struct operation op;
    if (!bytes || (bytes & 1u))
        return HPCLANG_RPL_FLASH_INVALID;
    int result = inspect(io, service, &area, &op, scratch, capacity);
    if (result)
        return result;
    if (op.status)
        return HPCLANG_RPL_FLASH_DIRTY;
    const struct hpclang_rpl_flash_io *flash = &io->flash;
    result = verify_root(flash, service, &area);
    if (result)
        return result;
    struct hpclang_rpl_flash_append_space space;
    result =
        hpclang_rpl_flash_plan_reserved_suffix(flash, bytes, area.library & ~(bank_size - 1u),
                                               area.first & ~(bank_size - 1u), replace, &space);
    int rewrite = result == HPCLANG_RPL_FLASH_NOSPACE && backup;
    if (rewrite)
        result = hpclang_rpl_flash_plan_tail_backup(flash, backup, bytes, &space);
    if (result || !space.sector_count)
        return result;
    /* A backup can reside in a protected bank. The suffix planner already
     * excludes both banks, so an invalid ordinary plan is inconsistent. */
    if (!valid_range(flash, &area, space.slot, space.sector_count))
        return rewrite ? HPCLANG_RPL_FLASH_NOSPACE : HPCLANG_RPL_FLASH_DIRTY;
    if (!service->check)
        return HPCLANG_RPL_FLASH_UNSUPPORTED;
    result = service->check(service->catalog, space.slot, area.library_bytes);
    if (result)
        return result;
    if (op.cell == area.image) {
        result = rotate(io, service, &area, scratch, 1);
        if (result)
            return result;
        op.cell = area.log;
    }
    uint32_t target = space.slot & ~(sector - 1u);
    if (rewrite) {
        /* Guarded from the start of the deleted run above. Save the entire
         * new live prefix, then point the ordinary replay descriptor at its
         * erased end marker. No other live record changes address. */
        uint32_t keep = space.slot - target;
        if (!hpclang_rpl_flash_read_bytes(flash, target, scratch, keep))
            return HPCLANG_RPL_FLASH_FAILED;
        memcpy(scratch + keep, backup, bytes);
        memset(scratch + keep + bytes, 0xff, sector - keep - bytes);
        space.slot += bytes;
        result = check_image(flash, service, &area, target, space.sector_count, scratch);
    } else
        result = hpclang_rpl_flash_read_reclaim_image(flash, target, scratch, capacity);
    if (result)
        return result;
    /* A cut up to and including the last descriptor byte leaves the target
     * unchanged. Nothing in the scratch sector alone can authorize replay. */
    if (hpclang_rpl_flash_restore_suffix(io, area.image, 1, scratch, 0))
        return HPCLANG_RPL_FLASH_FAILED;
    uint8_t data[cell_bytes];
    data[0] = published;
    memcpy(data + 1, "HPCOP01", 7);
    put32(data + 8, op.cell);
    put32(data + 12, area.library);
    put32(data + 16, space.slot);
    put32(data + 20, space.sector_count);
    put32(data + 24, hpclang_rpl_flash_crc32(scratch, sector));
    memcpy(data + 28, service->identity + 16, 32);
    put32(data + 60, hpclang_rpl_flash_crc32(data + 1, 59));
    if (write_bytes(flash, op.cell + 1u, data + 1, cell_bytes - 1u))
        return HPCLANG_RPL_FLASH_FAILED;
    int ready = hpclang_rpl_flash_program_byte(flash, op.cell, published);
    if (!ready && !owned)
        return HPCLANG_RPL_FLASH_DIRTY;
    /* A lost acknowledgement can also mean that publication succeeded.
     * The exclusive writer retains the mapping until no live operation
     * remains. No pre-publication validation failure enters this loop. */
    do {
        result = hpclang_rpl_flash_service_resume(io, service, scratch, capacity);
    } while (owned && result);
    return ready ? result : HPCLANG_RPL_FLASH_FAILED;
}

int hpclang_rpl_flash_service_make_room(const struct hpclang_rpl_flash_replay_io *io,
                                        const struct hpclang_rpl_flash_service *service,
                                        uint32_t bytes, uint8_t *scratch, uint32_t capacity)
{
    return make_room(io, service, bytes, 0, scratch, capacity, 0, NULL);
}

int hpclang_rpl_flash_service_write_owned(const struct hpclang_rpl_flash_replay_io *io,
                                          const struct hpclang_rpl_flash_service *service,
                                          const uint8_t *record, uint32_t bytes, int library,
                                          int replace, uint8_t *scratch, uint32_t capacity)
{
    int result = hpclang_rpl_flash_service_resume(io, service, scratch, capacity);
    if (result)
        return result;
    /* The verified descriptor gives the exact object span in nibbles.
     * Budget the larger of the two supported native allocation alignments. */
    uint32_t library_bytes = ((get32(service->identity + 8u) + 15u) & ~7u) / 2u;
    const struct hpclang_rpl_flash_admission admission = {service->catalog, service->number,
                                                          library_bytes, service->check};
    /* The ordinary path verifies the name and payload before any reclaim.
     * A creation needs one contiguous allocation, a replacement at most two.
     * A compacted last backup already contains the new value. Retrying
     * the same replacement verifies it through the ordinary no-op path. */
    for (unsigned remaining = replace ? 2u : 1u;; --remaining) {
        result = hpclang_rpl_flash_write_enrolled(&io->flash, record, bytes, library, replace,
                                                  &admission);
        if (result != HPCLANG_RPL_FLASH_NOSPACE || !remaining)
            return result;
        result = make_room(io, service, bytes, replace, scratch, capacity, 1,
                           replace && !library ? record : NULL);
        if (result)
            return result;
    }
}
