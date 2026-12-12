#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "rpl-port.h"

struct image
{
    uint8_t data[160];
    uint32_t count;
    uint32_t fail_at;
};

static const char library[] = "04b2062000108510b7000000000000000000000d5c2";
static const char backup[] = "26b20130008005f42545a55425f48041620900003210119200f9e3";

static void append(struct image *image, const char *text)
{
    for (; *text; ++text) {
        assert(image->count < sizeof(image->data));
        image->data[image->count++] = *text <= '9' ? *text - '0' : *text - 'a' + 10;
    }
}

static int read_nibble(void *context, uint32_t address, uint8_t *value)
{
    struct image *image = context;
    if (address >= image->count || address == image->fail_at)
        return 0;
    *value = image->data[address];
    return 1;
}

static void put_word(struct image *image, uint32_t at, uint32_t value, unsigned count)
{
    assert(at + count <= image->count);
    for (unsigned i = 0; i < count; ++i)
        image->data[at + i] = (value >> (4 * i)) & 15;
}

static void seal_library(struct image *image)
{
    uint32_t crc = 0;
    for (unsigned i = 5; i < image->count - 4; ++i)
        crc = (crc >> 4) ^ (((crc ^ image->data[i]) & 15) * 0x1081);
    put_word(image, image->count - 4, crc, 4);
}

struct visits
{
    unsigned count;
    unsigned abort_at;
    uint32_t targets[4];
};

static int visit_reference(void *context, enum hpclang_rpl_library_reference_kind kind,
                           uint32_t field, uint32_t target, uint32_t limit)
{
    struct visits *visits = context;
    assert(visits->count < 4);
    static const uint32_t fields[] = {27, 32, 67, 72};
    static const enum hpclang_rpl_library_reference_kind kinds[] = {
        HPCLANG_RPL_LIBRARY_LINKS, HPCLANG_RPL_LIBRARY_CONFIG, HPCLANG_RPL_LIBRARY_FUNCTION,
        HPCLANG_RPL_LIBRARY_FUNCTION};
    assert(field == fields[visits->count] && kind == kinds[visits->count]);
    assert(target + limit == 86);
    visits->targets[visits->count++] = target;
    return visits->abort_at == visits->count ? 77 : 0;
}

static void test_library_references(void)
{
    struct image image = {.count = 90, .fail_at = UINT32_MAX};
    put_word(&image, 0, 0x2b40, 5);
    put_word(&image, 5, 85, 5);
    put_word(&image, 14, 123, 3);
    put_word(&image, 27, 30, 5); /* Link table at 57. */
    put_word(&image, 32, 5, 5);  /* Configuration at 37. */
    put_word(&image, 37, 0x2d9d, 5);
    put_word(&image, 42, 0x312b, 5);
    put_word(&image, 47, 0x2a4e, 5);
    put_word(&image, 52, 5, 5);
    put_word(&image, 57, 0x2a4e, 5);
    put_word(&image, 62, 15, 5);
    put_word(&image, 67, (37u - 67u) & 0xfffff, 5);
    put_word(&image, 72, (47u - 72u) & 0xfffff, 5);
    seal_library(&image);
    struct image original = image;
    struct hpclang_rpl_reader reader = {read_nibble, &image};
    struct visits visits = {0};
    assert(hpclang_rpl_library_visit(&reader, 0, 90, visit_reference, &visits) == 0);
    const uint32_t expected[] = {57, 37, 37, 47};
    assert(visits.count == 4 && memcmp(visits.targets, expected, sizeof(expected)) == 0);
    assert(memcmp(&image, &original, sizeof(image)) == 0);
    visits = (struct visits){.abort_at = 2};
    assert(hpclang_rpl_library_visit(&reader, 0, 90, visit_reference, &visits) == 77);
    assert(visits.count == 2);
    for (unsigned end = 0; end < 90; ++end) {
        visits = (struct visits){0};
        assert(hpclang_rpl_library_visit(&reader, 0, end, visit_reference, &visits) < 0);
        assert(visits.count == 0);
    }
    for (unsigned at = 0; at < 90; ++at) {
        image.fail_at = at;
        visits = (struct visits){0};
        assert(hpclang_rpl_library_visit(&reader, 0, 90, visit_reference, &visits) < 0);
        assert(visits.count == 0);
    }
    image = original;
    put_word(&image, 17, 86 - 17, 5); /* Reference into CRC. */
    seal_library(&image);
    assert(hpclang_rpl_library_visit(&reader, 0, 90, visit_reference, &visits) ==
           HPCLANG_RPL_SPAN_BOUNDS);
    image = original;
    put_word(&image, 62, 14, 5); /* Partial five-nibble entry. */
    seal_library(&image);
    assert(hpclang_rpl_library_visit(&reader, 0, 90, visit_reference, &visits) ==
           HPCLANG_RPL_SPAN_MALFORMED);
    image = original;
    image.data[86] ^= 1;
    assert(hpclang_rpl_library_visit(&reader, 0, 90, visit_reference, &visits) ==
           HPCLANG_RPL_SPAN_MALFORMED);
    image = original;
    put_word(&image, 67, (12u - 67u) & 0xfffff, 5); /* Function points into header. */
    seal_library(&image);
    visits = (struct visits){0};
    assert(hpclang_rpl_library_visit(&reader, 0, 90, visit_reference, &visits) ==
           HPCLANG_RPL_SPAN_BOUNDS);
    assert(visits.count == 2); /* Caller discards partial traversal. */
    assert(hpclang_rpl_library_visit(NULL, 0, 90, visit_reference, &visits) ==
           HPCLANG_RPL_SPAN_UNAVAILABLE);
    assert(hpclang_rpl_library_visit(&reader, 0xffff0, 90, visit_reference, &visits) ==
           HPCLANG_RPL_SPAN_BOUNDS);
}

static void test_port_containment(void)
{
    struct image image = {.fail_at = UINT32_MAX};
    append(&image, "fffff");
    append(&image, library);
    append(&image, backup);
    append(&image, "00000");
    struct hpclang_rpl_reader reader = {read_nibble, &image};
    struct hpclang_rpl_port_entry entry = {.address = 123, .span = 456};
    struct hpclang_rpl_port_entry sentinel = entry;
    for (uint32_t target = 5; target < 102; ++target) {
        assert(hpclang_rpl_port_find(&reader, 5, image.count, target, &entry) == 1);
        assert(entry.address == (target < 48 ? 5u : 48u));
        assert(entry.span == (target < 48 ? 43u : 54u));
    }
    const uint32_t misses[] = {0, 4, 102, 106, 107, 0xfffff};
    for (unsigned i = 0; i < sizeof misses / sizeof misses[0]; ++i) {
        entry = sentinel;
        assert(hpclang_rpl_port_find(&reader, 5, image.count, misses[i], &entry) == 0);
        assert(memcmp(&entry, &sentinel, sizeof entry) == 0);
    }
    /* Validate later records and the terminator even when the first matches. */
    for (uint32_t failed = 5; failed < image.count; ++failed) {
        image.fail_at = failed;
        assert(hpclang_rpl_port_find(&reader, 5, image.count, 10, &entry) < 0);
        assert(memcmp(&entry, &sentinel, sizeof entry) == 0);
    }
    image.fail_at = UINT32_MAX;
    image.data[100] ^= 1;
    assert(hpclang_rpl_port_find(&reader, 5, image.count, 10, &entry) < 0);
    image.data[100] ^= 1;
    for (uint32_t end = 5; end < image.count; ++end) {
        assert(hpclang_rpl_port_find(&reader, 5, end, 10, &entry) < 0);
        assert(memcmp(&entry, &sentinel, sizeof entry) == 0);
    }
    assert(hpclang_rpl_port_find(&reader, 5, image.count, 0x100000, &entry) ==
           HPCLANG_RPL_SPAN_BOUNDS);
    assert(hpclang_rpl_port_find(NULL, 5, image.count, 10, &entry) < 0);
    assert(hpclang_rpl_port_find(&reader, 5, image.count, 10, NULL) < 0);
}

static void test_flash(void)
{
    struct image image = {.fail_at = UINT32_MAX};
    /* A 64-nibble slot: extent 62 starts at nibble 2. Metadata 1 at
     * nibble 7 must not be interpreted as high bits of the extent. */
    append(&image, "35e30001");
    append(&image, library);
    while (image.count < 64)
        append(&image, "f");
    append(&image, "35e30000");
    append(&image, backup);
    append(&image, "ffff");
    assert(image.count == 130);
    struct hpclang_rpl_reader reader = {read_nibble, &image};
    struct hpclang_rpl_port_cursor cursor = {.end = image.count};
    struct hpclang_rpl_port_entry entry;
    assert(hpclang_rpl_flash_next(&reader, &cursor, &entry) == 1);
    assert(entry.address == 8 && entry.span == 43 && entry.library_number == 123);
    assert(cursor.address == 64);
    assert(hpclang_rpl_flash_next(&reader, &cursor, &entry) == 1);
    assert(entry.address == 72 && entry.span == 54 && cursor.address == 128);
    struct hpclang_rpl_port_entry saved = entry;
    assert(hpclang_rpl_flash_next(&reader, &cursor, &entry) == 0);
    assert(hpclang_rpl_flash_next(&reader, &cursor, &entry) == 0);
    assert(memcmp(&entry, &saved, sizeof(entry)) == 0);

    for (uint32_t end = 0; end < 64; ++end) {
        cursor = (struct hpclang_rpl_port_cursor){.end = end};
        struct hpclang_rpl_port_cursor before = cursor;
        assert(hpclang_rpl_flash_next(&reader, &cursor, &entry) < 0);
        assert(memcmp(&cursor, &before, sizeof(cursor)) == 0);
        assert(memcmp(&entry, &saved, sizeof(entry)) == 0);
    }
    cursor = (struct hpclang_rpl_port_cursor){.end = image.count};
    image.data[0] = 0;
    assert(hpclang_rpl_flash_next(&reader, &cursor, &entry) == HPCLANG_RPL_SPAN_UNSUPPORTED);
    image.data[0] = 3;
    image.data[2] = 0;
    image.data[3] = 0;
    assert(hpclang_rpl_flash_next(&reader, &cursor, &entry) == HPCLANG_RPL_SPAN_MALFORMED);
    image.data[2] = 14;
    image.data[3] = 3;
    image.fail_at = 4;
    assert(hpclang_rpl_flash_next(&reader, &cursor, &entry) == HPCLANG_RPL_SPAN_UNAVAILABLE);
    image.fail_at = UINT32_MAX;
    image.data[50] ^= 1; // Native library CRC damage.
    assert(hpclang_rpl_flash_next(&reader, &cursor, &entry) == HPCLANG_RPL_SPAN_MALFORMED);
    assert(cursor.address == 0 && cursor.finished == 0);
    assert(memcmp(&entry, &saved, sizeof(entry)) == 0);

    // Deleted payloads are irrelevant, including the corrupted library CRC.
    image.data[0] = image.data[1] = 0;
    assert(hpclang_rpl_flash_next(&reader, &cursor, &entry) == 1);
    assert(entry.address == 72 && cursor.address == 128);
    cursor.address = 0;
    image.data[64] = image.data[65] = 0;
    assert(hpclang_rpl_flash_next(&reader, &cursor, &entry) == 0);
    assert(cursor.address == 128 && cursor.finished);
    assert(memcmp(&entry, &saved, sizeof(entry)) == 0);
    cursor = (struct hpclang_rpl_port_cursor){.end = image.count};
    image.data[64] = 1;
    assert(hpclang_rpl_flash_next(&reader, &cursor, &entry) == HPCLANG_RPL_SPAN_UNSUPPORTED);
    assert(cursor.address == 0 && !cursor.finished);
    assert(memcmp(&entry, &saved, sizeof(entry)) == 0);
}

struct catalog_state
{
    unsigned count;
    int stop;
};

static int visit_catalog(void *context, uint32_t record, uint32_t number,
                         const struct hpclang_rpl_library_binding *binding)
{
    struct catalog_state *state = context;
    assert(state->count < 2);
    assert(record == 8 + 16 * state->count);
    assert(number == 161);
    assert(binding->address == (state->count ? 0xdd56a : 0x4dee9));
    assert(binding->bank_switch == (state->count ? 0 : 0x22f2e));
    assert(binding->flags == (state->count ? 0x456 : 0x123));
    ++state->count;
    return state->stop;
}

static void test_catalog_traversal(void)
{
    struct image image = {.count = 40, .fail_at = UINT32_MAX};
    struct hpclang_rpl_reader reader = {read_nibble, &image};
    put_word(&image, 5, 2, 3);
    put_word(&image, 8, 161, 3);
    put_word(&image, 11, 0x4dee9, 5);
    put_word(&image, 16, 0x22f2e, 5);
    put_word(&image, 21, 0x123, 3);
    /* A duplicate ID cannot hide either live library reference. */
    put_word(&image, 24, 161, 3);
    put_word(&image, 27, 0xdd56a, 5);
    put_word(&image, 32, 0, 5);
    put_word(&image, 37, 0x456, 3);
    assert(hpclang_rpl_port1_catalog_overlap(&reader, 5, 35, 0x22f2e, 0xdee9, 0xdeea) == 1);
    assert(!hpclang_rpl_port1_catalog_overlap(&reader, 5, 35, 0x22f2e, 0, 0xdee9));
    assert(!hpclang_rpl_port1_catalog_overlap(&reader, 5, 35, 0x23c21, 0, 0x40000));
    image.fail_at = 37;
    assert(hpclang_rpl_port1_catalog_overlap(&reader, 5, 35, 0x22f2e, 0, 0x40000) < 0);
    image.fail_at = UINT32_MAX;
    put_word(&image, 32, 0x22f2e, 5);
    assert(hpclang_rpl_port1_catalog_overlap(&reader, 5, 35, 0x22f2e, 0, 0x40000) ==
           HPCLANG_RPL_SPAN_UNSUPPORTED);
    put_word(&image, 32, 0, 5);
    struct image before = image;
    struct catalog_state state = {0};
    assert(hpclang_rpl_catalog_visit(&reader, 5, 35, visit_catalog, &state) == 0);
    assert(state.count == 2 && memcmp(&image, &before, sizeof(image)) == 0);
    for (uint32_t limit = 0; limit < 35; ++limit) {
        state.count = 0;
        assert(hpclang_rpl_catalog_visit(&reader, 5, limit, visit_catalog, &state) < 0);
        assert(state.count == 0);
    }
    for (uint32_t failed = 5; failed < 40; ++failed) {
        image.fail_at = failed;
        state.count = 0;
        assert(hpclang_rpl_catalog_visit(&reader, 5, 35, visit_catalog, &state) ==
               HPCLANG_RPL_SPAN_UNAVAILABLE);
        assert(state.count == (failed >= 24));
    }
    image = before;
    state = (struct catalog_state){0, 73};
    assert(hpclang_rpl_catalog_visit(&reader, 5, 35, visit_catalog, &state) == 73);
    assert(state.count == 1);
    state = (struct catalog_state){0};
    image.data[37] = 16;
    assert(hpclang_rpl_catalog_visit(&reader, 5, 35, visit_catalog, &state) ==
           HPCLANG_RPL_SPAN_MALFORMED);
    assert(state.count == 1);
    image = before;
    state.count = 0;
    put_word(&image, 5, 0, 3);
    assert(hpclang_rpl_catalog_visit(&reader, 5, 3, visit_catalog, &state) == 0);
    assert(state.count == 0);
    assert(hpclang_rpl_catalog_visit(&reader, 0xfffff, 35, visit_catalog, &state) ==
           HPCLANG_RPL_SPAN_BOUNDS);
    assert(hpclang_rpl_catalog_visit(NULL, 5, 35, visit_catalog, &state) ==
           HPCLANG_RPL_SPAN_UNAVAILABLE);
    assert(hpclang_rpl_catalog_visit(&reader, 5, 35, NULL, &state) == HPCLANG_RPL_SPAN_UNAVAILABLE);
}

static void test_catalog_insertion(void)
{
    struct image image = {.count = 56, .fail_at = UINT32_MAX};
    const struct hpclang_rpl_reader reader = {read_nibble, &image};
    put_word(&image, 5, 3, 3);
    put_word(&image, 8, 1, 3);
    put_word(&image, 24, 161, 3);
    put_word(&image, 40, 275, 3);
    /* Nonzero bank switches and flags must be preserved as opaque metadata. */
    put_word(&image, 32, 0x12345, 5);
    put_word(&image, 37, 0xabc, 3);
    const uint32_t ids[] = {0, 123, 256, 4095};
    const uint32_t slots[] = {8, 24, 40, 56};
    struct hpclang_rpl_catalog_insertion plan;
    for (unsigned i = 0; i < 4; ++i) {
        assert(hpclang_rpl_catalog_plan_insert(&reader, 5, 51, ids[i], &plan) == 1);
        assert(plan.slot == slots[i] && plan.end == 56 && plan.count == 3);
    }
    const struct hpclang_rpl_catalog_insertion sentinel = {17, 18, 19};
    plan = sentinel;
    assert(hpclang_rpl_catalog_plan_insert(&reader, 5, 51, 161, &plan) == 0);
    assert(!memcmp(&plan, &sentinel, sizeof plan));
    for (unsigned cut = 5; cut < 56; ++cut) {
        image.fail_at = cut;
        assert(hpclang_rpl_catalog_plan_insert(&reader, 5, 51, 123, &plan) ==
               HPCLANG_RPL_SPAN_UNAVAILABLE);
        assert(!memcmp(&plan, &sentinel, sizeof plan));
    }
    image.fail_at = UINT32_MAX;
    /* A match must not hide an unreadable or unordered later record. */
    image.fail_at = 55;
    assert(hpclang_rpl_catalog_plan_insert(&reader, 5, 51, 1, &plan) < 0);
    image.fail_at = UINT32_MAX;
    for (unsigned id = 160; id <= 161; ++id) {
        put_word(&image, 40, id, 3);
        assert(hpclang_rpl_catalog_plan_insert(&reader, 5, 51, 1, &plan) ==
               HPCLANG_RPL_SPAN_MALFORMED);
        assert(!memcmp(&plan, &sentinel, sizeof plan));
    }
    put_word(&image, 40, 275, 3);
    for (unsigned limit = 0; limit < 51; ++limit)
        assert(hpclang_rpl_catalog_plan_insert(&reader, 5, limit, 123, &plan) ==
               HPCLANG_RPL_SPAN_BOUNDS);
    assert(hpclang_rpl_catalog_plan_insert(&reader, 5, 51, 4096, &plan) ==
           HPCLANG_RPL_SPAN_MALFORMED);
    assert(hpclang_rpl_catalog_plan_insert(&reader, UINT32_MAX, 51, 1, &plan) ==
           HPCLANG_RPL_SPAN_BOUNDS);
    assert(hpclang_rpl_catalog_plan_insert(NULL, 5, 51, 1, &plan) < 0);
    assert(hpclang_rpl_catalog_plan_insert(&reader, 5, 51, 1, NULL) < 0);
    assert(!memcmp(&plan, &sentinel, sizeof plan));
    put_word(&image, 5, 0, 3);
    assert(hpclang_rpl_catalog_plan_insert(&reader, 5, 3, 0, &plan) == 1);
    assert(plan.slot == 8 && plan.end == 8 && plan.count == 0);
}

static int read_home(void *context, uint32_t address, uint8_t *value)
{
    return address >= 0x80000 && read_nibble(context, address - 0x80000, value);
}

static void test_home_attachment(void)
{
    struct image image = {.count = 34, .fail_at = UINT32_MAX};
    const struct hpclang_rpl_reader reader = {read_home, &image};
    put_word(&image, 0, 0x2a96, 5);
    put_word(&image, 5, 2, 3);
    put_word(&image, 8, 123, 3);
    put_word(&image, 11, 0x90000, 5);
    put_word(&image, 16, 0x91000, 5);
    put_word(&image, 21, 275, 3);
    assert(hpclang_rpl_home_library_attached(&reader, 0x80000, 34, 123) == 1);
    assert(hpclang_rpl_home_library_attached(&reader, 0x80000, 34, 275) == 1);
    assert(hpclang_rpl_home_library_attached(&reader, 0x80000, 34, 124) == 0);
    for (unsigned at = 0; at < 34; ++at) {
        image.fail_at = at;
        assert(hpclang_rpl_home_library_attached(&reader, 0x80000, 34, 123) ==
               HPCLANG_RPL_SPAN_UNAVAILABLE);
        image.fail_at = UINT32_MAX;
        uint8_t saved = image.data[at];
        image.data[at] = 16;
        assert(hpclang_rpl_home_library_attached(&reader, 0x80000, 34, 123) ==
               HPCLANG_RPL_SPAN_MALFORMED);
        image.data[at] = saved;
    }
    for (unsigned limit = 0; limit < 34; ++limit)
        assert(hpclang_rpl_home_library_attached(&reader, 0x80000, limit, 123) ==
               HPCLANG_RPL_SPAN_BOUNDS);
    assert(hpclang_rpl_home_library_attached(NULL, 0x80000, 34, 123) < 0);
    assert(hpclang_rpl_home_library_attached(&reader, 0, 34, 123) < 0);
    assert(hpclang_rpl_home_library_attached(&reader, 0xfffff, 34, 123) < 0);
    assert(hpclang_rpl_home_library_attached(&reader, 0x80000, 34, 4096) < 0);
    put_word(&image, 0, 0x2a2c, 5);
    assert(hpclang_rpl_home_library_attached(&reader, 0x80000, 34, 123) ==
           HPCLANG_RPL_SPAN_MALFORMED);
    put_word(&image, 0, 0x2a96, 5);
    put_word(&image, 5, 0, 3);
    assert(hpclang_rpl_home_library_attached(&reader, 0x80000, 8, 123) == 0);
}

static void test_home_cache_overlap(void)
{
    struct image image = {.count = 64, .fail_at = UINT32_MAX};
    const struct hpclang_rpl_reader reader = {read_home, &image};
    const uint32_t home = 0x80000u;
    put_word(&image, 0, 0x2a96, 5);
    put_word(&image, 5, 1, 3);
    put_word(&image, 11, home + 21, 5);
    put_word(&image, 16, home + 36, 5);
    put_word(&image, 21, 0x2baa, 5);
    put_word(&image, 26, 0x40321, 5);
    put_word(&image, 31, 0x23c21, 5);
    put_word(&image, 36, 0x2baa, 5);
    put_word(&image, 41, 0x400ab, 5);
    put_word(&image, 46, 0x22e83, 5);
    assert(hpclang_rpl_port1_home_overlap(&reader, home, 21, 0x321, 0x322) == 1);
    assert(hpclang_rpl_port1_home_overlap(&reader, home, 21, 0xab, 0xac) == 1);
    assert(!hpclang_rpl_port1_home_overlap(&reader, home, 21, 0xac, 0x321));
    image.fail_at = 50;
    assert(hpclang_rpl_port1_home_overlap(&reader, home, 21, 0x321, 0x322) ==
           HPCLANG_RPL_SPAN_UNAVAILABLE);
    image.fail_at = UINT32_MAX;
    put_word(&image, 16, 0x40000, 5);
    assert(hpclang_rpl_port1_home_overlap(&reader, home, 21, 0x321, 0x322) == 1);
    assert(hpclang_rpl_port1_home_overlap(&reader, home, 21, 0, 1) == 1);
    assert(hpclang_rpl_port1_home_overlap(&reader, home, 21, 1, 2) == HPCLANG_RPL_SPAN_UNSUPPORTED);
    /* An unresolved hash field must not hide a live message field. */
    put_word(&image, 11, 0x40000, 5);
    put_word(&image, 16, home + 36, 5);
    assert(hpclang_rpl_port1_home_overlap(&reader, home, 21, 0xab, 0xac) == 1);
    put_word(&image, 11, home + 21, 5);
    put_word(&image, 16, 0, 5);
    assert(!hpclang_rpl_port1_home_overlap(&reader, home, 21, 0xab, 0xac));
}

static int read_stock_tables(void *context, uint32_t address, uint8_t *value)
{
    if (address >= 0x26c39 && address < 0x26c39 + 5)
        return read_nibble(context, 64 + address - 0x26c39, value);
    if (address >= 0x80711 && address < 0x80711 + 5)
        return read_nibble(context, 69 + address - 0x80711, value);
    if (address >= 0x8611d && address < 0x8611d + 19)
        return read_nibble(context, 74 + address - 0x8611d, value);
    return read_home(context, address, value);
}

static void test_stock_directory_overlap(void)
{
    struct image image = {.count = 93, .fail_at = UINT32_MAX};
    const struct hpclang_rpl_reader reader = {read_stock_tables, &image};
    put_word(&image, 64, 0x23c21, 5);
    put_word(&image, 69, 0x80000, 5);
    put_word(&image, 74, 1, 3);
    put_word(&image, 80, 0x40020, 5);
    put_word(&image, 85, 0x23c21, 5);
    put_word(&image, 0, 0x2a96, 5);
    put_word(&image, 5, 1, 3);
    put_word(&image, 11, 0x80015, 5);
    put_word(&image, 21, 0x2baa, 5);
    put_word(&image, 26, 0x40040, 5);
    put_word(&image, 31, 0x23c21, 5);
    assert(hpclang_rpl_port1_stock_directory_overlap(&reader, 0x20, 0x21) == 1);
    assert(hpclang_rpl_port1_stock_directory_overlap(&reader, 0x40, 0x41) == 1);
    assert(!hpclang_rpl_port1_stock_directory_overlap(&reader, 0x21, 0x40));
    /* The catalog and HOME cache each hold an executable switch address as
     * well as a payload address. Either switch can point into the edited range. */
    put_word(&image, 85, 0x40055, 5);
    put_word(&image, 31, 0x40065, 5);
    assert(hpclang_rpl_port1_stock_directory_overlap(&reader, 0x55, 0x56) == 1);
    assert(hpclang_rpl_port1_stock_directory_overlap(&reader, 0x65, 0x66) == 1);
    assert(!hpclang_rpl_port1_stock_directory_overlap(&reader, 0x56, 0x65));
    put_word(&image, 16, 0x40000, 5);
    assert(hpclang_rpl_port1_stock_directory_overlap(&reader, 0x55, 0x56) == 1);
    assert(hpclang_rpl_port1_stock_directory_overlap(&reader, 0x56, 0x65) ==
           HPCLANG_RPL_SPAN_UNSUPPORTED);
    put_word(&image, 16, 0, 5);
    image.fail_at = 21;
    assert(hpclang_rpl_port1_stock_directory_overlap(&reader, 0x55, 0x56) ==
           HPCLANG_RPL_SPAN_UNAVAILABLE);
    put_word(&image, 85, 0x23c21, 5);
    put_word(&image, 31, 0x23c21, 5);
    image.fail_at = 21;
    assert(hpclang_rpl_port1_stock_directory_overlap(&reader, 0x20, 0x21) ==
           HPCLANG_RPL_SPAN_UNAVAILABLE);
    put_word(&image, 64, 0x12345, 5);
    assert(hpclang_rpl_port1_stock_directory_overlap(&reader, 0x20, 0x21) ==
           HPCLANG_RPL_SPAN_UNSUPPORTED);
}

static void test_catalog_removal(void)
{
    struct image image = {.count = 56, .fail_at = UINT32_MAX};
    const struct hpclang_rpl_reader reader = {read_nibble, &image};
    const uint32_t ids[] = {0, 161, 4095};
    put_word(&image, 5, 3, 3);
    for (unsigned i = 0; i < 3; ++i) {
        uint32_t record = 8 + 16 * i;
        put_word(&image, record, ids[i], 3);
        put_word(&image, record + 3, 0x70000 + i, 5);
        put_word(&image, record + 8, 0x12345 + i, 5);
        put_word(&image, record + 13, 0xabc + i, 3);
    }
    const struct hpclang_rpl_catalog_removal sentinel = {17, 18, 19, {20, 21, 22}};
    struct hpclang_rpl_catalog_removal plan = sentinel;
    for (unsigned i = 0; i < 3; ++i) {
        assert(hpclang_rpl_catalog_plan_remove(&reader, 5, 51, ids[i], &plan) == 1);
        assert(plan.slot == 8 + 16 * i && plan.end == 56 && plan.count == 3);
        assert(plan.binding.address == 0x70000 + i);
        assert(plan.binding.bank_switch == 0x12345 + i && plan.binding.flags == 0xabc + i);
    }
    plan = sentinel;
    assert(hpclang_rpl_catalog_plan_remove(&reader, 5, 51, 160, &plan) == 0);
    assert(!memcmp(&plan, &sentinel, sizeof plan));
    /* A first-record match must not hide any later read failure or bad nibble. */
    for (uint32_t at = 5; at < 56; ++at) {
        image.fail_at = at;
        assert(hpclang_rpl_catalog_plan_remove(&reader, 5, 51, 0, &plan) ==
               HPCLANG_RPL_SPAN_UNAVAILABLE);
        assert(!memcmp(&plan, &sentinel, sizeof plan));
        image.fail_at = UINT32_MAX;
        uint8_t saved = image.data[at];
        image.data[at] = 16;
        assert(hpclang_rpl_catalog_plan_remove(&reader, 5, 51, 0, &plan) ==
               HPCLANG_RPL_SPAN_MALFORMED);
        assert(!memcmp(&plan, &sentinel, sizeof plan));
        image.data[at] = saved;
    }
    for (unsigned id = 160; id <= 161; ++id) {
        put_word(&image, 40, id, 3);
        assert(hpclang_rpl_catalog_plan_remove(&reader, 5, 51, 0, &plan) ==
               HPCLANG_RPL_SPAN_MALFORMED);
        assert(!memcmp(&plan, &sentinel, sizeof plan));
    }
    put_word(&image, 40, 4095, 3);
    for (uint32_t limit = 0; limit < 51; ++limit) {
        assert(hpclang_rpl_catalog_plan_remove(&reader, 5, limit, 0, &plan) ==
               HPCLANG_RPL_SPAN_BOUNDS);
        assert(!memcmp(&plan, &sentinel, sizeof plan));
    }
    assert(hpclang_rpl_catalog_plan_remove(NULL, 5, 51, 0, &plan) < 0);
    assert(hpclang_rpl_catalog_plan_remove(&reader, 5, 51, 0, NULL) < 0);
    assert(hpclang_rpl_catalog_plan_remove(&reader, UINT32_MAX, 51, 0, &plan) ==
           HPCLANG_RPL_SPAN_BOUNDS);
    assert(hpclang_rpl_catalog_plan_remove(&reader, 5, 51, 4096, &plan) ==
           HPCLANG_RPL_SPAN_MALFORMED);
    put_word(&image, 5, 0, 3);
    assert(hpclang_rpl_catalog_plan_remove(&reader, 5, 3, 0, &plan) == 0);
    assert(!memcmp(&plan, &sentinel, sizeof plan));
    /* Removing the sole entry has no following records to compact. */
    put_word(&image, 5, 1, 3);
    assert(hpclang_rpl_catalog_plan_remove(&reader, 5, 19, 0, &plan) == 1);
    assert(plan.slot == 8 && plan.end == 24 && plan.count == 1);
}

static void test_library_catalog_lookup(void)
{
    struct image image = {.count = 35, .fail_at = UINT32_MAX};
    struct hpclang_rpl_reader reader = {read_nibble, &image};
    put_word(&image, 0, 2, 3);
    put_word(&image, 3, 161, 3);
    put_word(&image, 6, 0x4dee9, 5);
    put_word(&image, 11, 0x22f2e, 5);
    put_word(&image, 16, 0x123, 3);
    put_word(&image, 19, 275, 3);
    put_word(&image, 22, 0xdd56a, 5);
    put_word(&image, 27, 0, 5);
    struct hpclang_rpl_library_binding binding = {1, 2, 3};
    assert(hpclang_rpl_library_lookup(&reader, 0, 35, 161, &binding) == 1);
    assert(binding.address == 0x4dee9 && binding.bank_switch == 0x22f2e && binding.flags == 0x123);
    assert(hpclang_rpl_library_lookup(&reader, 0, 35, 275, &binding) == 1);
    assert(binding.address == 0xdd56a && binding.bank_switch == 0);
    struct hpclang_rpl_library_binding before = binding;
    assert(hpclang_rpl_library_lookup(&reader, 0, 35, 900, &binding) == 0);
    assert(memcmp(&before, &binding, sizeof(binding)) == 0);
    for (uint32_t limit = 0; limit < 35; ++limit) {
        assert(hpclang_rpl_library_lookup(&reader, 0, limit, 161, &binding) < 0);
        assert(memcmp(&before, &binding, sizeof(binding)) == 0);
    }
    for (uint32_t failed = 0; failed < 22; ++failed) {
        image.fail_at = failed;
        assert(hpclang_rpl_library_lookup(&reader, 0, 35, 161, &binding) < 0);
        assert(memcmp(&before, &binding, sizeof(binding)) == 0);
    }
    image.fail_at = UINT32_MAX;
    put_word(&image, 19, 161, 3);
    assert(hpclang_rpl_library_lookup(&reader, 0, 35, 161, &binding) == HPCLANG_RPL_SPAN_MALFORMED);
    assert(memcmp(&before, &binding, sizeof(binding)) == 0);
    assert(hpclang_rpl_library_lookup(&reader, 0xfffff, 35, 161, &binding) ==
           HPCLANG_RPL_SPAN_BOUNDS);
    assert(hpclang_rpl_library_lookup(&reader, 0, 35, 0x1000, &binding) ==
           HPCLANG_RPL_SPAN_MALFORMED);
    assert(hpclang_rpl_library_lookup(&reader, 0, 35, 161, NULL) == HPCLANG_RPL_SPAN_UNAVAILABLE);
}

static void test_library_command_resolution(void)
{
    struct image image = {.count = 100, .fail_at = UINT32_MAX};
    struct hpclang_rpl_reader reader = {read_nibble, &image};
    put_word(&image, 5, 161, 3);
    put_word(&image, 18, 32, 5);
    put_word(&image, 50, 0x02a4e, 5);
    put_word(&image, 55, 20, 5);
    put_word(&image, 60, (30u - 60u) & 0xfffff, 5);
    put_word(&image, 65, 25, 5);
    put_word(&image, 70, 0, 5);
    uint32_t target = 123;
    assert(hpclang_rpl_library_command(&reader, 0, 100, 5, 161, 0, &target) == 1);
    assert(target == 30);
    assert(hpclang_rpl_library_command(&reader, 0, 100, 5, 161, 1, &target) == 1);
    assert(target == 90);
    assert(hpclang_rpl_library_command(&reader, 0, 100, 5, 161, 2, &target) == 0);
    assert(hpclang_rpl_library_command(&reader, 0, 100, 5, 161, 3, &target) == 0);
    assert(target == 90);
    assert(hpclang_rpl_library_command(&reader, 0, 74, 5, 161, 0, &target) ==
           HPCLANG_RPL_SPAN_BOUNDS);
    assert(hpclang_rpl_library_command(&reader, 0, 100, 5, 162, 0, &target) ==
           HPCLANG_RPL_SPAN_MALFORMED);
    assert(target == 90);
    const uint32_t reads[] = {5, 6, 7, 18, 22, 50, 54, 55, 59, 60, 64};
    for (unsigned i = 0; i < sizeof(reads) / sizeof(reads[0]); ++i) {
        image.fail_at = reads[i];
        assert(hpclang_rpl_library_command(&reader, 0, 100, 5, 161, 0, &target) < 0);
        assert(target == 90);
    }
    image.fail_at = UINT32_MAX;
    put_word(&image, 55, 21, 5);
    assert(hpclang_rpl_library_command(&reader, 0, 100, 5, 161, 0, &target) ==
           HPCLANG_RPL_SPAN_MALFORMED);
    put_word(&image, 55, 20, 5);
    put_word(&image, 60, 40, 5);
    assert(hpclang_rpl_library_command(&reader, 0, 100, 5, 161, 0, &target) ==
           HPCLANG_RPL_SPAN_BOUNDS);
    put_word(&image, 18, 0, 5);
    assert(hpclang_rpl_library_command(&reader, 0, 100, 5, 161, 0, &target) == 0);
    assert(target == 90);
    assert(hpclang_rpl_library_command(&reader, 0, 100, 99, 161, 0, &target) ==
           HPCLANG_RPL_SPAN_BOUNDS);
}

static void test_library_attachment_targets(void)
{
    struct image image = {.count = 100, .fail_at = UINT32_MAX};
    struct hpclang_rpl_reader reader = {read_nibble, &image};
    put_word(&image, 5, 161, 3);
    struct hpclang_rpl_library_attachment_targets result;
    for (unsigned mask = 0; mask < 4; ++mask) {
        put_word(&image, 8, mask & 1 ? 42 : 0, 5);
        put_word(&image, 13, mask & 2 ? 67 : 0, 5);
        assert(hpclang_rpl_library_attachment_resolve(&reader, 0, 100, 5, 161, &result) == 1);
        assert(result.present == mask && result.hash == (mask & 1 ? 50 : 0) &&
               result.messages == (mask & 2 ? 80 : 0));
    }
    /* A nonzero backward offset resolving to zero is present, not absent. */
    put_word(&image, 8, 0x100000 - 8, 5);
    assert(hpclang_rpl_library_attachment_resolve(&reader, 0, 100, 5, 161, &result) == 1);
    assert(result.present == 3 && result.hash == 0 && result.messages == 80);
    const struct hpclang_rpl_library_attachment_targets sentinel = {7, 91, 92};
    for (unsigned at = 5; at < 18; ++at) {
        result = sentinel;
        image.fail_at = at;
        assert(hpclang_rpl_library_attachment_resolve(&reader, 0, 100, 5, 161, &result) ==
               HPCLANG_RPL_SPAN_UNAVAILABLE);
        assert(!memcmp(&result, &sentinel, sizeof result));
        image.fail_at = UINT32_MAX;
        uint8_t original = image.data[at];
        image.data[at] = 16;
        assert(hpclang_rpl_library_attachment_resolve(&reader, 0, 100, 5, 161, &result) ==
               HPCLANG_RPL_SPAN_MALFORMED);
        assert(!memcmp(&result, &sentinel, sizeof result));
        image.data[at] = original;
    }
    result = sentinel;
    assert(hpclang_rpl_library_attachment_resolve(&reader, 1, 100, 5, 161, &result) ==
           HPCLANG_RPL_SPAN_BOUNDS);
    put_word(&image, 8, 42, 5);
    put_word(&image, 13, 87, 5);
    assert(hpclang_rpl_library_attachment_resolve(&reader, 0, 100, 5, 161, &result) ==
           HPCLANG_RPL_SPAN_BOUNDS);
    put_word(&image, 13, 67, 5);
    assert(hpclang_rpl_library_attachment_resolve(&reader, 0, 100, 5, 162, &result) ==
           HPCLANG_RPL_SPAN_MALFORMED);
    assert(hpclang_rpl_library_attachment_resolve(&reader, 0, 100, 5, 4096, &result) ==
           HPCLANG_RPL_SPAN_MALFORMED);
    assert(hpclang_rpl_library_attachment_resolve(&reader, 0, 27, 5, 161, &result) ==
           HPCLANG_RPL_SPAN_BOUNDS);
    assert(hpclang_rpl_library_attachment_resolve(&reader, 0, 100, 101, 161, &result) ==
           HPCLANG_RPL_SPAN_BOUNDS);
    assert(hpclang_rpl_library_attachment_resolve(&reader, 0, 0x100001, 5, 161, &result) ==
           HPCLANG_RPL_SPAN_BOUNDS);
    assert(hpclang_rpl_library_attachment_resolve(NULL, 0, 100, 5, 161, &result) ==
           HPCLANG_RPL_SPAN_UNAVAILABLE);
    assert(hpclang_rpl_library_attachment_resolve(&reader, 0, 100, 5, 161, NULL) ==
           HPCLANG_RPL_SPAN_UNAVAILABLE);
    assert(!memcmp(&result, &sentinel, sizeof result));
}

static void test_library_configuration(void)
{
    struct image image = {.count = 100, .fail_at = UINT32_MAX};
    struct hpclang_rpl_reader reader = {read_nibble, &image};
    put_word(&image, 5, 161, 3);
    uint32_t target = 91;
    assert(hpclang_rpl_library_configuration(&reader, 0, 100, 5, 161, &target) == 0);
    assert(target == 91);
    put_word(&image, 23, 57, 5);
    assert(hpclang_rpl_library_configuration(&reader, 0, 100, 5, 161, &target) == 1);
    assert(target == 80);
    /* A backward relative pointer wraps in the 20-bit Saturn address space. */
    put_word(&image, 23, 0x100000u - 21u, 5);
    assert(hpclang_rpl_library_configuration(&reader, 0, 100, 5, 161, &target) == 1);
    assert(target == 2);
    assert(hpclang_rpl_library_configuration(&reader, 3, 100, 5, 161, &target) ==
           HPCLANG_RPL_SPAN_BOUNDS);
    assert(target == 2);
    put_word(&image, 23, 77, 5);
    assert(hpclang_rpl_library_configuration(&reader, 0, 100, 5, 161, &target) ==
           HPCLANG_RPL_SPAN_BOUNDS);
    put_word(&image, 23, 57, 5);
    for (unsigned at = 0; at < image.count; ++at) {
        image.fail_at = at;
        int result = hpclang_rpl_library_configuration(&reader, 0, 100, 5, 161, &target);
        if ((at >= 5 && at < 8) || (at >= 23 && at < 28)) {
            assert(result == HPCLANG_RPL_SPAN_UNAVAILABLE);
            assert(target == 2);
        } else {
            assert(result == 1 && target == 80);
            target = 2;
        }
    }
    image.fail_at = UINT32_MAX;
    image.data[24] = 16;
    assert(hpclang_rpl_library_configuration(&reader, 0, 100, 5, 161, &target) ==
           HPCLANG_RPL_SPAN_MALFORMED);
    image.data[24] = 3;
    assert(hpclang_rpl_library_configuration(&reader, 0, 100, 5, 162, &target) ==
           HPCLANG_RPL_SPAN_MALFORMED);
    assert(hpclang_rpl_library_configuration(&reader, 0, 100, 5, 4096, &target) ==
           HPCLANG_RPL_SPAN_MALFORMED);
    assert(hpclang_rpl_library_configuration(&reader, 0, 27, 5, 161, &target) ==
           HPCLANG_RPL_SPAN_BOUNDS);
    assert(hpclang_rpl_library_configuration(&reader, 0, 100, 101, 161, &target) ==
           HPCLANG_RPL_SPAN_BOUNDS);
    assert(hpclang_rpl_library_configuration(&reader, 0, 0x100001, 5, 161, &target) ==
           HPCLANG_RPL_SPAN_BOUNDS);
    assert(hpclang_rpl_library_configuration(&reader, 10, 5, 5, 161, &target) ==
           HPCLANG_RPL_SPAN_BOUNDS);
    assert(hpclang_rpl_library_configuration(NULL, 0, 100, 5, 161, &target) ==
           HPCLANG_RPL_SPAN_UNAVAILABLE);
    assert(hpclang_rpl_library_configuration(&reader, 0, 100, 5, 161, NULL) ==
           HPCLANG_RPL_SPAN_UNAVAILABLE);
    assert(target == 2);
}

static void test_rom_bank_layout(void)
{
    uint8_t sizes[16] = {96};
    uint32_t bases[16] = {0x48000};
    for (unsigned i = 1; i < 14; ++i) {
        sizes[i] = 128;
        bases[i] = (i + 2) * 0x20000u;
    }
    struct hpclang_rpl_rom_bank bank = {11, 13}, saved = bank;
    for (unsigned i = 0; i < 16; ++i) {
        int result = hpclang_rpl_rom_bank_layout(sizes, 14, 0x47ff2, 0x200000, bases, i, &bank);
        assert(result == (i < 14));
        if (result)
            assert(bank.physical == bases[i] && bank.bytes == (uint32_t)sizes[i] * 1024u);
        else
            assert(memcmp(&bank, &saved, sizeof bank) == 0);
        bank = saved;
    }
    /* Validate the whole table even when querying its first or unused bank. */
    for (unsigned i = 0; i < 16; ++i) {
        bases[i] ^= 1024u;
        for (unsigned query = 0; query < 16; query += 15) {
            assert(hpclang_rpl_rom_bank_layout(sizes, 14, 0x47ff2, 0x200000, bases, query, &bank) ==
                   HPCLANG_RPL_SPAN_MALFORMED);
            assert(memcmp(&bank, &saved, sizeof bank) == 0);
        }
        bases[i] ^= 1024u;
    }
    for (unsigned i = 0; i < 14; ++i) {
        uint8_t old = sizes[i];
        sizes[i] = 0;
        assert(hpclang_rpl_rom_bank_layout(sizes, 14, 0x47ff2, 0x200000, bases, 0, &bank) < 0);
        sizes[i] = 129;
        assert(hpclang_rpl_rom_bank_layout(sizes, 14, 0x47ff2, 0x200000, bases, 0, &bank) < 0);
        sizes[i] = old;
    }
    assert(hpclang_rpl_rom_bank_layout(sizes, 14, 0x47ff2, 0x1fffff, bases, 0, &bank) ==
           HPCLANG_RPL_SPAN_BOUNDS);
    assert(hpclang_rpl_rom_bank_layout(sizes, 14, 0x47ff2, 0x200001, bases, 0, &bank) ==
           HPCLANG_RPL_SPAN_MALFORMED);
    assert(hpclang_rpl_rom_bank_layout(sizes, 14, 0x47ff1, 0x200000, bases, 0, &bank) ==
           HPCLANG_RPL_SPAN_MALFORMED);
    assert(hpclang_rpl_rom_bank_layout(sizes, 14, UINT32_MAX - 1, UINT32_MAX, bases, 0, &bank) ==
           HPCLANG_RPL_SPAN_BOUNDS);
    assert(hpclang_rpl_rom_bank_layout(sizes, 0, 0, 0x200000, bases, 0, &bank) < 0);
    assert(hpclang_rpl_rom_bank_layout(sizes, 17, 0, 0x200000, bases, 0, &bank) < 0);
    assert(hpclang_rpl_rom_bank_layout(sizes, 14, 0x47ff2, 0x200000, bases, 16, &bank) < 0);
    assert(hpclang_rpl_rom_bank_layout(NULL, 14, 0x47ff2, 0x200000, bases, 0, &bank) < 0);
    assert(hpclang_rpl_rom_bank_layout(sizes, 14, 0x47ff2, 0x200000, NULL, 0, &bank) < 0);
    assert(hpclang_rpl_rom_bank_layout(sizes, 14, 0x47ff2, 0x200000, bases, 0, NULL) < 0);
    assert(memcmp(&bank, &saved, sizeof bank) == 0);

    /* Geometry comes from metadata, not a special case for the observed ROM. */
    memset(bases, 0, sizeof bases);
    sizes[0] = 32;
    sizes[1] = 64;
    bases[0] = 0x800;
    bases[1] = 0x8800;
    assert(hpclang_rpl_rom_bank_layout(sizes, 2, 0x7fe, 0x18800, bases, 1, &bank) == 1);
    assert(bank.physical == 0x8800 && bank.bytes == 65536);
    /* All sixteen slots may be populated. */
    for (unsigned i = 0; i < 16; ++i) {
        sizes[i] = 1;
        bases[i] = 0x400 + i * 1024;
    }
    assert(hpclang_rpl_rom_bank_layout(sizes, 16, 0x3f0, 0x4400, bases, 15, &bank) == 1);
    assert(bank.physical == 0x4000 && bank.bytes == 1024);
}

struct bank_observations
{
    const struct image *image;
    uint8_t seen[160];
    unsigned count, stop;
    int positive;
};

static int observe_bank(void *context, uint32_t address, uint8_t value)
{
    struct bank_observations *observations = context;
    assert(address < sizeof(observations->seen));
    assert(value == observations->image->data[address]);
    observations->seen[address] = 1;
    return ++observations->count == observations->stop ? (observations->positive ? 1 : -79) : 0;
}

static void test_guarded_configuration(void)
{
    struct image image = {.count = 100, .fail_at = UINT32_MAX};
    struct hpclang_rpl_reader reader = {read_nibble, &image};
    put_word(&image, 5, 161, 3);
    const unsigned fields[] = {5, 6, 7, 23, 24, 25, 26, 27};
    for (unsigned present = 0; present < 2; ++present) {
        put_word(&image, 23, present ? 57 : 0, 5);
        uint32_t target = 91;
        struct bank_observations observations = {.image = &image};
        assert(hpclang_rpl_library_configuration_guarded(
                   &reader, 0, 100, 5, 161, &target, observe_bank, &observations) == (int)present);
        assert(target == (present ? 80u : 91u) && observations.count == 8);
        for (unsigned at = 0; at < 100; ++at)
            assert(observations.seen[at] == ((at >= 5 && at < 8) || (at >= 23 && at < 28)));
        for (unsigned i = 0; i < 8; ++i) {
            for (int positive = 0; positive < 2; ++positive) {
                target = 91;
                observations = (struct bank_observations){
                    .image = &image, .stop = i + 1, .positive = positive};
                int result = hpclang_rpl_library_configuration_guarded(
                    &reader, 0, 100, 5, 161, &target, observe_bank, &observations);
                assert(result == (positive ? HPCLANG_RPL_SPAN_MALFORMED : -79));
                assert(target == 91 && observations.count == i + 1);
            }
            observations = (struct bank_observations){.image = &image};
            image.fail_at = fields[i];
            assert(hpclang_rpl_library_configuration_guarded(&reader, 0, 100, 5, 161, &target,
                                                             observe_bank, &observations) ==
                   HPCLANG_RPL_SPAN_UNAVAILABLE);
            assert(target == 91 && !observations.seen[fields[i]]);
            image.fail_at = UINT32_MAX;
            uint8_t saved = image.data[fields[i]];
            image.data[fields[i]] = 16;
            observations = (struct bank_observations){.image = &image};
            assert(hpclang_rpl_library_configuration_guarded(&reader, 0, 100, 5, 161, &target,
                                                             observe_bank, &observations) ==
                   HPCLANG_RPL_SPAN_MALFORMED);
            assert(target == 91 && !observations.seen[fields[i]]);
            image.data[fields[i]] = saved;
        }
        assert(hpclang_rpl_library_configuration_guarded(&reader, 0, 100, 5, 161, &target, NULL,
                                                         &observations) ==
               HPCLANG_RPL_SPAN_UNAVAILABLE);
    }
}

static void test_guarded_bank_lookup(void)
{
    struct image image = {.count = 125, .fail_at = UINT32_MAX};
    const struct hpclang_rpl_reader reader = {read_nibble, &image};
    for (uint32_t i = 0; i < 16; ++i)
        put_word(&image, 7 * i, 0x12345 + i * i, 5);
    put_word(&image, 120, 0x45678, 5);
    struct bank_observations observations = {.image = &image};
    struct hpclang_rpl_bank_binding binding = {HPCLANG_RPL_BANK_FLASH, 99};
    assert(hpclang_rpl_bank_lookup_guarded(&reader, 0, 120, 0x45678, &binding, observe_bank,
                                           &observations) == 1);
    assert(binding.kind == HPCLANG_RPL_BANK_ERAM && !binding.index);
    assert(observations.count == 85);
    for (unsigned at = 0; at < 125; ++at)
        assert(observations.seen[at] == (at >= 120 || (at < 112 && at % 7 < 5)));
    const struct hpclang_rpl_bank_binding sentinel = {HPCLANG_RPL_BANK_FLASH, 99};
    for (unsigned stop = 1; stop <= 85; ++stop) {
        binding = sentinel;
        observations = (struct bank_observations){.image = &image, .stop = stop};
        assert(hpclang_rpl_bank_lookup_guarded(&reader, 0, 120, 0x12345, &binding, observe_bank,
                                               &observations) == -79);
        assert(observations.count == stop && !memcmp(&binding, &sentinel, sizeof(binding)));
    }
    for (unsigned at = 0; at < 125; ++at) {
        if (!(at >= 120 || (at < 112 && at % 7 < 5)))
            continue;
        binding = sentinel;
        observations = (struct bank_observations){.image = &image};
        image.fail_at = at;
        assert(hpclang_rpl_bank_lookup_guarded(&reader, 0, 120, 0x12345, &binding, observe_bank,
                                               &observations) == HPCLANG_RPL_SPAN_UNAVAILABLE);
        assert(!observations.seen[at] && !memcmp(&binding, &sentinel, sizeof(binding)));
        image.fail_at = UINT32_MAX;
        uint8_t old = image.data[at];
        image.data[at] = 16;
        observations = (struct bank_observations){.image = &image};
        assert(hpclang_rpl_bank_lookup_guarded(&reader, 0, 120, 0x12345, &binding, observe_bank,
                                               &observations) == HPCLANG_RPL_SPAN_MALFORMED);
        assert(!observations.seen[at] && !memcmp(&binding, &sentinel, sizeof(binding)));
        image.data[at] = old;
    }
    observations = (struct bank_observations){.image = &image};
    assert(hpclang_rpl_bank_lookup_guarded(&reader, 0, 120, 0x99999, &binding, observe_bank,
                                           &observations) == 0);
    assert(observations.count == 85 && !memcmp(&binding, &sentinel, sizeof(binding)));
    observations = (struct bank_observations){.image = &image, .stop = 85, .positive = 1};
    assert(hpclang_rpl_bank_lookup_guarded(&reader, 0, 120, 0x12345, &binding, observe_bank,
                                           &observations) == HPCLANG_RPL_SPAN_MALFORMED);
    assert(!memcmp(&binding, &sentinel, sizeof(binding)));
    put_word(&image, 120, 0x12345, 5);
    observations = (struct bank_observations){.image = &image};
    assert(hpclang_rpl_bank_lookup_guarded(&reader, 0, 120, 0x12345, &binding, observe_bank,
                                           &observations) == HPCLANG_RPL_SPAN_MALFORMED);
    assert(!memcmp(&binding, &sentinel, sizeof(binding)));
    assert(hpclang_rpl_bank_lookup_guarded(&reader, 0, 120, 0x12345, &binding, NULL,
                                           &observations) == HPCLANG_RPL_SPAN_UNAVAILABLE);
}

static void test_bank_alias(void)
{
    struct image image = {.count = 160, .fail_at = UINT32_MAX};
    const struct hpclang_rpl_reader reader = {read_nibble, &image};
    for (uint32_t i = 0; i < 16; ++i)
        put_word(&image, 7 * i, i == 2 ? 140 : 1000 + i, 5);
    put_word(&image, 120, 2000, 5);
    const uint8_t expected[20] = {1, 2, 3, 4};
    memcpy(image.data + 130, expected, sizeof expected);
    struct hpclang_rpl_bank_identity_range range = {130, 20, expected};
    const struct hpclang_rpl_bank_binding sentinel = {HPCLANG_RPL_BANK_ERAM, 99};
    struct hpclang_rpl_bank_binding output = sentinel;
    struct bank_observations observations = {.image = &image};
    assert(hpclang_rpl_bank_alias_lookup_guarded(&reader, 0, 120, 130, 130, 140, &range, 1, &output,
                                                 observe_bank, &observations) == 1);
    assert(output.kind == HPCLANG_RPL_BANK_FLASH && output.index == 2);
    assert(observations.count == 105);
    for (unsigned at = 130; at < 150; ++at) {
        output = sentinel;
        observations = (struct bank_observations){.image = &image};
        image.data[at] ^= 1;
        assert(hpclang_rpl_bank_alias_lookup_guarded(&reader, 0, 120, 130, 130, 140, &range, 1,
                                                     &output, observe_bank, &observations) ==
               HPCLANG_RPL_SPAN_UNSUPPORTED);
        assert(!memcmp(&output, &sentinel, sizeof output));
        image.data[at] ^= 1;
        image.fail_at = at;
        observations = (struct bank_observations){.image = &image};
        assert(hpclang_rpl_bank_alias_lookup_guarded(&reader, 0, 120, 130, 130, 140, &range, 1,
                                                     &output, observe_bank, &observations) ==
               HPCLANG_RPL_SPAN_UNAVAILABLE);
        assert(!memcmp(&output, &sentinel, sizeof output));
        image.fail_at = UINT32_MAX;
    }
    for (unsigned stop = 1; stop <= 105; ++stop) {
        observations = (struct bank_observations){.image = &image, .stop = stop};
        assert(hpclang_rpl_bank_alias_lookup_guarded(&reader, 0, 120, 130, 130, 140, &range, 1,
                                                     &output, observe_bank, &observations) == -79);
        assert(!memcmp(&output, &sentinel, sizeof output));
    }
    observations = (struct bank_observations){.image = &image, .stop = 1, .positive = 1};
    assert(hpclang_rpl_bank_alias_lookup_guarded(&reader, 0, 120, 130, 130, 140, &range, 1, &output,
                                                 observe_bank,
                                                 &observations) == HPCLANG_RPL_SPAN_MALFORMED);
    observations = (struct bank_observations){.image = &image};
    assert(hpclang_rpl_bank_alias_lookup_guarded(&reader, 0, 120, 131, 130, 140, &range, 1, &output,
                                                 observe_bank, &observations) == 0);
    assert(!observations.count);
    range.length = 10; /* Alias alone cannot qualify the canonical entry. */
    assert(hpclang_rpl_bank_alias_lookup_guarded(&reader, 0, 120, 130, 130, 140, &range, 1, &output,
                                                 observe_bank,
                                                 &observations) == HPCLANG_RPL_SPAN_UNSUPPORTED);
    range.length = 20;
    put_word(&image, 120, 140, 5); /* Ambiguous canonical table match. */
    assert(hpclang_rpl_bank_alias_lookup_guarded(&reader, 0, 120, 130, 130, 140, &range, 1, &output,
                                                 observe_bank,
                                                 &observations) == HPCLANG_RPL_SPAN_MALFORMED);
    assert(!memcmp(&output, &sentinel, sizeof output));
    put_word(&image, 120, 2000, 5);
    put_word(&image, 14, 3000, 5); /* Canonical entry absent. */
    observations = (struct bank_observations){.image = &image};
    assert(hpclang_rpl_bank_alias_lookup_guarded(&reader, 0, 120, 130, 130, 140, &range, 1, &output,
                                                 observe_bank, &observations) == 0);
    range.address = 0xfffff;
    assert(hpclang_rpl_bank_alias_lookup_guarded(&reader, 0, 120, 130, 130, 140, &range, 1, &output,
                                                 observe_bank,
                                                 &observations) == HPCLANG_RPL_SPAN_BOUNDS);
    range.address = 130;
    uint8_t invalid[20] = {16};
    range.nibbles = invalid;
    assert(hpclang_rpl_bank_alias_lookup_guarded(&reader, 0, 120, 130, 130, 140, &range, 1, &output,
                                                 observe_bank,
                                                 &observations) == HPCLANG_RPL_SPAN_MALFORMED);
    range.nibbles = expected;
    image.data[130] = 16;
    assert(hpclang_rpl_bank_alias_lookup_guarded(&reader, 0, 120, 130, 130, 140, &range, 1, &output,
                                                 observe_bank,
                                                 &observations) == HPCLANG_RPL_SPAN_MALFORMED);
    image.data[130] = expected[0];
    assert(hpclang_rpl_bank_alias_lookup_guarded(&reader, 0, 120, 130, 130, 140, &range, 0, &output,
                                                 observe_bank,
                                                 &observations) == HPCLANG_RPL_SPAN_UNAVAILABLE);
    assert(hpclang_rpl_bank_alias_lookup_guarded(&reader, 0, 120, 130, 130, 140, &range, 1, &output,
                                                 NULL,
                                                 &observations) == HPCLANG_RPL_SPAN_UNAVAILABLE);
    assert(!memcmp(&output, &sentinel, sizeof output));
}

static void test_bank_lookup(void)
{
    test_bank_alias();
    test_guarded_bank_lookup();
    struct image image = {.count = 125, .fail_at = UINT32_MAX};
    struct hpclang_rpl_reader reader = {read_nibble, &image};
    for (uint32_t i = 0; i < 16; ++i)
        put_word(&image, 7 * i, 0x12345 + i * i, 5);
    put_word(&image, 120, 0x45678, 5);
    struct hpclang_rpl_bank_binding binding = {HPCLANG_RPL_BANK_ERAM, 91};
    for (uint32_t i = 0; i < 16; ++i) {
        assert(hpclang_rpl_bank_lookup(&reader, 0, 120, 0x12345 + i * i, &binding) == 1);
        assert(binding.kind == HPCLANG_RPL_BANK_FLASH && binding.index == i);
    }
    assert(hpclang_rpl_bank_lookup(&reader, 0, 120, 0x45678, &binding) == 1);
    assert(binding.kind == HPCLANG_RPL_BANK_ERAM && binding.index == 0);
    struct hpclang_rpl_bank_binding before = binding;
    assert(hpclang_rpl_bank_lookup(&reader, 0, 120, 0x99999, &binding) == 0);
    assert(memcmp(&before, &binding, sizeof(binding)) == 0);
    image.fail_at = 120;
    assert(hpclang_rpl_bank_lookup(&reader, 0, 120, 0x12345, &binding) < 0);
    assert(memcmp(&before, &binding, sizeof(binding)) == 0);
    image.fail_at = UINT32_MAX;
    put_word(&image, 120, 0x12345, 5);
    assert(hpclang_rpl_bank_lookup(&reader, 0, 120, 0x12345, &binding) ==
           HPCLANG_RPL_SPAN_MALFORMED);
    assert(memcmp(&before, &binding, sizeof(binding)) == 0);
    put_word(&image, 120, 0, 5);
    assert(hpclang_rpl_bank_lookup(&reader, 0, 120, 0x12345, &binding) ==
           HPCLANG_RPL_SPAN_MALFORMED);
    assert(hpclang_rpl_bank_lookup(&reader, 0xfffff, 120, 0x12345, &binding) ==
           HPCLANG_RPL_SPAN_BOUNDS);
}

static int mapped_nibble(void *context, uint32_t address, uint8_t *value)
{
    if (address < 0x40000u)
        return 0;
    return read_nibble(context, address - 0x40000u, value);
}

static int observe_mapped_bank(void *context, uint32_t address, uint8_t value)
{
    assert(address >= 0x40000u);
    return observe_bank(context, address - 0x40000u, value);
}

static void test_guarded_flashptr(void)
{
    for (unsigned special = 0; special < 2; ++special) {
        struct image image = {.count = 15, .fail_at = UINT32_MAX};
        const struct hpclang_rpl_reader reader = {special ? mapped_nibble : read_nibble, &image};
        hpclang_rpl_bank_dependency_fn observe = special ? observe_mapped_bank : observe_bank;
        put_word(&image, 0, special ? 2 : 0x26ac, 5);
        if (special) {
            put_word(&image, 10, 0x6f8e, 5);
        } else {
            put_word(&image, 5, 0xfff, 3);
            put_word(&image, 8, 0xffff, 4);
        }
        unsigned count = special ? 10 : 12;
        for (unsigned fault = 0; fault < 5; ++fault) {
            for (unsigned stop = 1; stop <= (fault ? count : 1); ++stop) {
                unsigned at = special && stop > 5 ? stop + 4 : stop - 1;
                uint8_t saved = image.data[at];
                struct bank_observations observations = {.image = &image};
                if (fault == 1 || fault == 2) {
                    observations.stop = stop;
                    observations.positive = fault == 2;
                } else if (fault == 3) {
                    image.fail_at = at;
                } else if (fault == 4) {
                    image.data[at] = 16;
                }
                uint32_t target = 99;
                struct hpclang_rpl_flashptr decoded = {99, 99};
                int result = special ? hpclang_rpl_flashptr_table_lookup_guarded(
                                           &reader, 0x40000, 0x4000f, 0x40000, 1, &target, observe,
                                           &observations)
                                     : hpclang_rpl_flashptr_decode_guarded(&reader, 0, 12, &decoded,
                                                                           observe, &observations);
                if (!fault) {
                    assert(result == 1 && observations.count == count);
                    assert(special ? target == 0x6f8e
                                   : decoded.selector == 0xfff && decoded.index == 0xffff);
                    for (unsigned p = 0; p < 160; ++p)
                        assert(observations.seen[p] ==
                               (special ? p < 5 || (p >= 10 && p < 15) : p < 12));
                } else {
                    int expected = fault == 1   ? -79
                                   : fault == 3 ? HPCLANG_RPL_SPAN_UNAVAILABLE
                                                : HPCLANG_RPL_SPAN_MALFORMED;
                    assert(result == expected && target == 99 && decoded.selector == 99 &&
                           decoded.index == 99);
                    assert(observations.count == stop - (fault >= 3));
                }
                image.fail_at = UINT32_MAX;
                image.data[at] = saved;
            }
        }
    }
    {
        struct image image = {.count = 15, .fail_at = UINT32_MAX};
        const struct hpclang_rpl_reader mapped = {mapped_nibble, &image};
        const struct hpclang_rpl_reader source = {read_nibble, &image};
        struct bank_observations observations = {.image = &image};
        uint32_t target = 99;
        put_word(&image, 0, 2, 5);
        assert(!hpclang_rpl_flashptr_table_lookup_guarded(
            &mapped, 0x40000, 0x4000f, 0x40000, 2, &target, observe_mapped_bank, &observations));
        assert(target == 99 && observations.count == 5);
        struct hpclang_rpl_flashptr pointer = {99, 99};
        observations = (struct bank_observations){.image = &image};
        assert(hpclang_rpl_flashptr_decode_guarded(&source, 0, 12, &pointer, observe_bank,
                                                   &observations) == HPCLANG_RPL_SPAN_UNSUPPORTED);
        assert(pointer.selector == 99 && pointer.index == 99 && observations.count == 5);
        assert(hpclang_rpl_flashptr_decode_guarded(&source, 0, 12, &pointer, NULL, &observations) ==
               HPCLANG_RPL_SPAN_UNAVAILABLE);
        assert(hpclang_rpl_flashptr_table_lookup_guarded(&mapped, 0x40000, 0x4000f, 0x40000, 0,
                                                         &target, NULL, &observations) ==
               HPCLANG_RPL_SPAN_UNAVAILABLE);
    }
    for (unsigned stage = 0; stage < 2; ++stage) {
        struct image image = {.count = 160, .fail_at = UINT32_MAX};
        const struct hpclang_rpl_reader reader = {stage ? mapped_nibble : read_nibble, &image};
        hpclang_rpl_bank_dependency_fn observe = stage ? observe_mapped_bank : observe_bank;
        if (stage) {
            put_word(&image, 0, 0x20f, 4);
            put_word(&image, 29, 2, 5);
            put_word(&image, 39, 0x6f8e, 5);
        } else {
            for (unsigned i = 0; i < 16; ++i)
                put_word(&image, 80 + 5 * i, 0x70000 + i, 5);
            put_word(&image, 5, 0x70002, 5);
        }
        const unsigned count = stage ? 14 : 85;
        for (unsigned fault = 0; fault < 5; ++fault) {
            for (unsigned stop = 1; stop <= count; ++stop) {
                /* Lookup reads identity, count, selected target; configuration
                 * resolution reads selector 1 and every physical-bank cell. */
                unsigned at = stage ? (stop <= 4   ? stop - 1
                                       : stop <= 9 ? stop + 24
                                                   : stop + 29)
                                    : (stop <= 5 ? stop + 4 : stop + 74);
                uint8_t saved = image.data[at];
                struct bank_observations observations = {.image = &image};
                if (fault == 1 || fault == 2) {
                    observations.stop = stop;
                    observations.positive = fault == 2;
                } else if (fault == 3) {
                    image.fail_at = at;
                } else if (fault == 4) {
                    image.data[at] = 16;
                }
                uint32_t output = 99;
                int result = stage ? hpclang_rpl_flashptr_lookup_guarded(
                                         &reader, 0x40000, 2, 1, &output, observe, &observations)
                                   : hpclang_rpl_flashptr_bank_guarded(&reader, 0, 80, 1, &output,
                                                                       observe, &observations);
                if (!fault) {
                    assert(result == 1 && output == (stage ? 0x6f8e : 2));
                    assert(observations.count == count);
                    for (unsigned p = 0; p < 160; ++p) {
                        int expected = stage ? (p < 4 || (p >= 29 && p < 34) || (p >= 39 && p < 44))
                                             : ((p >= 5 && p < 10) || p >= 80);
                        assert(observations.seen[p] == expected);
                    }
                } else {
                    int expected = fault == 1   ? -79
                                   : fault == 3 ? HPCLANG_RPL_SPAN_UNAVAILABLE
                                                : HPCLANG_RPL_SPAN_MALFORMED;
                    assert(result == expected && output == 99);
                    assert(observations.count == stop - (fault >= 3));
                }
                image.fail_at = UINT32_MAX;
                image.data[at] = saved;
            }
        }
    }
}

static void test_flashptr_bank(void)
{
    test_guarded_flashptr();
    struct image image = {.count = 160, .fail_at = UINT32_MAX};
    const struct hpclang_rpl_reader reader = {read_nibble, &image};
    for (uint32_t i = 0; i < 16u; ++i)
        put_word(&image, 80u + 5u * i, 0x7f020u + i * i, 5);
    put_word(&image, 5, 0x7f024u, 5);  /* Selector 1 maps physical bank 2. */
    put_word(&image, 75, 0x7f020u, 5); /* Selector 15 maps physical bank 0. */
    uint32_t bank = 99;
    assert(hpclang_rpl_flashptr_bank(&reader, 0, 80, 1, &bank) == 1 && bank == 2);
    assert(hpclang_rpl_flashptr_bank(&reader, 0, 80, 15, &bank) == 1 && bank == 0);
    bank = 99;
    assert(!hpclang_rpl_flashptr_bank(&reader, 0, 80, 5, &bank) && bank == 99);
    put_word(&image, 25, 0x12345, 5);
    assert(!hpclang_rpl_flashptr_bank(&reader, 0, 80, 5, &bank) && bank == 99);
    for (unsigned at = 0; at < 160; ++at) {
        if (!(at >= 80 || (at >= 5 && at < 10)))
            continue;
        image.fail_at = at;
        assert(hpclang_rpl_flashptr_bank(&reader, 0, 80, 1, &bank) == HPCLANG_RPL_SPAN_UNAVAILABLE);
        assert(bank == 99);
    }
    image.fail_at = UINT32_MAX;
    put_word(&image, 155, 0x7f024, 5);
    assert(hpclang_rpl_flashptr_bank(&reader, 0, 80, 1, &bank) == HPCLANG_RPL_SPAN_MALFORMED);
    assert(bank == 99);
    assert(hpclang_rpl_flashptr_bank(&reader, 0xfffff, 80, 1, &bank) == HPCLANG_RPL_SPAN_BOUNDS);
    assert(hpclang_rpl_flashptr_bank(&reader, 0, 80, 16, &bank) == HPCLANG_RPL_SPAN_UNSUPPORTED);
    assert(bank == 99);
}

static void test_flashptr_special_table(void)
{
    struct image image = {.count = 15, .fail_at = UINT32_MAX};
    const struct hpclang_rpl_reader reader = {mapped_nibble, &image};
    put_word(&image, 0, 2, 5);
    put_word(&image, 5, 0x4d7ce, 5);
    put_word(&image, 10, 0x6f8e, 5);
    uint32_t target = 99;
    assert(hpclang_rpl_flashptr_table_lookup(&reader, 0x40000, 0x4000f, 0x40000, 0, &target) == 1);
    assert(target == 0x4d7ce);
    assert(hpclang_rpl_flashptr_table_lookup(&reader, 0x40000, 0x4000f, 0x40000, 1, &target) == 1);
    assert(target == 0x6f8e);
    assert(!hpclang_rpl_flashptr_table_lookup(&reader, 0x40000, 0x4000f, 0x40000, 2, &target));
    assert(target == 0x6f8e);
    for (uint32_t end = 0; end < 15; ++end) {
        assert(hpclang_rpl_flashptr_table_lookup(&reader, 0x40000, 0x40000 + end, 0x40000, 0,
                                                 &target) == HPCLANG_RPL_SPAN_BOUNDS);
        assert(target == 0x6f8e);
    }
    for (uint32_t at = 0; at < 10; ++at) {
        image.fail_at = at;
        assert(hpclang_rpl_flashptr_table_lookup(&reader, 0x40000, 0x4000f, 0x40000, 0, &target) ==
               HPCLANG_RPL_SPAN_UNAVAILABLE);
        assert(target == 0x6f8e);
    }
    image.fail_at = UINT32_MAX;
    put_word(&image, 0, 0, 5);
    assert(!hpclang_rpl_flashptr_table_lookup(&reader, 0x40000, 0x4000f, 0x40000, 0, &target));
    put_word(&image, 0, 2, 5);
    put_word(&image, 5, 0x80000, 5);
    assert(hpclang_rpl_flashptr_table_lookup(&reader, 0x40000, 0x4000f, 0x40000, 0, &target) ==
           HPCLANG_RPL_SPAN_BOUNDS);
    assert(target == 0x6f8e);
    /* This special format must not bypass ordinary ROM-bank identity checks. */
    assert(hpclang_rpl_flashptr_lookup(&reader, 0x40000, 0, 0, &target) ==
           HPCLANG_RPL_SPAN_MALFORMED);
    assert(target == 0x6f8e);
}

static void test_flashptr_resolution(void)
{
    struct image source = {.count = 12, .fail_at = UINT32_MAX};
    struct image table = {.count = 49, .fail_at = UINT32_MAX};
    const struct hpclang_rpl_reader reader = {read_nibble, &source};
    const struct hpclang_rpl_reader mapped = {mapped_nibble, &table};
    put_word(&source, 0, 0x26ac, 5);
    put_word(&source, 5, 6, 3);
    put_word(&source, 8, 1, 4);
    struct hpclang_rpl_flashptr pointer = {99, 99};
    assert(hpclang_rpl_flashptr_decode(&reader, 0, 12, &pointer) == 1);
    assert(pointer.selector == 6 && pointer.index == 1);
    const struct hpclang_rpl_flashptr before = pointer;
    for (unsigned i = 0; i < 12; ++i) {
        assert(hpclang_rpl_flashptr_decode(&reader, 0, i, &pointer) == HPCLANG_RPL_SPAN_BOUNDS);
        source.fail_at = i;
        assert(hpclang_rpl_flashptr_decode(&reader, 0, 12, &pointer) ==
               HPCLANG_RPL_SPAN_UNAVAILABLE);
        assert(!memcmp(&before, &pointer, sizeof pointer));
    }
    source.fail_at = UINT32_MAX;
    put_word(&table, 0, 0x60f, 4);
    put_word(&table, 29, 3, 5);
    put_word(&table, 34, 0x6f8e, 5);
    put_word(&table, 39, 0x4f622, 5);
    put_word(&table, 44, 0, 5);
    uint32_t target = 0xaaaaa;
    assert(hpclang_rpl_flashptr_lookup(&mapped, 0x40000, pointer.selector, pointer.index,
                                       &target) == 1);
    assert(target == 0x4f622);
    pointer.index = 0;
    assert(hpclang_rpl_flashptr_lookup(&mapped, 0x40000, pointer.selector, pointer.index,
                                       &target) == 1);
    assert(target == 0x6f8e);
    pointer.index = 2;
    assert(
        !hpclang_rpl_flashptr_lookup(&mapped, 0x40000, pointer.selector, pointer.index, &target));
    pointer.index = 3;
    assert(
        !hpclang_rpl_flashptr_lookup(&mapped, 0x40000, pointer.selector, pointer.index, &target));
    assert(target == 0x6f8e);
    pointer = before;
    for (unsigned i = 0; i < 49; ++i) {
        if (!(i < 4 || (i >= 29 && i < 34) || (i >= 39 && i < 44)))
            continue;
        table.fail_at = i;
        assert(hpclang_rpl_flashptr_lookup(&mapped, 0x40000, pointer.selector, pointer.index,
                                           &target) == HPCLANG_RPL_SPAN_UNAVAILABLE);
        assert(target == 0x6f8e);
    }
    table.fail_at = UINT32_MAX;
    put_word(&table, 0, 0x6f0, 4);
    assert(hpclang_rpl_flashptr_lookup(&mapped, 0x40000, pointer.selector, pointer.index,
                                       &target) == HPCLANG_RPL_SPAN_MALFORMED);
    put_word(&table, 0, 0x50f, 4);
    assert(hpclang_rpl_flashptr_lookup(&mapped, 0x40000, pointer.selector, pointer.index,
                                       &target) == HPCLANG_RPL_SPAN_MALFORMED);
    put_word(&table, 0, 0x60f, 4);
    put_word(&table, 29, 0xfffff, 5);
    assert(hpclang_rpl_flashptr_lookup(&mapped, 0x40000, pointer.selector, pointer.index,
                                       &target) == HPCLANG_RPL_SPAN_BOUNDS);
    put_word(&table, 29, 3, 5);
    put_word(&table, 39, 0x80000, 5);
    assert(hpclang_rpl_flashptr_lookup(&mapped, 0x40000, pointer.selector, pointer.index,
                                       &target) == HPCLANG_RPL_SPAN_BOUNDS);
    assert(hpclang_rpl_flashptr_lookup(&mapped, 0x7ffff, pointer.selector, pointer.index,
                                       &target) == HPCLANG_RPL_SPAN_BOUNDS);
    pointer.selector = 16;
    assert(hpclang_rpl_flashptr_lookup(&mapped, 0x40000, pointer.selector, pointer.index,
                                       &target) == HPCLANG_RPL_SPAN_UNSUPPORTED);
    assert(target == 0x6f8e);
}

static void test_acptr_resolution(void)
{
    struct image rom = {.count = 125, .fail_at = UINT32_MAX};
    struct image source = {.count = 15, .fail_at = UINT32_MAX};
    const struct hpclang_rpl_reader tables = {read_nibble, &rom};
    const struct hpclang_rpl_reader reader = {read_nibble, &source};
    for (uint32_t i = 0; i < 16; ++i)
        put_word(&rom, i * 7u, 0x12345u + i * i, 5);
    put_word(&rom, 120, 0x45678u, 5);
    put_word(&source, 0, 0x02baau, 5);
    const uint32_t pointers[] = {0x40000u, 0x7327eu, 0x7ffffu};
    struct hpclang_rpl_banked_target target;
    for (uint32_t bank = 0; bank <= 16; ++bank) {
        put_word(&source, 10, bank < 16 ? 0x12345u + bank * bank : 0x45678u, 5);
        for (unsigned i = 0; i < sizeof pointers / sizeof pointers[0]; ++i) {
            put_word(&source, 5, pointers[i], 5);
            assert(hpclang_rpl_acptr_resolve(&reader, 0, 15, &tables, 0, 120, &target) == 1);
            assert(target.bank.kind ==
                   (bank < 16 ? HPCLANG_RPL_BANK_FLASH : HPCLANG_RPL_BANK_ERAM));
            assert(target.bank.index == (bank < 16 ? bank : 0));
            assert(target.offset == pointers[i] - 0x40000u);
            struct bank_observations so = {.image = &source}, ro = {.image = &rom};
            struct hpclang_rpl_banked_target guarded;
            assert(hpclang_rpl_acptr_resolve_guarded(&reader, 0, 15, &tables, 0, 120, &guarded,
                                                     observe_bank, &so, observe_bank, &ro) == 1);
            assert(!memcmp(&guarded, &target, sizeof target));
            assert(so.count == 15 && ro.count == 85);
            for (unsigned at = 0; at < 125; ++at) {
                assert(so.seen[at] == (at < 15));
                assert(ro.seen[at] == (at >= 120 || (at < 112 && at % 7 < 5)));
            }
        }
    }
    const struct hpclang_rpl_banked_target before = target;
    for (unsigned stream = 0; stream < 2; ++stream) {
        struct image *failing = stream ? &rom : &source;
        for (unsigned at = 0; at < (stream ? 125u : 15u); ++at) {
            if (stream && at < 120 && (at >= 112 || at % 7 >= 5))
                continue;
            struct bank_observations so = {.image = &source}, ro = {.image = &rom};
            failing->fail_at = at;
            assert(hpclang_rpl_acptr_resolve_guarded(&reader, 0, 15, &tables, 0, 120, &target,
                                                     observe_bank, &so, observe_bank,
                                                     &ro) == HPCLANG_RPL_SPAN_UNAVAILABLE);
            assert(!memcmp(&target, &before, sizeof target));
            assert(!(stream ? ro.seen[at] : so.seen[at]));
            failing->fail_at = UINT32_MAX;
            uint8_t old = failing->data[at];
            failing->data[at] = 16;
            assert(hpclang_rpl_acptr_resolve_guarded(&reader, 0, 15, &tables, 0, 120, &target,
                                                     observe_bank, &so, observe_bank,
                                                     &ro) == HPCLANG_RPL_SPAN_MALFORMED);
            assert(!memcmp(&target, &before, sizeof target));
            failing->data[at] = old;
        }
    }
    for (unsigned stream = 0; stream < 2; ++stream) {
        for (unsigned stop = 1; stop <= (stream ? 85u : 15u); ++stop) {
            struct bank_observations so = {.image = &source}, ro = {.image = &rom};
            struct bank_observations *failing = stream ? &ro : &so;
            failing->stop = stop;
            assert(hpclang_rpl_acptr_resolve_guarded(&reader, 0, 15, &tables, 0, 120, &target,
                                                     observe_bank, &so, observe_bank, &ro) == -79);
            assert(!memcmp(&target, &before, sizeof target));
            assert(failing->count == stop && (stream || !ro.count));
            failing->positive = 1;
            so.count = ro.count = 0;
            assert(hpclang_rpl_acptr_resolve_guarded(&reader, 0, 15, &tables, 0, 120, &target,
                                                     observe_bank, &so, observe_bank,
                                                     &ro) == HPCLANG_RPL_SPAN_MALFORMED);
            assert(!memcmp(&target, &before, sizeof target));
        }
    }
    for (unsigned limit = 0; limit < 15; ++limit) {
        assert(hpclang_rpl_acptr_resolve(&reader, 0, limit, &tables, 0, 120, &target) ==
               HPCLANG_RPL_SPAN_BOUNDS);
        assert(!memcmp(&target, &before, sizeof target));
    }
    for (unsigned at = 0; at < 15; ++at) {
        source.fail_at = at;
        assert(hpclang_rpl_acptr_resolve(&reader, 0, 15, &tables, 0, 120, &target) ==
               HPCLANG_RPL_SPAN_UNAVAILABLE);
        assert(!memcmp(&target, &before, sizeof target));
    }
    source.fail_at = UINT32_MAX;
    const uint32_t invalid[] = {0, 0x3ffffu, 0x80000u, 0xfffffu};
    for (unsigned i = 0; i < sizeof invalid / sizeof invalid[0]; ++i) {
        put_word(&source, 5, invalid[i], 5);
        assert(hpclang_rpl_acptr_resolve(&reader, 0, 15, &tables, 0, 120, &target) ==
               HPCLANG_RPL_SPAN_BOUNDS);
        assert(!memcmp(&target, &before, sizeof target));
    }
    put_word(&source, 5, 0x50000u, 5);
    put_word(&source, 10, 0x99999u, 5);
    assert(!hpclang_rpl_acptr_resolve(&reader, 0, 15, &tables, 0, 120, &target));
    assert(!memcmp(&target, &before, sizeof target));
    put_word(&source, 10, 0x45678u, 5);
    rom.fail_at = 120;
    assert(hpclang_rpl_acptr_resolve(&reader, 0, 15, &tables, 0, 120, &target) ==
           HPCLANG_RPL_SPAN_UNAVAILABLE);
    assert(!memcmp(&target, &before, sizeof target));
    rom.fail_at = UINT32_MAX;
    put_word(&rom, 0, 0x45678u, 5);
    assert(hpclang_rpl_acptr_resolve(&reader, 0, 15, &tables, 0, 120, &target) ==
           HPCLANG_RPL_SPAN_MALFORMED);
    assert(!memcmp(&target, &before, sizeof target));
    source.data[0] = 16;
    assert(hpclang_rpl_acptr_resolve(&reader, 0, 15, &tables, 0, 120, &target) ==
           HPCLANG_RPL_SPAN_MALFORMED);
    assert(!memcmp(&target, &before, sizeof target));
    put_word(&source, 0, 0x2614u, 5);
    assert(hpclang_rpl_acptr_resolve(&reader, 0, 15, &tables, 0, 120, &target) ==
           HPCLANG_RPL_SPAN_UNSUPPORTED);
    assert(!memcmp(&target, &before, sizeof target));
}

static void test_catalog_rebind(void)
{
    struct image image = {.count = 160, .fail_at = UINT32_MAX};
    struct hpclang_rpl_reader reader = {read_nibble, &image};
    const struct hpclang_rpl_catalog_rebind rebind = {275, 0x22f5a, 0x6fdd4, 0x6fd94};
    put_word(&image, 5, 2, 3);
    put_word(&image, 8, 124, 3);
    put_word(&image, 11, 0x732b2, 5);
    put_word(&image, 16, 0x22f5a, 5);
    put_word(&image, 24, 275, 3);
    put_word(&image, 27, rebind.previous, 5);
    put_word(&image, 32, rebind.bank_switch, 5);
    uint32_t field = 123;
    assert(hpclang_rpl_catalog_rebind_field(&reader, 5, 35, &rebind, &field) == 1);
    assert(field == 27);
    /* Rebuilt catalog at a different RAM address, with reversed record order.
     * The old field still contains plausible data but must never be returned. */
    put_word(&image, 70, 2, 3);
    memcpy(image.data + 73, image.data + 24, 16);
    memcpy(image.data + 89, image.data + 8, 16);
    struct image before = image;
    assert(hpclang_rpl_catalog_rebind_field(&reader, 70, 35, &rebind, &field) == 1);
    assert(field == 76 && !memcmp(&image, &before, sizeof image));
    put_word(&image, 76, rebind.replacement, 5);
    assert(hpclang_rpl_catalog_rebind_field(&reader, 70, 35, &rebind, &field) == 1 && field == 76);
    for (uint32_t at = 70; at < 105; ++at) {
        image.fail_at = at;
        field = 123;
        assert(hpclang_rpl_catalog_rebind_field(&reader, 70, 35, &rebind, &field) ==
               HPCLANG_RPL_SPAN_UNAVAILABLE);
        assert(field == 123);
    }
    image.fail_at = UINT32_MAX;
    put_word(&image, 81, rebind.bank_switch + 1, 5);
    assert(hpclang_rpl_catalog_rebind_field(&reader, 70, 35, &rebind, &field) ==
               HPCLANG_RPL_SPAN_MALFORMED &&
           field == 123);
    put_word(&image, 81, rebind.bank_switch, 5);
    put_word(&image, 76, rebind.previous + 1, 5);
    assert(hpclang_rpl_catalog_rebind_field(&reader, 70, 35, &rebind, &field) ==
               HPCLANG_RPL_SPAN_MALFORMED &&
           field == 123);
    put_word(&image, 76, rebind.previous, 5);
    put_word(&image, 89, 275, 3);
    assert(hpclang_rpl_catalog_rebind_field(&reader, 70, 35, &rebind, &field) ==
               HPCLANG_RPL_SPAN_MALFORMED &&
           field == 123);
    put_word(&image, 89, 124, 3);
    put_word(&image, 73, 100, 3);
    assert(!hpclang_rpl_catalog_rebind_field(&reader, 70, 35, &rebind, &field));
    assert(field == 123);
    put_word(&image, 73, 275, 3);
    const struct hpclang_rpl_catalog_rebind multi = {275, 0x22f5a, 0x12345, 0xabcde};
    for (unsigned mask = 0; mask < 32; ++mask) {
        uint32_t mixed = 0;
        for (unsigned j = 0; j < 5; ++j) {
            uint32_t source = (mask & (1u << j)) ? multi.replacement : multi.previous;
            mixed |= source & (15u << (4 * j));
        }
        put_word(&image, 76, mixed, 5);
        assert(hpclang_rpl_catalog_rebind_field(&reader, 70, 35, &multi, &field) == 1);
        assert(field == 76);
        for (unsigned j = 0; j < 5; ++j) {
            put_word(&image, 76 + j, 0, 1); /* Neither old nor new nibble. */
            field = 123;
            assert(hpclang_rpl_catalog_rebind_field(&reader, 70, 35, &multi, &field) ==
                   HPCLANG_RPL_SPAN_MALFORMED);
            assert(field == 123);
            put_word(&image, 76, mixed, 5);
        }
    }
}

struct geometry_control
{
    unsigned reads, observations, stop, mode;
};
struct geometry_image
{
    uint8_t data[2048];
    struct geometry_control *control;
};

static void geometry_put(struct geometry_image *image, unsigned at, uint32_t value, unsigned width)
{
    for (unsigned i = 0; i < width; ++i)
        image->data[at + i] = (value >> (i * 4u)) & 15u;
}
static int geometry_read(void *context, uint32_t address, uint8_t *value)
{
    struct geometry_image *image = context;
    assert(address < sizeof image->data);
    struct geometry_control *control = image->control;
    *value = image->data[address];
    if (++control->reads == control->stop) {
        if (control->mode == 1)
            return 0;
        if (control->mode == 2)
            *value = 16;
    }
    return 1;
}
static int geometry_observe(void *context, uint32_t address, uint8_t value)
{
    struct geometry_image *image = context;
    assert(image->data[address] == value);
    struct geometry_control *control = image->control;
    if (++control->observations == control->stop && control->mode >= 3)
        return control->mode == 3 ? -71 : 71;
    return 0;
}
static void test_geometry_capture(void)
{
    struct geometry_control control = {0};
    struct geometry_image rom = {.control = &control}, state = {.control = &control};
    geometry_put(&rom, 0x20, 0x20, 8);
    geometry_put(&rom, 0x28, 0x3fe, 8);
    geometry_put(&rom, 0x40, 2, 2);
    geometry_put(&rom, 0x7fc, 64, 2);
    geometry_put(&rom, 0x7fe, 32, 2);
    geometry_put(&state, 0x80, 0x400, 8);
    geometry_put(&state, 0x88, 0x10400, 8);
    struct hpclang_rpl_reader rr = {geometry_read, &rom}, sr = {geometry_read, &state};
    struct hpclang_rpl_rom_bank banks[16], expected[16] = {{0x400, 0x10000}, {0x10400, 0x8000}};
    assert(!hpclang_rpl_rom_bank_capture_guarded(&rr, &sr, 0x10, 0x40, 0x18400, banks,
                                                 geometry_observe, &rom, geometry_observe, &state));
    assert(!memcmp(banks, expected, sizeof banks) && control.reads == 150 &&
           control.observations == 150);
    for (unsigned mode = 1; mode <= 4; ++mode) {
        for (unsigned stop = 1; stop <= 150; ++stop) {
            control = (struct geometry_control){.stop = stop, .mode = mode};
            memset(banks, 0xa5, sizeof banks);
            struct hpclang_rpl_rom_bank before[16];
            memcpy(before, banks, sizeof banks);
            int result = hpclang_rpl_rom_bank_capture_guarded(&rr, &sr, 0x10, 0x40, 0x18400, banks,
                                                              geometry_observe, &rom,
                                                              geometry_observe, &state);
            assert(result == (mode == 1   ? HPCLANG_RPL_SPAN_UNAVAILABLE
                              : mode == 3 ? -71
                                          : HPCLANG_RPL_SPAN_MALFORMED));
            assert(control.reads == stop && !memcmp(banks, before, sizeof banks));
        }
    }
    control = (struct geometry_control){0};
    geometry_put(&state, 0x90, 1, 8); /* Unpopulated bank must have no base. */
    assert(hpclang_rpl_rom_bank_capture_guarded(&rr, &sr, 0x10, 0x40, 0x18400, banks,
                                                geometry_observe, &rom, geometry_observe,
                                                &state) < 0);
    assert(hpclang_rpl_rom_bank_capture_guarded(&rr, &sr, 0x7fff9, 0x40, 0x18400, banks,
                                                geometry_observe, &rom, geometry_observe,
                                                &state) < 0);
    assert(hpclang_rpl_rom_bank_capture_guarded(NULL, &sr, 0x10, 0x40, 0x18400, banks,
                                                geometry_observe, &rom, geometry_observe,
                                                &state) < 0);
}

static void test_registration_plan(void)
{
    struct image port = {.fail_at = UINT32_MAX};
    append(&port, backup);
    uint32_t address = port.count;
    append(&port, library);
    uint32_t terminator = port.count;
    append(&port, "00000");
    struct image catalog = {.count = 35, .fail_at = UINT32_MAX};
    put_word(&catalog, 0, 2, 3);
    put_word(&catalog, 3, 1, 3);
    put_word(&catalog, 19, 200, 3);
    /* Equal numeric addresses in independent mappings must not alias. */
    const struct hpclang_rpl_reader pr = {read_nibble, &port};
    const struct hpclang_rpl_reader cr = {read_nibble, &catalog};
    struct hpclang_rpl_library_registration plan, sentinel;
    memset(&sentinel, 0xa5, sizeof sentinel);
    plan = sentinel;
    assert(hpclang_rpl_library_registration_plan(&pr, 0, port.count, &cr, 0, catalog.count, 123,
                                                 &plan) == 1);
    assert(plan.source.address == address && plan.source.library_number == 123);
    assert(plan.header == address + 16);
    assert(plan.insertion.slot == 19 && plan.insertion.end == 35 && plan.insertion.count == 2);
    struct image saved_port = port, saved_catalog = catalog;
    plan = sentinel;
    assert(hpclang_rpl_library_registration_plan(&pr, 0, port.count, &cr, 0, catalog.count, 124,
                                                 &plan) == 0);
    assert(!memcmp(&plan, &sentinel, sizeof plan));
    put_word(&catalog, 19, 123, 3);
    assert(hpclang_rpl_library_registration_plan(&pr, 0, port.count, &cr, 0, catalog.count, 123,
                                                 &plan) == 2);
    assert(!memcmp(&plan, &sentinel, sizeof plan));
    catalog = saved_catalog;
    /* A found library must not hide a damaged trailing record or catalog. */
    for (unsigned mapping = 0; mapping < 2; ++mapping) {
        struct image *image = mapping ? &catalog : &port;
        for (uint32_t cut = 0; cut < image->count; ++cut) {
            image->fail_at = cut;
            assert(hpclang_rpl_library_registration_plan(&pr, 0, port.count, &cr, 0, catalog.count,
                                                         123, &plan) < 0);
            assert(!memcmp(&plan, &sentinel, sizeof plan));
        }
        image->fail_at = UINT32_MAX;
    }
    port.count = terminator;
    append(&port, library);
    append(&port, "00000");
    assert(hpclang_rpl_library_registration_plan(&pr, 0, port.count, &cr, 0, catalog.count, 123,
                                                 &plan) == HPCLANG_RPL_SPAN_MALFORMED);
    assert(!memcmp(&plan, &sentinel, sizeof plan));
    port = saved_port;
    put_word(&catalog, 19, 0, 3);
    assert(hpclang_rpl_library_registration_plan(&pr, 0, port.count, &cr, 0, catalog.count, 123,
                                                 &plan) == HPCLANG_RPL_SPAN_MALFORMED);
    assert(!memcmp(&plan, &sentinel, sizeof plan));
    catalog = saved_catalog;
    assert(hpclang_rpl_library_registration_plan(&pr, 0, port.count, &cr, 0, catalog.count, 4096,
                                                 &plan) == HPCLANG_RPL_SPAN_MALFORMED);
    assert(!memcmp(&plan, &sentinel, sizeof plan));
    assert(!memcmp(&port, &saved_port, sizeof port));
    assert(!memcmp(&catalog, &saved_catalog, sizeof catalog));
}

static void test_movable_message_library(void)
{
    struct image original = {.fail_at = UINT32_MAX};
    append(&original, "04b2027000108510b7000000f000000000000008e92074000c2a20100001000033000860736c"
                      "616e67602c696262716279702d6563737167656f17d");
    const struct hpclang_rpl_port_entry entry = {.span = original.count, .name_length = 1};
    struct image image = original;
    const struct hpclang_rpl_reader reader = {read_nibble, &image};
    assert(hpclang_rpl_library_data_movable(&reader, &entry) == 1);
    /* Insert an empty message ahead of the existing one, keeping both length
     * words and the record CRC consistent with the larger array. */
    memmove(image.data + 69, image.data + 64, image.count - 64);
    image.count += 5;
    put_word(&image, 5, image.count - 5, 5);
    put_word(&image, 44, image.count - 48, 5);
    put_word(&image, 59, 2, 5);
    put_word(&image, 64, 5, 5);
    seal_library(&image);
    struct hpclang_rpl_port_cursor cursor = {.end = image.count};
    struct hpclang_rpl_port_entry expanded;
    assert(hpclang_rpl_port_next(&reader, &cursor, &expanded) == 1);
    assert(hpclang_rpl_library_data_movable(&reader, &expanded) == 1);
    /* A message table and an empty configuration can coexist. The config
     * offset must lead to exactly the two program words before the CRC. */
    const unsigned config = image.count - 4;
    image.count += 10;
    put_word(&image, 5, image.count - 5, 5);
    put_word(&image, 34, config - 34, 5);
    put_word(&image, config, 0x2d9d, 5);
    put_word(&image, config + 5, 0x312b, 5);
    seal_library(&image);
    cursor = (struct hpclang_rpl_port_cursor){.end = image.count};
    assert(hpclang_rpl_port_next(&reader, &cursor, &expanded) == 1);
    assert(hpclang_rpl_library_data_movable(&reader, &expanded) == 1);
    for (unsigned n = config; n < config + 10; ++n) {
        image.fail_at = n;
        assert(hpclang_rpl_library_data_movable(&reader, &expanded) ==
               HPCLANG_RPL_SPAN_UNAVAILABLE);
        image.fail_at = UINT32_MAX;
        image.data[n] ^= 1;
        seal_library(&image);
        assert(!hpclang_rpl_library_data_movable(&reader, &expanded));
        image.data[n] ^= 1;
    }
    put_word(&image, 34, config - 33, 5);
    seal_library(&image);
    assert(!hpclang_rpl_library_data_movable(&reader, &expanded));
    /* A character and string with payload bytes resembling SEMI are inline. */
    put_word(&image, 34, config - 34, 5);
    image.count += 23;
    assert(image.count <= sizeof image.data);
    put_word(&image, 5, image.count - 5, 5);
    put_word(&image, config + 5, 0x29bf, 5);
    put_word(&image, config + 10, 'A', 2);
    put_word(&image, config + 12, 0x2a2c, 5);
    put_word(&image, config + 17, 11, 5);
    put_word(&image, config + 22, 0x312b, 6);
    put_word(&image, config + 28, 0x312b, 5);
    seal_library(&image);
    cursor = (struct hpclang_rpl_port_cursor){.end = image.count};
    assert(hpclang_rpl_port_next(&reader, &cursor, &expanded) == 1);
    assert(hpclang_rpl_library_data_movable(&reader, &expanded) == 1);
    put_word(&image, config + 17, 12, 5);
    assert(!hpclang_rpl_library_data_movable(&reader, &expanded));
    put_word(&image, config + 17, 20, 5);
    assert(!hpclang_rpl_library_data_movable(&reader, &expanded));
    put_word(&image, config + 5, 0x2baa, 5);
    assert(!hpclang_rpl_library_data_movable(&reader, &expanded));
    /* All four fixed numeric formats occupy inline nibbles, even when the
     * mantissa resembles a return word. A truncated operand must not fit. */
    const struct
    {
        uint32_t type, span;
    } numeric[] = {{0x2933, 21}, {0x2955, 26}, {0x2977, 37}, {0x299d, 47}};
    for (unsigned i = 0; i < sizeof numeric / sizeof numeric[0]; ++i) {
        image = (struct image){.fail_at = UINT32_MAX};
        append(&image, library);
        unsigned start = image.count - 4;
        image.count += numeric[i].span + 10;
        put_word(&image, 5, image.count - 5, 5);
        put_word(&image, 34, start - 34, 5);
        put_word(&image, start, 0x2d9d, 5);
        put_word(&image, start + 5, numeric[i].type, 5);
        put_word(&image, start + 10, 0x312b, 5);
        put_word(&image, start + 5 + numeric[i].span, 0x312b, 5);
        seal_library(&image);
        cursor = (struct hpclang_rpl_port_cursor){.end = image.count};
        assert(hpclang_rpl_port_next(&reader, &cursor, &expanded) == 1);
        assert(hpclang_rpl_library_data_movable(&reader, &expanded) == 1);
        image.count -= 6;
        put_word(&image, 5, image.count - 5, 5);
        seal_library(&image);
        cursor = (struct hpclang_rpl_port_cursor){.end = image.count};
        assert(hpclang_rpl_port_next(&reader, &cursor, &expanded) == 1);
        assert(!hpclang_rpl_library_data_movable(&reader, &expanded));
    }
    /* Hash, message offset, links, config, array prologue/extent, element
     * type, dimension, element count, and embedded string length. */
    const unsigned fields[] = {19, 24, 29, 34, 39, 44, 49, 54, 59, 64};
    for (unsigned i = 0; i < sizeof fields / sizeof fields[0]; ++i) {
        image = original;
        image.data[fields[i]] ^= 1;
        seal_library(&image);
        assert(hpclang_rpl_library_data_movable(&reader, &entry) == 0);
        image = original;
        image.fail_at = fields[i];
        assert(hpclang_rpl_library_data_movable(&reader, &entry) == HPCLANG_RPL_SPAN_UNAVAILABLE);
    }
}

int main(void)
{
    test_movable_message_library();
    test_registration_plan();
    test_geometry_capture();
    test_catalog_rebind();
    test_catalog_insertion();
    test_stock_directory_overlap();
    test_catalog_removal();
    test_home_attachment();
    test_home_cache_overlap();
    test_acptr_resolution();
    test_flashptr_resolution();
    test_flashptr_bank();
    test_flashptr_special_table();
    test_bank_lookup();
    test_library_command_resolution();
    test_library_attachment_targets();
    test_library_configuration();
    test_guarded_configuration();
    test_rom_bank_layout();
    test_library_catalog_lookup();
    test_catalog_traversal();
    test_port_containment();
    test_library_references();
    test_flash();
    /* Owned synthetic library 123, title X, empty table offsets. The backup is
     * the Stock-generated PORTZERO fixture. Adjacency catches CRC over-counting. */
    struct image image = {.fail_at = UINT32_MAX};
    append(&image, library);
    append(&image, backup);
    append(&image, "00000");
    struct hpclang_rpl_reader reader = {read_nibble, &image};
    struct hpclang_rpl_port_cursor cursor = {.end = image.count};
    struct hpclang_rpl_port_entry entry;
    assert(hpclang_rpl_port_next(&reader, &cursor, &entry) == 1);
    assert(entry.address == 0 && entry.span == 43 && entry.value_span == 43);
    assert(entry.library_number == 123 && entry.name_length == 1 && entry.name[0] == 'X');
    assert(cursor.address == 43);
    assert(hpclang_rpl_port_next(&reader, &cursor, &entry) == 1);
    assert(entry.address == 43 && entry.span == 54 && entry.value_span == 14);
    assert(entry.name_length == 8 && memcmp(entry.name, "PORTZERO", 8) == 0);
    struct hpclang_rpl_port_entry saved = entry;
    assert(hpclang_rpl_port_next(&reader, &cursor, &entry) == 0);
    assert(hpclang_rpl_port_next(&reader, &cursor, &entry) == 0);
    assert(memcmp(&entry, &saved, sizeof(entry)) == 0);

    /* Truncation, unreadable data and corrupt metadata/CRC must not advance. */
    for (uint32_t end = 0; end < 43; ++end) {
        cursor = (struct hpclang_rpl_port_cursor){.end = end};
        struct hpclang_rpl_port_cursor before = cursor;
        assert(hpclang_rpl_port_next(&reader, &cursor, &entry) < 0);
        assert(memcmp(&cursor, &before, sizeof(cursor)) == 0);
        assert(memcmp(&entry, &saved, sizeof(entry)) == 0);
    }
    cursor = (struct hpclang_rpl_port_cursor){.end = image.count};
    image.fail_at = 17;
    assert(hpclang_rpl_port_next(&reader, &cursor, &entry) == HPCLANG_RPL_SPAN_UNAVAILABLE);
    image.fail_at = UINT32_MAX;
    const uint32_t corrupt[] = {10, 14, 17, 30, 42};
    for (uint32_t i = 0; i < sizeof(corrupt) / sizeof(corrupt[0]); ++i) {
        image.data[corrupt[i]] ^= 1;
        assert(hpclang_rpl_port_next(&reader, &cursor, &entry) == HPCLANG_RPL_SPAN_MALFORMED);
        assert(cursor.address == 0 && cursor.finished == 0);
        image.data[corrupt[i]] ^= 1;
    }
    cursor.address = image.count - 4;
    assert(hpclang_rpl_port_next(&reader, &cursor, &entry) == HPCLANG_RPL_SPAN_BOUNDS);
    cursor.address = UINT32_MAX;
    assert(hpclang_rpl_port_next(&reader, &cursor, &entry) == HPCLANG_RPL_SPAN_BOUNDS);
    return 0;
}
