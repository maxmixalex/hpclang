#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <hpclang/bootstrap.h>

#include "object-snapshot.h"
#include "rpl-mutation.h"
#include "rpl-recovery-reservation.h"
#include "rpl-reference.h"
#include "rpl-object-store.h"
#include "rpl-port-mutation.h"
#include "rpl-port.h"
#include "rpl-backup.h"
#include "rpl-stock-memory.h"
#include "rpl-toolbox.h"
#include "stage-stack.h"

enum
{
    NIBBLES = 0x100000u,
    TEMPTOP = 0x806eeu,
    RSKTOP = 0x806f3u,
    DSKTOP = 0x806f8u,
    EDITLINE = 0x806fdu,
    USEROB = 0x80711u,
    CONTEXT = 0x8071bu,
    TEMPENV = 0x80702u,
    TOUCHTAB = 0x8070cu,
    FSTVGERPTR = 0x8072fu,
    AVMEM = 0x80e9bu,
    DORRP = 0x02a96u
};

static uint8_t memory[NIBBLES];
static uint32_t rejected_read;
static uint32_t writes;
static uint32_t watched_field, watched_writes;
static uint32_t rejected_write, rejected_commit_read;
static uint32_t write_trace[8192];

const struct hpclang_boot_info *hpclang_boot_info(void)
{
    return NULL;
}

#ifdef HPCLANG_TEST_WRAP_ALLOC
void *__real_malloc(size_t size);
void __real_free(void *pointer);
static int track_allocation, reject_allocation;
static unsigned allocation_attempts, allocation_frees;
static void *tracked_allocation;

void *__wrap_malloc(size_t size)
{
    if (track_allocation) {
        ++allocation_attempts;
        if (reject_allocation)
            return NULL;
    }
    void *pointer = __real_malloc(size);
    if (track_allocation)
        tracked_allocation = pointer;
    return pointer;
}

void __wrap_free(void *pointer)
{
    if (pointer && pointer == tracked_allocation) {
        ++allocation_frees;
        tracked_allocation = NULL;
    }
    __real_free(pointer);
}
#endif

static int read_nibble(void *context, uint32_t address, uint8_t *value)
{
    (void)context;
    if (value == NULL || address >= NIBBLES || address == rejected_read ||
        (writes && address == rejected_commit_read))
        return 0;
    *value = memory[address] & 0x0fu;
    return 1;
}

static int write_nibble(void *context, uint32_t address, uint8_t value)
{
    (void)context;
    if (address >= NIBBLES || value > 0x0fu || writes == rejected_write)
        return 0;
    memory[address] = value;
    if (writes < sizeof write_trace / sizeof write_trace[0])
        write_trace[writes] = address;
    ++writes;
    if (address == watched_field)
        ++watched_writes;
    return 1;
}

static void put_word(uint32_t address, uint32_t nibbles, uint32_t value)
{
    assert(address + nibbles <= NIBBLES);
    for (uint32_t i = 0u; i < nibbles; ++i)
        memory[address + i] = (uint8_t)((value >> (i * 4u)) & 0x0fu);
}

static uint32_t get_word(uint32_t address, uint32_t nibbles)
{
    assert(address + nibbles <= NIBBLES);
    uint32_t value = 0u;
    for (uint32_t i = 0u; i < nibbles; ++i)
        value |= (uint32_t)memory[address + i] << (i * 4u);
    return value;
}

static struct hpclang_object *make_string1(uint8_t ch)
{
    struct hpclang_object *object = malloc(sizeof(*object) + 6u);
    assert(object != NULL);
    object->kind = HPCLANG_OBJECT_STRING;
    object->nibble_count = 12u;
    object->native_prologue = 0x02a2cu;
    memset(object->data, 0, 6u);

    const uint32_t prologue = 0x02a2cu;
    for (uint32_t i = 0u; i < 5u; ++i) {
        uint8_t nibble = (uint8_t)((prologue >> (i * 4u)) & 0x0fu);
        if ((i & 1u) == 0u)
            object->data[i >> 1] = nibble;
        else
            object->data[i >> 1] |= (uint8_t)(nibble << 4);
    }

    /* DOCSTR length counts [length field + payload], excluding prologue. */
    const uint32_t length = 7u;
    for (uint32_t i = 0u; i < 5u; ++i) {
        uint32_t nibble_index = 5u + i;
        uint8_t nibble = (uint8_t)((length >> (i * 4u)) & 0x0fu);
        if ((nibble_index & 1u) == 0u)
            object->data[nibble_index >> 1] |= nibble;
        else
            object->data[nibble_index >> 1] |= (uint8_t)(nibble << 4);
    }

    object->data[5] = (uint8_t)((ch & 0x0fu) | (uint8_t)(ch & 0xf0u));
    return object;
}

static struct hpclang_object *make_char(uint8_t ch)
{
    struct hpclang_object *object = malloc(sizeof(*object) + 4u);
    assert(object != NULL);
    object->kind = HPCLANG_OBJECT_CHARACTER;
    object->nibble_count = 7u;
    object->native_prologue = 0x029bfu;
    memset(object->data, 0, 4u);

    const uint32_t prologue = 0x029bfu;
    for (uint32_t i = 0u; i < 5u; ++i) {
        uint8_t nibble = (uint8_t)((prologue >> (i * 4u)) & 0x0fu);
        if ((i & 1u) == 0u)
            object->data[i >> 1] = nibble;
        else
            object->data[i >> 1] |= (uint8_t)(nibble << 4);
    }
    object->data[2] |= (uint8_t)((ch & 0x0fu) << 4);
    object->data[3] = (uint8_t)(ch >> 4);
    return object;
}

static struct hpclang_rpl_mutation_io setup(uint32_t depth)
{
    memset(memory, 0, sizeof(memory));
    rejected_read = UINT32_MAX;
    rejected_write = rejected_commit_read = UINT32_MAX;
    writes = 0;

    const uint32_t ttop = 0x84000u;
    const uint32_t rstk = 0x85000u;
    const uint32_t dstk = 0x90000u;

    put_word(TEMPTOP, 5u, ttop);
    put_word(RSKTOP, 5u, rstk);
    put_word(DSKTOP, 5u, dstk);
    put_word(EDITLINE, 5u, dstk + (depth + 1u) * 5u);
    put_word(AVMEM, 5u, (dstk - rstk) / 5u);

    for (uint32_t i = ttop; i < rstk; ++i)
        memory[i] = (uint8_t)(i & 0x0fu);

    /* A zero return-stack sentinel keeps reference scanning structurally valid. */
    put_word(rstk - 5u, 5u, 0u);

    for (uint32_t level = 0u; level < depth; ++level)
        put_word(dstk + level * 5u, 5u, 0x82000u + level * 0x20u);

    const struct hpclang_rpl_mutation_io io = {
        .read_nibble = read_nibble,
        .write_nibble = write_nibble,
        .context = NULL,
        .temp_limit = 0x86000u,
        .user_limit = 0x88000u,
        .stack_reserve_nibbles = 0u,
    };
    return io;
}

static void assert_char_at(uint32_t address, uint8_t ch)
{
    assert(get_word(address, 5u) == 0x029bfu);
    assert(get_word(address + 5u, 2u) == ch);
}

static uint32_t prepare_named_char(uint8_t value)
{
    const uint32_t home = 0x92000u;
    const uint32_t chain = home + 8u;
    const uint32_t link = chain + 5u;
    const uint32_t item = link + 5u;
    const uint32_t object = item + 6u;

    put_word(USEROB, 5u, home);
    put_word(CONTEXT, 5u, home);
    put_word(home, 5u, DORRP);
    put_word(home + 5u, 3u, 0u);
    put_word(chain, 5u, item - chain);
    put_word(link, 5u, 0u);
    put_word(item, 2u, 1u);
    put_word(item + 2u, 2u, (uint32_t)'A');
    put_word(item + 4u, 2u, 1u);
    put_word(object, 5u, 0x029bfu);
    put_word(object + 5u, 2u, value);
    return object;
}

struct named_pair
{
    uint32_t home;
    uint32_t chain;
    uint32_t link_a;
    uint32_t item_a;
    uint32_t object_a;
    uint32_t link_b;
    uint32_t item_b;
    uint32_t object_b;
};

static struct named_pair prepare_two_named_chars(void)
{
    const struct named_pair pair = {
        .home = 0x92000u,
        .chain = 0x92008u,
        .link_b = 0x9200du,
        .item_b = 0x92012u,
        .object_b = 0x92018u,
        .link_a = 0x9201fu,
        .item_a = 0x92024u,
        .object_a = 0x9202au,
    };

    put_word(USEROB, 5u, pair.home);
    put_word(CONTEXT, 5u, pair.home);
    put_word(pair.home, 5u, DORRP);
    put_word(pair.home + 5u, 3u, 0u);

    put_word(pair.chain, 5u, pair.item_a - pair.chain);

    put_word(pair.link_b, 5u, 0u);
    put_word(pair.item_b, 2u, 1u);
    put_word(pair.item_b + 2u, 2u, (uint32_t)'B');
    put_word(pair.item_b + 4u, 2u, 1u);
    put_word(pair.object_b, 5u, 0x029bfu);
    put_word(pair.object_b + 5u, 2u, (uint32_t)'B');

    put_word(pair.link_a, 5u, pair.link_a - pair.item_b);
    put_word(pair.item_a, 2u, 1u);
    put_word(pair.item_a + 2u, 2u, (uint32_t)'A');
    put_word(pair.item_a + 4u, 2u, 1u);
    put_word(pair.object_a, 5u, 0x029bfu);
    put_word(pair.object_a + 5u, 2u, (uint32_t)'A');

    return pair;
}

static void test_userob_shift_roundtrip(void)
{
    struct hpclang_rpl_mutation_io io = setup(1u);
    struct named_pair pair = prepare_two_named_chars();

    uint32_t native_moving = pair.object_b;
    uint32_t native_fixed = pair.object_a;
    uint32_t *native_roots[] = {&native_moving, &native_fixed};
    io.native_roots = native_roots;
    io.native_root_count = 2u;

    uint32_t old_dstk = get_word(DSKTOP, 5u);
    uint32_t old_avmem = get_word(AVMEM, 5u);
    put_word(old_dstk, 5u, pair.object_b);

    /*
     * B ends exactly where A's backward-link word begins. Opening five
     * nibbles before that boundary requires two independent relative-link
     * corrections: HOME-chain->A and A-link->B.
     */
    assert(pair.object_b + 7u == pair.link_a);
    assert(hpclang_rpl_mutation_userob_shift_before(&io, pair.link_a, 5) ==
           HPCLANG_RPL_MUTATION_OK);

    assert(native_moving == pair.object_b - 5u);
    assert(native_fixed == pair.object_a);
    assert(get_word(DSKTOP, 5u) == old_dstk - 5u);
    assert(get_word(AVMEM, 5u) == old_avmem - 1u);
    assert(get_word(USEROB, 5u) == pair.home - 5u);
    assert(get_word(CONTEXT, 5u) == pair.home - 5u);
    assert(get_word(old_dstk - 5u, 5u) == pair.object_b - 5u);

    uint32_t moved_chain = pair.chain - 5u;
    assert(get_word(moved_chain, 5u) == pair.item_a - moved_chain);
    assert(get_word(pair.link_a, 5u) == pair.link_a - (pair.item_b - 5u));
    assert_char_at(pair.object_b - 5u, 'B');
    assert_char_at(pair.object_a, 'A');

    /*
     * The opened five-nibble interval is deliberately left to the higher
     * named-store operation. Closing that untouched interval must restore the
     * exact original geometry and pointer values.
     */
    assert(hpclang_rpl_mutation_userob_shift_before(&io, pair.link_a, -5) ==
           HPCLANG_RPL_MUTATION_OK);

    assert(native_moving == pair.object_b);
    assert(native_fixed == pair.object_a);
    assert(get_word(DSKTOP, 5u) == old_dstk);
    assert(get_word(AVMEM, 5u) == old_avmem);
    assert(get_word(USEROB, 5u) == pair.home);
    assert(get_word(CONTEXT, 5u) == pair.home);
    assert(get_word(old_dstk, 5u) == pair.object_b);
    assert(get_word(pair.chain, 5u) == pair.item_a - pair.chain);
    assert(get_word(pair.link_a, 5u) == pair.link_a - pair.item_b);
    assert_char_at(pair.object_b, 'B');
    assert_char_at(pair.object_a, 'A');
}

static void test_userob_shift_rejects_removed_reference(void)
{
    struct hpclang_rpl_mutation_io io = setup(1u);
    struct named_pair pair = prepare_two_named_chars();

    uint32_t old_dstk = get_word(DSKTOP, 5u);
    uint32_t old_avmem = get_word(AVMEM, 5u);
    uint32_t old_home = get_word(USEROB, 5u);
    uint32_t old_chain = get_word(pair.chain, 5u);
    uint32_t old_link = get_word(pair.link_a, 5u);

    put_word(old_dstk, 5u, pair.link_a - 1u);
    assert(hpclang_rpl_mutation_userob_shift_before(&io, pair.link_a, -2) ==
           HPCLANG_RPL_MUTATION_BUSY);

    /* An ARM-held launcher root must veto the same removal even when the
       ordinary data-stack reference points elsewhere. */
    put_word(old_dstk, 5u, pair.object_a);
    uint32_t native_root = pair.link_a - 1u;
    uint32_t *native_roots[] = {&native_root};
    io.native_roots = native_roots;
    io.native_root_count = 1u;
    assert(hpclang_rpl_mutation_userob_shift_before(&io, pair.link_a, -2) ==
           HPCLANG_RPL_MUTATION_BUSY);
    assert(native_root == pair.link_a - 1u);

    assert(get_word(DSKTOP, 5u) == old_dstk);
    assert(get_word(AVMEM, 5u) == old_avmem);
    assert(get_word(USEROB, 5u) == old_home);
    assert(get_word(pair.chain, 5u) == old_chain);
    assert(get_word(pair.link_a, 5u) == old_link);
}

static void test_retained_reference_does_not_hide_invalid_root(void)
{
    struct hpclang_rpl_mutation_io io = setup(1u);
    struct named_pair pair = prepare_two_named_chars();
    uint32_t retained = pair.object_b;
    uint32_t *roots[] = {&retained, NULL};
    io.native_roots = roots;
    io.native_root_count = 2u;
    uint8_t *before = malloc(sizeof(memory));
    assert(before != NULL);
    memcpy(before, memory, sizeof(memory));
    struct hpclang_object *value = make_string1('X');
    retained = pair.link_a - 1u;
    assert(hpclang_rpl_mutation_userob_shift_before(&io, pair.link_a, -2) ==
           HPCLANG_RPL_MUTATION_MALFORMED);
    retained = pair.object_b;
    assert(hpclang_rpl_mutation_store_replace(&io, pair.home, (const uint8_t *)"B", 1u, value) ==
           HPCLANG_RPL_MUTATION_MALFORMED);
    assert(hpclang_rpl_mutation_store_remove(&io, pair.home, (const uint8_t *)"B", 1u) ==
           HPCLANG_RPL_MUTATION_MALFORMED);
    assert(memcmp(before, memory, sizeof(memory)) == 0);
    assert(retained == pair.object_b);
    free(value);
    free(before);
}

static void test_userob_shift_nospace_is_non_mutating(void)
{
    struct hpclang_rpl_mutation_io io = setup(1u);
    struct named_pair pair = prepare_two_named_chars();

    uint32_t old_dstk = get_word(DSKTOP, 5u);
    uint32_t old_avmem = get_word(AVMEM, 5u);
    uint32_t old_home = get_word(USEROB, 5u);
    uint32_t old_chain = get_word(pair.chain, 5u);
    io.user_limit = old_dstk - 4u;

    assert(hpclang_rpl_mutation_userob_shift_before(&io, pair.link_a, 5) ==
           HPCLANG_RPL_MUTATION_NOSPACE);
    assert(get_word(DSKTOP, 5u) == old_dstk);
    assert(get_word(AVMEM, 5u) == old_avmem);
    assert(get_word(USEROB, 5u) == old_home);
    assert(get_word(pair.chain, 5u) == old_chain);
}

static void test_named_remove_oldest_preserves_reference(void)
{
    struct hpclang_rpl_mutation_io io = setup(1u);
    struct named_pair pair = prepare_two_named_chars();

    const uint32_t old_dstk = get_word(DSKTOP, 5u);
    put_word(old_dstk, 5u, pair.object_b);

    assert(hpclang_rpl_mutation_store_remove(&io, pair.home, (const uint8_t *)"B", 1u) ==
           HPCLANG_RPL_MUTATION_OK);

    const struct hpclang_rpl_reader reader = {
        .read_nibble = read_nibble,
        .context = NULL,
    };
    uint32_t new_home = get_word(USEROB, 5u);
    struct hpclang_rpl_directory_entry_view entry;
    assert(hpclang_rpl_directory_find(&reader, new_home, (const uint8_t *)"B", 1u, &entry) ==
           HPCLANG_RPL_STORE_NOT_FOUND);
    assert(hpclang_rpl_directory_find(&reader, new_home, (const uint8_t *)"A", 1u, &entry) ==
           HPCLANG_RPL_STORE_OK);
    assert_char_at(entry.object_address, 'A');

    const uint32_t removed_nibbles = (pair.object_b + 7u) - pair.link_b;
    const uint32_t new_dstk = old_dstk + removed_nibbles;
    assert(get_word(DSKTOP, 5u) == new_dstk);

    uint32_t preserved = get_word(new_dstk, 5u);
    assert(preserved != pair.object_b);
    assert_char_at(preserved, 'B');
}

/* One nested directory, with both ARM-held and Stock stack references. */
static void test_nested_mutation_preserves_context_and_references(void)
{
    struct hpclang_rpl_mutation_io io = setup(1u);
    struct named_pair pair = prepare_two_named_chars();
    const uint32_t home = pair.home;
    const uint32_t child = home + 24u;
    memmove(memory + child, memory + home, pair.object_a + 7u - home);
    memset(memory + home, 0, 24u);
    put_word(home, 5u, DORRP);
    put_word(home + 8u, 5u, 10u);
    put_word(home + 18u, 2u, 1u);
    put_word(home + 20u, 2u, 'D');
    put_word(home + 22u, 2u, 1u);
    put_word(CONTEXT, 5u, child);
    uint32_t retained = pair.object_b + 24u;
    uint32_t *roots[] = {&retained};
    io.native_roots = roots;
    io.native_root_count = 1u;
    put_word(get_word(DSKTOP, 5u), 5u, retained);
    const struct hpclang_rpl_reader reader = {.read_nibble = read_nibble};
    struct hpclang_rpl_directory_entry_view entry;
    struct hpclang_object *value = make_string1('X');

    assert(hpclang_rpl_mutation_store_remove(&io, child, (const uint8_t *)"B", 1u) ==
           HPCLANG_RPL_MUTATION_OK);
    assert_char_at(retained, 'B');
    assert(get_word(get_word(DSKTOP, 5u), 5u) == retained);

    for (unsigned step = 0u; step < 3u; ++step) {
        uint32_t current = get_word(CONTEXT, 5u);
        uint8_t path[8];
        uint32_t size = 0u, count = 0u;
        assert(hpclang_rpl_directory_path_to(&reader, current, path, sizeof(path), &size, &count) ==
               HPCLANG_RPL_STORE_OK);
        assert(count == 1u && size == 2u && path[0] == 1u && path[1] == 'D');
        assert(hpclang_rpl_directory_find(&reader, get_word(USEROB, 5u), (const uint8_t *)"D", 1u,
                                          &entry) == HPCLANG_RPL_STORE_OK);
        assert(entry.object_address == current);
        assert(hpclang_rpl_directory_find(&reader, current, (const uint8_t *)"B", 1u, &entry) ==
               HPCLANG_RPL_STORE_NOT_FOUND);
        if (step == 0u)
            assert(hpclang_rpl_mutation_store_replace(&io, current, (const uint8_t *)"A", 1u,
                                                      value) == HPCLANG_RPL_MUTATION_OK);
        else if (step == 1u)
            assert(hpclang_rpl_mutation_store_create(&io, current, (const uint8_t *)"C", 1u,
                                                     value) == HPCLANG_RPL_MUTATION_OK);
        else
            assert(hpclang_rpl_mutation_store_remove(&io, current, (const uint8_t *)"C", 1u) ==
                   HPCLANG_RPL_MUTATION_OK);
        assert_char_at(retained, 'B');
        assert(get_word(get_word(DSKTOP, 5u), 5u) == retained);
    }
    assert(hpclang_rpl_directory_find(&reader, get_word(CONTEXT, 5u), (const uint8_t *)"C", 1u,
                                      &entry) == HPCLANG_RPL_STORE_NOT_FOUND);
    assert(hpclang_rpl_directory_find(&reader, get_word(CONTEXT, 5u), (const uint8_t *)"A", 1u,
                                      &entry) == HPCLANG_RPL_STORE_OK);
    assert(get_word(entry.object_address, 5u) == 0x02a2cu);
    assert(get_word(entry.object_address + 10u, 2u) == 'X');
    free(value);
}

/* HPGCC3 sat3_dir.c __sat3_fixptrs2: exercise each root family, including
 * tables whose own
 * storage moves during TEMPOB preservation. */
static void prepare_reference_tables(const struct named_pair *pair)
{
    put_word(get_word(DSKTOP, 5u), 5u, pair->object_b);
    put_word(0x84ffbu, 5u, pair->object_b);
    put_word(0x84ff6u, 5u, 0u);
    memset(memory + 0x84400u, 0, 0x300u);
    put_word(TEMPENV, 5u, 0x84400u);
    put_word(0x84400u, 5u, 25u);
    put_word(0x8440au, 5u, pair->object_b);
    put_word(0x8440fu, 5u, pair->object_b + 5u);
    put_word(TOUCHTAB, 5u, 0x84500u);
    put_word(0x84503u, 5u, pair->object_b);
    put_word(0x84508u, 5u, pair->object_a);
    put_word(FSTVGERPTR, 5u, 0x84600u);
    put_word(0x84600u, 5u, 0x12345u); /* header is not a pointer cell */
    put_word(0x8460fu, 5u, 2u);
    put_word(0x84623u, 5u, pair->object_b);
    put_word(0x8463cu, 5u, pair->object_b + 5u);
    put_word(0x84641u, 5u, pair->object_a);
    put_word(0x80734u, 5u, pair->object_b);
}

static void test_all_reference_families_survive_preservation(void)
{
    for (uint32_t remove = 0; remove < 2; ++remove) {
        struct hpclang_rpl_mutation_io io = setup(1u);
        struct named_pair pair = prepare_two_named_chars();
        prepare_reference_tables(&pair);
        uint32_t native = pair.object_b;
        uint32_t *roots[] = {&native};
        io.native_roots = roots;
        io.native_root_count = 1u;
        struct hpclang_object *value = make_string1('X');
        int result =
            remove ? hpclang_rpl_mutation_store_remove(&io, pair.home, (const uint8_t *)"B", 1u)
                   : hpclang_rpl_mutation_store_replace(&io, pair.home, (const uint8_t *)"B", 1u,
                                                        value);
        assert(result == HPCLANG_RPL_MUTATION_OK);
        const uint32_t preserved = 0x84001u;
        const uint32_t delta = 13u; /* seven-nibble CHAR plus TEMP block overhead */
        assert(native == preserved);
        assert_char_at(preserved, 'B');
        assert(get_word(get_word(DSKTOP, 5u), 5u) == preserved);
        assert(get_word(0x84ffbu + delta, 5u) == preserved);
        assert(get_word(TEMPENV, 5u) == 0x84400u + delta);
        assert(get_word(0x8440au + delta, 5u) == preserved);
        assert(get_word(0x8440fu + delta, 5u) == preserved + 5u);
        assert(get_word(TOUCHTAB, 5u) == 0x84500u + delta);
        assert(get_word(0x84503u + delta, 5u) == preserved);
        assert(get_word(0x84508u + delta, 5u) == pair.object_a);
        assert(get_word(FSTVGERPTR, 5u) == 0x84600u + delta);
        assert(get_word(0x84600u + delta, 5u) == 0x12345u);
        assert(get_word(0x84623u + delta, 5u) == preserved);
        assert(get_word(0x8463cu + delta, 5u) == preserved + 5u);
        assert(get_word(0x84641u + delta, 5u) == pair.object_a);
        assert(get_word(0x80734u, 5u) == preserved);
        hpclang_object_release(value);
    }
}

static void test_reference_preflight_rejects_before_writing(void)
{
    for (uint32_t fault = 0; fault < 4; ++fault) {
        struct hpclang_rpl_mutation_io io = setup(1u);
        struct named_pair pair = prepare_two_named_chars();
        prepare_reference_tables(&pair);
        int expected = HPCLANG_RPL_MUTATION_MALFORMED;
        switch (fault) {
        case 0:
            put_word(0x84400u, 5u, 0xfffffu);
            break;
        case 1:
            put_word(TOUCHTAB, 5u, NIBBLES - 2u);
            break;
        case 2:
            put_word(0x8460fu, 5u, 257u);
            break;
        default:
            rejected_read = 0x84646u; /* late terminator after several retained roots */
            expected = HPCLANG_RPL_MUTATION_IO;
            break;
        }
        uint8_t *before = malloc(sizeof(memory));
        assert(before != NULL);
        memcpy(before, memory, sizeof(memory));
        struct hpclang_object *value = make_string1('X');
        assert(hpclang_rpl_mutation_store_replace(&io, pair.home, (const uint8_t *)"B", 1u,
                                                  value) == expected);
        assert(hpclang_rpl_mutation_store_remove(&io, pair.home, (const uint8_t *)"B", 1u) ==
               expected);
        assert(hpclang_rpl_mutation_store_create(&io, pair.home, (const uint8_t *)"C", 1u, value) ==
               expected);
        assert(writes == 0u);
        assert(memcmp(before, memory, sizeof(memory)) == 0);
        free(before);
        hpclang_object_release(value);
    }
}

static void test_impossible_free_memory_is_rejected(void)
{
    for (uint32_t large = 0; large < 2; ++large) {
        struct hpclang_rpl_mutation_io io = setup(1u);
        struct named_pair pair = prepare_two_named_chars();
        uint32_t cells = (get_word(DSKTOP, 5u) - get_word(RSKTOP, 5u)) / 5u;
        put_word(AVMEM, 5u, large ? 0xfffffu : cells + 1u);
        uint8_t *before = malloc(sizeof(memory));
        assert(before != NULL);
        memcpy(before, memory, sizeof(memory));
        struct hpclang_object *value = make_string1('X');
        assert(hpclang_rpl_mutation_store_create(&io, pair.home, (const uint8_t *)"C", 1u, value) ==
               HPCLANG_RPL_MUTATION_MALFORMED);
        assert(hpclang_rpl_mutation_store_replace(&io, pair.home, (const uint8_t *)"B", 1u,
                                                  value) == HPCLANG_RPL_MUTATION_MALFORMED);
        assert(hpclang_rpl_mutation_store_remove(&io, pair.home, (const uint8_t *)"B", 1u) ==
               HPCLANG_RPL_MUTATION_MALFORMED);
        assert(hpclang_rpl_mutation_push_snapshot(&io, value) == HPCLANG_RPL_MUTATION_MALFORMED);
        assert(hpclang_rpl_mutation_replace(&io, 1u, value) == HPCLANG_RPL_MUTATION_MALFORMED);
        assert(hpclang_rpl_mutation_drop(&io, 1u) == HPCLANG_RPL_MUTATION_MALFORMED);
        assert(writes == 0u && memcmp(before, memory, sizeof(memory)) == 0);
        free(before);
        hpclang_object_release(value);
    }
}

static void test_named_remove_newest(void)
{
    struct hpclang_rpl_mutation_io io = setup(1u);
    struct named_pair pair = prepare_two_named_chars();

    assert(hpclang_rpl_mutation_store_remove(&io, pair.home, (const uint8_t *)"A", 1u) ==
           HPCLANG_RPL_MUTATION_OK);

    const struct hpclang_rpl_reader reader = {
        .read_nibble = read_nibble,
        .context = NULL,
    };
    uint32_t new_home = get_word(USEROB, 5u);
    struct hpclang_rpl_directory_entry_view entry;
    assert(hpclang_rpl_directory_find(&reader, new_home, (const uint8_t *)"A", 1u, &entry) ==
           HPCLANG_RPL_STORE_NOT_FOUND);
    assert(hpclang_rpl_directory_find(&reader, new_home, (const uint8_t *)"B", 1u, &entry) ==
           HPCLANG_RPL_STORE_OK);
    assert_char_at(entry.object_address, 'B');
}

static void test_named_remove_missing_is_non_mutating(void)
{
    struct hpclang_rpl_mutation_io io = setup(1u);
    struct named_pair pair = prepare_two_named_chars();

    uint32_t old_dstk = get_word(DSKTOP, 5u);
    uint32_t old_home = get_word(USEROB, 5u);
    assert(hpclang_rpl_mutation_store_remove(&io, pair.home, (const uint8_t *)"Z", 1u) ==
           HPCLANG_RPL_MUTATION_NOT_FOUND);
    assert(get_word(DSKTOP, 5u) == old_dstk);
    assert(get_word(USEROB, 5u) == old_home);
}

struct reservation_fault
{
    unsigned calls, cut, mode, address;
};

static void test_reservation_binds_ready_journal(void)
{
    const struct hpclang_rpl_flash_io flash = {.first = 0x140000, .end = 0x200000};
    struct hpclang_rpl_flash_installed_recovery installed = {0x180105, 0x160105, 0x161121,
                                                             0x140000};
    uint8_t identity[48] = "HPCROOT1";
    identity[9] = 2;
    identity[12] = 16;
    uint8_t image[HPCLANG_RPL_FLASH_SECTOR_BYTES] = {0};
    uint8_t journal[HPCLANG_RPL_FLASH_SECTOR_RECORD_BYTES];
    assert(!hpclang_rpl_flash_sector_encode(flash.first, flash.end, installed.journal_slot,
                                            installed.target, image, journal, sizeof journal));
    uint8_t header[80], expected[80];
    uint32_t crc = 0;
    for (unsigned i = 0; i < 4; ++i)
        crc |= (uint32_t)journal[sizeof journal - 4 + i] << (8 * i);
    assert(hpclang_rpl_recovery_reservation_header(identity, &installed, crc, 512, expected));
    assert(hpclang_rpl_recovery_reservation_bind_journal(&flash, &installed, identity, journal,
                                                         sizeof journal, 512, header));
    assert(!memcmp(header, expected, sizeof header));
    installed.target += HPCLANG_RPL_FLASH_SECTOR_BYTES;
    assert(!hpclang_rpl_recovery_reservation_bind_journal(&flash, &installed, identity, journal,
                                                          sizeof journal, 512, header));
    installed.target -= HPCLANG_RPL_FLASH_SECTOR_BYTES;
    journal[24] ^= 1;
    assert(!hpclang_rpl_recovery_reservation_bind_journal(&flash, &installed, identity, journal,
                                                          sizeof journal, 512, header));
    journal[24] ^= 1;
    journal[0] = 0; /* A retired journal retains its original image CRC. */
    assert(!hpclang_rpl_recovery_reservation_bind_journal(&flash, &installed, identity, journal,
                                                          sizeof journal, 512, header));
    assert(!memcmp(header, expected, sizeof header));
}

static void test_recovery_reservation_binding(void)
{
    setup(1u);
    uint8_t identity[48] = "HPCROOT1";
    identity[9] = 2; /* 512 nibbles, owned descriptor at nibble 16. */
    identity[12] = 16;
    for (unsigned i = 16; i < sizeof identity; ++i)
        identity[i] = (uint8_t)(i * 3);
    const struct hpclang_rpl_flash_installed_recovery installed = {0x180105, 0x160105, 0x161121,
                                                                   0x140000};
    uint8_t header[HPCLANG_RPL_RECOVERY_RESERVATION_HEADER_BYTES];
    assert(hpclang_rpl_recovery_reservation_header(identity, &installed, 0x12345678, 512, header));
    static const uint8_t coordinates[24] = {5, 1, 24, 0, 5,   1,  22, 0,  33, 17, 22, 0,
                                            0, 0, 20, 0, 120, 86, 52, 18, 0,  2,  0,  0};
    assert(sizeof header == 80 && !memcmp(header, "HPCMEM2", 8));
    assert(!memcmp(header + 8, identity, 48) && !memcmp(header + 56, coordinates, 24));
    uint8_t output[sizeof header];
    memset(output, 0xa5, sizeof output);
    const uint32_t invalid[] = {0, 79, UINT32_MAX};
    for (unsigned i = 0; i < sizeof invalid / sizeof invalid[0]; ++i) {
        assert(
            !hpclang_rpl_recovery_reservation_header(identity, &installed, 0, invalid[i], output));
        for (unsigned j = 0; j < sizeof output; ++j)
            assert(output[j] == 0xa5);
    }
    identity[12] = 1;
    assert(!hpclang_rpl_recovery_reservation_header(identity, &installed, 0, 512, output));
    identity[12] = 16;
    const struct hpclang_rpl_reader reader = {read_nibble, NULL};
    const unsigned object = 0x90000;
    put_word(object, 5, 0x2a2c);
    put_word(object + 5, 5, 1029);
    for (unsigned i = 0; i < sizeof header; ++i)
        put_word(object + 10 + 2 * i, 2, header[i]);
    assert(hpclang_rpl_recovery_reservation_match(&reader, object, header) == 1);
    /* Every nibble of identity, coordinates, transaction CRC and capacity matters. */
    for (unsigned i = 0; i < 2 * sizeof header; ++i) {
        memory[object + 10 + i] ^= 1;
        assert(hpclang_rpl_recovery_reservation_match(&reader, object, header) == 0);
        memory[object + 10 + i] ^= 1;
    }
    for (unsigned i = 0; i < 10 + 2 * sizeof header; ++i) {
        rejected_read = object + i;
        assert(hpclang_rpl_recovery_reservation_match(&reader, object, header) == -1);
    }
    rejected_read = UINT32_MAX;
    put_word(object, 5, 0x29bf);
    assert(hpclang_rpl_recovery_reservation_match(&reader, object, header) == 0);
    put_word(object, 5, 0x2a2c);
    put_word(object + 5, 5, 1031);
    assert(hpclang_rpl_recovery_reservation_match(&reader, object, header) == 0);
    put_word(object + 5, 5, 1029);
    uint8_t previous[sizeof header];
    assert(
        hpclang_rpl_recovery_reservation_header(identity, &installed, 0x12345679, 512, previous));
    assert(hpclang_rpl_recovery_reservation_match(&reader, object, previous) == 0);
    identity[16] ^= 1;
    assert(
        hpclang_rpl_recovery_reservation_header(identity, &installed, 0x12345678, 512, previous));
    assert(hpclang_rpl_recovery_reservation_match(&reader, object, previous) == 0);
    assert(hpclang_rpl_recovery_reservation_match(&reader, 0xfffff, header) == -1);
    header[8] ^= 1;
    assert(hpclang_rpl_recovery_reservation_match(&reader, object, header) == -1);
    assert(writes == 0);
}

static int reservation_write(void *context, uint32_t address, uint8_t value)
{
    struct reservation_fault *fault = context;
    int result = write_nibble(NULL, address, value);
    if (++fault->calls == fault->cut) {
        if (!fault->mode)
            return 0; /* Lost acknowledgement after the actual write. */
        if (fault->mode == 1)
            memory[fault->address] ^= 1u;
        else
            rejected_read = fault->address;
    }
    return result;
}

static struct named_pair prepare_reservation_home(void)
{
    struct named_pair pair = prepare_two_named_chars();
    /* Insert the native oldest null-named directory before the two variables. */
    memmove(memory + pair.link_b + 20u, memory + pair.link_b, pair.object_a + 7u - pair.link_b);
    memset(memory + pair.link_b, 0, 20u);
    pair.link_a += 20u;
    pair.item_a += 20u;
    pair.object_a += 20u;
    pair.link_b += 20u;
    pair.item_b += 20u;
    pair.object_b += 20u;
    put_word(pair.chain, 5u, pair.item_a - pair.chain);
    put_word(pair.link_b, 5u, pair.link_b - (pair.chain + 10u));
    put_word(pair.chain + 12u, 5u, DORRP);
    put_word(pair.chain + 17u, 3u, 0x7ffu);
    return pair;
}

static void test_recovery_reservation_create(void)
{
    struct hpclang_rpl_mutation_io io = setup(1u);
    struct named_pair pair = prepare_reservation_home();
    struct hpclang_object *snapshot = make_string1('R');
    const struct hpclang_rpl_recovery_reservation sentinel = {123u, 456u};
    struct hpclang_rpl_recovery_reservation created = sentinel;
    struct reservation_fault fault = {0};
    io.context = &fault;
    io.write_nibble = reservation_write;
    assert(hpclang_rpl_recovery_reservation_create(&io, (const uint8_t *)"C", 1, snapshot,
                                                   &created) == HPCLANG_RPL_MUTATION_OK);
    unsigned count = fault.calls, object = created.object;
    assert(count > 0 && created.capacity == 1u && get_word(object + 10u, 2) == 'R');
    assert(get_word(USEROB, 5) < pair.home);
    /* Both same-content and different-type existing objects remain conflicts. */
    created = sentinel;
    assert(hpclang_rpl_recovery_reservation_create(&io, (const uint8_t *)"C", 1, snapshot,
                                                   &created) == HPCLANG_RPL_MUTATION_EXISTS);
    assert(hpclang_rpl_recovery_reservation_create(&io, (const uint8_t *)"B", 1, snapshot,
                                                   &created) == HPCLANG_RPL_MUTATION_EXISTS);
    assert(fault.calls == count && !memcmp(&created, &sentinel, sizeof created));
    for (unsigned cut = 1; cut <= count; ++cut) {
        io = setup(1u);
        prepare_reservation_home();
        fault = (struct reservation_fault){.cut = cut};
        io.context = &fault;
        io.write_nibble = reservation_write;
        assert(hpclang_rpl_recovery_reservation_create(&io, (const uint8_t *)"C", 1, snapshot,
                                                       &created) ==
               HPCLANG_RPL_MUTATION_INCOMPLETE);
        assert(fault.calls == cut && !memcmp(&created, &sentinel, sizeof created));
    }
    /* Success acknowledgements cannot hide a bad payload or failed readback. */
    for (unsigned mode = 1; mode <= 2; ++mode) {
        io = setup(1u);
        prepare_reservation_home();
        fault = (struct reservation_fault){.cut = count, .mode = mode, .address = object + 10u};
        io.context = &fault;
        io.write_nibble = reservation_write;
        assert(hpclang_rpl_recovery_reservation_create(&io, (const uint8_t *)"C", 1, snapshot,
                                                       &created) ==
               HPCLANG_RPL_MUTATION_INCOMPLETE);
        assert(fault.calls == count && !memcmp(&created, &sentinel, sizeof created));
    }
    io = setup(1u);
    prepare_reservation_home();
    rejected_read = USEROB;
    assert(hpclang_rpl_recovery_reservation_create(&io, (const uint8_t *)"C", 1, snapshot,
                                                   &created) == HPCLANG_RPL_MUTATION_IO);
    assert(writes == 0 && !memcmp(&created, &sentinel, sizeof created));
    rejected_read = UINT32_MAX;
    snapshot->data[2] ^= 0x10u; /* The native length must agree with the snapshot. */
    assert(hpclang_rpl_recovery_reservation_create(&io, (const uint8_t *)"C", 1, snapshot,
                                                   &created) == HPCLANG_RPL_MUTATION_MALFORMED);
    assert(writes == 0 && !memcmp(&created, &sentinel, sizeof created));
    hpclang_object_release(snapshot);
}

static void test_recovery_reservation_discard_created(void)
{
    struct hpclang_object *snapshot = make_string1('R');
    struct hpclang_rpl_mutation_io io = setup(1u);
    struct named_pair pair = prepare_reservation_home();
    struct hpclang_rpl_recovery_reservation created;
    assert(hpclang_rpl_recovery_reservation_create(&io, (const uint8_t *)"C", 1, snapshot,
                                                   &created) == HPCLANG_RPL_MUTATION_OK);
    static uint8_t original[NIBBLES];
    memcpy(original, memory, sizeof memory);
    unsigned before = writes;
    const struct hpclang_rpl_reader reader = {io.read_nibble, io.context};
    const struct hpclang_rpl_recovery_reservation initial = created;
    assert(hpclang_rpl_recovery_reservation_check_created(
               &reader, (const uint8_t *)"C", 1, snapshot, &created) == HPCLANG_RPL_MUTATION_OK);
    assert(!memcmp(&created, &initial, sizeof created));
    assert(writes == before && !memcmp(original, memory, sizeof memory));
    for (unsigned fault = 0; fault < 6; ++fault) {
        struct hpclang_rpl_recovery_reservation receipt = created;
        const uint8_t *name = (const uint8_t *)"C";
        int expected = HPCLANG_RPL_MUTATION_EXISTS;
        if (fault == 0)
            --receipt.object;
        else if (fault == 1)
            ++receipt.capacity;
        else if (fault == 2)
            snapshot->data[5] ^= 1u;
        else if (fault == 3)
            name = (const uint8_t *)"B";
        else if (fault == 4) {
            rejected_read = created.object + 10u;
            expected = HPCLANG_RPL_MUTATION_IO;
        } else {
            name = (const uint8_t *)"D";
            expected = HPCLANG_RPL_MUTATION_NOT_FOUND;
        }
        const struct hpclang_rpl_recovery_reservation sentinel = receipt;
        assert(hpclang_rpl_recovery_reservation_check_created(&reader, name, 1, snapshot,
                                                              &receipt) == expected);
        assert(!memcmp(&receipt, &sentinel, sizeof receipt));
        assert(writes == before && !memcmp(original, memory, sizeof memory));
        assert(hpclang_rpl_recovery_reservation_discard_created(&io, name, 1, snapshot, &receipt) ==
               expected);
        assert(!memcmp(&receipt, &sentinel, sizeof receipt));
        assert(writes == before && !memcmp(original, memory, sizeof memory));
        if (fault == 2)
            snapshot->data[5] ^= 1u;
        rejected_read = UINT32_MAX;
    }
    struct reservation_fault fault = {0};
    io.context = &fault;
    io.write_nibble = reservation_write;
    assert(hpclang_rpl_recovery_reservation_discard_created(&io, (const uint8_t *)"C", 1, snapshot,
                                                            &created) == HPCLANG_RPL_MUTATION_OK);
    assert(!created.object && !created.capacity);
    assert(hpclang_rpl_recovery_reservation_check_created(&reader, (const uint8_t *)"C", 1,
                                                          snapshot, &created) ==
           HPCLANG_RPL_MUTATION_UNAVAILABLE);
    assert(get_word(USEROB, 5) == pair.home);
    unsigned count = fault.calls;
    assert(count > 0);
    assert(hpclang_rpl_recovery_reservation_discard_created(&io, (const uint8_t *)"C", 1, snapshot,
                                                            &created) ==
           HPCLANG_RPL_MUTATION_UNAVAILABLE);
    assert(fault.calls == count);
    for (unsigned cut = 1; cut <= count; ++cut) {
        io = setup(1u);
        prepare_reservation_home();
        assert(hpclang_rpl_recovery_reservation_create(&io, (const uint8_t *)"C", 1, snapshot,
                                                       &created) == HPCLANG_RPL_MUTATION_OK);
        const struct hpclang_rpl_recovery_reservation sentinel = created;
        fault = (struct reservation_fault){.cut = cut};
        io.context = &fault;
        io.write_nibble = reservation_write;
        assert(hpclang_rpl_recovery_reservation_discard_created(&io, (const uint8_t *)"C", 1,
                                                                snapshot, &created) ==
               HPCLANG_RPL_MUTATION_INCOMPLETE);
        assert(fault.calls == cut && !memcmp(&created, &sentinel, sizeof created));
    }
    io = setup(1u);
    prepare_reservation_home();
    assert(hpclang_rpl_recovery_reservation_create(&io, (const uint8_t *)"C", 1, snapshot,
                                                   &created) == HPCLANG_RPL_MUTATION_OK);
    const struct hpclang_rpl_recovery_reservation retained = created;
    fault = (struct reservation_fault){.cut = count, .mode = 2, .address = USEROB};
    io.context = &fault;
    io.write_nibble = reservation_write;
    assert(hpclang_rpl_recovery_reservation_discard_created(&io, (const uint8_t *)"C", 1, snapshot,
                                                            &created) ==
           HPCLANG_RPL_MUTATION_INCOMPLETE);
    assert(!memcmp(&created, &retained, sizeof created));
    hpclang_object_release(snapshot);
}

static uint8_t creation_flash[244];
static unsigned creation_programs, creation_failure;
static int creation_read(void *context, uint32_t at, uint16_t *value)
{
    assert(context == creation_flash && at >= 0x1e0104 &&
           at + 1 < 0x1e0104 + sizeof creation_flash);
    if (creation_failure == 1)
        return 0;
    unsigned offset = at - 0x1e0104;
    *value = creation_flash[offset] | (uint16_t)creation_flash[offset + 1] << 8;
    return 1;
}
static int creation_program(void *context, uint32_t at, uint16_t value)
{
    assert(context == creation_flash && at == 0x1e0114);
    ++creation_programs;
    if (creation_failure != 2) {
        creation_flash[at - 0x1e0104] &= value;
        creation_flash[at - 0x1e0104 + 1] &= value >> 8;
    }
    return creation_failure != 2 && creation_failure != 3;
}

static void test_recovery_creation_commit(void)
{
    uint8_t identity[48] = "HPCROOT1", header[80], intent[240], saved_flash[244];
    identity[9] = 2;
    identity[12] = 16;
    for (unsigned i = 16; i < sizeof identity; ++i)
        identity[i] = (uint8_t)(i * 3);
    const struct hpclang_rpl_flash_installed_recovery installed = {0x180105, 0x160105, 0x161121,
                                                                   0x140000};
    const struct hpclang_rpl_flash_io flash = {creation_flash, creation_read, creation_program,
                                               0x140000, 0x200000};
    uint8_t image[HPCLANG_RPL_FLASH_SECTOR_BYTES] = {0};
    uint8_t journal[HPCLANG_RPL_FLASH_SECTOR_RECORD_BYTES];
    uint8_t other_journal[sizeof journal];
    assert(!hpclang_rpl_flash_sector_encode(flash.first, flash.end, installed.journal_slot,
                                            installed.target, image, journal, sizeof journal));
    image[0] = 1;
    assert(!hpclang_rpl_flash_sector_encode(flash.first, flash.end, installed.journal_slot,
                                            installed.target, image, other_journal,
                                            sizeof other_journal));
    static uint8_t saved_ram[NIBBLES];
    for (unsigned fault = 0; fault < 10; ++fault) {
        struct hpclang_rpl_mutation_io io = setup(1);
        prepare_reservation_home();
        assert(hpclang_rpl_recovery_reservation_bind_journal(&flash, &installed, identity, journal,
                                                             sizeof journal, 80, header));
        struct hpclang_object *snapshot = malloc(sizeof(*snapshot) + 85);
        assert(snapshot);
        snapshot->kind = HPCLANG_OBJECT_STRING;
        snapshot->native_prologue = 0x2a2c;
        snapshot->nibble_count = 170;
        memset(snapshot->data, 0, 85);
        for (unsigned i = 0; i < 10; ++i) {
            uint32_t value = i < 5 ? 0x2a2c : 165;
            snapshot->data[i / 2] |= ((value >> (4 * (i % 5))) & 15) << (4 * (i & 1));
        }
        memcpy(snapshot->data + 5, header, sizeof header);
        struct hpclang_rpl_recovery_reservation receipt;
        assert(!hpclang_rpl_recovery_reservation_create(&io, (const uint8_t *)"C", 1, snapshot,
                                                        &receipt));
        const uint8_t *name = (const uint8_t *)(fault == 3 ? "D" : "C");
        if (fault == 4)
            header[24] ^= 1;
        assert(!hpclang_rpl_flash_creation_encode(0x140000, 0x200000, 0x1e0105, header, name, 1,
                                                  intent, sizeof intent));
        memset(creation_flash, 255, sizeof creation_flash);
        memcpy(creation_flash + 1, intent, sizeof intent);
        if (fault == 1)
            ++receipt.capacity;
        if (fault == 2)
            snapshot->data[84] ^= 1;
        if (fault == 5)
            creation_flash[24] ^= 1;
        if (fault == 9)
            creation_flash[17] = 0x7e;
        creation_failure = fault >= 6 && fault <= 8 ? fault - 5 : 0;
        creation_programs = 0;
        memcpy(saved_flash, creation_flash, sizeof saved_flash);
        memcpy(saved_ram, memory, sizeof memory);
        const struct hpclang_rpl_recovery_reservation saved_receipt = receipt;
        const struct hpclang_rpl_reader reader = {io.read_nibble, io.context};
        if (fault == 0 || fault == 4) {
            /* A valid READY journal for another image, or a claim belonging to
             * a different root, cannot use this live reservation. */
            const uint8_t *candidate = fault == 0 ? other_journal : journal;
            assert(hpclang_rpl_recovery_reservation_activate(
                       &flash, header, candidate, sizeof journal, &reader, name, 1, snapshot,
                       &receipt) == HPCLANG_RPL_FLASH_DIRTY);
            assert(creation_programs == 0 &&
                   !memcmp(saved_flash, creation_flash, sizeof saved_flash));
        }
        int result = hpclang_rpl_recovery_reservation_complete_creation(
            &flash, 0x1e0105, intent, sizeof intent, &reader, snapshot, &receipt);
        assert(result == (!fault || fault == 9 ? 0 : HPCLANG_RPL_FLASH_DIRTY));
        assert(!memcmp(saved_ram, memory, sizeof memory));
        assert(!memcmp(&saved_receipt, &receipt, sizeof receipt));
        if (!fault || fault >= 7) {
            assert(creation_programs == (fault == 9 ? 0 : 1));
            creation_failure = creation_programs = 0;
            assert(!hpclang_rpl_recovery_reservation_complete_creation(
                &flash, 0x1e0105, intent, sizeof intent, &reader, snapshot, &receipt));
            assert(creation_programs == (fault == 7 ? 1 : 0));
            assert(creation_flash[17] == 0x7e);
            saved_flash[17] = 0x7e;
        } else {
            assert(!creation_programs);
        }
        assert(!memcmp(saved_flash, creation_flash, sizeof saved_flash));
        hpclang_object_release(snapshot);
    }
}

static void test_recovery_reservation_hidden_preflight(void)
{
    struct hpclang_object *snapshot = make_string1('R');
    const struct hpclang_rpl_recovery_reservation sentinel = {123u, 456u};
    struct hpclang_rpl_recovery_reservation created = sentinel;
    static uint8_t original[NIBBLES];
    for (unsigned fault = 0; fault < 27; ++fault) {
        struct hpclang_rpl_mutation_io io = setup(1u);
        struct named_pair pair = prepare_reservation_home();
        int expected = HPCLANG_RPL_MUTATION_IO;
        if (fault < 3)
            rejected_read = pair.home + 5u + fault;
        else if (fault < 20)
            rejected_read = pair.chain + fault - 3u;
        else if (fault == 20) {
            put_word(pair.chain, 5u, 0u);
            expected = HPCLANG_RPL_MUTATION_UNSUPPORTED;
        } else if (fault == 21) {
            put_word(pair.chain + 10u, 2u, 1u);
            expected = HPCLANG_RPL_MUTATION_UNSUPPORTED;
        } else if (fault == 22) {
            put_word(pair.chain + 12u, 5u, 0x02a2cu);
            expected = HPCLANG_RPL_MUTATION_UNSUPPORTED;
        } else if (fault == 23) {
            put_word(pair.chain + 5u, 5u, 1u);
            expected = HPCLANG_RPL_MUTATION_MALFORMED;
        } else if (fault == 24) {
            put_word(pair.chain, 5u, 0xfffffu);
            expected = HPCLANG_RPL_MUTATION_MALFORMED;
        } else if (fault == 25) {
            put_word(USEROB, 5u, 0xff000u);
            put_word(0xff000u, 5u, DORRP);
            put_word(0xff005u, 3u, 0xfffu);
            expected = HPCLANG_RPL_MUTATION_MALFORMED;
        } else {
            put_word(USEROB, 5u, 0xffff0u);
            put_word(0xffff0u, 5u, DORRP);
            expected = HPCLANG_RPL_MUTATION_MALFORMED;
        }
        memcpy(original, memory, sizeof memory);
        assert(hpclang_rpl_recovery_reservation_create(&io, (const uint8_t *)"C", 1u, snapshot,
                                                       &created) == expected);
        assert(!writes && !memcmp(original, memory, sizeof memory));
        assert(!memcmp(&created, &sentinel, sizeof created));
    }
    hpclang_object_release(snapshot);
}

static void test_named_create(void)
{
    struct hpclang_rpl_mutation_io io = setup(1u);
    struct named_pair pair = prepare_two_named_chars();
    struct hpclang_object *char_c = make_char('C');

    const uint32_t old_dstk = get_word(DSKTOP, 5u);
    put_word(old_dstk, 5u, pair.object_b);

    const uint32_t entry_nibbles = 18u;
    assert(hpclang_rpl_mutation_store_create(&io, pair.home, (const uint8_t *)"C", 1u, char_c) ==
           HPCLANG_RPL_MUTATION_OK);

    const uint32_t new_home = get_word(USEROB, 5u);
    const uint32_t new_dstk = get_word(DSKTOP, 5u);
    assert(new_home == pair.home - entry_nibbles);
    assert(new_dstk == old_dstk - entry_nibbles);
    assert(get_word(new_dstk, 5u) == pair.object_b - entry_nibbles);

    const struct hpclang_rpl_reader reader = {
        .read_nibble = read_nibble,
        .context = NULL,
    };
    struct hpclang_rpl_directory_entry_view entry;
    assert(hpclang_rpl_directory_find(&reader, new_home, (const uint8_t *)"C", 1u, &entry) ==
           HPCLANG_RPL_STORE_OK);
    assert(entry.prologue == 0x029bfu);
    assert_char_at(entry.object_address, 'C');

    uint32_t committed_dstk = get_word(DSKTOP, 5u);
    assert(hpclang_rpl_mutation_store_create(&io, new_home, (const uint8_t *)"B", 1u, char_c) ==
           HPCLANG_RPL_MUTATION_EXISTS);
    assert(get_word(DSKTOP, 5u) == committed_dstk);

    hpclang_object_release(char_c);
}

static void test_named_create_nospace_is_non_mutating(void)
{
    struct hpclang_rpl_mutation_io io = setup(1u);
    struct named_pair pair = prepare_two_named_chars();
    struct hpclang_object *char_c = make_char('C');

    const uint32_t old_dstk = get_word(DSKTOP, 5u);
    const uint32_t old_home = get_word(USEROB, 5u);
    io.user_limit = old_dstk - 17u;

    assert(hpclang_rpl_mutation_store_create(&io, pair.home, (const uint8_t *)"C", 1u, char_c) ==
           HPCLANG_RPL_MUTATION_NOSPACE);
    assert(get_word(DSKTOP, 5u) == old_dstk);
    assert(get_word(USEROB, 5u) == old_home);

    hpclang_object_release(char_c);
}

static void test_named_size_changing_replace(void)
{
    struct hpclang_rpl_mutation_io io = setup(1u);
    struct named_pair pair = prepare_two_named_chars();
    struct hpclang_object *string_b = make_string1('B');
    struct hpclang_object *char_b = make_char('B');

    uint32_t old_dstk = get_word(DSKTOP, 5u);
    uint32_t old_avmem = get_word(AVMEM, 5u);

    assert(hpclang_rpl_mutation_store_replace(&io, pair.home, (const uint8_t *)"B", 1u, string_b) ==
           HPCLANG_RPL_MUTATION_OK);

    uint32_t expanded_home = get_word(USEROB, 5u);
    assert(expanded_home == pair.home - 5u);
    assert(get_word(DSKTOP, 5u) == old_dstk - 5u);
    assert(get_word(AVMEM, 5u) == old_avmem - 1u);

    const struct hpclang_rpl_reader reader = {
        .read_nibble = read_nibble,
        .context = NULL,
    };
    struct hpclang_rpl_directory_entry_view entry;
    assert(hpclang_rpl_directory_find(&reader, expanded_home, (const uint8_t *)"B", 1u, &entry) ==
           HPCLANG_RPL_STORE_OK);
    assert(entry.object_address == pair.object_b - 5u);
    assert(entry.prologue == 0x02a2cu);

    uint32_t span = 0u;
    assert(hpclang_rpl_object_span(&reader, entry.object_address, NIBBLES - entry.object_address,
                                   &span) == HPCLANG_RPL_SPAN_OK);
    assert(span == string_b->nibble_count);
    assert(entry.object_address + span == pair.link_a);

    assert(hpclang_rpl_mutation_store_replace(&io, expanded_home, (const uint8_t *)"B", 1u,
                                              char_b) == HPCLANG_RPL_MUTATION_OK);

    assert(get_word(USEROB, 5u) == pair.home);
    assert(get_word(DSKTOP, 5u) == old_dstk);
    assert(get_word(AVMEM, 5u) == old_avmem);
    assert_char_at(pair.object_b, 'B');

    hpclang_object_release(string_b);
    hpclang_object_release(char_b);
}

static void test_named_size_change_preserves_reference(void)
{
    struct hpclang_rpl_mutation_io io = setup(1u);
    struct named_pair pair = prepare_two_named_chars();
    struct hpclang_object *string_b = make_string1('B');

    uint32_t old_dstk = get_word(DSKTOP, 5u);
    put_word(old_dstk, 5u, pair.object_b);

    assert(hpclang_rpl_mutation_store_replace(&io, pair.home, (const uint8_t *)"B", 1u, string_b) ==
           HPCLANG_RPL_MUTATION_OK);

    uint32_t new_dstk = get_word(DSKTOP, 5u);
    assert(new_dstk == old_dstk - 5u);
    uint32_t preserved = get_word(new_dstk, 5u);
    assert(preserved != pair.object_b - 5u);
    assert_char_at(preserved, 'B');

    const struct hpclang_rpl_reader reader = {
        .read_nibble = read_nibble,
        .context = NULL,
    };
    uint32_t expanded_home = get_word(USEROB, 5u);
    struct hpclang_rpl_directory_entry_view entry;
    assert(hpclang_rpl_directory_find(&reader, expanded_home, (const uint8_t *)"B", 1u, &entry) ==
           HPCLANG_RPL_STORE_OK);
    assert(entry.prologue == 0x02a2cu);

    hpclang_object_release(string_b);
}

static void test_named_same_size_replace(void)
{
    struct hpclang_rpl_mutation_io io = setup(1u);
    uint32_t object_address = prepare_named_char('A');
    struct hpclang_object *char_b = make_char('B');
    struct hpclang_object *char_c = make_char('C');

    assert(hpclang_rpl_mutation_store_replace(&io, 0x92000u, (const uint8_t *)"A", 1u, char_b) ==
           HPCLANG_RPL_MUTATION_OK);
    assert_char_at(object_address, 'B');

    const uint32_t dstk = get_word(DSKTOP, 5u);
    put_word(dstk, 5u, object_address);
    assert(hpclang_rpl_mutation_store_replace(&io, 0x92000u, (const uint8_t *)"A", 1u, char_c) ==
           HPCLANG_RPL_MUTATION_OK);
    assert_char_at(object_address, 'C');

    uint32_t preserved = get_word(dstk, 5u);
    assert(preserved != object_address);
    assert_char_at(preserved, 'B');

    assert(hpclang_rpl_mutation_store_replace(&io, 0x92000u, (const uint8_t *)"A", 1u, char_c) ==
           HPCLANG_RPL_MUTATION_OK);
    assert_char_at(object_address, 'C');
    assert(get_word(dstk, 5u) == preserved);
    assert_char_at(preserved, 'B');

    assert(hpclang_rpl_mutation_store_replace(&io, 0x92000u, (const uint8_t *)"NO", 2u, char_b) ==
           HPCLANG_RPL_MUTATION_NOT_FOUND);

    hpclang_object_release(char_b);
    hpclang_object_release(char_c);
}

static void test_named_reference_preservation_nospace_is_non_mutating(void)
{
    struct hpclang_rpl_mutation_io io = setup(1u);
    uint32_t object_address = prepare_named_char('B');
    struct hpclang_object *char_c = make_char('C');

    const uint32_t dstk = get_word(DSKTOP, 5u);
    put_word(dstk, 5u, object_address);
    io.temp_limit = get_word(RSKTOP, 5u) + 17u;

    assert(hpclang_rpl_mutation_store_replace(&io, 0x92000u, (const uint8_t *)"A", 1u, char_c) ==
           HPCLANG_RPL_MUTATION_NOSPACE);
    assert_char_at(object_address, 'B');
    assert(get_word(dstk, 5u) == object_address);

    hpclang_object_release(char_c);
}

static void test_temp_allocation_retargets_existing_reference(void)
{
    struct hpclang_rpl_mutation_io io = setup(1u);
    struct hpclang_object *object = make_char('N');

    const uint32_t old_ttop = get_word(TEMPTOP, 5u);
    const uint32_t old_temp_object = old_ttop + 0x20u;
    put_word(old_temp_object, 5u, 0x029bfu);
    put_word(old_temp_object + 5u, 2u, (uint32_t)'T');

    const uint32_t dstk = get_word(DSKTOP, 5u);
    put_word(dstk, 5u, old_temp_object);

    const uint32_t delta = object->nibble_count + 6u;
    assert(hpclang_rpl_mutation_push_snapshot(&io, object) == HPCLANG_RPL_MUTATION_OK);

    const uint32_t new_dstk = get_word(DSKTOP, 5u);
    assert(new_dstk == dstk - 5u);
    /*
     * The pre-existing level moved from level 1 to level 2 when push inserted
     * the new object. Its pointer must follow the old TEMP object upward.
     */
    assert(get_word(new_dstk + 5u, 5u) == old_temp_object + delta);
    assert_char_at(old_temp_object + delta, 'T');

    hpclang_object_release(object);
}

static void test_push_transaction(void)
{
    struct hpclang_rpl_mutation_io io = setup(1u);
    struct hpclang_object *object = make_char('A');

    uint8_t original[0x1000];
    memcpy(original, &memory[0x84000u], sizeof(original));

    assert(hpclang_rpl_mutation_push_snapshot(&io, object) == HPCLANG_RPL_MUTATION_OK);

    const uint32_t delta = object->nibble_count + 6u;
    const uint32_t object_address = 0x84001u;
    assert(get_word(TEMPTOP, 5u) == 0x84000u + delta);
    assert(get_word(RSKTOP, 5u) == 0x85000u + delta);
    assert(get_word(DSKTOP, 5u) == 0x8fffbu);
    assert(get_word(0x8fffbu, 5u) == object_address);
    assert(get_word(0x84000u + 1u + object->nibble_count, 5u) == delta);
    assert_char_at(object_address, 'A');

    /* The old TEMPOB..RSKTOP region moved upward intact before object copy. */
    for (uint32_t i = 0u; i < sizeof(original); ++i)
        assert(memory[0x84000u + delta + i] == original[i]);

    assert(get_word(AVMEM, 5u) == (0x8fffbu - (0x85000u + delta)) / 5u);

    hpclang_object_release(object);
}

static void test_named_preservation_accounting(void)
{
    for (uint32_t residue = 0; residue < 5; ++residue) {
        for (uint32_t remove = 0; remove < 2; ++remove) {
            struct hpclang_rpl_mutation_io io = setup(1u);
            struct named_pair pair = prepare_two_named_chars();
            uint32_t dstk = get_word(DSKTOP, 5u) + residue;
            put_word(DSKTOP, 5u, dstk);
            put_word(EDITLINE, 5u, dstk + 10u);
            put_word(dstk, 5u, pair.object_b);
            const uint32_t reserved = 7u;
            put_word(AVMEM, 5u, (dstk - get_word(RSKTOP, 5u)) / 5u - reserved);
            struct hpclang_object *value = make_string1('X');
            int result =
                remove ? hpclang_rpl_mutation_store_remove(&io, pair.home, (const uint8_t *)"B", 1u)
                       : hpclang_rpl_mutation_store_replace(&io, pair.home, (const uint8_t *)"B",
                                                            1u, value);
            assert(result == HPCLANG_RPL_MUTATION_OK);
            uint32_t final_cells = (get_word(DSKTOP, 5u) - get_word(RSKTOP, 5u)) / 5u;
            assert(get_word(AVMEM, 5u) == final_cells - reserved);
            assert_char_at(get_word(get_word(DSKTOP, 5u), 5u), 'B');
            hpclang_object_release(value);
        }
    }
}

static void test_avmem_reservation_is_preserved(void)
{
    struct hpclang_rpl_mutation_io io = setup(1u);
    struct hpclang_object *object = make_char('R');

    uint32_t old_avmem = get_word(AVMEM, 5u) - 7u;
    put_word(AVMEM, 5u, old_avmem);

    uint32_t rstk = get_word(RSKTOP, 5u);
    uint32_t dstk = get_word(DSKTOP, 5u);
    uint32_t delta = object->nibble_count + 6u;
    uint32_t old_cells = (dstk - rstk) / 5u;
    uint32_t new_cells = (dstk - (rstk + delta)) / 5u;
    uint32_t temp_cost = old_cells - new_cells;

    assert(hpclang_rpl_mutation_push_snapshot(&io, object) == HPCLANG_RPL_MUTATION_OK);
    assert(get_word(AVMEM, 5u) == old_avmem - temp_cost - 1u);

    io = setup(1u);
    old_avmem = get_word(AVMEM, 5u) - 9u;
    put_word(AVMEM, 5u, old_avmem);
    rstk = get_word(RSKTOP, 5u);
    dstk = get_word(DSKTOP, 5u);
    old_cells = (dstk - rstk) / 5u;
    new_cells = (dstk - (rstk + delta)) / 5u;
    temp_cost = old_cells - new_cells;

    assert(hpclang_rpl_mutation_replace(&io, 1u, object) == HPCLANG_RPL_MUTATION_OK);
    assert(get_word(AVMEM, 5u) == old_avmem - temp_cost);

    hpclang_object_release(object);
}

static void test_stack_reserve_blocks_last_cell(void)
{
    struct hpclang_rpl_mutation_io io = setup(1u);
    struct hpclang_object *object = make_char('S');

    uint32_t dstk = get_word(DSKTOP, 5u);
    io.user_limit = dstk - 5u;
    io.stack_reserve_nibbles = 5u;

    uint32_t before_ttop = get_word(TEMPTOP, 5u);
    uint32_t before_rstk = get_word(RSKTOP, 5u);
    uint32_t before_dstk = get_word(DSKTOP, 5u);
    assert(hpclang_rpl_mutation_push_snapshot(&io, object) == HPCLANG_RPL_MUTATION_NOSPACE);
    assert(get_word(TEMPTOP, 5u) == before_ttop);
    assert(get_word(RSKTOP, 5u) == before_rstk);
    assert(get_word(DSKTOP, 5u) == before_dstk);

    hpclang_object_release(object);
}

static void test_nospace_is_non_mutating(void)
{
    struct hpclang_rpl_mutation_io io = setup(1u);
    struct hpclang_object *object = make_char('B');

    io.temp_limit = 0x85010u;
    uint32_t ttop = get_word(TEMPTOP, 5u);
    uint32_t rstk = get_word(RSKTOP, 5u);
    uint32_t dstk = get_word(DSKTOP, 5u);
    uint32_t avmem = get_word(AVMEM, 5u);

    assert(hpclang_rpl_mutation_push_snapshot(&io, object) == HPCLANG_RPL_MUTATION_NOSPACE);
    assert(get_word(TEMPTOP, 5u) == ttop);
    assert(get_word(RSKTOP, 5u) == rstk);
    assert(get_word(DSKTOP, 5u) == dstk);
    assert(get_word(AVMEM, 5u) == avmem);

    io = setup(1u);
    io.user_limit = 0x8fffcu;
    ttop = get_word(TEMPTOP, 5u);
    rstk = get_word(RSKTOP, 5u);
    assert(hpclang_rpl_mutation_push_snapshot(&io, object) == HPCLANG_RPL_MUTATION_NOSPACE);
    assert(get_word(TEMPTOP, 5u) == ttop);
    assert(get_word(RSKTOP, 5u) == rstk);

    hpclang_object_release(object);
}

static void test_drop_and_replace(void)
{
    struct hpclang_rpl_mutation_io io = setup(2u);
    struct hpclang_object *object = make_char('C');

    uint32_t old_top = get_word(DSKTOP, 5u);
    assert(hpclang_rpl_mutation_replace(&io, 2u, object) == HPCLANG_RPL_MUTATION_OK);
    assert(get_word(DSKTOP, 5u) == old_top);

    uint32_t replacement = get_word(old_top + 5u, 5u);
    assert(replacement == 0x84001u);
    assert_char_at(replacement, 'C');

    uint32_t avmem = get_word(AVMEM, 5u);
    assert(hpclang_rpl_mutation_drop(&io, 2u) == HPCLANG_RPL_MUTATION_OK);
    assert(get_word(DSKTOP, 5u) == old_top + 10u);
    assert(get_word(AVMEM, 5u) == avmem + 2u);

    uint32_t before = get_word(DSKTOP, 5u);
    assert(hpclang_rpl_mutation_drop(&io, 1u) == HPCLANG_RPL_MUTATION_LEVEL);
    assert(get_word(DSKTOP, 5u) == before);

    hpclang_object_release(object);
}

static void test_native_arena_pins_prefix_without_overwriting_payload(void)
{
    struct hpclang_rpl_mutation_io io = setup(1u);
    io.temp_limit = 0x8f000u;
    const uint32_t first = 0x84000u - 13u;
    put_word(0x806e9u, 5u, first - 5u);
    put_word(first, 1u, 0u);
    put_word(first + 1u, 5u, 0x029bfu);
    put_word(first + 6u, 2u, 'A');
    put_word(first + 8u, 5u, 13u);
    memory[0x87000u] = 11u;
    uint32_t roots[] = {0x82000u, 0x82005u, 0x8200au};
    uint32_t count = 0u;
    uint32_t old_avmem = get_word(AVMEM, 5u);
    assert(hpclang_rpl_mutation_pin_arena(&io, 0x86000u, 0x88000u, roots, 3u, &count) == 0);
    assert(count == 5u);
    assert(get_word(TEMPTOP, 5u) == 0x88000u);
    assert(get_word(RSKTOP, 5u) == 0x89000u);
    assert(get_word(DSKTOP, 5u) == 0x90000u - 25u);
    assert(get_word(0x90000u, 5u) == 0x82000u); /* incoming stack untouched */
    for (uint32_t i = 0u; i < 3u; ++i)
        assert(get_word(0x90000u - (i + 1u) * 5u, 5u) == roots[i]);
    assert(get_word(0x90000u - 20u, 5u) == 0x84001u);
    assert(get_word(0x90000u - 25u, 5u) == first + 1u);
    assert(get_word(0x84001u, 5u) == 0x02a2cu);
    assert(get_word(0x87ffbu, 5u) == 0x4000u);
    assert(memory[0x87000u] == 11u);
    uint32_t cost = (0x90000u - 0x85000u) / 5u - (0x90000u - 0x89000u) / 5u;
    assert(get_word(AVMEM, 5u) == old_avmem - cost - count);

    io = setup(1u);
    put_word(0x806e9u, 5u, first - 5u);
    put_word(0x83ffbu, 5u, 0u); /* broken prefix chain */
    writes = 0u;
    assert(hpclang_rpl_mutation_pin_arena(&io, 0x86000u, 0x88000u, roots, 3u, &count) != 0);
    assert(writes == 0u);

    io = setup(1u);
    put_word(0x806e9u, 5u, 0x83ffbu); /* empty prefix, insufficient native space */
    writes = 0u;
    assert(hpclang_rpl_mutation_pin_arena(&io, 0x86000u, 0x8f000u, roots, 3u, &count) ==
           HPCLANG_RPL_MUTATION_NOSPACE);
    assert(writes == 0u);
}

static void test_stack_reorder(void)
{
    struct hpclang_rpl_mutation_io io = setup(3u);
    uint32_t top = get_word(DSKTOP, 5u), avmem = get_word(AVMEM, 5u) - 7u;
    put_word(AVMEM, 5u, avmem); /* Preserve an existing native reservation. */
    assert(hpclang_rpl_mutation_reorder(&io, 0) == HPCLANG_RPL_MUTATION_OK);
    assert(get_word(top, 5u) == 0x82020u);
    assert(get_word(top + 5u, 5u) == 0x82000u);
    assert(get_word(top + 10u, 5u) == 0x82040u);
    assert(get_word(AVMEM, 5u) == avmem);
    assert(get_word(DSKTOP, 5u) == top);
    assert(get_word(TEMPTOP, 5u) == 0x84000u);

    assert(hpclang_rpl_mutation_reorder(&io, 1) == HPCLANG_RPL_MUTATION_OK);
    assert(get_word(DSKTOP, 5u) == top + 5u);
    assert(get_word(top + 5u, 5u) == 0x82020u);
    assert(get_word(top + 10u, 5u) == 0x82040u);
    assert(get_word(AVMEM, 5u) == avmem + 1u);
    assert(get_word(TEMPTOP, 5u) == 0x84000u);

    for (int nip = 0; nip <= 1; ++nip) {
        io = setup(1u);
        assert(hpclang_rpl_mutation_reorder(&io, nip) == HPCLANG_RPL_MUTATION_LEVEL);
        assert(writes == 0u);
        io = setup(2u);
        rejected_read = get_word(DSKTOP, 5u) + 9u;
        assert(hpclang_rpl_mutation_reorder(&io, nip) == HPCLANG_RPL_MUTATION_IO);
        assert(writes == 0u);
        rejected_read = UINT32_MAX;
        put_word(AVMEM, 5u, 0xfffffu);
        assert(hpclang_rpl_mutation_reorder(&io, nip) == HPCLANG_RPL_MUTATION_MALFORMED);
        assert(writes == 0u);
        io = setup(2u);
        put_word(get_word(DSKTOP, 5u) + 5u, 5u, 0u);
        assert(hpclang_rpl_mutation_reorder(&io, nip) == HPCLANG_RPL_MUTATION_MALFORMED);
        assert(writes == 0u);
    }
}

static void test_backup_overwrite_preserves_old_value_and_crc(void)
{
    struct hpclang_rpl_mutation_io io = setup(1);
    uint32_t home_value = prepare_named_char('H');
    put_word(0x80716, 5, home_value + 7);
    const struct hpclang_rpl_reader reader = {read_nibble, NULL};
    put_word(0x82000, 5, 0x029bf);
    put_word(0x82005, 2, 'A');
    uint8_t *packed = NULL;
    uint32_t span;
    assert(hpclang_rpl_backup_encode(&reader, 0x82000, 7, (const uint8_t *)"DATA", 4, &packed,
                                     &span) == 0);
    assert(hpclang_rpl_port0_create_backup(&io, packed, span) == HPCLANG_RPL_MUTATION_OK);
    free(packed);
    uint32_t port = get_word(0x80716, 5);
    struct hpclang_rpl_backup_view old;
    assert(hpclang_rpl_backup_view(&reader, port, NIBBLES - port, &old) == 0);
    uint32_t root = old.value_address;
    uint32_t *roots[] = {&root};
    io.native_roots = roots;
    io.native_root_count = 1;
    put_word(get_word(DSKTOP, 5), 5, root);
    put_word(0x82005, 2, 'B');
    assert(hpclang_rpl_backup_encode(&reader, 0x82000, 7, (const uint8_t *)"DATA", 4, &packed,
                                     &span) == 0);
    uint32_t home = get_word(USEROB, 5);
    assert(hpclang_rpl_port0_replace_backup(&io, packed, span) == HPCLANG_RPL_MUTATION_OK);
    struct hpclang_rpl_backup_view updated;
    assert(hpclang_rpl_backup_view(&reader, port, NIBBLES - port, &updated) == 0);
    assert(updated.value_address == old.value_address && updated.checksum != old.checksum);
    assert(get_word(USEROB, 5) == home && get_word(0x80716, 5) == port);
    assert_char_at(updated.value_address, 'B');
    assert(root != old.value_address && root < io.temp_limit);
    assert_char_at(root, 'A');
    assert(get_word(get_word(DSKTOP, 5), 5) == root);
    uint32_t before = writes;
    packed[(span - 1) / 2] ^= 1u << (4 * ((span - 1) & 1));
    assert(hpclang_rpl_port0_replace_backup(&io, packed, span) == HPCLANG_RPL_MUTATION_MALFORMED);
    assert(writes == before);
    free(packed);
    assert(hpclang_rpl_backup_encode(&reader, 0x82000, 7, (const uint8_t *)"MISS", 4, &packed,
                                     &span) == 0);
    assert(hpclang_rpl_port0_replace_backup(&io, packed, span) == HPCLANG_RPL_MUTATION_NOT_FOUND);
    assert(writes == before);
    free(packed);
    put_word(0x82000, 5, 0x02a2c);
    put_word(0x82005, 5, 5);
    assert(hpclang_rpl_backup_encode(&reader, 0x82000, 10, (const uint8_t *)"DATA", 4, &packed,
                                     &span) == 0);
    uint32_t saved_limit = io.user_limit;
    io.user_limit = get_word(DSKTOP, 5);
    assert(hpclang_rpl_port0_replace_backup(&io, packed, span) == HPCLANG_RPL_MUTATION_NOSPACE);
    assert(writes == before && get_word(0x80716, 5) == port);
    io.user_limit = saved_limit;
    assert(hpclang_rpl_port0_replace_backup(&io, packed, span) == HPCLANG_RPL_MUTATION_OK);
    assert(get_word(0x80716, 5) == port - 3 && get_word(USEROB, 5) == home - 3);
    assert(hpclang_rpl_backup_view(&reader, port - 3, NIBBLES - port + 3, &updated) == 0);
    assert(updated.value_span == 10 && get_word(updated.value_address, 5) == 0x02a2c);
    assert_char_at(root, 'A');
    before = writes;
    assert(hpclang_rpl_port0_replace_backup(&io, packed, span) == 0 && writes == before);
    free(packed);
    /* Shrinking preserves both a root to the complete backup and a stack
     * reference to its enclosed string, including the backup CRC. */
    uint32_t backup_root = port - 3;
    uint32_t value_root = updated.value_address;
    uint32_t *shrink_roots[] = {&root, &backup_root, &value_root};
    io.native_roots = shrink_roots;
    io.native_root_count = 3;
    put_word(get_word(DSKTOP, 5), 5, value_root);
    put_word(0x82000, 5, 0x029bf);
    put_word(0x82005, 2, 'C');
    assert(hpclang_rpl_backup_encode(&reader, 0x82000, 7, (const uint8_t *)"DATA", 4, &packed,
                                     &span) == 0);
    assert(hpclang_rpl_port0_replace_backup(&io, packed, span) == HPCLANG_RPL_MUTATION_OK);
    assert(get_word(0x80716, 5) == port && get_word(USEROB, 5) == home);
    assert(hpclang_rpl_backup_view(&reader, port, NIBBLES - port, &updated) == 0);
    assert_char_at(updated.value_address, 'C');
    assert(backup_root < io.temp_limit && value_root < io.temp_limit);
    struct hpclang_rpl_backup_view preserved;
    assert(hpclang_rpl_backup_view(&reader, backup_root, NIBBLES - backup_root, &preserved) == 0);
    assert(preserved.value_address == value_root && get_word(value_root, 5) == 0x02a2c);
    assert(get_word(get_word(DSKTOP, 5), 5) == value_root);
    free(packed);
}

static void test_port0_backup_overlap(void)
{
    setup(1);
    const struct hpclang_rpl_reader reader = {read_nibble, NULL};
    put_word(0x80716, 5, 0x92000);
    put_word(0x92000, 5, 0);
    assert(!hpclang_rpl_port0_record_overlap(&reader, 0x41234, 0x41235));
    put_word(0x82000, 5, 0x2a74);
    put_word(0x82005, 5, 0x2baa);
    put_word(0x8200a, 5, 0x41234);
    put_word(0x8200f, 5, 0x23c21);
    put_word(0x82014, 5, 0x312b);
    uint8_t *packed;
    uint32_t span;
    assert(!hpclang_rpl_backup_encode(&reader, 0x82000, 25, NULL, 0, &packed, &span));
    /* Install directly in the fixture so its final terminator can be damaged. */
    for (uint32_t n = 0; n < span; ++n)
        memory[0x92000 + n] = (packed[n / 2] >> (4 * (n % 2))) & 15;
    free(packed);
    uint32_t before = writes;
    assert(hpclang_rpl_port0_record_overlap(&reader, 0x41234, 0x41235) == 1);
    assert(!hpclang_rpl_port0_record_overlap(&reader, 0x41233, 0x41234));
    assert(!hpclang_rpl_port0_record_overlap(&reader, 0x41235, 0x41236));
    /* An indexed library command before the backup cannot hide a known bank pointer. */
    put_word(0x82000, 5, 0x2e92);
    put_word(0x82005, 3, 123);
    put_word(0x82008, 3, 0);
    uint32_t indexed_span;
    assert(!hpclang_rpl_backup_encode(&reader, 0x82000, 11, NULL, 0, &packed, &indexed_span));
    uint32_t indexed = 0x92000 - indexed_span;
    for (uint32_t n = 0; n < indexed_span; ++n)
        memory[indexed + n] = (packed[n / 2] >> (4 * (n % 2))) & 15;
    free(packed);
    put_word(0x80716, 5, indexed);
    assert(hpclang_rpl_port0_record_overlap(&reader, 0x41234, 0x41235) == 1);
    assert(hpclang_rpl_port0_record_overlap(&reader, 0x41235, 0x41236) ==
           HPCLANG_RPL_SPAN_UNSUPPORTED);
    /* A compact directory array has a known extent but no supported walker.
     * Its backup precedes both the index and the backup that pins ERAM. */
    put_word(0x82000, 5, 0x29e8);
    put_word(0x82005, 5, 20);
    put_word(0x8200a, 5, 0x2a96);
    put_word(0x8200f, 5, 1);
    put_word(0x82014, 5, 0);
    uint32_t array_span;
    assert(!hpclang_rpl_backup_encode(&reader, 0x82000, 25, NULL, 0, &packed, &array_span));
    uint32_t array = indexed - array_span;
    for (uint32_t n = 0; n < array_span; ++n)
        memory[array + n] = (packed[n / 2] >> (4 * (n % 2))) & 15;
    free(packed);
    put_word(0x80716, 5, array);
    assert(hpclang_rpl_port0_record_overlap(&reader, 0x41234, 0x41235) == 1);
    assert(hpclang_rpl_port0_record_overlap(&reader, 0x41235, 0x41236) ==
           HPCLANG_RPL_SPAN_UNSUPPORTED);
    put_word(0x92000 + span, 5, 0xfffff);
    assert(hpclang_rpl_port0_record_overlap(&reader, 0x41234, 0x41235) < 0);
    put_word(0x80716, 5, 0x40000);
    assert(hpclang_rpl_port0_record_overlap(&reader, 0x41234, 0x41235) == HPCLANG_RPL_SPAN_BOUNDS);
    assert(writes == before);
}

static void test_port_remove_preserves_backup_references(void)
{
    for (int variant = 0; variant < 6; ++variant) {
        int failure = variant % 3;
        struct hpclang_rpl_mutation_io io = setup(1);
        uint32_t home_value = prepare_named_char('H');
        uint32_t original_end = home_value + 7;
        put_word(0x80716, 5, original_end);
        const struct hpclang_rpl_reader reader = {read_nibble, NULL};
        put_word(0x82000, 5, 0x029bf);
        put_word(0x82005, 2, 'A');
        uint8_t *packed;
        uint32_t span;
        assert(hpclang_rpl_backup_encode(&reader, 0x82000, 7, (const uint8_t *)"DATA", 4, &packed,
                                         &span) == 0);
        assert(hpclang_rpl_port0_create_backup(&io, packed, span) == 0);
        free(packed);
        uint32_t old_port = get_word(0x80716, 5);
        struct hpclang_rpl_backup_view old;
        assert(hpclang_rpl_backup_view(&reader, old_port, NIBBLES - old_port, &old) == 0);
        uint32_t backup_root = old_port, value_root = old.value_address;
        uint32_t prefix_span = 0, prefix_root = 0;
        if (variant >= 3) {
            assert(hpclang_rpl_backup_encode(&reader, 0x82000, 7, (const uint8_t *)"PREFIX", 6,
                                             &packed, &prefix_span) == 0);
            assert(hpclang_rpl_port0_create_backup(&io, packed, prefix_span) == 0);
            free(packed);
            prefix_root = get_word(0x80716, 5);
        }
        uint32_t *roots[] = {&backup_root, &value_root, &prefix_root};
        io.native_roots = roots;
        io.native_root_count = 3;
        put_word(get_word(DSKTOP, 5), 5, value_root);
        uint32_t saved_writes = writes;
        if (failure == 1)
            io.temp_limit = get_word(RSKTOP, 5);
        if (failure == 2)
            memory[original_end - 1] ^= 1;
        int result = hpclang_rpl_port0_remove_backup(&io, (const uint8_t *)"DATA", 4);
        if (failure) {
            assert(result != 0 && writes == saved_writes);
            assert(backup_root == old_port && value_root == old.value_address);
            assert(get_word(0x80716, 5) == old_port - prefix_span);
            continue;
        }
        assert(result == 0 && get_word(0x80716, 5) == original_end - prefix_span);
        assert(backup_root != old_port && backup_root < io.temp_limit);
        struct hpclang_rpl_backup_view preserved;
        assert(hpclang_rpl_backup_view(&reader, backup_root, NIBBLES - backup_root, &preserved) ==
               0);
        assert(preserved.value_address == value_root);
        assert_char_at(value_root, 'A');
        assert(get_word(get_word(DSKTOP, 5), 5) == value_root);
        assert_char_at(home_value - prefix_span, 'H');
        if (prefix_span) {
            assert(prefix_root == original_end - prefix_span);
            struct hpclang_rpl_backup_view prefix;
            assert(hpclang_rpl_backup_view(&reader, prefix_root, NIBBLES - prefix_root, &prefix) ==
                   0);
            assert_char_at(prefix.value_address, 'A');
        }
        saved_writes = writes;
        assert(hpclang_rpl_port0_remove_backup(&io, (const uint8_t *)"DATA", 4) ==
               HPCLANG_RPL_MUTATION_NOT_FOUND);
        assert(writes == saved_writes);
    }
}

static void test_library_table_reference_preservation(void)
{
    for (unsigned failure = 0; failure < 3; ++failure) {
        struct hpclang_rpl_mutation_io io = setup(1);
        uint32_t object = prepare_named_char('A');
        io.library_table = 0x8611du;
        put_word(io.library_table, 3, 2);
        const uint32_t record = io.library_table + 3;
        put_word(record, 3, 123);
        put_word(record + 3, 5, object);
        put_word(record + 8, 5, 0);
        put_word(record + 16, 3, 124);
        put_word(record + 19, 5, object);
        put_word(record + 24, 5, 0x22f18);
        if (failure == 1)
            rejected_read = record + 24;
        if (failure == 2)
            io.library_table = NIBBLES - 2;
        struct hpclang_object *replacement = make_char('B');
        int result = hpclang_rpl_mutation_overwrite_value(&io, object, replacement);
        free(replacement);
        if (failure) {
            assert(result != 0 && writes == 0);
            assert_char_at(object, 'A');
            assert(get_word(record + 3, 5) == object);
            continue;
        }
        assert(result == 0);
        uint32_t retained = get_word(record + 3, 5);
        assert(retained != object && retained < io.temp_limit);
        assert_char_at(retained, 'A');
        assert_char_at(object, 'B');
        assert(get_word(record + 19, 5) == object);
        assert(get_word(record, 3) == 123 && get_word(record + 16, 3) == 124);
    }
}

static void test_overwrite_port_value_preserves_references(void)
{
    struct hpclang_rpl_mutation_io io = setup(1);
    prepare_named_char('H');
    const uint32_t address = 0xf0000;
    put_word(address, 5, 0x029bf);
    put_word(address + 5, 2, 'A');
    uint32_t root = address;
    uint32_t *roots[] = {&root};
    io.native_roots = roots;
    io.native_root_count = 1;
    put_word(get_word(DSKTOP, 5), 5, address);
    struct hpclang_object *value = make_char('B');
    assert(hpclang_rpl_mutation_overwrite_value(&io, address, value) == HPCLANG_RPL_MUTATION_OK);
    assert_char_at(address, 'B');
    assert(root != address && root < io.temp_limit);
    assert(get_word(get_word(DSKTOP, 5), 5) == root);
    assert_char_at(root, 'A');
    uint32_t before = writes;
    assert(hpclang_rpl_mutation_overwrite_value(&io, address, value) == HPCLANG_RPL_MUTATION_OK);
    assert(writes == before);
    assert(hpclang_rpl_mutation_overwrite_value(&io, NIBBLES - 2, value) ==
           HPCLANG_RPL_MUTATION_MALFORMED);
    assert(writes == before);
    free(value);
}

static void test_port1_append_respects_native_pool(void)
{
    const char *backup = "26b20130008005f42545a55425f48041620900003210119200f9e3";
    const char *library = "04b2062000108510b7000000000000000000000d5c2";
    uint8_t packed[27] = {0};
    for (uint32_t i = 0; i < 54; ++i) {
        uint8_t n = backup[i] <= '9' ? backup[i] - '0' : backup[i] - 'a' + 10;
        packed[i / 2] |= n << (4 * (i & 1));
    }
    for (int failure = 0; failure < 5; ++failure) {
        struct hpclang_rpl_mutation_io io = setup(1);
        for (uint32_t i = 0; i < 43; ++i)
            memory[i] = library[i] <= '9' ? library[i] - '0' : library[i] - 'a' + 10;
        uint8_t saved[43];
        memcpy(saved, memory, sizeof(saved));
        uint32_t limit = 103;
        memory[limit] = 11; /* First nibble of ARM-owned storage. */
        if (failure == 1)
            limit = 102;
        else if (failure == 2)
            limit = 0;
        else if (failure == 3)
            memory[42] ^= 1;
        else if (failure == 4)
            rejected_read = 100;
        int result = hpclang_rpl_port1_create_backup(&io, limit, packed, 54);
        if (failure) {
            assert(result != HPCLANG_RPL_MUTATION_OK && writes == 0);
            assert(memory[103] == 11);
            continue;
        }
        assert(result == HPCLANG_RPL_MUTATION_OK);
        assert(!memcmp(saved, memory, sizeof(saved)) && memory[103] == 11);
        const struct hpclang_rpl_reader reader = {read_nibble, NULL};
        struct hpclang_rpl_port_cursor cursor = {0, 0x40000u, 0};
        struct hpclang_rpl_port_entry entry;
        assert(hpclang_rpl_port_next(&reader, &cursor, &entry) == 1 && entry.library_number == 123);
        assert(hpclang_rpl_port_next(&reader, &cursor, &entry) == 1 && entry.address == 43);
        assert(entry.name_length == 8 && !memcmp(entry.name, "PORTZERO", 8));
        assert(hpclang_rpl_port_next(&reader, &cursor, &entry) == 0);
        uint32_t before = writes;
        assert(hpclang_rpl_port1_create_backup(&io, limit, packed, 54) ==
               HPCLANG_RPL_MUTATION_EXISTS);
        assert(writes == before);
    }
}

static void test_port1_library_append(void)
{
    const char *backup = "26b20130008005f42545a55425f48041620900003210119200f9e3";
    const char *library = "04b2062000108510b7000000000000000000000d5c2";
    for (unsigned failure = 0; failure < 6; ++failure) {
        struct hpclang_rpl_mutation_io io = setup(1);
        uint8_t packed[22] = {0};
        for (uint32_t i = 0; i < 43; ++i) {
            uint8_t n = library[i] <= '9' ? library[i] - '0' : library[i] - 'a' + 10;
            packed[i / 2] |= n << (4 * (i & 1));
        }
        for (uint32_t i = 0; i < 54; ++i)
            memory[i] = backup[i] <= '9' ? backup[i] - '0' : backup[i] - 'a' + 10;
        uint8_t saved[54];
        memcpy(saved, memory, sizeof saved);
        uint32_t limit = 103;
        memory[limit] = 11;
        if (failure == 1)
            --limit;
        else if (failure == 2)
            packed[21] ^= 1;
        else if (failure == 3)
            memory[53] ^= 1;
        else if (failure == 4)
            rejected_read = 102;
        else if (failure == 5)
            packed[0] = 0x62;
        int result = hpclang_rpl_port1_create_library(&io, limit, packed, 43);
        if (failure) {
            assert(result != HPCLANG_RPL_MUTATION_OK && writes == 0);
            assert(memory[103] == 11);
            continue;
        }
        assert(result == HPCLANG_RPL_MUTATION_OK && memory[103] == 11);
        assert(!memcmp(saved, memory, sizeof saved));
        const struct hpclang_rpl_reader reader = {read_nibble, NULL};
        struct hpclang_rpl_port_cursor cursor = {0, 0x40000u, 0};
        struct hpclang_rpl_port_entry entry;
        assert(hpclang_rpl_port_next(&reader, &cursor, &entry) == 1 && entry.address == 0);
        assert(hpclang_rpl_port_next(&reader, &cursor, &entry) == 1 && entry.address == 54);
        assert(entry.library_number == 123 && entry.name_length == 1 && entry.name[0] == 'X');
        assert(hpclang_rpl_port_next(&reader, &cursor, &entry) == 0);
        uint32_t before = writes;
        assert(hpclang_rpl_port1_create_library(&io, limit, packed, 43) ==
               HPCLANG_RPL_MUTATION_EXISTS);
        assert(writes == before);
    }
}

static void test_port1_append_publication_failures(void)
{
    const char *encodings[] = {"26b20130008005f42545a55425f48041620900003210119200f9e3",
                               "04b2062000108510b7000000000000000000000d5c2"};
    for (unsigned library = 0; library < 2; ++library) {
        uint32_t span = (uint32_t)strlen(encodings[library]);
        uint32_t prefix = (uint32_t)strlen(encodings[!library]);
        uint8_t packed[27] = {0};
        for (uint32_t i = 0; i < span; ++i) {
            char ch = encodings[library][i];
            packed[i / 2] |= (uint8_t)(ch <= '9' ? ch - '0' : ch - 'a' + 10) << (4 * (i & 1));
        }
        for (uint32_t fail = 0; fail <= span + 6; ++fail) {
            struct hpclang_rpl_mutation_io io = setup(1);
            for (uint32_t i = 0; i < prefix; ++i) {
                char ch = encodings[!library][i];
                memory[i] = (uint8_t)(ch <= '9' ? ch - '0' : ch - 'a' + 10);
            }
            uint8_t saved[54];
            memcpy(saved, memory, prefix);
            uint32_t limit = prefix + span + 6;
            memory[limit] = 11;
            rejected_write = fail;
            int result = library ? hpclang_rpl_port1_create_library(&io, limit, packed, span)
                                 : hpclang_rpl_port1_create_backup(&io, limit, packed, span);
            assert(writes == fail && memory[limit] == 11);
            assert(!memcmp(saved, memory, prefix));
            if (fail < span + 1) {
                assert(result == HPCLANG_RPL_MUTATION_IO);
                assert(get_word(prefix, 5) == 0); /* Old chain still terminates here. */
            } else if (fail < span + 6) {
                assert(result == HPCLANG_RPL_MUTATION_INCOMPLETE);
            } else {
                assert(result == HPCLANG_RPL_MUTATION_OK);
                for (uint32_t i = 0; i < span; ++i)
                    assert(memory[prefix + i] == ((packed[i / 2] >> (4 * (i & 1))) & 15));
                for (uint32_t i = 0; i < 6; ++i)
                    assert(memory[prefix + span + i] == 0);
            }
        }
    }
}

struct port1_guard_fixture
{
    uint32_t start, end, calls;
    int result;
};

/* One explicitly supplied reference, not production root discovery. Exercise
 * the real edit guard with predicted page mappings and physical alias checks. */
struct port1_mapped_reference
{
    uint32_t map[256], port_map[256], target, span, calls;
    uint8_t owners[64];
    struct hpclang_rpl_rom_bank bank;
};

static int check_port1_mapped_reference(void *context, uint32_t start, uint32_t end)
{
    struct port1_mapped_reference *reference = context;
    ++reference->calls;
    uint32_t selected[256];
    memcpy(selected, reference->map, sizeof selected);
    int result = hpclang_rpl_stock_bank_window_select(reference->map + 64, reference->owners,
                                                      &reference->bank, selected + 64);
    if (result)
        return HPCLANG_RPL_MUTATION_UNSUPPORTED;
    result = hpclang_rpl_stock_spans_overlap(selected, reference->target, reference->span,
                                             reference->port_map, start, end - start);
    return result < 0 ? HPCLANG_RPL_MUTATION_MALFORMED
           : result   ? HPCLANG_RPL_MUTATION_BUSY
                      : HPCLANG_RPL_MUTATION_OK;
}

static void test_port1_mapping_guard(void)
{
    for (unsigned remove = 0; remove < 2; ++remove)
        for (unsigned mode = 0; mode < 6; ++mode) {
            struct hpclang_rpl_mutation_io io = setup(1);
            const struct hpclang_rpl_reader reader = {read_nibble, NULL};
            put_word(0x82000, 5, 0x029bf);
            put_word(0x82005, 2, 'A');
            uint8_t *packed = NULL;
            uint32_t span;
            assert(!hpclang_rpl_backup_encode(&reader, 0x82000, 7, (const uint8_t *)"DATA", 4,
                                              &packed, &span));
            assert(!hpclang_rpl_port1_create_backup(&io, 256, packed, span));
            free(packed);
            put_word(0x82005, 2, 'B');
            assert(!hpclang_rpl_backup_encode(&reader, 0x82000, 7, (const uint8_t *)"DATA", 4,
                                              &packed, &span));
            struct port1_mapped_reference reference = {
                .target = 0x40000, .span = 1, .bank = {0x48000, 0x18000}};
            for (unsigned i = 0; i < 256; ++i) {
                reference.map[i] = i * 0x800u;
                reference.port_map[i] = 0x08000000u + i * 0x800u;
            }
            for (unsigned i = 0; i < 64; ++i) {
                reference.map[64 + i] = 0x08020000u + i * 0x800u;
                reference.port_map[i] = 0x08020000u + i * 0x800u;
            }
            int expected = HPCLANG_RPL_MUTATION_BUSY;
            if (mode == 0) {
                /* Same logical address, physically disjoint after selection. */
                expected = HPCLANG_RPL_MUTATION_OK;
            } else if (mode == 1) {
                reference.owners[0] = 2; /* ERAM survives Flash selection. */
            } else if (mode == 2) {
                reference.target = 0x80000;
                reference.map[128] = 0x08020000; /* A differently addressed alias. */
            } else if (mode == 3) {
                reference.target = 0x40fff;
                reference.span = 2;
                reference.owners[1] = 2;
                reference.map[65] = 0x08020000; /* Mixed span's second page aliases. */
            } else if (mode == 4) {
                reference.owners[0] = reference.owners[63] = 2;
                reference.map[127] = 1; /* Late invalid input cannot hide behind a hit. */
                expected = HPCLANG_RPL_MUTATION_UNSUPPORTED;
            } else {
                reference.target = 0xfffff;
                reference.span = 2;
                expected = HPCLANG_RPL_MUTATION_MALFORMED;
            }
            const struct hpclang_rpl_port1_guard guard = {check_port1_mapped_reference, &reference};
            uint8_t before[256];
            memcpy(before, memory, sizeof before);
            uint32_t before_writes = writes;
            int result = remove ? hpclang_rpl_port1_remove_backup(&io, 256, (const uint8_t *)"DATA",
                                                                  4, &guard)
                                : hpclang_rpl_port1_replace_backup(&io, 256, packed, span, &guard);
            assert(result == expected && reference.calls == 1);
            if (expected) {
                assert(writes == before_writes);
                assert(!memcmp(before, memory, sizeof before));
            } else {
                assert(writes > before_writes);
                assert(memcmp(before, memory, sizeof before));
            }
            free(packed);
        }
}

static int check_port1_fixture(void *context, uint32_t start, uint32_t end)
{
    struct port1_guard_fixture *fixture = context;
    fixture->start = start;
    fixture->end = end;
    ++fixture->calls;
    return fixture->result;
}

static const uint8_t renamed_library[] = {0x40, 0x2b, 0x80, 0x02, 0x00, 0x02, 0x58, 0x59,
                                          0x02, 0x7b, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                          0x00, 0x00, 0x00, 0x00, 0x90, 0x59, 0x02};

static void test_port1_edit_owned_suffix(void)
{
    struct port1_guard_fixture fixture = {0};
    const struct hpclang_rpl_port1_guard guard = {check_port1_fixture, &fixture};
    struct hpclang_rpl_mutation_io io = setup(1);
    const struct hpclang_rpl_reader reader = {read_nibble, NULL};
    put_word(0x82000, 5, 0x029bf);
    put_word(0x82005, 2, 'A');
    uint8_t *small = NULL, *same = NULL, *tail = NULL, *large = NULL;
    uint32_t small_span, same_span, tail_span, large_span;
    assert(hpclang_rpl_backup_encode(&reader, 0x82000, 7, (const uint8_t *)"DATA", 4, &small,
                                     &small_span) == 0);
    put_word(0x82005, 2, 'B');
    assert(hpclang_rpl_backup_encode(&reader, 0x82000, 7, (const uint8_t *)"DATA", 4, &same,
                                     &same_span) == 0);
    assert(same_span == small_span);
    put_word(0x82005, 2, 'T');
    assert(hpclang_rpl_backup_encode(&reader, 0x82000, 7, (const uint8_t *)"TAIL", 4, &tail,
                                     &tail_span) == 0);
    put_word(0x82000, 5, 0x02a2c);
    put_word(0x82005, 5, 5);
    assert(hpclang_rpl_backup_encode(&reader, 0x82000, 10, (const uint8_t *)"DATA", 4, &large,
                                     &large_span) == 0);
    uint32_t limit = large_span + tail_span + 6;
    assert(hpclang_rpl_port1_create_backup(&io, limit, small, small_span) == 0);
    assert(hpclang_rpl_port1_create_backup(&io, limit, tail, tail_span) == 0);
    memory[limit] = 11;
    uint32_t before = writes;
    assert(hpclang_rpl_port1_replace_backup(&io, limit, large, large_span, NULL) ==
           HPCLANG_RPL_MUTATION_UNAVAILABLE);
    const struct hpclang_rpl_port1_guard missing = {0};
    assert(hpclang_rpl_port1_remove_backup(&io, limit, (const uint8_t *)"DATA", 4, &missing) ==
           HPCLANG_RPL_MUTATION_UNAVAILABLE);
    fixture.result = HPCLANG_RPL_MUTATION_BUSY;
    assert(hpclang_rpl_port1_replace_backup(&io, limit, large, large_span, &guard) ==
           HPCLANG_RPL_MUTATION_BUSY);
    assert(fixture.start == 0 && fixture.end == small_span + tail_span && fixture.calls == 1);
    assert(hpclang_rpl_port1_remove_backup(&io, limit, (const uint8_t *)"DATA", 4, &guard) ==
           HPCLANG_RPL_MUTATION_BUSY);
    fixture.result = HPCLANG_RPL_MUTATION_IO;
    assert(hpclang_rpl_port1_replace_backup(&io, limit, same, same_span, &guard) ==
           HPCLANG_RPL_MUTATION_IO);
    assert(fixture.start == 0 && fixture.end == small_span && fixture.calls == 3);
    assert(writes == before);
    fixture.result = HPCLANG_RPL_MUTATION_BUSY;
    /* Same-size edits never move the following record or the allocator pad. */
    rejected_read = small_span + tail_span + 5u;
    assert(!hpclang_rpl_port1_replace_backup(&io, limit, small, small_span, &guard));
    assert(!hpclang_rpl_port1_replace_backup(&io, limit, tail, tail_span, &guard));
    /* Reading an exact match needs no writable prefix. A changed record must
     * fit in that prefix even when the rest of the directory is read-only. */
    assert(!hpclang_rpl_port1_replace_backup(&io, 0, tail, tail_span, &guard));
    assert(hpclang_rpl_port1_replace_backup(&io, small_span - 1, same, same_span, &guard) ==
           HPCLANG_RPL_MUTATION_NOSPACE);
    assert(fixture.calls == 3 && writes == before);
    assert(hpclang_rpl_port1_replace_backup(&io, small_span, same, same_span, &guard) ==
           HPCLANG_RPL_MUTATION_BUSY);
    assert(writes == before);
    rejected_read = UINT32_MAX;
    assert(hpclang_rpl_port1_remove_backup(&io, limit, (const uint8_t *)"TAIL", 4, &guard) ==
           HPCLANG_RPL_MUTATION_BUSY);
    assert(fixture.start == small_span && fixture.end == small_span + tail_span);
    assert(writes == before);
    fixture.result = HPCLANG_RPL_MUTATION_OK;
    uint8_t suffix[256];
    assert(limit - small_span <= sizeof suffix);
    memcpy(suffix, memory + small_span, limit - small_span);
    assert(!hpclang_rpl_port1_replace_backup(&io, small_span, same, same_span, &guard));
    assert(writes == before + same_span &&
           !memcmp(suffix, memory + small_span, limit - small_span));
    before = writes;
    assert(hpclang_rpl_port1_replace_backup(&io, limit - 1, large, large_span, &guard) ==
           HPCLANG_RPL_MUTATION_NOSPACE);
    assert(writes == before);
    rejected_read = limit - 1;
    assert(hpclang_rpl_port1_replace_backup(&io, limit, large, large_span, &guard) ==
           HPCLANG_RPL_MUTATION_IO);
    assert(writes == before);
    rejected_read = UINT32_MAX;
    assert(hpclang_rpl_port1_replace_backup(&io, limit, large, large_span, &guard) == 0);
    assert(memory[limit] == 11);
    struct hpclang_rpl_port_cursor cursor = {0, 0x40000u, 0};
    struct hpclang_rpl_port_entry entry;
    assert(hpclang_rpl_port_next(&reader, &cursor, &entry) == 1 && entry.value_span == 10);
    assert(hpclang_rpl_port_next(&reader, &cursor, &entry) == 1 && entry.address == large_span);
    assert(!memcmp(entry.name, "TAIL", 4));
    assert_char_at(entry.value_address, 'T');
    assert(hpclang_rpl_port1_replace_backup(&io, limit, small, small_span, &guard) == 0);
    cursor = (struct hpclang_rpl_port_cursor){0, 0x40000u, 0};
    assert(hpclang_rpl_port_next(&reader, &cursor, &entry) == 1);
    assert_char_at(entry.value_address, 'A');
    assert(hpclang_rpl_port_next(&reader, &cursor, &entry) == 1 && entry.address == small_span);
    assert_char_at(entry.value_address, 'T');
    before = writes;
    small[0] ^= 1;
    assert(hpclang_rpl_port1_replace_backup(&io, limit, small, small_span, &guard) ==
           HPCLANG_RPL_MUTATION_MALFORMED);
    small[0] ^= 1;
    assert(writes == before);
    assert(hpclang_rpl_port1_remove_backup(&io, limit, (const uint8_t *)"MISS", 4, &guard) ==
           HPCLANG_RPL_MUTATION_NOT_FOUND);
    assert(writes == before);
    assert(hpclang_rpl_port1_remove_backup(&io, limit, (const uint8_t *)"DATA", 4, &guard) == 0);
    cursor = (struct hpclang_rpl_port_cursor){0, 0x40000u, 0};
    assert(hpclang_rpl_port_next(&reader, &cursor, &entry) == 1 && entry.address == 0);
    assert_char_at(entry.value_address, 'T');
    assert(hpclang_rpl_port_next(&reader, &cursor, &entry) == 0);
    assert(hpclang_rpl_port1_remove_backup(&io, limit, (const uint8_t *)"TAIL", 4, &guard) == 0);
    assert(get_word(0, 5) == 0 && memory[limit] == 11);

    /* A surviving Port 1 backup points inside DATA. Removal would leave
     * its ACPTR dangling even though the external root guard permits it. */
    io = setup(1);
    put_word(0x82000, 5, 0x2baau);
    put_word(0x82005, 5, 0x40001u);
    put_word(0x8200a, 5, 0);
    uint8_t *alias = NULL;
    uint32_t alias_span;
    assert(!hpclang_rpl_backup_encode(&reader, 0x82000, 15, (const uint8_t *)"REF", 3, &alias,
                                      &alias_span));
    assert(!hpclang_rpl_port1_create_backup(&io, 256, small, small_span));
    assert(!hpclang_rpl_port1_create_backup(&io, 256, alias, alias_span));
    before = writes;
    fixture.result = HPCLANG_RPL_MUTATION_UNSUPPORTED;
    assert(hpclang_rpl_port1_replace_backup(&io, 256, same, same_span, &guard) ==
           HPCLANG_RPL_MUTATION_BUSY);
    assert(hpclang_rpl_port1_remove_backup(&io, 256, (const uint8_t *)"DATA", 4, &guard) ==
           HPCLANG_RPL_MUTATION_BUSY);
    assert(hpclang_rpl_port1_remove_backup(&io, 256, (const uint8_t *)"REF", 3, &guard) ==
           HPCLANG_RPL_MUTATION_UNSUPPORTED);
    assert(writes == before);
    fixture.result = HPCLANG_RPL_MUTATION_OK;
    assert(hpclang_rpl_port1_remove_backup(&io, 256, (const uint8_t *)"DATA", 4, &guard) ==
           HPCLANG_RPL_MUTATION_BUSY);
    assert(writes == before);
    assert(!hpclang_rpl_port1_remove_backup(&io, 256, (const uint8_t *)"REF", 3, &guard));
    free(alias);
    alias = NULL;
    assert(!hpclang_rpl_backup_encode(&reader, 0x82000, 15, (const uint8_t *)"DATA", 4, &alias,
                                      &alias_span));
    before = writes;
    assert(hpclang_rpl_port1_replace_backup(&io, 256, alias, alias_span, &guard) ==
           HPCLANG_RPL_MUTATION_BUSY);
    assert(writes == before);
    assert(!hpclang_rpl_port1_remove_backup(&io, 256, (const uint8_t *)"DATA", 4, &guard));
    free(alias);

    /* A backup before the target stays in place, but its ACPTR still blocks
     * removal of the later record. */
    io = setup(1);
    put_word(0x82000, 5, 0x2baa);
    put_word(0x82005, 5, 0x40040u);
    put_word(0x8200a, 5, 0);
    uint32_t prefix_span;
    assert(!hpclang_rpl_backup_encode(&reader, 0x82000, 15, (const uint8_t *)"LINK", 4, &alias,
                                      &prefix_span));
    assert(prefix_span <= 0x40u && 0x40u < prefix_span + small_span);
    assert(!hpclang_rpl_port1_create_backup(&io, 256, alias, prefix_span));
    assert(!hpclang_rpl_port1_create_backup(&io, 256, small, small_span));
    before = writes;
    assert(hpclang_rpl_port1_remove_backup(&io, 256, (const uint8_t *)"DATA", 4, &guard) ==
           HPCLANG_RPL_MUTATION_BUSY);
    assert(writes == before);
    free(alias);

    /* The 68-nibble library's configuration points to the following DATA
     * record at native address 0x40044. The external guard permits the edit. */
    static const uint8_t config[] = {0x40, 0x2b, 0xf0, 0x03, 0x00, 0x01, 0x58, 0x01, 0x7b,
                                     0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x05,
                                     0x00, 0xd0, 0xd9, 0x02, 0xaa, 0x2b, 0x40, 0x04, 0x40,
                                     0x21, 0x3c, 0xb2, 0x12, 0x03, 0xb7, 0x16};
    io = setup(1);
    fixture.result = HPCLANG_RPL_MUTATION_OK;
    assert(!hpclang_rpl_port1_create_library(&io, 256, config, 68));
    assert(!hpclang_rpl_port1_create_backup(&io, 256, small, small_span));
    before = writes;
    assert(hpclang_rpl_port1_replace_backup(&io, 256, same, same_span, &guard) ==
           HPCLANG_RPL_MUTATION_BUSY);
    assert(hpclang_rpl_port1_remove_backup(&io, 256, (const uint8_t *)"DATA", 4, &guard) ==
           HPCLANG_RPL_MUTATION_BUSY);
    assert(writes == before);

    /* A saved directory has its own chain and no HOME attachment prefix. */
    for (unsigned live = 0; live < 2; ++live) {
        io = setup(1);
        uint32_t dir = 0x82000;
        put_word(dir, 5, DORRP);
        put_word(dir + 5, 3, 0x7ff);
        put_word(dir + 8, 5, 10);
        put_word(dir + 13, 5, 0);
        put_word(dir + 18, 2, 0);
        put_word(dir + 20, 5, 0x2baa);
        put_word(dir + 25, 5, live ? 0x40001 : 0x90000);
        put_word(dir + 30, 5, 0);
        uint8_t *saved = NULL;
        uint32_t saved_span;
        assert(!hpclang_rpl_backup_encode(&reader, dir, 35, (const uint8_t *)"DIR", 3, &saved,
                                          &saved_span));
        assert(!hpclang_rpl_port1_create_backup(&io, 256, small, small_span));
        assert(!hpclang_rpl_port1_create_backup(&io, 256, saved, saved_span));
        before = writes;
        int removed = hpclang_rpl_port1_remove_backup(&io, 256, (const uint8_t *)"DATA", 4, &guard);
        assert(removed == (live ? HPCLANG_RPL_MUTATION_BUSY : HPCLANG_RPL_MUTATION_OK));
        if (live)
            assert(writes == before);
        else {
            cursor = (struct hpclang_rpl_port_cursor){0, 256, 0};
            assert(hpclang_rpl_port_next(&reader, &cursor, &entry) == 1 && entry.address == 0);
            assert(get_word(entry.value_address + 25, 5) == 0x90000);
        }
        free(saved);
    }

    /* Only a header-only library can follow a size-changing edit. Even then
     * the guard must cover the original library and can refuse before writes. */
    io = setup(1);
    assert(hpclang_rpl_port1_create_backup(&io, 256, small, small_span) == 0);
    const char *library = "04b2062000108510b7000000000000000000000d5c2";
    uint8_t header[43];
    for (unsigned i = 0; i < sizeof(header); ++i)
        header[i] = library[i] <= '9' ? library[i] - '0' : library[i] - 'a' + 10;
    memcpy(memory + small_span, header, sizeof(header));
    before = writes;
    fixture.result = HPCLANG_RPL_MUTATION_BUSY;
    assert(hpclang_rpl_port1_remove_backup(&io, 256, (const uint8_t *)"DATA", 4, &guard) ==
           HPCLANG_RPL_MUTATION_BUSY);
    assert(fixture.start == 0 && fixture.end == small_span + sizeof(header) && writes == before);
    fixture.result = HPCLANG_RPL_MUTATION_OK;
    assert(!hpclang_rpl_port1_replace_backup(&io, 256, large, large_span, &guard));
    assert(!memcmp(memory + large_span, header, sizeof(header)));
    assert(!hpclang_rpl_port1_remove_backup(&io, 256, (const uint8_t *)"DATA", 4, &guard));
    assert(!memcmp(memory, header, sizeof(header)));
    cursor = (struct hpclang_rpl_port_cursor){0, 256, 0};
    assert(hpclang_rpl_port_next(&reader, &cursor, &entry) == 1 && entry.library_number == 123);
    assert(hpclang_rpl_port_next(&reader, &cursor, &entry) == 0);

    before = writes;
    assert(hpclang_rpl_port1_remove_library(&io, 256, 124, &guard) ==
           HPCLANG_RPL_MUTATION_NOT_FOUND);
    assert(hpclang_rpl_port1_remove_library(&io, 256, 4096, &guard) ==
           HPCLANG_RPL_MUTATION_MALFORMED);
    assert(hpclang_rpl_port1_replace_library(&io, 256, 124, renamed_library, 45, &guard) ==
           HPCLANG_RPL_MUTATION_MALFORMED);
    uint8_t invalid[sizeof(renamed_library)];
    memcpy(invalid, renamed_library, sizeof(invalid));
    invalid[20] ^= 0x10; /* CRC */
    assert(hpclang_rpl_port1_replace_library(&io, 256, 123, invalid, 45, &guard) ==
           HPCLANG_RPL_MUTATION_MALFORMED);
    fixture.result = HPCLANG_RPL_MUTATION_BUSY;
    assert(hpclang_rpl_port1_remove_library(&io, 256, 123, &guard) == HPCLANG_RPL_MUTATION_BUSY);
    assert(writes == before);
    fixture.result = HPCLANG_RPL_MUTATION_OK;
    assert(!hpclang_rpl_port1_create_backup(&io, 256, small, small_span));
    assert(!hpclang_rpl_port1_replace_library(&io, 256, 123, renamed_library, 45, &guard));
    assert(fixture.start == 0 && fixture.end == sizeof(header) + small_span);
    cursor = (struct hpclang_rpl_port_cursor){0, 256, 0};
    assert(hpclang_rpl_port_next(&reader, &cursor, &entry) == 1 && entry.library_number == 123);
    assert(entry.name_length == 2 && !memcmp(entry.name, "XY", 2));
    assert(hpclang_rpl_port_next(&reader, &cursor, &entry) == 1 && entry.address == 45);
    assert(entry.name_length == 4 && !memcmp(entry.name, "DATA", 4));
    assert(!hpclang_rpl_port1_remove_library(&io, 256, 123, &guard));
    assert(fixture.start == 0 && fixture.end == 45 + small_span);
    cursor = (struct hpclang_rpl_port_cursor){0, 256, 0};
    assert(hpclang_rpl_port_next(&reader, &cursor, &entry) == 1 && entry.address == 0);
    assert(entry.name_length == 4 && !memcmp(entry.name, "DATA", 4));
    assert(hpclang_rpl_port_next(&reader, &cursor, &entry) == 0);

    /* A CRC-valid nonzero offset or even a single unreferenced body nibble
     * precludes movement. A same-size replacement leaves either library fixed. */
    for (unsigned body = 0; body <= 1; ++body) {
        io = setup(1);
        assert(!hpclang_rpl_port1_create_backup(&io, 256, small, small_span));
        memcpy(memory + small_span, header, sizeof(header));
        uint32_t fixed_at = small_span + sizeof(header);
        memcpy(memory + fixed_at, header, sizeof(header));
        put_word(fixed_at + 16, 3, 124);
        put_word(fixed_at + 5, 5, sizeof(header) - 5 + body);
        memory[fixed_at + (body ? 39 : 19)] = 1;
        uint32_t crc = 0;
        for (unsigned i = 5; i < sizeof(header) - 4 + body; ++i)
            crc = (crc >> 4) ^ (((crc ^ memory[fixed_at + i]) & 15u) * 0x1081u);
        put_word(fixed_at + sizeof(header) - 4 + body, 4, crc);
        before = writes;
        assert(hpclang_rpl_port1_replace_backup(&io, 256, large, large_span, &guard) ==
               HPCLANG_RPL_MUTATION_UNSUPPORTED);
        assert(hpclang_rpl_port1_remove_backup(&io, 256, (const uint8_t *)"DATA", 4, &guard) ==
               HPCLANG_RPL_MUTATION_UNSUPPORTED);
        assert(hpclang_rpl_port1_remove_library(&io, 256, 123, &guard) ==
               HPCLANG_RPL_MUTATION_UNSUPPORTED);
        fixture.result = HPCLANG_RPL_MUTATION_BUSY;
        assert(hpclang_rpl_port1_remove_library(&io, 256, 124, &guard) ==
               HPCLANG_RPL_MUTATION_BUSY);
        assert(fixture.start == fixed_at && fixture.end == fixed_at + sizeof(header) + body);
        fixture.result = HPCLANG_RPL_MUTATION_OK;
        uint8_t executable[22] = {0};
        for (unsigned i = 0; i < sizeof(header) + body; ++i)
            executable[i / 2] |= memory[fixed_at + i] << (4 * (i % 2));
        assert(!hpclang_rpl_port1_replace_library(&io, 256, 124, executable, sizeof(header) + body,
                                                  &guard));
        /* A different CRC-valid library with the same ID still cannot install
         * this opaque body. Change only the resident title and its CRC. */
        memory[fixed_at + 12] ^= 1;
        crc = 0;
        for (unsigned i = 5; i < sizeof(header) - 4 + body; ++i)
            crc = (crc >> 4) ^ (((crc ^ memory[fixed_at + i]) & 15u) * 0x1081u);
        put_word(fixed_at + sizeof(header) - 4 + body, 4, crc);
        assert(hpclang_rpl_port1_replace_library(&io, 256, 124, executable, sizeof(header) + body,
                                                 &guard) == HPCLANG_RPL_MUTATION_UNSUPPORTED);
        assert(writes == before);
        assert(!hpclang_rpl_port1_replace_backup(&io, 256, same, same_span, &guard));
        assert(fixture.start == 0 && fixture.end == small_span);
        cursor = (struct hpclang_rpl_port_cursor){0, 256, 0};
        assert(hpclang_rpl_port_next(&reader, &cursor, &entry) == 1);
        assert_char_at(entry.value_address, 'B');
        assert(!hpclang_rpl_port1_create_backup(&io, 256, tail, tail_span));
        before = writes;
        fixture.result = HPCLANG_RPL_MUTATION_BUSY;
        assert(hpclang_rpl_port1_remove_library(&io, 256, 124, &guard) ==
               HPCLANG_RPL_MUTATION_BUSY);
        assert(fixture.start == fixed_at &&
               fixture.end == fixed_at + sizeof(header) + body + tail_span);
        assert(writes == before);
        fixture.result = HPCLANG_RPL_MUTATION_OK;
        assert(!hpclang_rpl_port1_remove_library(&io, 256, 124, &guard));
        assert(hpclang_rpl_port_next(&reader, &cursor, &entry) == 1 && entry.library_number == 123);
        assert(hpclang_rpl_port_next(&reader, &cursor, &entry) == 1 && entry.address == fixed_at);
        assert(entry.name_length == 4 && !memcmp(entry.name, "TAIL", 4));
        assert_char_at(entry.value_address, 'T');
        assert(hpclang_rpl_port_next(&reader, &cursor, &entry) == 0);
        uint32_t last = cursor.address;
        assert(!hpclang_rpl_port1_create_library(&io, 256, executable, sizeof(header) + body));
        assert(!hpclang_rpl_port1_remove_library(&io, 256, 124, &guard));
        assert(fixture.start == last && fixture.end == last + sizeof(header) + body);
    }
    /* Growth, shrinkage, same-size replacement and deletion must distinguish
     * interrupted commits from preflight I/O errors at every write boundary. */
    for (unsigned mode = 0; mode < 4; ++mode) {
        const uint8_t *old = mode == 1 ? large : small;
        uint32_t old_span = mode == 1 ? large_span : small_span;
        const uint8_t *next = mode == 0 ? large : mode == 1 ? small : same;
        uint32_t next_span = mode == 0 ? large_span : mode == 3 ? 0 : small_span;
        uint32_t expected_writes = next_span + (mode == 2 ? 0 : tail_span + 6);
        for (uint32_t fault = 0; fault <= expected_writes; ++fault) {
            io = setup(1);
            fixture.result = 0;
            assert(!hpclang_rpl_port1_create_backup(&io, 256, old, old_span));
            assert(!hpclang_rpl_port1_create_backup(&io, 256, tail, tail_span));
            memory[256] = 11;
            writes = 0;
            rejected_write = fault;
            int result =
                mode == 3
                    ? hpclang_rpl_port1_remove_backup(&io, 256, (const uint8_t *)"DATA", 4, &guard)
                    : hpclang_rpl_port1_replace_backup(&io, 256, next, next_span, &guard);
            assert(result == (fault == expected_writes ? HPCLANG_RPL_MUTATION_OK
                                                       : HPCLANG_RPL_MUTATION_INCOMPLETE));
            assert(writes == fault && memory[256] == 11);
            if (fault == expected_writes) {
                cursor = (struct hpclang_rpl_port_cursor){0, 0x40000u, 0};
                if (mode != 3)
                    assert(hpclang_rpl_port_next(&reader, &cursor, &entry) == 1 &&
                           entry.span == next_span);
                assert(hpclang_rpl_port_next(&reader, &cursor, &entry) == 1);
                assert_char_at(entry.value_address, 'T');
                assert(hpclang_rpl_port_next(&reader, &cursor, &entry) == 0);
            }
        }
        if (mode == 2)
            continue;
        io = setup(1);
        assert(!hpclang_rpl_port1_create_backup(&io, 256, old, old_span));
        assert(!hpclang_rpl_port1_create_backup(&io, 256, tail, tail_span));
        writes = 0;
        rejected_commit_read = old_span + (mode == 0 ? tail_span + 4 : 1);
        int result =
            mode == 3
                ? hpclang_rpl_port1_remove_backup(&io, 256, (const uint8_t *)"DATA", 4, &guard)
                : hpclang_rpl_port1_replace_backup(&io, 256, next, next_span, &guard);
        assert(result == HPCLANG_RPL_MUTATION_INCOMPLETE && writes == 1);
    }
    free(small);
    free(same);
    free(tail);
    free(large);
}

struct root_cut
{
    uint32_t *root, original;
};
static int read_after_root_cut(void *context, uint32_t address, uint8_t *value)
{
    const struct root_cut *cut = context;
    return *cut->root == cut->original && read_nibble(NULL, address, value);
}

static int port0_fault_operation(const struct hpclang_rpl_mutation_io *io, unsigned operation,
                                 const uint8_t *packed, uint32_t span)
{
    if (operation == 0)
        return hpclang_rpl_port0_create_backup(io, packed, span);
    if (operation == 1)
        return hpclang_rpl_port0_replace_backup(io, packed, span);
    if (operation == 3)
        return hpclang_rpl_port0_create_library(io, packed, span);
    return hpclang_rpl_port0_remove_backup(io, (const uint8_t *)"DATA", 4);
}

static void test_port0_commit_failures(void)
{
    uint8_t *before = malloc(sizeof memory);
    assert(before);
    for (unsigned operation = 0; operation < 4; ++operation) {
        struct hpclang_rpl_mutation_io io = setup(1);
        uint32_t root = prepare_named_char('H');
        put_word(0x80716, 5, root + 7);
        put_word(get_word(DSKTOP, 5), 5, root);
        uint32_t *roots[] = {&root, &root};
        io.native_roots = roots;
        io.native_root_count = 2; /* Duplicate root identity remains supported. */
        const struct hpclang_rpl_reader reader = {read_nibble, NULL};
        put_word(0x82000, 5, 0x029bf);
        put_word(0x82005, 2, 'A');
        uint8_t *packed;
        uint32_t span;
        assert(!hpclang_rpl_backup_encode(&reader, 0x82000, 7, (const uint8_t *)"DATA", 4, &packed,
                                          &span));
        if (operation == 1 || operation == 2) {
            assert(!hpclang_rpl_port0_create_backup(&io, packed, span));
            free(packed);
            root = get_word(0x80716, 5); /* Preserve the old wrapper via TEMP. */
            put_word(0x82005, 2, 'B');
            assert(!hpclang_rpl_backup_encode(&reader, 0x82000, 7, (const uint8_t *)"DATA", 4,
                                              &packed, &span));
        }
        if (operation == 3) {
            const char *library = "04b2062000108510b7000000000000000000000d5c2";
            free(packed);
            packed = calloc(22, 1);
            assert(packed);
            span = 43;
            for (uint32_t i = 0; i < span; ++i) {
                uint8_t nibble = library[i] <= '9' ? library[i] - '0' : library[i] - 'a' + 10;
                packed[i / 2] |= nibble << (4 * (i & 1));
            }
        }
        uint32_t original = root;
        memcpy(before, memory, sizeof memory);
        writes = 0;
#ifdef HPCLANG_TEST_WRAP_ALLOC
        allocation_attempts = 0;
        track_allocation = reject_allocation = 1;
        int allocation_result = port0_fault_operation(&io, operation, packed, span);
        track_allocation = reject_allocation = 0;
        assert(allocation_result == HPCLANG_RPL_MUTATION_NOMEM && allocation_attempts == 1);
        assert(!writes && root == original && !memcmp(before, memory, sizeof memory));
#endif
        assert(!port0_fault_operation(&io, operation, packed, span));
        uint32_t total = writes;
        assert(total);
        for (uint32_t cut = 0; cut < total; ++cut) {
            memcpy(memory, before, sizeof memory);
            root = original;
            writes = 0;
            rejected_write = cut;
            assert(port0_fault_operation(&io, operation, packed, span) ==
                   HPCLANG_RPL_MUTATION_INCOMPLETE);
            assert(writes == cut);
        }
        rejected_write = UINT32_MAX;
        memcpy(memory, before, sizeof memory);
        root = original;
        writes = 0;
        rejected_read = 0x80716;
        assert(port0_fault_operation(&io, operation, packed, span) == HPCLANG_RPL_MUTATION_IO);
        assert(!writes && root == original && !memcmp(before, memory, sizeof memory));
        rejected_read = UINT32_MAX;
        if (!operation) {
            struct root_cut cut = {&root, original};
            io.context = &cut;
            io.read_nibble = read_after_root_cut;
            assert(port0_fault_operation(&io, operation, packed, span) ==
                   HPCLANG_RPL_MUTATION_INCOMPLETE);
            assert(root != original && !writes); /* ARM change precedes Saturn writes. */
        }
        free(packed);
    }
    free(before);
}

static void test_port0_reinstall_program_library(void)
{
    static const uint8_t program[] = {0x40, 0x2b, 0x70, 0x03, 0x00, 0x01, 0x58, 0x01, 0xec, 0x06,
                                      0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x05, 0x00, 0xd0,
                                      0xd9, 0x02, 0xbf, 0x29, 0x10, 0xb4, 0x12, 0x03, 0x4b, 0x85};
    static const uint8_t empty[] = {0x40, 0x2b, 0x00, 0x03, 0x00, 0x01, 0x58, 0x01, 0xec,
                                    0x06, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x05,
                                    0x00, 0xd0, 0xd9, 0x02, 0x2b, 0x31, 0xa0, 0x44, 0x06};
    struct hpclang_rpl_mutation_io io = setup(1);
    uint32_t object = prepare_named_char('A');
    put_word(0x80716, 5, object + 7);
    assert(!hpclang_rpl_port0_create_library(&io, program, 60));
    uint32_t before = writes;
    assert(!hpclang_rpl_port0_replace_library(&io, program, 60));
    uint8_t renamed[sizeof program];
    memcpy(renamed, program, sizeof renamed);
    renamed[6] = 'Y';
    renamed[28] = 0x16;
    renamed[29] = 0x2c;
    assert(writes == before);
    assert(!hpclang_rpl_port0_replace_library(&io, renamed, 60));
    assert(!hpclang_rpl_port0_replace_library(&io, empty, 53));
    assert(!hpclang_rpl_port0_replace_library(&io, program, 60));
    assert(!hpclang_rpl_port0_remove_library(&io, 0x6ec));
    assert(hpclang_rpl_port0_remove_library(&io, 0x6ec) == HPCLANG_RPL_MUTATION_NOT_FOUND);
}

static void test_port0_create_library(void)
{
    const char *library = "04b2062000108510b7000000000000000000000d5c2";
    for (int failure_case = 0; failure_case < 5; ++failure_case) {
        struct hpclang_rpl_mutation_io io = setup(1);
        uint32_t object = prepare_named_char('A');
        uint32_t port = object + 7;
        put_word(0x80716, 5, port);
        uint8_t packed[22] = {0};
        for (uint32_t i = 0; i < 43; ++i) {
            uint8_t nibble = library[i] <= '9' ? library[i] - '0' : library[i] - 'a' + 10;
            packed[i / 2] |= nibble << (4 * (i & 1));
        }
        uint32_t root = object;
        uint32_t *roots[] = {&root};
        io.native_roots = roots;
        io.native_root_count = 1;
        uint32_t dstk = get_word(DSKTOP, 5);
        put_word(dstk, 5, object);
        if (failure_case == 1)
            packed[21] ^= 1; /* Invalid CRC. */
        else if (failure_case == 2)
            io.user_limit = dstk;
        else if (failure_case == 3)
            rejected_read = port - 1;
        else if (failure_case == 4)
            packed[0] = 0x62; /* Backup prologue cannot enter the library path. */
        int result = hpclang_rpl_port0_create_library(&io, packed, 43);
        if (failure_case) {
            assert(result != HPCLANG_RPL_MUTATION_OK && writes == 0);
            assert(root == object && get_word(DSKTOP, 5) == dstk);
            assert(get_word(0x80716, 5) == port);
            continue;
        }
        assert(result == HPCLANG_RPL_MUTATION_OK);
        assert(root == object - 43 && get_word(dstk - 43, 5) == root);
        assert_char_at(root, 'A');
        const struct hpclang_rpl_reader reader = {read_nibble, NULL};
        struct hpclang_rpl_port_cursor cursor = {port - 43, NIBBLES, 0};
        struct hpclang_rpl_port_entry entry;
        assert(hpclang_rpl_port_next(&reader, &cursor, &entry) == 1);
        assert(entry.prologue == 0x02b40 && entry.library_number == 123);
        assert(entry.name_length == 1 && entry.name[0] == 'X');
        assert(hpclang_rpl_port_next(&reader, &cursor, &entry) == 0);
        uint32_t before = writes;
        assert(hpclang_rpl_port0_create_library(&io, packed, 43) == HPCLANG_RPL_MUTATION_EXISTS);
        assert(writes == before);
        /* A different title does not make the same library ID unique. */
        packed[6] = 'Y';
        uint32_t crc = 0;
        for (uint32_t i = 5; i < 39; ++i) {
            uint8_t nibble = (packed[i / 2] >> (4 * (i & 1))) & 15;
            crc = (crc >> 4) ^ (((crc ^ nibble) & 15) * 0x1081);
        }
        for (uint32_t i = 0; i < 4; ++i) {
            uint32_t shift = 4 * ((39 + i) & 1);
            packed[(39 + i) / 2] =
                (packed[(39 + i) / 2] & ~(15u << shift)) | (((crc >> (4 * i)) & 15) << shift);
        }
        assert(hpclang_rpl_port0_create_library(&io, packed, 43) == HPCLANG_RPL_MUTATION_EXISTS);
        assert(writes == before);
        assert(!hpclang_rpl_port0_replace_library(&io, packed, 43));
        cursor = (struct hpclang_rpl_port_cursor){port - 43, NIBBLES, 0};
        assert(hpclang_rpl_port_next(&reader, &cursor, &entry) == 1);
        assert(entry.library_number == 123 && entry.name[0] == 'Y');
        before = writes;
        assert(!hpclang_rpl_port0_replace_library(&io, packed, 43));
        assert(writes == before);
        assert(hpclang_rpl_port0_remove_library(&io, 124) == HPCLANG_RPL_MUTATION_NOT_FOUND);
        assert(writes == before);
        assert(!hpclang_rpl_port0_replace_library(&io, renamed_library, 45));
        assert(get_word(0x80716, 5) == port - 45 && root == object - 45);
        assert_char_at(root, 'A');
        assert(!hpclang_rpl_port0_replace_library(&io, packed, 43));
        assert(get_word(0x80716, 5) == port - 43 && root == object - 43);
        assert(!hpclang_rpl_port0_remove_library(&io, 123));
        assert(get_word(0x80716, 5) == port && root == object);
        assert_char_at(root, 'A');
        before = writes;
        assert(hpclang_rpl_port0_replace_library(&io, packed, 43) ==
               HPCLANG_RPL_MUTATION_NOT_FOUND);
        assert(writes == before);
        assert(hpclang_rpl_port0_remove_library(&io, 123) == HPCLANG_RPL_MUTATION_NOT_FOUND);
    }
}

static void test_port0_create_preserves_home_and_library(void)
{
    const char *backup = "26b20130008005f42545a55425f48041620900003210119200f9e3";
    const char *library = "04b2062000108510b7000000000000000000000d5c2";
    uint8_t packed[27] = {0};
    for (uint32_t i = 0; i < 54; ++i) {
        uint8_t n = backup[i] <= '9' ? backup[i] - '0' : backup[i] - 'a' + 10;
        packed[i / 2] |= n << (4 * (i & 1));
    }
    for (int failure_case = 0; failure_case < 4; ++failure_case) {
        struct hpclang_rpl_mutation_io io = setup(1);
        uint32_t object = prepare_named_char('A');
        uint32_t port = object + 7;
        put_word(0x80716, 5, port);
        for (uint32_t i = 0; i < 43; ++i)
            memory[port + i] = library[i] <= '9' ? library[i] - '0' : library[i] - 'a' + 10;
        uint8_t saved_library[48];
        memcpy(saved_library, memory + port, sizeof(saved_library));
        uint32_t root = object;
        uint32_t *roots[] = {&root};
        io.native_roots = roots;
        io.native_root_count = 1;
        uint32_t dstk = get_word(DSKTOP, 5);
        put_word(dstk, 5, object);
        if (failure_case == 1)
            io.user_limit = dstk;
        else if (failure_case == 2)
            memory[port + 42] ^= 1;
        else if (failure_case == 3)
            rejected_read = port - 1;
        int result = hpclang_rpl_port0_create_backup(&io, packed, 54);
        if (failure_case) {
            assert(result != HPCLANG_RPL_MUTATION_OK && writes == 0);
            assert(get_word(DSKTOP, 5) == dstk && get_word(0x80716, 5) == port);
            continue;
        }
        assert(result == HPCLANG_RPL_MUTATION_OK);
        assert(get_word(0x80716, 5) == port - 54);
        assert(get_word(DSKTOP, 5) == dstk - 54);
        assert(get_word(dstk - 54, 5) == object - 54 && root == object - 54);
        assert_char_at(root, 'A');
        assert(memcmp(saved_library, memory + port, sizeof(saved_library)) == 0);
        const struct hpclang_rpl_reader reader = {read_nibble, NULL};
        struct hpclang_rpl_port_cursor cursor = {port - 54, NIBBLES, 0};
        struct hpclang_rpl_port_entry entry;
        assert(hpclang_rpl_port_next(&reader, &cursor, &entry) == 1);
        assert(entry.prologue == 0x02b62 && entry.name_length == 8);
        assert(hpclang_rpl_port_next(&reader, &cursor, &entry) == 1);
        assert(entry.library_number == 123 && entry.address == port);
        assert(hpclang_rpl_port_next(&reader, &cursor, &entry) == 0);
        uint32_t saved_writes = writes;
        assert(hpclang_rpl_port0_create_backup(&io, packed, 54) == HPCLANG_RPL_MUTATION_EXISTS);
        assert(writes == saved_writes);

        /* HOME mutation keeps its old fence. Port contraction must update the
         * structural port boundary without treating it as a live value root. */
        assert(hpclang_rpl_mutation_userob_shift_before(&io, port, -54) ==
               HPCLANG_RPL_MUTATION_MALFORMED);
        assert(hpclang_rpl_port0_shift_backups(&io, port - 1, -53) ==
               HPCLANG_RPL_MUTATION_MALFORMED);
        assert(hpclang_rpl_port0_shift_backups(&io, port + 43, -97) ==
               HPCLANG_RPL_MUTATION_UNSUPPORTED);
        assert(writes == saved_writes);
        uint32_t backup_root = port - 54;
        uint32_t *live_roots[] = {&root, &backup_root};
        io.native_roots = live_roots;
        io.native_root_count = 2;
        assert(hpclang_rpl_port0_shift_backups(&io, port, -54) == HPCLANG_RPL_MUTATION_BUSY);
        assert(writes == saved_writes);
        io.native_roots = roots;
        io.native_root_count = 1;
        assert(hpclang_rpl_port0_shift_backups(&io, port, -54) == HPCLANG_RPL_MUTATION_OK);
        assert(get_word(0x80716, 5) == port && get_word(DSKTOP, 5) == dstk);
        assert(root == object && get_word(dstk, 5) == object);
        assert_char_at(root, 'A');
        assert(memcmp(saved_library, memory + port, sizeof(saved_library)) == 0);
    }
}

struct root_visit_state
{
    uint32_t count;
    unsigned found;
    int stop;
};

struct source_visit_state
{
    uint32_t slots[512], values[512], count, index;
    unsigned counts[11];
    int stop;
};

static int collect_flat_root(void *context, uint32_t slot, uint32_t value)
{
    struct source_visit_state *state = context;
    assert(state->count < 512);
    state->slots[state->count] = slot;
    state->values[state->count++] = value;
    return 0;
}

static int visit_source_root(void *context, enum hpclang_rpl_root_source source, uint32_t slot,
                             uint32_t value)
{
    struct source_visit_state *state = context;
    assert(state->index < state->count);
    assert(slot == state->slots[state->index] && value == state->values[state->index]);
    ++state->index;
    enum hpclang_rpl_root_source expected;
    if (!slot)
        expected = HPCLANG_RPL_ROOT_NATIVE;
    else if (slot >= 0x90000 && slot <= 0x90005)
        expected = HPCLANG_RPL_ROOT_DATA_STACK;
    else if (slot == 0x84ffb)
        expected = HPCLANG_RPL_ROOT_RETURN_STACK;
    else if (slot == 0x8440a || slot == 0x8440f)
        expected = HPCLANG_RPL_ROOT_TEMPENV;
    else if (slot == 0x84503 || slot == 0x84508)
        expected = HPCLANG_RPL_ROOT_TOUCHTAB;
    else if (slot == 0x84623 || slot == 0x8463c || slot == 0x84641)
        expected = HPCLANG_RPL_ROOT_VGER;
    else if (slot == 0x86123)
        expected = HPCLANG_RPL_ROOT_LIBRARY;
    else if (slot == 0x86138)
        expected = HPCLANG_RPL_ROOT_LIBRARY_SWITCH;
    else if (slot == 0x8068d || slot == 0x80695 || slot == 0x806d0 || slot == 0x806d5)
        expected = HPCLANG_RPL_ROOT_DISPLAY;
    else {
        assert(slot >= 0x806da && slot < 0x806da + 396 * 5 && (slot - 0x806da) % 5 == 0);
        expected = HPCLANG_RPL_ROOT_SYSTEM;
    }
    assert(source == expected);
    ++state->counts[source];
    return state->stop;
}

static void test_attachment_relocation(void)
{
    struct hpclang_rpl_mutation_io io = setup(1);
    uint32_t home = 0x92000;
    put_word(USEROB, 5, home);
    put_word(home, 5, DORRP);
    put_word(home + 5, 3, 2);
    put_word(home + 8, 3, 171);
    put_word(home + 11, 5, 0x84003);
    put_word(home + 16, 5, 0x83000);
    put_word(home + 21, 3, 222);
    put_word(home + 24, 5, 0);
    put_word(home + 29, 5, 0x84ffe);
    put_word(home + 34, 5, 0); /* Empty HOME after the attachment records. */
    struct hpclang_object *object = make_char('L');
    for (unsigned offset = 0; offset < 5; ++offset) {
        rejected_read = home + 29 + offset;
        assert(hpclang_rpl_mutation_push_snapshot(&io, object) == HPCLANG_RPL_MUTATION_IO);
        assert(!writes && get_word(home + 11, 5) == 0x84003);
    }
    rejected_read = UINT32_MAX;
    assert(!hpclang_rpl_mutation_push_snapshot(&io, object));
    uint32_t delta = object->nibble_count + 6;
    assert(get_word(home + 11, 5) == 0x84003 + delta);
    assert(get_word(home + 29, 5) == 0x84ffe + delta);
    assert(get_word(home + 16, 5) == 0x83000 && !get_word(home + 24, 5));
    assert(get_word(home + 8, 3) == 171 && get_word(home + 21, 3) == 222);
    hpclang_object_release(object);

    /* HOME and one referenced object move together. Rewrite through the old
     * HOME root before SYSUPD changes it, then carry those fields with HOME. */
    io = setup(1);
    struct named_pair pair = prepare_two_named_chars();
    memmove(memory + pair.chain + 13, memory + pair.chain, pair.object_a + 7 - pair.chain);
    put_word(pair.home + 5, 3, 1);
    put_word(pair.home + 8, 3, 171);
    put_word(pair.home + 11, 5, pair.object_b + 13);
    put_word(pair.home + 16, 5, pair.object_a + 13);
    assert(!hpclang_rpl_mutation_userob_shift_before(&io, pair.link_a + 13, 5));
    home = get_word(USEROB, 5);
    assert(home == pair.home - 5 && get_word(home + 8, 3) == 171);
    assert(get_word(home + 11, 5) == pair.object_b + 13 - 5);
    assert(get_word(home + 16, 5) == pair.object_a + 13);
    assert(!hpclang_rpl_mutation_userob_shift_before(&io, pair.link_a + 13, -5));
    assert(get_word(USEROB, 5) == pair.home);
    assert(get_word(pair.home + 11, 5) == pair.object_b + 13);
    assert(get_word(pair.home + 16, 5) == pair.object_a + 13);
}

static void test_display_root_relocation(void)
{
    struct hpclang_rpl_mutation_io io = setup(1);
    const uint32_t slots[] = {0x8068d, 0x80695, 0x806d0, 0x806d5};
    io.display_roots = slots;
    io.display_root_count = 4;
    const uint32_t pointers[] = {0x84003, 0x84fff, 0x83000, 0};
    for (unsigned i = 0; i < 4; ++i)
        put_word(slots[i], 5, pointers[i]);
    struct hpclang_object *object = make_char('D');
    rejected_read = slots[3];
    assert(hpclang_rpl_mutation_push_snapshot(&io, object) == HPCLANG_RPL_MUTATION_IO);
    assert(!writes && get_word(TEMPTOP, 5) == 0x84000);
    rejected_read = UINT32_MAX;
    assert(hpclang_rpl_mutation_push_snapshot(&io, object) == 0);
    uint32_t delta = object->nibble_count + 6;
    assert(get_word(slots[0], 5) == pointers[0] + delta);
    assert(get_word(slots[1], 5) == pointers[1] + delta);
    assert(get_word(slots[2], 5) == pointers[2]);
    assert(get_word(slots[3], 5) == 0);
    hpclang_object_release(object);
}

static uint8_t root_reads[NIBBLES], root_dependencies[NIBBLES];
struct dependency_visit_state
{
    struct source_visit_state roots;
    unsigned calls, stop_at;
};

static int track_root_read(void *context, uint32_t address, uint8_t *value)
{
    if (!read_nibble(context, address, value))
        return 0;
    root_reads[address] = 1;
    return 1;
}

static int visit_root_dependency(void *context, uint32_t address, uint8_t value)
{
    struct dependency_visit_state *state = context;
    assert(address < NIBBLES && value == (memory[address] & 15));
    root_dependencies[address] = 1;
    return ++state->calls == state->stop_at ? 83 : 0;
}

static void check_guarded_roots(const struct hpclang_rpl_mutation_io *io,
                                const struct source_visit_state *baseline)
{
    struct hpclang_rpl_mutation_io tracked = *io;
    tracked.read_nibble = track_root_read;
    struct dependency_visit_state state = {.roots = *baseline};
    state.roots.index = 0;
    memset(root_reads, 0, sizeof root_reads);
    memset(root_dependencies, 0, sizeof root_dependencies);
    assert(!hpclang_rpl_mutation_visit_guarded_roots(&tracked, visit_source_root,
                                                     visit_root_dependency, &state));
    assert(state.roots.index == baseline->count && state.calls > 0);
    assert(!memcmp(root_reads, root_dependencies, sizeof root_reads));
    /* Structural fields as well as the pointers themselves must be guarded. */
    const uint32_t metadata[] = {DSKTOP,     EDITLINE, RSKTOP,  TEMPENV, TOUCHTAB,
                                 FSTVGERPTR, 0x84400,  0x8611d, 0x86128};
    for (unsigned i = 0; i < sizeof metadata / sizeof metadata[0]; ++i)
        assert(root_dependencies[metadata[i]]);
    unsigned total = state.calls;
    const unsigned stops[] = {1, total / 2, total};
    for (unsigned i = 0; i < sizeof stops / sizeof stops[0]; ++i) {
        state = (struct dependency_visit_state){.roots = *baseline, .stop_at = stops[i]};
        state.roots.index = 0;
        assert(hpclang_rpl_mutation_visit_guarded_roots(&tracked, visit_source_root,
                                                        visit_root_dependency, &state) == 83);
        assert(state.calls == stops[i]);
    }
    state = (struct dependency_visit_state){.roots = *baseline};
    state.roots.index = 0;
    state.roots.stop = 73;
    assert(hpclang_rpl_mutation_visit_guarded_roots(&tracked, visit_source_root,
                                                    visit_root_dependency, &state) == 73);
    state.roots.index = 0;
    state.roots.stop = 0;
    rejected_read = 0x86128;
    assert(hpclang_rpl_mutation_visit_guarded_roots(&tracked, visit_source_root,
                                                    visit_root_dependency,
                                                    &state) == HPCLANG_RPL_MUTATION_IO);
    rejected_read = UINT32_MAX;
    assert(hpclang_rpl_mutation_visit_guarded_roots(&tracked, visit_source_root, NULL, &state) ==
           HPCLANG_RPL_MUTATION_UNAVAILABLE);
    assert(!writes);
}

static void test_root_sources(void)
{
    struct hpclang_rpl_mutation_io io = setup(1);
    struct named_pair pair = prepare_two_named_chars();
    prepare_reference_tables(&pair);
    uint32_t native = pair.object_b;
    uint32_t *roots[] = {&native, &native, &native};
    io.native_roots = roots;
    io.native_root_count = sizeof roots / sizeof roots[0];
    io.library_table = 0x8611d;
    const uint32_t display[] = {0x8068d, 0x80695, 0x806d0, 0x806d5};
    io.display_roots = display;
    io.display_root_count = 4;
    for (unsigned i = 0; i < 4; ++i)
        put_word(display[i], 5, 0x86800 + i * 20);
    put_word(0x8611d, 3, 2);
    put_word(0x86123, 5, 0x81234);
    put_word(0x86128, 5, 0);
    put_word(0x86133, 5, 0x41234);
    put_word(0x86138, 5, 0x22f5a);
    /* A return cursor may point inside the bank window without identifying
     * an object header. The upper endpoint itself is outside the edit. */
    put_word(0x84ffbu, 5u, 0x4789au);
    assert(hpclang_rpl_mutation_check_root_range(&io, 0x47899u, 0x4789bu) ==
           HPCLANG_RPL_MUTATION_BUSY);
    assert(hpclang_rpl_mutation_check_root_range(&io, 0x47899u, 0x4789au) == 0);
    io.library_table = 0xfffffu;
    assert(hpclang_rpl_mutation_check_root_range(&io, 0x47899u, 0x4789bu) ==
           HPCLANG_RPL_MUTATION_MALFORMED);
    io.library_table = 0x8611du;
    put_word(0x84ffbu, 5u, pair.object_b);
    struct source_visit_state state = {0};
    uint8_t *before = malloc(sizeof memory);
    assert(before);
    memcpy(before, memory, sizeof memory);
    assert(hpclang_rpl_mutation_visit_roots(&io, collect_flat_root, &state) == 0);
    assert(hpclang_rpl_mutation_visit_root_sources(&io, visit_source_root, &state) == 0);
    assert(state.index == state.count);
    const unsigned counts[] = {1, 2, 1, 2, 2, 3, 396, 1, 4, 0, 1};
    assert(memcmp(counts, state.counts, sizeof counts) == 0);
    check_guarded_roots(&io, &state);
    state.index = 0;
    state.stop = 73;
    assert(hpclang_rpl_mutation_visit_root_sources(&io, visit_source_root, &state) == 73);
    assert(state.index == 1);
    state.index = 0;
    state.stop = 0;
    rejected_read = 0x86128;
    assert(hpclang_rpl_mutation_visit_root_sources(&io, visit_source_root, &state) ==
           HPCLANG_RPL_MUTATION_IO);
    assert(writes == 0 && native == pair.object_b && memcmp(before, memory, sizeof memory) == 0);
    assert(hpclang_rpl_mutation_visit_root_sources(&io, NULL, &state) ==
           HPCLANG_RPL_MUTATION_UNAVAILABLE);
    for (unsigned i = 0; i < 4; ++i) {
        state.index = 0;
        rejected_read = display[i];
        assert(hpclang_rpl_mutation_visit_root_sources(&io, visit_source_root, &state) ==
               HPCLANG_RPL_MUTATION_IO);
    }
    rejected_read = UINT32_MAX;
    uint32_t invalid[] = {0x8068d, 0x8068f};
    io.display_roots = invalid;
    io.display_root_count = 2;
    state.index = 0;
    assert(hpclang_rpl_mutation_visit_root_sources(&io, visit_source_root, &state) ==
           HPCLANG_RPL_MUTATION_MALFORMED);
    assert(state.index == 0 && !writes);
    invalid[1] = 0x806da;
    assert(hpclang_rpl_mutation_visit_root_sources(&io, visit_source_root, &state) ==
           HPCLANG_RPL_MUTATION_MALFORMED);
    free(before);
}

static int visit_root(void *context, uint32_t slot, uint32_t value)
{
    struct root_visit_state *state = context;
    ++state->count;
    if (slot == 0 && value == 0x82345)
        state->found |= 1;
    if (slot == 0x90000 && value == 0x82000)
        state->found |= 2;
    if (slot == 0x84ffb && value == 0x1d91b)
        state->found |= 4;
    return state->stop;
}

static void test_read_only_root_visit(void)
{
    struct hpclang_rpl_mutation_io io = setup(1);
    uint32_t native = 0x82345;
    uint32_t *roots[] = {&native};
    io.native_roots = roots;
    io.native_root_count = 1;
    put_word(0x84ffb, 5, 0x1d91b);
    put_word(0x84ff6, 5, 0);
    uint8_t *before = malloc(sizeof(memory));
    assert(before);
    memcpy(before, memory, sizeof(memory));
    struct root_visit_state state = {0};
    assert(hpclang_rpl_mutation_visit_roots(&io, visit_root, &state) == 0);
    assert(state.found == 7);
    assert(writes == 0 && native == 0x82345);
    assert(memcmp(before, memory, sizeof(memory)) == 0);
    state = (struct root_visit_state){.stop = 79};
    assert(hpclang_rpl_mutation_visit_roots(&io, visit_root, &state) == 79);
    assert(state.count == 1 && writes == 0);
    rejected_read = DSKTOP;
    state = (struct root_visit_state){0};
    assert(hpclang_rpl_mutation_visit_roots(&io, visit_root, &state) != 0);
    assert(writes == 0 && memcmp(before, memory, sizeof(memory)) == 0);
    assert(hpclang_rpl_mutation_visit_roots(&io, NULL, &state) == HPCLANG_RPL_MUTATION_UNAVAILABLE);
    free(before);
}

struct temp_visit_state
{
    uint32_t count;
    int stop;
};

static int visit_temp(void *context, uint32_t first, uint32_t nibbles)
{
    struct temp_visit_state *state = context;
    assert(state->count < 2);
    assert(first == (state->count ? 0x83006u : 0x83013u));
    assert(nibbles == (state->count ? 7u : 11u));
    ++state->count;
    return state->stop;
}

struct guarded_temp_state
{
    struct temp_visit_state allocations;
    unsigned calls, stop_at;
};

static int visit_temp_dependency(void *context, uint32_t address, uint8_t value)
{
    struct guarded_temp_state *state = context;
    assert(value == memory[address] && value <= 15);
    root_dependencies[address] = 1;
    return ++state->calls == state->stop_at ? 83 : 0;
}

static void check_guarded_temp(const struct hpclang_rpl_mutation_io *io)
{
    struct hpclang_rpl_mutation_io tracked = *io;
    tracked.read_nibble = track_root_read;
    struct guarded_temp_state state = {0};
    memset(root_reads, 0, sizeof root_reads);
    memset(root_dependencies, 0, sizeof root_dependencies);
    assert(!hpclang_rpl_mutation_visit_guarded_temp(&tracked, visit_temp, visit_temp_dependency,
                                                    &state));
    assert(state.allocations.count == 2 && state.calls == 35);
    assert(!memcmp(root_reads, root_dependencies, sizeof root_reads));
    const uint32_t fields[] = {TEMPTOP - 5, TEMPTOP, 0x83000, 0x8300d, 0x8301e};
    for (unsigned i = 0; i < sizeof fields / sizeof fields[0]; ++i)
        for (unsigned n = 0; n < 5; ++n)
            assert(root_dependencies[fields[i] + n]);
    /* No allocation payload was interpreted as a dependency. */
    assert(!root_dependencies[0x83006] && !root_dependencies[0x83013]);
    state = (struct guarded_temp_state){0};
    uint32_t extent = UINT32_MAX;
    memset(root_reads, 0, sizeof root_reads);
    memset(root_dependencies, 0, sizeof root_dependencies);
    assert(hpclang_rpl_mutation_find_guarded_temp(&tracked, 0x83013, &extent, visit_temp_dependency,
                                                  &state) == 0);
    assert(extent == 11 && state.calls == 35 && !writes);
    assert(!memcmp(root_reads, root_dependencies, sizeof root_reads));
    extent = UINT32_MAX;
    state = (struct guarded_temp_state){0};
    assert(hpclang_rpl_mutation_find_guarded_temp(&tracked, 0x83014, &extent, visit_temp_dependency,
                                                  &state) == HPCLANG_RPL_MUTATION_NOT_FOUND);
    assert(extent == UINT32_MAX && state.calls == 35 && !writes);
    for (unsigned stop = 1; stop <= 35; ++stop) {
        state = (struct guarded_temp_state){.stop_at = stop};
        assert(hpclang_rpl_mutation_find_guarded_temp(&tracked, 0x83013, &extent,
                                                      visit_temp_dependency, &state) == 83);
        assert(extent == UINT32_MAX && state.calls == stop && !writes);
        state = (struct guarded_temp_state){.stop_at = stop};
        assert(hpclang_rpl_mutation_visit_guarded_temp(&tracked, visit_temp, visit_temp_dependency,
                                                       &state) == 83);
        assert(state.calls == stop);
    }
    state = (struct guarded_temp_state){.allocations.stop = 81};
    assert(hpclang_rpl_mutation_visit_guarded_temp(&tracked, visit_temp, visit_temp_dependency,
                                                   &state) == 81);
    assert(state.allocations.count == 1);
    for (unsigned i = 0; i < sizeof fields / sizeof fields[0]; ++i)
        for (unsigned n = 0; n < 5; ++n) {
            rejected_read = fields[i] + n;
            state = (struct guarded_temp_state){0};
            assert(hpclang_rpl_mutation_find_guarded_temp(&tracked, 0x83013, &extent,
                                                          visit_temp_dependency,
                                                          &state) == HPCLANG_RPL_MUTATION_IO);
            assert(extent == UINT32_MAX && !writes);
            state = (struct guarded_temp_state){0};
            assert(hpclang_rpl_mutation_visit_guarded_temp(&tracked, visit_temp,
                                                           visit_temp_dependency,
                                                           &state) == HPCLANG_RPL_MUTATION_IO);
            assert(!state.allocations.count);
        }
    rejected_read = UINT32_MAX;
    put_word(0x8300d, 5, 10);
    state = (struct guarded_temp_state){0};
    assert(hpclang_rpl_mutation_find_guarded_temp(&tracked, 0x83013, &extent, visit_temp_dependency,
                                                  &state) == HPCLANG_RPL_MUTATION_MALFORMED);
    assert(extent == UINT32_MAX && !writes);
    state = (struct guarded_temp_state){0};
    assert(hpclang_rpl_mutation_visit_guarded_temp(&tracked, visit_temp, visit_temp_dependency,
                                                   &state) == HPCLANG_RPL_MUTATION_MALFORMED);
    assert(!state.allocations.count);
    put_word(0x8300d, 5, 13);
    assert(hpclang_rpl_mutation_visit_guarded_temp(&tracked, visit_temp, NULL, &state) ==
           HPCLANG_RPL_MUTATION_UNAVAILABLE);
    assert(hpclang_rpl_mutation_visit_guarded_temp(&tracked, NULL, visit_temp_dependency, &state) ==
           HPCLANG_RPL_MUTATION_UNAVAILABLE);
    assert(!writes);
}

static void test_port1_temp_references(void)
{
    struct hpclang_rpl_mutation_io io = setup(0);
    uint32_t bottom = 0x83000, payload = bottom + 6;
    io.library_table = bottom - 3; /* Empty catalog and cache. */
    put_word(TEMPTOP - 5, 5, bottom);
    put_word(bottom, 5, 0);
    /* One allocation holds an indexed command followed by a bank pointer. */
    put_word(payload, 5, 0x2e92);
    put_word(payload + 5, 3, 123);
    put_word(payload + 8, 3, 0);
    put_word(payload + 11, 5, 0x2baa);
    put_word(payload + 16, 5, 0x41234);
    put_word(payload + 21, 5, 0x23c21);
    put_word(payload + 26, 5, 32);
    put_word(TEMPTOP, 5, payload + 31);
    assert(hpclang_rpl_port1_check_temp_cache(&io, 0x1234, 0x1235) == HPCLANG_RPL_MUTATION_BUSY);
    assert(hpclang_rpl_port1_check_temp_cache(&io, 0x1235, 0x1236) ==
           HPCLANG_RPL_MUTATION_UNSUPPORTED);
    put_word(payload + 26, 5, 0);
    assert(hpclang_rpl_port1_check_temp_cache(&io, 0x1234, 0x1235) ==
           HPCLANG_RPL_MUTATION_MALFORMED);
    put_word(TEMPTOP, 5, bottom + 5);
    assert(hpclang_rpl_port1_check_temp_cache(&io, 0x1234, 0x1235) == HPCLANG_RPL_MUTATION_OK);
    /* A detached library's cache wrapper still points into the bank window. */
    io.library_table = bottom - 33;
    uint32_t object = io.library_table + 3;
    put_word(object, 5, 0x2a4e);
    put_word(object + 5, 5, 10);
    put_word(object + 10, 5, 0x41235);
    put_word(object + 15, 5, 0x2baa);
    put_word(object + 20, 5, 0x41234);
    put_word(object + 25, 5, 0x45678);
    assert(hpclang_rpl_port1_check_temp_cache(&io, 0x1234, 0x1235) == HPCLANG_RPL_MUTATION_BUSY);
    assert(hpclang_rpl_port1_check_temp_cache(&io, 0x5678, 0x5679) == HPCLANG_RPL_MUTATION_BUSY);
    assert(hpclang_rpl_port1_check_temp_cache(&io, 0x1235, 0x1236) ==
           HPCLANG_RPL_MUTATION_UNSUPPORTED);
    put_word(object, 5, 0x2a2c);
    assert(!hpclang_rpl_port1_check_temp_cache(&io, 0x1235, 0x1236));
    assert(!writes);
}

static void test_temp_allocation_visit(void)
{
    struct hpclang_rpl_mutation_io io = setup(0);
    put_word(TEMPTOP - 5, 5, 0x83000);
    put_word(0x83000, 5, 0);
    put_word(TEMPTOP, 5, 0x83023);
    put_word(0x8300d, 5, 13);
    put_word(0x8301e, 5, 17);
    check_guarded_temp(&io);
    struct temp_visit_state state = {0};
    assert(hpclang_rpl_mutation_visit_temp(&io, visit_temp, &state) == 0);
    assert(state.count == 2 && writes == 0);
    for (uint32_t address = 0x83000; address <= 0x83023; ++address) {
        uint32_t extent = UINT32_MAX;
        int expected =
            address == 0x83006 || address == 0x83013 ? 0 : HPCLANG_RPL_MUTATION_NOT_FOUND;
        assert(hpclang_rpl_mutation_find_temp(&io, address, &extent) == expected);
        assert(extent == (address == 0x83006 ? 7u : address == 0x83013 ? 11u : UINT32_MAX));
        assert(writes == 0);
    }
    uint32_t extent = UINT32_MAX;
    assert(hpclang_rpl_mutation_find_temp(NULL, 0x83013, &extent) ==
           HPCLANG_RPL_MUTATION_UNAVAILABLE);
    assert(extent == UINT32_MAX);
    assert(hpclang_rpl_mutation_find_temp(&io, 0x83013, NULL) == HPCLANG_RPL_MUTATION_UNAVAILABLE);
    state = (struct temp_visit_state){.stop = 81};
    assert(hpclang_rpl_mutation_visit_temp(&io, visit_temp, &state) == 81);
    assert(state.count == 1 && writes == 0);
    const uint32_t bad[] = {0, 10, 14, 0xfffff};
    for (uint32_t i = 0; i < sizeof(bad) / sizeof(bad[0]); ++i) {
        put_word(0x8300d, 5, bad[i]);
        state = (struct temp_visit_state){0};
        assert(hpclang_rpl_mutation_visit_temp(&io, visit_temp, &state) ==
               HPCLANG_RPL_MUTATION_MALFORMED);
        assert(state.count == 0 && writes == 0);
        /* Even a matching newer allocation cannot hide a broken older footer. */
        assert(hpclang_rpl_mutation_find_temp(&io, 0x83013, &extent) ==
               HPCLANG_RPL_MUTATION_MALFORMED);
        assert(extent == UINT32_MAX && writes == 0);
    }
    put_word(0x8300d, 5, 13);
    rejected_read = 0x8300d;
    assert(hpclang_rpl_mutation_find_temp(&io, 0x83013, &extent) != 0);
    assert(extent == UINT32_MAX && writes == 0);
    assert(hpclang_rpl_mutation_visit_temp(&io, visit_temp, &state) != 0);
    assert(state.count == 0 && writes == 0);
    rejected_read = UINT32_MAX;
    put_word(TEMPTOP, 5, 0x83005);
    assert(hpclang_rpl_mutation_find_temp(&io, 0x83006, &extent) == HPCLANG_RPL_MUTATION_NOT_FOUND);
    assert(extent == UINT32_MAX && writes == 0);
    assert(hpclang_rpl_mutation_visit_temp(&io, visit_temp, &state) == 0);
    assert(state.count == 0);
    put_word(0x83000, 5, 1);
    assert(hpclang_rpl_mutation_visit_temp(&io, visit_temp, &state) ==
           HPCLANG_RPL_MUTATION_MALFORMED);
}

static struct hpclang_rpl_reference opaque_object(uint32_t at, uint32_t type, uint32_t extent)
{
    put_word(at, 5, type);
    put_word(at + 5, 5, extent - 5);
    return (struct hpclang_rpl_reference){HPCLANG_RPL_REFERENCE_OPAQUE, at, at, extent, type};
}

static void test_toolbox_caller(void)
{
    struct hpclang_rpl_mutation_io io = setup(0);
    const uint32_t command = 0x83007;
    uint32_t pc = command + 627, descriptor = 0x84200;
    uint32_t cpu[0x99c / 4] = {0};
    uint32_t *stack = cpu + 0x978 / 4;
    uint32_t *roots[] = {&pc, stack + 7, &descriptor};
    uint32_t masks[] = {UINT32_MAX, UINT32_MAX, UINT32_MAX};
    io.native_roots = roots;
    io.native_root_count = 3;
    io.native_root_masks = masks;
    put_word(TEMPTOP - 5, 5, command - 6);
    put_word(TEMPTOP, 5, command + 1175 + 5);
    put_word(command + 1175, 5, 1181);
    put_word(0x8076b, 5, command + 1170);
    stack[7] = stack[6] = command + 176;

    /* All eight cursor positions reach the last digest input only when
     * the launcher's consumed root matches the top by identity. */
    rejected_read = command + 1174;
    for (unsigned i = 0; i < 8; ++i) {
        cpu[0x998 / 4] = i;
        stack[(i + 7) & 7] = stack[(i + 6) & 7] = command + 176;
        roots[1] = stack + ((i + 7) & 7);
        assert(hpclang_rpl_toolbox_caller(&io, &pc, cpu) == HPCLANG_RPL_SPAN_UNAVAILABLE);
        roots[1] = stack + ((i + 6) & 7);
        assert(hpclang_rpl_toolbox_caller(&io, &pc, cpu) == HPCLANG_RPL_SPAN_UNSUPPORTED);
    }
    cpu[0x998 / 4] = 8;
    roots[1] = stack + 7;
    assert(hpclang_rpl_toolbox_caller(&io, &pc, cpu) == HPCLANG_RPL_SPAN_UNSUPPORTED);
    cpu[0x998 / 4] = 0;
    uint32_t duplicate = pc;
    assert(hpclang_rpl_toolbox_caller(&io, &duplicate, cpu) == HPCLANG_RPL_SPAN_UNSUPPORTED);
    masks[1] = 0xfffff;
    assert(hpclang_rpl_toolbox_caller(&io, &pc, cpu) == HPCLANG_RPL_SPAN_UNSUPPORTED);
    masks[1] = UINT32_MAX;
    roots[2] = &pc;
    assert(hpclang_rpl_toolbox_caller(&io, &pc, cpu) == HPCLANG_RPL_SPAN_UNSUPPORTED);
    roots[2] = &descriptor;
    ++stack[7];
    assert(hpclang_rpl_toolbox_caller(&io, &pc, cpu) == HPCLANG_RPL_SPAN_UNSUPPORTED);
    --stack[7];
    put_word(0x8076b, 5, command + 1171);
    assert(hpclang_rpl_toolbox_caller(&io, &pc, cpu) == HPCLANG_RPL_SPAN_UNSUPPORTED);
    put_word(0x8076b, 5, command + 1170);
    rejected_read = UINT32_MAX;
    /* Correct geometry and register values do not authenticate an unknown program. */
    assert(hpclang_rpl_toolbox_caller(&io, &pc, cpu) == HPCLANG_RPL_SPAN_UNSUPPORTED);
    assert(!writes);
}

static void test_toolbox_objects(void)
{
    struct hpclang_rpl_mutation_io io = setup(0);
    const uint32_t at = 0x83007;
    struct hpclang_rpl_reference edge = opaque_object(at, 0x2a4e, 14);
    put_word(at + 10, 4, 0x75e6);
    assert(!hpclang_rpl_toolbox_object(&io, &edge, 0x1596fc));
    memory[at + 13] ^= 1;
    assert(hpclang_rpl_toolbox_object(&io, &edge, 0x1596fc) == HPCLANG_RPL_SPAN_UNSUPPORTED);

    /* A known CODE length at an odd address still needs an exact digest.
     * Read the final nibble but leave the next object's first nibble alone. */
    edge = opaque_object(at, 0x2dcc, 973);
    rejected_read = at + edge.extent;
    assert(hpclang_rpl_toolbox_object(&io, &edge, 0x1596fc) == HPCLANG_RPL_SPAN_UNSUPPORTED);
    --rejected_read;
    assert(hpclang_rpl_toolbox_object(&io, &edge, 0x1596fc) == HPCLANG_RPL_SPAN_UNAVAILABLE);
    rejected_read = UINT32_MAX;

    put_word(TEMPTOP - 5, 5, at - 6);
    put_word(TEMPTOP, 5, at + 798 + 5);
    put_word(at + 798, 5, 804);
    edge = opaque_object(at, 0x2a4e, 798);
    put_word(0x8078e, 5, at);
    assert(!hpclang_rpl_toolbox_object(&io, &edge, 0x1596fc));
    put_word(0x8078e, 5, at + 1);
    assert(hpclang_rpl_toolbox_object(&io, &edge, 0x1596fc) == HPCLANG_RPL_SPAN_UNSUPPORTED);

    edge = opaque_object(at, 0x2a4e, 50);
    const uint32_t fields[] = {0x0fc00000, 0x08040000, 0x10000, 0x08040000, 0x001596fc};
    for (unsigned i = 0; i < 5; ++i)
        put_word(at + 10 + 8 * i, 8, fields[i]);
    /* The descriptor must occupy its entire TEMP allocation. */
    assert(hpclang_rpl_toolbox_object(&io, &edge, 0x1596fc) == HPCLANG_RPL_SPAN_UNSUPPORTED);
    put_word(TEMPTOP, 5, at + 55);
    put_word(at + 50, 5, 56);
    assert(!hpclang_rpl_toolbox_object(&io, &edge, 0x1596fc));
    assert(hpclang_rpl_toolbox_object(&io, &edge, 0) == HPCLANG_RPL_SPAN_UNSUPPORTED);
    assert(hpclang_rpl_toolbox_object(&io, &edge, 0x15973c) == HPCLANG_RPL_SPAN_UNSUPPORTED);
    put_word(at + 42, 8, 0x15973c);
    assert(!hpclang_rpl_toolbox_object(&io, &edge, 0x15973c));
    put_word(at + 42, 8, fields[4]);
    put_word(at + 10, 8, 0x01c00000);
    assert(!hpclang_rpl_toolbox_object(&io, &edge, 0x1596fc));
    for (unsigned i = 0; i < 5; ++i) {
        memory[at + 10 + 8 * i] ^= 1;
        assert(hpclang_rpl_toolbox_object(&io, &edge, 0x1596fc) == HPCLANG_RPL_SPAN_UNSUPPORTED);
        memory[at + 10 + 8 * i] ^= 1;
    }
    rejected_read = at + 50;
    assert(hpclang_rpl_toolbox_object(&io, &edge, 0x1596fc) == HPCLANG_RPL_SPAN_UNAVAILABLE);
    rejected_read = UINT32_MAX;
    edge.kind = HPCLANG_RPL_REFERENCE_EXECUTION;
    assert(hpclang_rpl_toolbox_object(&io, &edge, 0x1596fc) == HPCLANG_RPL_SPAN_UNSUPPORTED);
    assert(!writes);
}

static struct hpclang_rpl_mutation_io setup_catalog_growth(void)
{
    struct hpclang_rpl_mutation_io io = setup(1);
    io.library_table = 0x82000;
    put_word(USEROB, 5, 0x92000);
    put_word(0x92000, 5, DORRP);
    put_word(io.library_table, 3, 2);
    put_word(0x82003, 3, 10);
    put_word(0x82006, 5, 0x83001);
    put_word(0x82013, 3, 20);
    put_word(0x82016, 5, 0x83002);
    put_word(0x806e9, 5, 0x83000);
    put_word(TEMPTOP, 5, 0x83005);
    put_word(RSKTOP, 5, 0x8300f);
    put_word(0x83005, 5, 0);
    put_word(0x8300a, 5, 0x83001);
    put_word(0x90000, 5, 0x83002);
    put_word(AVMEM, 5, (0x90000 - 0x8300f) / 5 - 7);
    memory[0x82555] = 11;
    return io;
}

struct object_guard_state
{
    struct hpclang_rpl_reference_guard_builder builder;
    unsigned edges;
};

static int catalog_object_edge(void *context, const struct hpclang_rpl_reference *edge)
{
    struct object_guard_state *state = context;
    assert(edge->kind == HPCLANG_RPL_REFERENCE_INLINE || edge->kind == HPCLANG_RPL_REFERENCE_ACPTR);
    ++state->edges;
    return 0;
}

static int catalog_object_dependency(void *context, uint32_t address, uint8_t value)
{
    struct object_guard_state *state = context;
    return hpclang_rpl_reference_guards_observe(&state->builder, 7, address, value);
}

static int read_guarded_object_nibble(void *context, uint32_t mapping, uint32_t at, uint8_t *value)
{
    return mapping == *(const uint32_t *)context && read_nibble(NULL, at, value);
}

static int reject_shift_execution(void *context, const struct hpclang_rpl_reference *edge)
{
    assert(edge->kind == HPCLANG_RPL_REFERENCE_EXECUTION);
    return *(const int *)context;
}

static int resolve_catalog_switch(void *context, const struct hpclang_rpl_reference *edge)
{
    assert(edge->kind == HPCLANG_RPL_REFERENCE_EXECUTION);
    assert(edge->field == *(const uint32_t *)context && edge->target == 0x23c21);
    assert(!edge->extent && !edge->auxiliary);
    return HPCLANG_RPL_SPAN_OK;
}

static void test_catalog_switch_without_cache(void)
{
    struct hpclang_rpl_mutation_io io = setup(1);
    prepare_named_char('A');
    uint32_t bottom = 0x83000;
    put_word(0x806e9, 5, bottom);
    put_word(TEMPTOP, 5, bottom + 5);
    put_word(RSKTOP, 5, bottom + 10);
    io.library_table = bottom - 19;
    put_word(io.library_table, 3, 1);
    put_word(io.library_table + 3, 3, 123);
    put_word(io.library_table + 6, 5, 0x40010);
    uint32_t slot = io.library_table + 11;
    put_word(slot, 5, 0x23c21);

    int stop = 71;
    struct hpclang_rpl_ram_shift_scan scan = {
        .first = bottom, .delta = 15, .resolve = reject_shift_execution, .resolve_context = &stop};
    struct hpclang_rpl_reference_node workspace[8];
    struct hpclang_rpl_reference_guard guards[1024];
    hpclang_rpl_reference_edits_begin(&scan.edits, NULL, 0);
    hpclang_rpl_reference_guards_begin(&scan.guards, guards, 1024);
    assert(hpclang_rpl_mutation_collect_ram_shift(&io, &scan, workspace, 8, 8) == stop);

    struct hpclang_rpl_catalog_repairs owned = {0};
    assert(hpclang_rpl_mutation_plan_ram_repairs(&io, bottom, 15, NULL, NULL, &owned) ==
           HPCLANG_RPL_MUTATION_UNSUPPORTED);
    stop = HPCLANG_RPL_SPAN_UNAVAILABLE;
    assert(hpclang_rpl_mutation_plan_ram_repairs(&io, bottom, 15, reject_shift_execution, &stop,
                                                 &owned) == HPCLANG_RPL_MUTATION_IO);
    assert(!owned.edits && !owned.guards && !writes);
    assert(!hpclang_rpl_mutation_plan_ram_repairs(&io, bottom, 15, resolve_catalog_switch, &slot,
                                                  &owned));
    uint32_t mapping = 1;
    const struct hpclang_rpl_reference_reader mapped = {read_guarded_object_nibble, &mapping};
    assert(!hpclang_rpl_reference_guards_validate(&mapped, owned.guards, owned.guard_count));
    memory[slot] ^= 1;
    assert(hpclang_rpl_reference_guards_validate(&mapped, owned.guards, owned.guard_count));
    assert(!writes);
    hpclang_rpl_mutation_free_ram_repairs(&owned);
}

static void test_home_temp_cache_dependencies(void)
{
    struct hpclang_rpl_mutation_io io = setup(1);
    prepare_named_char('A');
    uint32_t bottom = 0x83000, payload = bottom + 6, footer = payload + 15;
    put_word(0x806e9, 5, bottom);
    put_word(TEMPTOP, 5, footer + 5);
    put_word(payload, 5, 0x2baa);
    put_word(payload + 5, 5, footer + 9);
    put_word(footer, 5, 21);
    io.library_table = bottom - 18;
    put_word(io.library_table, 3, 0);
    put_word(bottom - 15, 5, 0x2baa);
    put_word(bottom - 10, 5, 0x84789);
    struct hpclang_rpl_reference_guard guards[64];
    struct object_guard_state state = {0};
    struct hpclang_rpl_reference_node workspace[8];
    hpclang_rpl_reference_guards_begin(&state.builder, guards, 64);
    assert(!hpclang_rpl_mutation_visit_home_temp_cache(&io, workspace, 8, 8, catalog_object_edge,
                                                       catalog_object_dependency, &state));
    assert(state.edges == 3 && !writes);
    uint32_t mapping = 7;
    const struct hpclang_rpl_reference_reader mapped = {read_guarded_object_nibble, &mapping};
    assert(!hpclang_rpl_reference_guards_validate(&mapped, guards, state.builder.count));
    uint32_t dependencies[] = {USEROB,           0x806e9, TEMPTOP, footer,      payload + 5,
                               io.library_table, 0x806d0, 0x80695, bottom - 15, bottom - 10};
    for (unsigned i = 0; i < sizeof dependencies / sizeof *dependencies; ++i) {
        memory[dependencies[i]] ^= 1;
        assert(hpclang_rpl_reference_guards_validate(&mapped, guards, state.builder.count));
        memory[dependencies[i]] ^= 1;
    }

    put_word(RSKTOP, 5, footer + 10);
    struct hpclang_rpl_reference_edit edits[4];
    struct hpclang_rpl_reference_guard scan_guards[1024];
    struct hpclang_rpl_ram_shift_scan scan = {.first = bottom, .delta = 16};
    hpclang_rpl_reference_edits_begin(&scan.edits, edits, 4);
    hpclang_rpl_reference_guards_begin(&scan.guards, scan_guards, 1024);
    assert(!hpclang_rpl_mutation_collect_ram_shift(&io, &scan, workspace, 8, 8));
    assert(scan.edits.count == 1 && edits[0].field == payload + 5 && edits[0].value == footer + 25);
    assert(scan.end == footer + 10 && scan.guards.count && !writes);
    struct hpclang_rpl_catalog_repairs owned = {0};
    assert(!hpclang_rpl_mutation_plan_ram_repairs(&io, bottom, 16, NULL, NULL, &owned));
    assert(owned.main_mapping == 1 && owned.edit_count == 1 &&
           owned.guard_count == scan.guards.count);
    assert(owned.edits[0].field == payload + 5 && owned.edits[0].value == footer + 25 && !writes);
#ifdef HPCLANG_TEST_WRAP_ALLOC
    track_allocation = reject_allocation = 1;
    assert(hpclang_rpl_mutation_plan_ram_repairs(&io, bottom, 16, NULL, NULL, &owned) ==
           HPCLANG_RPL_MUTATION_NOMEM);
    track_allocation = reject_allocation = 0;
    assert(!owned.edits && !owned.guards && !owned.edit_count && !owned.guard_count && !writes);
#endif
    put_word(payload + 5, 5, scan.end);
    hpclang_rpl_reference_edits_begin(&scan.edits, edits, 4);
    hpclang_rpl_reference_guards_begin(&scan.guards, scan_guards, 1024);
    assert(!hpclang_rpl_mutation_collect_ram_shift(&io, &scan, workspace, 8, 8));
    assert(!scan.edits.count && !writes);
    assert(!hpclang_rpl_mutation_plan_ram_repairs(&io, bottom, 16, NULL, NULL, &owned));
    assert(!owned.edit_count && owned.guard_count && !writes);
    mapping = 1;
    assert(!hpclang_rpl_reference_guards_validate(&mapped, scan_guards, scan.guards.count));
    memory[RSKTOP] ^= 1;
    assert(hpclang_rpl_reference_guards_validate(&mapped, scan_guards, scan.guards.count));
    memory[RSKTOP] ^= 1;
    put_word(payload + 5, 5, 0x43456);
    put_word(payload + 10, 5, 0x23c21);
    hpclang_rpl_reference_edits_begin(&scan.edits, edits, 4);
    hpclang_rpl_reference_guards_begin(&scan.guards, scan_guards, 1024);
    assert(hpclang_rpl_mutation_collect_ram_shift(&io, &scan, workspace, 8, 8) ==
           HPCLANG_RPL_SPAN_UNSUPPORTED);
    assert(hpclang_rpl_mutation_plan_ram_repairs(&io, bottom, 16, NULL, NULL, &owned) ==
           HPCLANG_RPL_MUTATION_UNSUPPORTED);
    assert(!owned.edits && !owned.guards && !writes);
    int stop = 71;
    scan.resolve = reject_shift_execution;
    scan.resolve_context = &stop;
    hpclang_rpl_reference_edits_begin(&scan.edits, edits, 4);
    hpclang_rpl_reference_guards_begin(&scan.guards, scan_guards, 1024);
    assert(hpclang_rpl_mutation_collect_ram_shift(&io, &scan, workspace, 8, 8) == stop);
    stop = HPCLANG_RPL_SPAN_DEPTH;
    assert(hpclang_rpl_mutation_plan_ram_repairs(&io, bottom, 16, reject_shift_execution, &stop,
                                                 &owned) == HPCLANG_RPL_MUTATION_MALFORMED);
    put_word(payload + 10, 5, 0);
    const uint32_t unreadable[] = {RSKTOP, footer, payload + 5, bottom - 10};
    for (unsigned i = 0; i < sizeof unreadable / sizeof unreadable[0]; ++i) {
        rejected_read = unreadable[i];
        assert(hpclang_rpl_mutation_plan_ram_repairs(&io, bottom, 16, NULL, NULL, &owned) ==
               HPCLANG_RPL_MUTATION_IO);
        assert(!owned.edits && !owned.guards && !writes);
    }
    rejected_read = UINT32_MAX;
    put_word(payload, 5, 0x2933); /* Real exceeds the 15-nibble allocation. */
    assert(hpclang_rpl_mutation_plan_ram_repairs(&io, bottom, 16, NULL, NULL, &owned) ==
           HPCLANG_RPL_MUTATION_MALFORMED);
    assert(hpclang_rpl_mutation_plan_ram_repairs(NULL, bottom, 16, NULL, NULL, &owned) ==
           HPCLANG_RPL_MUTATION_UNAVAILABLE);
    assert(!owned.edits && !owned.guards && !writes);
    hpclang_rpl_mutation_free_ram_repairs(&owned);
}

static int alias_catalog_location(void *context, const struct hpclang_rpl_library_binding *binding,
                                  struct hpclang_rpl_catalog_locations *locations)
{
    (void)context;
    (void)binding;
    *locations = (struct hpclang_rpl_catalog_locations){{7, 9}, 0x12580, 0};
    return 0;
}

static struct hpclang_rpl_mutation_io setup_home_attachments(unsigned count)
{
    struct hpclang_rpl_mutation_io io = setup(1);
    uint32_t home = 0x90040, chain = home + 8 + 13 * count, item = chain + 10;
    put_word(USEROB, 5, home);
    put_word(CONTEXT, 5, home);
    put_word(home, 5, DORRP);
    put_word(home + 5, 3, count);
    for (unsigned i = 0; i < count; ++i) {
        put_word(home + 8 + 13 * i, 3, 10 * (i + 1));
        put_word(home + 11 + 13 * i, 5, home);
        put_word(home + 16 + 13 * i, 5, 0x93000);
    }
    put_word(chain, 5, 10);
    put_word(chain + 5, 5, 0);
    put_word(item, 2, 1);
    put_word(item + 2, 2, 'A');
    put_word(item + 4, 2, 1);
    put_word(item + 6, 5, 0x029bf);
    put_word(item + 11, 2, 'Z');
    put_word(0x80716, 5, item + 13);
    put_word(0x90000, 5, item + 6);
    return io;
}

static void test_port1_attach_cached(void)
{
    struct hpclang_rpl_mutation_io io = setup_home_attachments(0);
    io.library_table = 0x81000;
    uint32_t first = io.library_table + 3, display = first + 1, hash = display + 35;
    uint32_t message = hash + 15, bank = 0x23c21;
    put_word(io.library_table, 3, 0);
    put_word(0x806d0, 5, display);
    put_word(0x80695, 5, display + 20);
    put_word(display, 5, 0x2b1e);
    put_word(display + 5, 5, 30);
    /* Pixel data deliberately looks like a matching hash wrapper. */
    put_word(display + 20, 5, 0x2baa);
    put_word(display + 25, 5, 0x40000);
    put_word(display + 30, 5, bank);
    struct hpclang_rpl_library_attachment_targets tables = {
        .present = 3, .hash = 0, .messages = 42};
    put_word(0x806e9, 5, message + 15);
    put_word(hash, 5, 0x2baa);
    put_word(hash + 5, 5, 0x40000);
    put_word(hash + 10, 5, bank);
    put_word(message, 5, 0x2baa);
    put_word(message + 5, 5, 0x40000 + tables.messages);
    put_word(message + 10, 5, bank + 1);
    assert(hpclang_rpl_port1_attach_cached(&io, 123, &tables, bank, hash, message) ==
           HPCLANG_RPL_MUTATION_MALFORMED);
    assert(!writes);
    assert(hpclang_rpl_port1_attach_cached(&io, 123, &tables, bank, 0, 0) ==
           HPCLANG_RPL_MUTATION_NOT_FOUND);
    assert(!writes);
    put_word(message + 10, 5, bank);
    assert(hpclang_rpl_port1_attach_cached(&io, 123, &tables, bank, display + 20, message) ==
           HPCLANG_RPL_MUTATION_MALFORMED);
    assert(!writes);
    assert(!hpclang_rpl_port1_attach_cached(&io, 123, &tables, bank, 0, 0));
    uint32_t home = get_word(USEROB, 5);
    assert(get_word(home + 5, 3) == 1 && get_word(home + 8, 3) == 123);
    assert(get_word(home + 11, 5) == hash && get_word(home + 16, 5) == message);
}

static void test_home_attach(void)
{
    uint32_t successful_writes = 0;
    /* Native DETACH looks up by ID. Exercise every insertion gap, including
     * a middle entry followed by an existing reference to the moved HOME. */
    for (unsigned gap = 0; gap <= 3; ++gap) {
        struct hpclang_rpl_mutation_io io = setup_home_attachments(3);
        uint32_t number = 5 + gap * 10;
        uint32_t port = get_word(0x80716, 5), body = 0x90048 + 3 * 13;
        uint8_t before[160];
        assert(port - 0x90000 < sizeof before);
        memcpy(before, memory + 0x90000, port - 0x90000);
        assert(!hpclang_rpl_mutation_home_attach(&io, number, 0, 0x94000));
        uint32_t home = get_word(USEROB, 5);
        assert(home == 0x90033 && get_word(home + 5, 3) == 4);
        for (unsigned i = 0; i < 4; ++i) {
            uint32_t slot = home + 8 + 13 * i;
            uint32_t id = i == gap ? number : 10 * (i + (i < gap));
            assert(get_word(slot, 3) == id);
            assert(get_word(slot + 3, 5) == (i == gap ? 0 : home));
            assert(get_word(slot + 8, 5) == (i == gap ? 0x94000 : 0x93000));
        }
        assert(!memcmp(before + body - 0x90000, memory + body, port - body));
        assert(!hpclang_rpl_mutation_home_detach(&io, number));
        assert(!memcmp(before, memory + 0x90000, port - 0x90000));
    }
    for (unsigned count = 0; count <= 3; ++count) {
        struct hpclang_rpl_mutation_io io = setup_home_attachments(count);
        uint32_t body = 0x90048 + 13 * count, port = get_word(0x80716, 5);
        uint32_t old_free = get_word(AVMEM, 5);
        uint8_t before[160];
        assert(port - 0x90000 < sizeof before);
        memcpy(before, memory + 0x90000, port - 0x90000);
        uint32_t second = count ? 0x93000 : 0;
        assert(hpclang_rpl_mutation_home_attach(&io, 123, 0x90040, second) == 0);
        assert(get_word(USEROB, 5) == 0x90033 && get_word(CONTEXT, 5) == 0x90033);
        assert(get_word(0x90038, 3) == count + 1 && get_word(DSKTOP, 5) == 0x8fff3);
        assert(get_word(0x8fff3, 5) == body + 16 && get_word(AVMEM, 5) == old_free - 3);
        assert(get_word(0x80716, 5) == port);
        assert(!memcmp(before + body - 0x90000, memory + body, port - body));
        for (unsigned i = 0; i <= count; ++i) {
            uint32_t at = 0x9003b + 13 * i;
            assert(get_word(at, 3) == (i == count ? 123 : 10 * (i + 1)));
            assert(get_word(at + 3, 5) == 0x90033);
            assert(get_word(at + 8, 5) == (i == count ? second : 0x93000));
        }
        assert(write_trace[writes - 3] == 0x90038 && write_trace[writes - 1] == 0x9003a);
        if (count == 3)
            successful_writes = writes;
        assert(hpclang_rpl_mutation_home_detach(&io, 123) == 0);
        assert(get_word(USEROB, 5) == 0x90040 && get_word(CONTEXT, 5) == 0x90040);
        assert(get_word(DSKTOP, 5) == 0x90000 && get_word(AVMEM, 5) == old_free);
        assert(!memcmp(before, memory + 0x90000, port - 0x90000));
    }
    for (unsigned scenario = 0; scenario < 8; ++scenario) {
        struct hpclang_rpl_mutation_io io = setup_home_attachments(3);
        uint32_t number = 123, first = 0x90040, second = 0x93000;
        int expected = HPCLANG_RPL_MUTATION_MALFORMED;
        if (scenario == 0)
            number = 0x1000;
        if (scenario == 1)
            first = NIBBLES;
        if (scenario == 2)
            second = NIBBLES;
        if (scenario == 3) {
            number = 10;
            expected = HPCLANG_RPL_MUTATION_EXISTS;
        }
        if (scenario == 4 || scenario == 5) {
            number = scenario == 4 ? 10 : 123;
            rejected_read = scenario == 4 ? 0x9006e : 0x90020;
            expected = HPCLANG_RPL_MUTATION_IO;
        }
        if (scenario == 6) {
            io.user_limit = 0x90000;
            expected = HPCLANG_RPL_MUTATION_NOSPACE;
        }
        if (scenario == 7) {
            put_word(0x90045, 3, 0xfff);
            expected = HPCLANG_RPL_MUTATION_NOSPACE;
        }
        uint8_t before[NIBBLES];
        memcpy(before, memory, sizeof before);
        assert(hpclang_rpl_mutation_home_attach(&io, number, first, second) == expected);
        assert(!writes && !memcmp(before, memory, sizeof before));
    }
    for (uint32_t cut = 0; cut < successful_writes; ++cut) {
        struct hpclang_rpl_mutation_io io = setup_home_attachments(3);
        rejected_write = cut;
        assert(hpclang_rpl_mutation_home_attach(&io, 123, 0x90040, 0x93000) ==
               HPCLANG_RPL_MUTATION_INCOMPLETE);
        assert(writes == cut);
    }
    struct hpclang_rpl_mutation_io io = setup_home_attachments(3);
    rejected_commit_read = 0x90020;
    assert(hpclang_rpl_mutation_home_attach(&io, 123, 0x90040, 0x93000) ==
           HPCLANG_RPL_MUTATION_INCOMPLETE);
    assert(writes);
}

static void test_home_detach(void)
{
    uint32_t successful_writes = 0;
    for (unsigned selected = 0; selected < 4; ++selected) {
        unsigned count = selected == 3 ? 1 : 3, index = selected % 3;
        struct hpclang_rpl_mutation_io io = setup_home_attachments(count);
        uint32_t object = 0x90040 + 24 + 13 * count;
        uint32_t old_free = get_word(AVMEM, 5);
        assert(hpclang_rpl_mutation_home_detach(&io, 10 * (index + 1)) == 0);
        assert(get_word(USEROB, 5) == 0x9004d && get_word(CONTEXT, 5) == 0x9004d);
        assert(get_word(0x90052, 3) == count - 1 && get_word(DSKTOP, 5) == 0x9000d);
        assert(get_word(0x9000d, 5) == object && get_word(AVMEM, 5) == old_free + 2);
        assert_char_at(object, 'Z');
        struct hpclang_rpl_reader reader = {read_nibble, NULL};
        struct hpclang_rpl_directory_entry_view entry;
        assert(hpclang_rpl_directory_find(&reader, 0x9004d, (const uint8_t *)"A", 1, &entry) == 0);
        assert(entry.object_address == object);
        unsigned output = 0;
        for (unsigned i = 0; i < count; ++i) {
            if (i == index)
                continue;
            uint32_t at = 0x90055 + 13 * output++;
            assert(get_word(at, 3) == 10 * (i + 1));
            assert(get_word(at + 3, 5) == 0x9004d && get_word(at + 8, 5) == 0x93000);
        }
        assert(write_trace[writes - 3] == 0x90052 && write_trace[writes - 1] == 0x90054);
        if (!selected)
            successful_writes = writes;
    }
    for (unsigned scenario = 0; scenario < 5; ++scenario) {
        struct hpclang_rpl_mutation_io io = setup_home_attachments(3);
        int expected = HPCLANG_RPL_MUTATION_NOT_FOUND;
        uint32_t number = 123;
        if (scenario == 1) {
            number = 10;
            put_word(0x90062, 3, 10);
            expected = HPCLANG_RPL_MUTATION_MALFORMED;
        }
        if (scenario == 2) {
            number = 10;
            put_word(0x90000, 5, 0x90049);
            expected = HPCLANG_RPL_MUTATION_BUSY;
        }
        if (scenario == 3) {
            number = 10;
            rejected_read = 0x9006e;
            expected = HPCLANG_RPL_MUTATION_IO;
        }
        if (scenario == 4) {
            number = 10;
            rejected_read = 0x90020;
            expected = HPCLANG_RPL_MUTATION_IO;
        }
        uint8_t before[NIBBLES];
        memcpy(before, memory, sizeof before);
        assert(hpclang_rpl_mutation_home_detach(&io, number) == expected);
        assert(!writes && !memcmp(before, memory, sizeof before));
    }
    for (uint32_t cut = 0; cut < successful_writes; ++cut) {
        struct hpclang_rpl_mutation_io io = setup_home_attachments(3);
        rejected_write = cut;
        assert(hpclang_rpl_mutation_home_detach(&io, 10) == HPCLANG_RPL_MUTATION_INCOMPLETE);
        assert(writes == cut);
    }
    struct hpclang_rpl_mutation_io io = setup_home_attachments(3);
    rejected_commit_read = 0x90020;
    assert(hpclang_rpl_mutation_home_detach(&io, 10) == HPCLANG_RPL_MUTATION_INCOMPLETE);
    assert(writes);
}

static void test_catalog_attached_rejection(void)
{
    for (unsigned scenario = 0; scenario < 7; ++scenario) {
        struct hpclang_rpl_mutation_io io = setup_catalog_growth();
        struct hpclang_rpl_reader reader = {io.read_nibble, io.context};
        struct hpclang_rpl_catalog_removal plan;
        assert(hpclang_rpl_catalog_plan_remove(&reader, io.library_table, 35, 10, &plan) == 1);
        put_word(0x92005, 3, 2);
        put_word(0x92008, 3, 10);
        put_word(0x9200b, 5, 0x93000);
        put_word(0x92010, 5, 0x94000);
        put_word(0x92015, 3, 20);
        int expected = HPCLANG_RPL_MUTATION_BUSY;
        switch (scenario) {
        case 0:
            break;
        case 1:
            rejected_read = 0x92021;
            expected = HPCLANG_RPL_MUTATION_IO;
            break;
        case 2:
            put_word(USEROB, 5, 0);
            expected = HPCLANG_RPL_MUTATION_MALFORMED;
            break;
        case 3:
            put_word(0x92000, 5, 0x2a2c);
            expected = HPCLANG_RPL_MUTATION_MALFORMED;
            break;
        case 4:
            rejected_read = USEROB;
            expected = HPCLANG_RPL_MUTATION_IO;
            break;
        case 5:
            put_word(0x92008, 3, 11);
            put_word(0x92015, 3, 10);
            break;
        case 6:
            put_word(USEROB, 5, 0xffff8);
            put_word(0xffff8, 5, DORRP);
            put_word(0xffffd, 3, 1);
            expected = HPCLANG_RPL_MUTATION_MALFORMED;
            break;
        }
        uint8_t before[NIBBLES];
        memcpy(before, memory, sizeof before);
        assert(hpclang_rpl_catalog_remove_repaired(&io, 10, &plan, NULL) == expected);
        assert(!writes && !memcmp(before, memory, sizeof before));
    }
}

static void test_catalog_remove_commit(void)
{
    uint32_t successful_writes = 0;
    for (unsigned index = 0; index < 2; ++index) {
        struct hpclang_rpl_mutation_io io = setup_catalog_growth();
        uint32_t old_avmem = get_word(AVMEM, 5);
        struct hpclang_rpl_reader reader = {io.read_nibble, io.context};
        struct hpclang_rpl_catalog_removal plan;
        assert(hpclang_rpl_catalog_plan_remove(&reader, io.library_table, 35, index ? 20 : 10,
                                               &plan) == 1);
        assert(hpclang_rpl_catalog_remove_repaired(&io, index ? 20 : 10, &plan, NULL) == 0);
        assert(get_word(io.library_table, 3) == 1);
        assert(get_word(0x82003, 3) == (index ? 10 : 20));
        assert(get_word(0x82006, 5) == (index ? 0x82ff1 : 0x82ff2));
        assert(get_word(0x806e9, 5) == 0x82ff0);
        assert(get_word(TEMPTOP, 5) == 0x82ff5 && get_word(RSKTOP, 5) == 0x82fff);
        assert(get_word(0x82ffa, 5) == 0x82ff1 && get_word(0x90000, 5) == 0x82ff2);
        assert(get_word(AVMEM, 5) == old_avmem + 3);
        assert(memory[0x82545] == 11);
        assert(write_trace[writes - 3] == io.library_table);
        assert(write_trace[writes - 1] == io.library_table + 2);
        if (!index)
            successful_writes = writes;
    }
    /* Middle/sole removal and caller-proven embedded/register repairs. */
    for (unsigned count = 1; count <= 3; count += 2) {
        struct hpclang_rpl_mutation_io io = setup_catalog_growth();
        put_word(io.library_table, 3, count);
        if (count == 3) {
            put_word(0x82023, 3, 30);
            put_word(0x82026, 5, 0x83003);
        }
        put_word(0x82500, 5, 0x83004);
        uint32_t native = 0xabc83004;
        struct hpclang_rpl_register_repair reg = {&native, native};
        const struct hpclang_rpl_reference_edit edit = {7, 0x82500, 0x83004, 0x82ff4, 5};
        const struct hpclang_rpl_catalog_repairs repairs = {.main_mapping = 7,
                                                            .edits = &edit,
                                                            .edit_count = 1,
                                                            .registers = &reg,
                                                            .register_count = 1};
        struct hpclang_rpl_reader reader = {io.read_nibble, io.context};
        struct hpclang_rpl_catalog_removal plan;
        uint32_t number = count == 1 ? 10 : 20;
        assert(hpclang_rpl_catalog_plan_remove(&reader, io.library_table, 51, number, &plan) == 1);
        assert(hpclang_rpl_catalog_remove_repaired(&io, number, &plan, &repairs) == 0);
        assert(get_word(io.library_table, 3) == count - 1);
        assert(get_word(0x824f0, 5) == 0x82ff4 && native == 0xabc82ff4);
        if (count == 3) {
            assert(get_word(0x82003, 3) == 10 && get_word(0x82013, 3) == 30);
            assert(get_word(0x82016, 5) == 0x82ff3);
        }
    }
    /* No write may precede plan/binding, root, guard or edit validation. */
    for (unsigned scenario = 0; scenario < 11; ++scenario) {
        struct hpclang_rpl_mutation_io io = setup_catalog_growth();
        struct hpclang_rpl_reader reader = {io.read_nibble, io.context};
        struct hpclang_rpl_catalog_removal plan;
        assert(hpclang_rpl_catalog_plan_remove(&reader, io.library_table, 35, 10, &plan) == 1);
        struct hpclang_rpl_reference_edit edit = {0};
        struct hpclang_rpl_reference_guard guard = {0};
        uint32_t native = 0xabc82004;
        struct hpclang_rpl_register_repair reg = {&native, native};
        struct hpclang_rpl_catalog_repairs repairs = {.main_mapping = 7};
        switch (scenario) {
        case 0:
            ++plan.slot;
            break;
        case 1:
            ++plan.end;
            break;
        case 2:
            ++plan.count;
            break;
        case 3:
            ++plan.binding.address;
            break;
        case 4:
            ++plan.binding.bank_switch;
            break;
        case 5:
            ++plan.binding.flags;
            break;
        case 6:
            put_word(0x90000, 5, 0x82004);
            break;
        case 7:
            repairs.registers = &reg;
            repairs.register_count = 1;
            break;
        case 8:
            edit = (struct hpclang_rpl_reference_edit){7, 0x82004, 0, 0, 1};
            repairs.edits = &edit;
            repairs.edit_count = 1;
            break;
        case 9:
            guard = (struct hpclang_rpl_reference_guard){7, 0x82555, 12, 1};
            repairs.guards = &guard;
            repairs.guard_count = 1;
            break;
        case 10:
            rejected_read = 0x8300e;
            break;
        }
        uint8_t before[NIBBLES];
        memcpy(before, memory, sizeof before);
        assert(hpclang_rpl_catalog_remove_repaired(&io, 10, &plan, &repairs) < 0);
        assert(!writes && !memcmp(before, memory, sizeof before) && native == 0xabc82004);
    }
    /* A source read can fail after root edits have already committed. */
    {
        struct hpclang_rpl_mutation_io io = setup_catalog_growth();
        struct hpclang_rpl_reader reader = {io.read_nibble, io.context};
        struct hpclang_rpl_catalog_removal plan;
        assert(hpclang_rpl_catalog_plan_remove(&reader, io.library_table, 35, 10, &plan) == 1);
        rejected_commit_read = 0x82555;
        assert(hpclang_rpl_catalog_remove_repaired(&io, 10, &plan, NULL) ==
               HPCLANG_RPL_MUTATION_INCOMPLETE);
        assert(writes && get_word(io.library_table, 3) == 2);
    }
    /* Every write boundary, including final count publication, is non-replayable. */
    for (uint32_t cut = 0; cut < successful_writes; ++cut) {
        struct hpclang_rpl_mutation_io io = setup_catalog_growth();
        struct hpclang_rpl_reader reader = {io.read_nibble, io.context};
        struct hpclang_rpl_catalog_removal plan;
        assert(hpclang_rpl_catalog_plan_remove(&reader, io.library_table, 35, 10, &plan) == 1);
        rejected_write = cut;
        assert(hpclang_rpl_catalog_remove_repaired(&io, 10, &plan, NULL) ==
               HPCLANG_RPL_MUTATION_INCOMPLETE);
        assert(writes == cut);
    }
}

static void test_port0_registration_commit(void)
{
    const char *library = "04b2062000108510b7000000000000000000000d5c2";
    uint8_t *before = malloc(sizeof memory);
    assert(before);
    for (unsigned scenario = 0; scenario < 10; ++scenario) {
        struct hpclang_rpl_mutation_io io = setup_catalog_growth();
        put_word(0x80716, 5, 0x93000);
        for (unsigned i = 0; i < 43; ++i)
            memory[0x93000 + i] = library[i] <= '9' ? library[i] - '0' : library[i] - 'a' + 10;
        put_word(0x9302b, 5, 0);
        const struct hpclang_rpl_reader reader = {io.read_nibble, io.context};
        assert(hpclang_rpl_port0_attach_library(&io, 123) == HPCLANG_RPL_MUTATION_NOT_FOUND);
        assert(!writes);
        struct hpclang_rpl_library_registration plan;
        assert(hpclang_rpl_library_registration_plan(&reader, 0x93000, 0x100000, &reader,
                                                     io.library_table, 0x100000 - io.library_table,
                                                     123, &plan) == 1);
        int expected = HPCLANG_RPL_MUTATION_MALFORMED;
        if (scenario == 1) {
            put_word(0x93000, 5, 0);
            expected = HPCLANG_RPL_MUTATION_NOT_FOUND;
        } else if (scenario == 2)
            ++plan.header;
        else if (scenario == 3)
            memory[0x9302a] ^= 1;
        else if (scenario == 4) {
            put_word(0x82013, 3, 123);
            expected = HPCLANG_RPL_MUTATION_EXISTS;
        } else if (scenario == 5) {
            rejected_read = 0x80716;
            expected = HPCLANG_RPL_MUTATION_IO;
        } else if (scenario == 6) {
            rejected_write = 0;
            expected = HPCLANG_RPL_MUTATION_INCOMPLETE;
        } else if (scenario == 7)
            ++plan.source.address;
        else if (scenario >= 8) {
            /* Even when the source is outside the old arena, catalog growth
             * must not reach it. Use the exact-fit case as a positive control. */
            if (scenario == 8)
                expected = HPCLANG_RPL_MUTATION_NOSPACE;
            uint32_t port = 0x8300f + (scenario == 8 ? 15u : 16u);
            memcpy(memory + port, memory + 0x93000, 48);
            put_word(0x80716, 5, port);
            assert(hpclang_rpl_library_registration_plan(
                       &reader, port, 0x100000, &reader, io.library_table,
                       0x100000 - io.library_table, 123, &plan) == 1);
        }
        memcpy(before, memory, sizeof memory);
        int result = hpclang_rpl_port0_register_library_repaired(&io, 123, &plan, NULL);
        if (scenario && scenario != 9) {
            assert(result == expected && !writes && !memcmp(before, memory, sizeof memory));
        } else {
            assert(!result && writes && get_word(io.library_table, 3) == 3);
            struct hpclang_rpl_library_binding binding;
            assert(hpclang_rpl_library_lookup(&reader, io.library_table,
                                              0x100000 - io.library_table, 123, &binding) == 1);
            assert(binding.address == plan.header && !binding.bank_switch && !binding.flags);
            struct hpclang_rpl_catalog_removal removal;
            assert(hpclang_rpl_ram_library_removal_plan(&reader, plan.source.address, 0x100000, 0,
                                                        &reader, io.library_table, 51, 123,
                                                        &removal) == 1);
            assert(!hpclang_rpl_ram_library_plan_unregistration(&io, NULL, 0, 0, 123, &removal));
            put_word(0x80716, 5, plan.source.address + 43);
            assert(hpclang_rpl_ram_library_plan_unregistration(&io, NULL, 0, 0, 123, &removal) ==
                   HPCLANG_RPL_MUTATION_NOT_FOUND);
            put_word(0x80716, 5, plan.source.address);
            uint32_t home = get_word(USEROB, 5);
            put_word(home + 5, 3, 1);
            put_word(home + 8, 3, 123);
            struct hpclang_rpl_catalog_removal refused = {.slot = 7};
            unsigned before_refusal = writes;
            assert(hpclang_rpl_ram_library_plan_unregistration(&io, NULL, 0, 0, 123, &refused) ==
                   HPCLANG_RPL_MUTATION_BUSY);
            assert(refused.slot == 7 && writes == before_refusal);
            put_word(home + 5, 3, 0);
            put_word(home + 8, 3, 0);
            assert(removal.binding.address == plan.header);
            assert(!memcmp(before + plan.source.address, memory + plan.source.address, 48));
            assert(write_trace[writes - 1] == io.library_table + 2);
            unsigned registered_writes = writes;
            put_word(removal.slot + 8, 5, 0x23c21);
            assert(hpclang_rpl_port0_attach_library(&io, 123) == HPCLANG_RPL_MUTATION_UNSUPPORTED);
            assert(writes == registered_writes);
        }
    }
    free(before);
}

static int read_registration_eram(void *context, uint32_t address, uint8_t *value)
{
    if (address >= 48u)
        return 0;
    *value = ((const uint8_t *)context)[address];
    return 1;
}

static void test_port1_registration_commit(void)
{
    const char library[] = "04b2062000108510b7000000000000000000000d5c2";
    struct hpclang_rpl_mutation_io io = setup_catalog_growth();
    put_word(0x80716, 5, 0x93000);
    uint8_t bank[48] = {0};
    const struct hpclang_rpl_reader eram = {read_registration_eram, bank};
    for (unsigned i = 0; i < sizeof library - 1; ++i)
        bank[i] = library[i] <= '9' ? library[i] - '0' : library[i] - 'a' + 10;
    const struct hpclang_rpl_reader reader = {io.read_nibble, io.context};
    struct hpclang_rpl_library_registration plan;
    assert(hpclang_rpl_library_registration_plan(&eram, 0, 48, &reader, io.library_table,
                                                 0x100000 - io.library_table, 123, &plan) == 1);
    uint8_t source[48];
    memcpy(source, bank, sizeof source);
    assert(hpclang_rpl_port1_register_library_repaired(&io, &eram, 48, 0, 123, &plan, NULL) ==
           HPCLANG_RPL_MUTATION_MALFORMED);
    assert(hpclang_rpl_port1_register_library_repaired(&io, &eram, 47, 0x23c21, 123, &plan, NULL) !=
           HPCLANG_RPL_MUTATION_OK);
    ++plan.header;
    assert(hpclang_rpl_port1_register_library_repaired(&io, &eram, 48, 0x23c21, 123, &plan, NULL) ==
           HPCLANG_RPL_MUTATION_MALFORMED);
    --plan.header;
    assert(!writes);
    assert(!hpclang_rpl_port1_register_library_repaired(&io, &eram, 48, 0x23c21, 123, &plan, NULL));
    struct hpclang_rpl_library_binding binding;
    assert(hpclang_rpl_library_lookup(&reader, io.library_table, 0x100000 - io.library_table, 123,
                                      &binding) == 1);
    assert(binding.address == 0x40010u && binding.bank_switch == 0x23c21 && !binding.flags);
    assert(!memcmp(source, bank, sizeof source));
    unsigned published = writes;
    /* With no space for another entry, the installed library is still discoverable. */
    put_word(0x80716, 5, get_word(0x806f3, 5));
    struct hpclang_rpl_library_registration unchanged = {.header = 7};
    assert(hpclang_rpl_ram_library_plan_registration(&io, &eram, 48, 123, &unchanged) ==
           HPCLANG_RPL_MUTATION_EXISTS);
    assert(unchanged.header == 7 && writes == published);
    assert(hpclang_rpl_port1_register_library_repaired(&io, &eram, 48, 0x23c21, 123, &plan, NULL) ==
           HPCLANG_RPL_MUTATION_EXISTS);
    struct hpclang_rpl_catalog_removal removal = {.slot = 7};
    assert(hpclang_rpl_ram_library_removal_plan(&eram, 0, 48, 0x23c22, &reader, io.library_table,
                                                51, 123, &removal) == HPCLANG_RPL_SPAN_UNSUPPORTED);
    assert(removal.slot == 7);
    put_word(plan.insertion.slot + 3, 5, binding.address + 1);
    assert(hpclang_rpl_ram_library_removal_plan(&eram, 0, 48, 0x23c21, &reader, io.library_table,
                                                51, 123, &removal) == HPCLANG_RPL_SPAN_UNSUPPORTED);
    assert(removal.slot == 7);
    struct hpclang_rpl_library_attachment_targets tables = {.present = 7};
    assert(hpclang_rpl_ram_library_attachment_targets(&eram, 0, 48, 0x23c21, &reader,
                                                      io.library_table, 51, 123,
                                                      &tables) == HPCLANG_RPL_SPAN_UNSUPPORTED);
    assert(tables.present == 7);
    assert(hpclang_rpl_port1_attach_library(&io, &eram, 48, 0x23c21, 123, 0, 0) ==
           HPCLANG_RPL_MUTATION_UNSUPPORTED);
    assert(writes == published);
    put_word(plan.insertion.slot + 3, 5, binding.address);
    assert(hpclang_rpl_ram_library_attachment_targets(&eram, 0, 48, 0x23c21, &reader,
                                                      io.library_table, 51, 123, &tables) == 1);
    assert(!tables.present && !tables.hash && !tables.messages);
    uint32_t position = get_word(0x806e9, 5);
    assert(hpclang_rpl_port1_cache_library_table(&io, &eram, 48, 0x23c21, 123,
                                                 HPCLANG_RPL_LIBRARY_MESSAGE_TABLE, &position,
                                                 NULL) == HPCLANG_RPL_MUTATION_NOT_FOUND);
    assert(writes == published);
    assert(hpclang_rpl_ram_library_removal_plan(&eram, 0, 48, 0x23c21, &reader, io.library_table,
                                                51, 123, &removal) == 1);
    assert(writes == published && removal.slot == plan.insertion.slot);
    bank[42] ^= 1; /* The source CRC changed after planning. */
    assert(hpclang_rpl_ram_library_unregister_repaired(&io, &eram, 48, 0x23c21, 123, &removal,
                                                       NULL) < 0);
    assert(writes == published);
    bank[42] ^= 1;
    assert(
        !hpclang_rpl_ram_library_unregister_repaired(&io, &eram, 48, 0x23c21, 123, &removal, NULL));
    assert(!memcmp(source, bank, sizeof source));
    assert(!hpclang_rpl_ram_library_removal_plan(&eram, 0, 48, 0x23c21, &reader, io.library_table,
                                                 51, 123, &removal));
}

struct test_cache_growth
{
    uint32_t position, width;
    unsigned calls;
    int result;
};

static int plan_test_cache_growth(void *context, uint32_t position, uint32_t width,
                                  struct hpclang_rpl_catalog_repairs *repairs)
{
    struct test_cache_growth *plan = context;
    ++plan->calls;
    assert(position == plan->position && width == plan->width);
    repairs->main_mapping = 1;
    return plan->result;
}

static void test_port1_cache_registered_tables(void)
{
    struct hpclang_rpl_mutation_io io = setup_catalog_growth();
    const struct hpclang_rpl_reader eram = {io.read_nibble, io.context};
    /* Zero-based ERAM fixture with two distinct table targets. */
    put_word(0, 5, 0x2b40);
    put_word(5, 5, 56);
    put_word(14, 3, 20);
    put_word(17, 5, 37 - 17);
    put_word(22, 5, 47 - 22);
    put_word(37, 5, 0x2911);
    put_word(47, 5, 0x2911);
    uint32_t crc = 0;
    for (unsigned i = 5; i < 57; ++i)
        crc = (crc >> 4) ^ (((crc ^ memory[i]) & 15u) * 0x1081u);
    put_word(57, 4, crc);
    put_word(0x82016, 5, 0x4000e);
    put_word(0x8201b, 5, 0x23c21);
    uint32_t first = io.library_table + 3 + 2 * 16;
    put_word(first, 5, 0x2a2c);
    put_word(first + 5, 5, 0x83000 - first - 5);
    uint32_t position = 0;
    int present;
    unsigned initial = writes;
    assert(!hpclang_rpl_port1_plan_library_cache(
        &io, &eram, 67, 0x23c21, 20, HPCLANG_RPL_LIBRARY_HASH_TABLE, &position, &present));
    assert(!present && position == 0x83000 && writes == initial);
    assert(!hpclang_rpl_port1_cache_library_table(&io, &eram, 67, 0x23c21, 20,
                                                  HPCLANG_RPL_LIBRARY_HASH_TABLE, &position, NULL));
    assert(position == 0x83000);
    unsigned cached = writes;
    assert(!hpclang_rpl_port1_plan_library_cache(
        &io, &eram, 67, 0x23c21, 20, HPCLANG_RPL_LIBRARY_HASH_TABLE, &position, &present));
    assert(present && position == 0x83000 && writes == cached);
    assert(!hpclang_rpl_port1_plan_library_cache(
        &io, &eram, 67, 0x23c21, 20, HPCLANG_RPL_LIBRARY_MESSAGE_TABLE, &position, &present));
    assert(!present && position == 0x8300f && writes == cached);
    assert(!hpclang_rpl_port1_cache_library_table(&io, &eram, 67, 0x23c21, 20,
                                                  HPCLANG_RPL_LIBRARY_HASH_TABLE, &position, NULL));
    assert(writes == cached && position == 0x83000);
    assert(hpclang_rpl_port1_cache_library_table(&io, &eram, 67, 0x23c21, 20,
                                                 HPCLANG_RPL_LIBRARY_MESSAGE_TABLE, &position,
                                                 NULL) == HPCLANG_RPL_MUTATION_MALFORMED);
    assert(writes == cached && position == 0x83000);
    position = 0x8300f;
    assert(!hpclang_rpl_port1_cache_library_table(
        &io, &eram, 67, 0x23c21, 20, HPCLANG_RPL_LIBRARY_MESSAGE_TABLE, &position, NULL));
    assert(get_word(0x83000, 5) == 0x2baa && get_word(0x83005, 5) == 0x40000 + 37 &&
           get_word(0x8300a, 5) == 0x23c21);
    assert(get_word(0x8300f, 5) == 0x2baa && get_word(0x83014, 5) == 0x40000 + 47 &&
           get_word(0x83019, 5) == 0x23c21);
    unsigned prior = writes;
    assert(hpclang_rpl_port1_uncache_library_table(&io, &eram, 67, 0x23c21, 20,
                                                   HPCLANG_RPL_LIBRARY_HASH_TABLE, 0x8300f,
                                                   NULL) == HPCLANG_RPL_MUTATION_MALFORMED);
    uint32_t live = 0x83010, *roots[] = {&live};
    io.native_roots = roots;
    io.native_root_count = 1;
    assert(hpclang_rpl_port1_uncache_library_table(&io, &eram, 67, 0x23c21, 20,
                                                   HPCLANG_RPL_LIBRARY_MESSAGE_TABLE, 0x8300f,
                                                   NULL) == HPCLANG_RPL_MUTATION_BUSY);
    assert(writes == prior);
    io.native_root_count = 0;
    assert(!hpclang_rpl_port1_uncache_library_table(
        &io, &eram, 67, 0x23c21, 20, HPCLANG_RPL_LIBRARY_MESSAGE_TABLE, 0x8300f, NULL));
    assert(get_word(0x806e9, 5) == 0x8300f && get_word(0x83005, 5) == 0x40000 + 37);
    assert(!hpclang_rpl_port1_uncache_library_table(&io, &eram, 67, 0x23c21, 20,
                                                    HPCLANG_RPL_LIBRARY_HASH_TABLE, 0x83000, NULL));
    assert(get_word(0x806e9, 5) == 0x83000 && get_word(0x82016, 5) == 0x4000e);
    struct test_cache_growth plan = {0x83000u, 30u, 0, HPCLANG_RPL_MUTATION_NOMEM};
    prior = writes;
    assert(hpclang_rpl_port1_attach_library_repaired(&io, &eram, 67, 0x23c21, 20,
                                                     plan_test_cache_growth,
                                                     &plan) == HPCLANG_RPL_MUTATION_NOMEM);
    assert(plan.calls == 1 && writes == prior && get_word(0x806e9, 5) == 0x83000 &&
           get_word(0x92005, 3) == 0);
    plan.result = HPCLANG_RPL_MUTATION_OK;
    /* HOME needs to move the data stack even though the new wrappers live
     * elsewhere. Refuse before allocating either wrapper if that move fails. */
    rejected_read = get_word(DSKTOP, 5) + 0x100;
    assert(hpclang_rpl_port1_attach_library_repaired(&io, &eram, 67, 0x23c21, 20,
                                                     plan_test_cache_growth,
                                                     &plan) == HPCLANG_RPL_MUTATION_IO);
    assert(writes == prior && plan.calls == 1 && get_word(0x806e9, 5) == 0x83000);
    rejected_read = UINT32_MAX;
    /* Two wrappers fit in six cells, but HOME also needs its attachment record. */
    uint32_t avmem = get_word(AVMEM, 5);
    put_word(AVMEM, 5, 6);
    assert(hpclang_rpl_port1_attach_library_repaired(&io, &eram, 67, 0x23c21, 20,
                                                     plan_test_cache_growth,
                                                     &plan) == HPCLANG_RPL_MUTATION_NOSPACE);
    assert(plan.calls == 1 && writes == prior && get_word(0x806e9, 5) == 0x83000);
    put_word(AVMEM, 5, avmem);
    struct hpclang_rpl_mutation_io tight_home = io;
    tight_home.user_limit = get_word(DSKTOP, 5) - 12;
    assert(hpclang_rpl_port1_attach_library_repaired(&tight_home, &eram, 67, 0x23c21, 20,
                                                     plan_test_cache_growth,
                                                     &plan) == HPCLANG_RPL_MUTATION_NOSPACE);
    assert(plan.calls == 1 && writes == prior);
    /* One nibble short of both wrappers plus the guard. */
    struct hpclang_rpl_mutation_io limited = io;
    limited.temp_limit = get_word(0x806f3, 5) + 34;
    assert(hpclang_rpl_port1_attach_library_repaired(&limited, &eram, 67, 0x23c21, 20,
                                                     plan_test_cache_growth,
                                                     &plan) == HPCLANG_RPL_MUTATION_NOSPACE);
    assert(plan.calls == 1 && writes == prior);
    /* Two wrappers and the existing five-nibble guard fit exactly. */
    limited.temp_limit = get_word(0x806f3, 5) + 35;
    assert(!hpclang_rpl_port1_attach_library_repaired(&limited, &eram, 67, 0x23c21, 20,
                                                      plan_test_cache_growth, &plan));
    uint32_t home = get_word(USEROB, 5);
    assert(plan.calls == 2 && get_word(0x806e9, 5) == 0x8301e && get_word(home + 5, 3) == 1);
    assert(get_word(home + 8, 3) == 20 && get_word(home + 11, 5) == 0x83000 &&
           get_word(home + 16, 5) == 0x8300f);
    prior = writes;
    assert(hpclang_rpl_port1_attach_library_repaired(&io, &eram, 67, 0x23c21, 20,
                                                     plan_test_cache_growth,
                                                     &plan) == HPCLANG_RPL_MUTATION_EXISTS);
    assert(plan.calls == 2 && writes == prior);
    plan.position = 0x8300fu;
    plan.width = 15u;
    assert(!hpclang_rpl_mutation_home_detach(&io, 20));
    assert(!hpclang_rpl_port1_uncache_library_table(
        &io, &eram, 67, 0x23c21, 20, HPCLANG_RPL_LIBRARY_MESSAGE_TABLE, 0x8300f, NULL));
    assert(!hpclang_rpl_port1_attach_library_repaired(&io, &eram, 67, 0x23c21, 20,
                                                      plan_test_cache_growth, &plan));
    home = get_word(USEROB, 5);
    assert(plan.calls == 3 && get_word(0x806e9, 5) == 0x8301e &&
           get_word(home + 11, 5) == 0x83000 && get_word(home + 16, 5) == 0x8300f);
    /* Stock may cache the message table first. Keep it in place when the
     * missing hash table is added at TEMPBOTTOM. */
    assert(!hpclang_rpl_mutation_home_detach(&io, 20));
    put_word(0x83005, 5, 0x40000u + 47);
    put_word(0x83014, 5, 0x40000u + 37);
    assert(!hpclang_rpl_port1_uncache_library_table(&io, &eram, 67, 0x23c21, 20,
                                                    HPCLANG_RPL_LIBRARY_HASH_TABLE, 0x8300f, NULL));
    assert(!hpclang_rpl_port1_attach_library_repaired(&io, &eram, 67, 0x23c21, 20,
                                                      plan_test_cache_growth, &plan));
    home = get_word(USEROB, 5);
    assert(plan.calls == 4 && get_word(0x806e9, 5) == 0x8301e &&
           get_word(home + 11, 5) == 0x8300f && get_word(home + 16, 5) == 0x83000);
    assert(!hpclang_rpl_mutation_home_detach(&io, 20));
    assert(!hpclang_rpl_port1_attach_library_repaired(&io, &eram, 67, 0x23c21, 20,
                                                      plan_test_cache_growth, &plan));
    home = get_word(USEROB, 5);
    assert(plan.calls == 4 && get_word(home + 11, 5) == 0x8300f &&
           get_word(home + 16, 5) == 0x83000);
}

static void test_catalog_alias_repairs(void)
{
    uint8_t *before = malloc(sizeof memory);
    assert(before);
    for (unsigned fault = 0; fault <= 38; ++fault) {
        struct hpclang_rpl_mutation_io io = setup_catalog_growth();
        uint32_t native = 0x82500, *roots[] = {&native};
        io.native_roots = roots;
        io.native_root_count = 1;
        /* Controlled independent catalog: its native target encoding aliases
         * 82580 in the moving region. No actual ROM bank is written. */
        put_word(0x82500, 3, 1);
        put_word(0x82503, 3, 275);
        put_word(0x82506, 5, 0x70000);
        put_word(0x8250b, 5, 0);
        put_word(0x82510, 3, 7);
        const struct hpclang_rpl_reader reader = {io.read_nibble, io.context};
        const struct hpclang_rpl_catalog_move move = {7, 7, 0x82013, 0x83005, 16};
        struct hpclang_rpl_reference_edit edits[2];
        struct hpclang_rpl_reference_guard guards[3];
        struct hpclang_rpl_catalog_reference_plan refs = {edits, 2, 0, guards, 3, 0};
        assert(!hpclang_rpl_catalog_plan_relocation_offsets(&reader, 0x82500, 19, &move, 0,
                                                            alias_catalog_location, NULL, &refs));
        struct hpclang_rpl_catalog_insertion insertion;
        assert(hpclang_rpl_catalog_plan_insert(&reader, io.library_table,
                                               0x100000 - io.library_table, 15, &insertion) == 1);
        const struct hpclang_rpl_library_binding binding = {0x83022, 0, 0};
        const struct hpclang_rpl_catalog_repairs repairs = {
            7, edits, refs.edit_count, guards, refs.guard_count, NULL, 0, NULL, NULL, 0};
        if (fault < 19)
            memory[0x82500 + fault] ^= 1;
        else if (fault < 38)
            rejected_read = 0x82500 + fault - 19;
        memcpy(before, memory, sizeof memory);
        int result = hpclang_rpl_catalog_insert_repaired(&io, 15, &binding, &insertion, &repairs);
        if (fault < 38) {
            assert(result ==
                   (fault < 19 ? HPCLANG_RPL_MUTATION_MALFORMED : HPCLANG_RPL_MUTATION_IO));
            assert(!writes && native == 0x82500 && !memcmp(before, memory, sizeof memory));
        } else {
            assert(!result && writes && native == 0x82510);
            assert(get_word(0x82516, 5) == 0x70010 && get_word(0x8251b, 5) == 0);
            assert(get_word(io.library_table, 3) == 3);
        }
    }
    free(before);
}

static void test_catalog_observed_guards(void)
{
    uint8_t *before = malloc(sizeof memory);
    assert(before);
    /* Reject a changed field or a failed guard read at every observed nibble.
     * The object lives outside the catalog/root metadata, so those independent
     * preflights cannot substitute for validating the parser's observations. */
    for (unsigned fault = 0; fault <= 50; ++fault) {
        struct hpclang_rpl_mutation_io io = setup_catalog_growth();
        uint32_t native = 0x82500, *roots[] = {&native};
        io.native_roots = roots;
        io.native_root_count = 1;
        put_word(0x82500, 5, 0x2a74);
        put_word(0x82505, 5, 0x2baa);
        put_word(0x8250a, 5, 0x12345);
        put_word(0x8250f, 5, 0);
        put_word(0x82514, 5, 0x312b);
        struct hpclang_rpl_reference_guard guards[8];
        struct object_guard_state state = {0};
        assert(!hpclang_rpl_reference_guards_begin(&state.builder, guards, 8));
        const struct hpclang_rpl_reader reader = {io.read_nibble, io.context};
        const struct hpclang_rpl_reference_node object = {0x82500, 25, 0};
        struct hpclang_rpl_reference_node work[1];
        assert(!hpclang_rpl_reference_visit_guarded_nested(
            &reader, &object, work, 1, 2, catalog_object_edge, catalog_object_dependency, &state));
        assert(state.edges == 2 && state.builder.count == 4);
        struct hpclang_rpl_catalog_insertion insertion;
        assert(hpclang_rpl_catalog_plan_insert(&reader, io.library_table,
                                               0x100000 - io.library_table, 15, &insertion) == 1);
        const struct hpclang_rpl_library_binding binding = {0x83022, 0, 0};
        const struct hpclang_rpl_catalog_repairs repairs = {
            7, NULL, 0, guards, state.builder.count, NULL, 0, NULL, NULL, 0};
        if (fault < 25)
            memory[0x82500 + fault] ^= 1;
        else if (fault < 50)
            rejected_read = 0x82500 + fault - 25;
        memcpy(before, memory, sizeof memory);
        int result = hpclang_rpl_catalog_insert_repaired(&io, 15, &binding, &insertion, &repairs);
        if (fault < 50) {
            assert(result ==
                   (fault < 25 ? HPCLANG_RPL_MUTATION_MALFORMED : HPCLANG_RPL_MUTATION_IO));
            assert(!writes && native == 0x82500 && !memcmp(before, memory, sizeof memory));
        } else {
            assert(!result && writes && native == 0x82510);
            assert(get_word(io.library_table, 3) == 3 && get_word(insertion.slot, 3) == 15);
            assert(!memcmp(memory + 0x82510, before + 0x82500, 25));
        }
    }
    free(before);
}

static void test_catalog_insert_commit(void)
{
    const struct hpclang_rpl_library_binding binding = {0x83022, 0x26c30, 7};
    uint32_t complete_writes = 0;
    for (unsigned number = 5; number <= 25; number += 10) {
        struct hpclang_rpl_mutation_io io = setup_catalog_growth();
        const struct hpclang_rpl_reader reader = {io.read_nibble, io.context};
        struct hpclang_rpl_catalog_insertion plan;
        assert(hpclang_rpl_catalog_plan_insert(&reader, io.library_table,
                                               0x100000 - io.library_table, number, &plan) == 1);
        assert(!hpclang_rpl_catalog_insert_repaired(&io, number, &binding, &plan, NULL));
        assert(get_word(io.library_table, 3) == 3);
        assert(get_word(plan.slot, 3) == number);
        assert(get_word(plan.slot + 3, 5) == binding.address);
        assert(get_word(plan.slot + 8, 5) == binding.bank_switch);
        assert(get_word(plan.slot + 13, 3) == binding.flags);
        assert(writes < sizeof write_trace / sizeof write_trace[0]);
        for (unsigned i = 0; i < 3; ++i)
            assert(write_trace[writes - 3 + i] == io.library_table + i);
        for (unsigned i = 0; i < 16; ++i)
            assert(write_trace[writes - 19 + i] == plan.slot + i);
        struct hpclang_rpl_library_binding found;
        assert(hpclang_rpl_library_lookup(&reader, io.library_table, 0x100000 - io.library_table,
                                          number, &found) == 1);
        assert(found.address == binding.address && found.bank_switch == binding.bank_switch &&
               found.flags == binding.flags);
        if (number == 15)
            complete_writes = writes;
    }
    /* Commit failure at growth start/end and every record/count publication nibble. */
    for (unsigned fault = 0; fault < 21; ++fault) {
        struct hpclang_rpl_mutation_io io = setup_catalog_growth();
        const struct hpclang_rpl_catalog_insertion plan = {0x82013, 0x82023, 2};
        rejected_write = fault == 0 ? 0 : complete_writes - 21 + fault;
        assert(hpclang_rpl_catalog_insert_repaired(&io, 15, &binding, &plan, NULL) ==
               HPCLANG_RPL_MUTATION_INCOMPLETE);
        assert(writes == rejected_write);
        if (fault <= 18)
            assert(get_word(io.library_table, 3) == 2);
    }
    for (unsigned fault = 0; fault < 8; ++fault) {
        struct hpclang_rpl_mutation_io io = setup_catalog_growth();
        struct hpclang_rpl_catalog_insertion plan = {0x82013, 0x82023, 2};
        struct hpclang_rpl_library_binding added = binding;
        uint32_t number = 15;
        if (fault == 0)
            ++plan.slot;
        if (fault == 1)
            ++plan.end;
        if (fault == 2)
            ++plan.count;
        if (fault == 3)
            number = 20;
        if (fault == 4)
            added.address = 0x100000;
        if (fault == 5)
            added.bank_switch = 0x100000;
        if (fault == 6)
            added.flags = 0x1000;
        if (fault == 7)
            put_word(0x82013, 3, 9);
        int result = hpclang_rpl_catalog_insert_repaired(&io, number, &added, &plan, NULL);
        assert(result ==
               (fault == 3 ? HPCLANG_RPL_MUTATION_EXISTS : HPCLANG_RPL_MUTATION_MALFORMED));
        assert(!writes && get_word(io.library_table, 3) == 2);
    }
}

static int stage_read_word(void *context, uint32_t address, unsigned width, uint32_t *value)
{
    *value = 0;
    for (unsigned i = 0; i < width; ++i) {
        uint8_t nibble;
        if (!read_nibble(context, address + i, &nibble))
            return 0;
        *value |= (uint32_t)nibble << (4 * i);
    }
    return 1;
}

static void test_immediate_return_relocation(void)
{
    const struct hpclang_stage_stack_io stage = {NULL, stage_read_word, NULL};
    for (uint32_t instruction = 0; instruction <= 0x30; instruction += 0x10) {
        for (uint32_t cursor = 0; cursor < 8; ++cursor) {
            for (int fail = 0; fail < 2; ++fail) {
                struct hpclang_rpl_mutation_io io = setup_catalog_growth();
                uint32_t pc = 0x82500, stack[8];
                /* Equal numbers below the top deliberately look like roots. */
                for (unsigned i = 0; i < 8; ++i)
                    stack[i] = 0x82555;
                put_word(pc, 2, instruction);
                uint32_t *root = hpclang_stage_immediate_return_root(&stage, pc, stack, cursor);
                assert(root == &stack[(cursor + 7) & 7]);
                /* Independent callers may register the same cell again. */
                uint32_t *roots[] = {&pc, root, root};
                io.native_roots = roots;
                io.native_root_count = 3;
                if (fail)
                    rejected_read = 0x90000;
                int result = hpclang_rpl_mutation_catalog_grow(&io, 0x82013);
                assert(fail ? result < 0 : result == 0);
                uint32_t delta = fail ? 0 : 16;
                assert(pc == 0x82500 + delta && get_word(pc, 2) == instruction);
                for (unsigned i = 0; i < 8; ++i)
                    assert(stack[i] == 0x82555 + (i == ((cursor + 7) & 7) ? delta : 0));
                assert(memory[*root] == 11);
                if (fail)
                    assert(!writes);
                else
                    assert(hpclang_stage_immediate_return_root(&stage, pc, stack, cursor) == root);
            }
        }
    }
}

static void test_conditional_return_relocation(void)
{
    const struct hpclang_stage_stack_io stage = {NULL, stage_read_word, NULL};
    for (unsigned carry = 0; carry < 2; ++carry)
        for (unsigned cursor = 0; cursor < 8; ++cursor)
            for (unsigned fail = 0; fail < 2; ++fail) {
                struct hpclang_rpl_mutation_io io = setup_catalog_growth();
                uint32_t pc = 0x82400, stack[8], *roots[9] = {&pc};
                for (unsigned i = 0; i < 8; ++i)
                    stack[i] = 0x82555;
                stack[(cursor + 7) & 7] = 0x82520;
                put_word(pc, 2, carry ? 0x20 : 0x30);
                put_word(0x82520, 3, carry ? 4 : 5);
                assert(hpclang_stage_return_roots(&stage, pc, stack, cursor, roots + 1) == 2);
                assert(roots[1] == stack + ((cursor + 7) & 7));
                assert(roots[2] == stack + ((cursor + 6) & 7));
                io.native_roots = roots;
                io.native_root_count = 3;
                if (fail)
                    rejected_read = 0x90000;
                int result = hpclang_rpl_mutation_catalog_grow(&io, 0x82013);
                assert(fail ? result < 0 : result == 0);
                unsigned delta = fail ? 0 : 16;
                assert(pc == 0x82400 + delta);
                assert(stack[(cursor + 7) & 7] == 0x82520 + delta);
                for (unsigned i = 0; i < 8; ++i)
                    if (i != ((cursor + 7) & 7))
                        assert(stack[i] == 0x82555 + (i == ((cursor + 6) & 7) ? delta : 0));
                assert(get_word(pc, 2) == (carry ? 0x20u : 0x30u));
                assert(get_word(stack[(cursor + 7) & 7], 3) == (carry ? 4u : 5u));
                if (fail)
                    assert(!writes);
            }
}

static void test_return_chain_relocation(void)
{
    const struct hpclang_stage_stack_io stage = {NULL, stage_read_word, NULL};
    for (unsigned length = 1; length <= 8; ++length) {
        for (unsigned cursor = 0; cursor < 8; ++cursor) {
            for (unsigned fail = 0; fail < 2; ++fail) {
                struct hpclang_rpl_mutation_io io = setup_catalog_growth();
                uint32_t pc = 0x82400, stack[8], before[8];
                uint32_t *roots[9] = {&pc};
                for (unsigned i = 0; i < 8; ++i)
                    stack[i] = 0x82500;
                put_word(pc, 2, 0x10);
                for (unsigned depth = 0; depth < length; ++depth) {
                    stack[(cursor + 7 - depth) & 7] = 0x82500 + depth * 0x20;
                    put_word(0x82500 + depth * 0x20, 2,
                             depth + 1 < length ? 0x10 * (depth % 4) : 0xab);
                }
                memcpy(before, stack, sizeof stack);
                unsigned count = hpclang_stage_return_roots(&stage, pc, stack, cursor, roots + 1);
                assert(count == length);
                io.native_roots = roots;
                io.native_root_count = count + 1;
                if (fail)
                    rejected_read = 0x90000;
                int result = hpclang_rpl_mutation_catalog_grow(&io, 0x82013);
                assert(fail ? result < 0 : result == 0);
                unsigned delta = fail ? 0 : 16;
                assert(pc == 0x82400 + delta);
                for (unsigned depth = 0; depth < 8; ++depth) {
                    unsigned slot = (cursor + 7 - depth) & 7;
                    assert(stack[slot] == before[slot] + (depth < length ? delta : 0));
                }
                if (fail) {
                    assert(!writes);
                    continue;
                }
                /* Independently consume the actual relocated instructions and
                 * stack values, reaching the marker after exactly length pops. */
                uint32_t next = pc;
                for (unsigned depth = 0; depth < length; ++depth) {
                    uint32_t opcode = get_word(next, 2);
                    assert(opcode == 0 || opcode == 0x10 || opcode == 0x20 || opcode == 0x30);
                    next = stack[(cursor + 7 - depth) & 7];
                }
                assert(get_word(next, 2) == 0xab);
            }
        }
    }
}

static void test_catalog_switch_growth(void)
{
    for (unsigned fail = 0; fail < 3; ++fail) {
        struct hpclang_rpl_mutation_io io = setup_catalog_growth();
        put_word(0x8200b, 5, 0x82555); /* Main-RAM executable switch. */
        put_word(0x8201b, 5, 0x22f5a); /* Fixed ROM executable switch. */
        put_word(0x82555, 2, 0x10);    /* RTN at the RAM function entry. */
        if (fail)
            rejected_read = fail == 1 ? 0x8200b : 0x8201b;
        int result = hpclang_rpl_mutation_catalog_grow(&io, 0x82013);
        if (fail) {
            assert(result == HPCLANG_RPL_MUTATION_IO && !writes);
            assert(get_word(0x8200b, 5) == 0x82555);
            assert(get_word(0x8201b, 5) == 0x22f5a);
            continue;
        }
        assert(!result);
        assert(get_word(0x8200b, 5) == 0x82565);
        assert(get_word(get_word(0x8200b, 5), 2) == 0x10);
        assert(get_word(0x8202b, 5) == 0x22f5a);
        /* Equal-looking payload addresses refer to the selected bank. Neither
         * follows the main-RAM move of the executable function or the record. */
        assert(get_word(0x82006, 5) == 0x83001);
        assert(get_word(0x82026, 5) == 0x83002);
    }
}

static void test_jump_return_relocation(void)
{
    const struct hpclang_stage_stack_io stage = {NULL, stage_read_word, NULL};
    for (unsigned cursor = 0; cursor < 8; ++cursor) {
        struct hpclang_rpl_mutation_io io = setup_catalog_growth();
        uint32_t pc = 0x82400, stack[8];
        for (unsigned i = 0; i < 8; ++i)
            stack[i] = 0x82700;
        stack[(cursor + 7) & 7] = 0x82500;
        stack[(cursor + 6) & 7] = 0x82600;
        put_word(pc, 1, 6); /* GOTO back to RTN. */
        put_word(pc + 1, 3, (0x823e0 - pc - 1) & 0xfff);
        put_word(0x823e0, 2, 0x10);
        put_word(0x82500, 2, 0xc8); /* GOLONG back to RTNCC. */
        put_word(0x82502, 4, (0x824e0 - 0x82502) & 0xffff);
        put_word(0x824e0, 2, 0x30);
        put_word(0x82600, 2, 0xd8); /* GOVLNG to RTNSC needs an operand repair. */
        put_word(0x82602, 5, 0x82620);
        put_word(0x82620, 2, 0x20);
        put_word(0x82700, 2, 0xab);
        uint32_t *roots[9] = {&pc};
        assert(hpclang_stage_return_roots(&stage, pc, stack, cursor, roots + 1) == 3);
        io.native_roots = roots;
        io.native_root_count = 4;
        const struct hpclang_rpl_reference_edit edit = {1, 0x82602, 0x82620, 0x82630, 5};
        const struct hpclang_rpl_catalog_repairs repairs = {1,    &edit, 1,    NULL, 0,
                                                            NULL, 0,     NULL, NULL, 0};
        assert(!hpclang_rpl_mutation_catalog_grow_repaired(&io, 0x82013, &repairs));
        assert(pc == 0x82410);
        for (unsigned depth = 0; depth < 8; ++depth) {
            uint32_t expected = depth == 0   ? 0x82510
                                : depth == 1 ? 0x82610
                                : depth == 2 ? 0x82710
                                             : 0x82700;
            assert(stack[(cursor + 7 - depth) & 7] == expected);
        }
        assert(get_word(pc + 1, 3) == ((0x823f0 - pc - 1) & 0xfff));
        assert(get_word(0x82512, 4) == ((0x824f0 - 0x82512) & 0xffff));
        assert(get_word(0x82612, 5) == 0x82630);
        assert(get_word(0x823f0, 2) == 0x10 && get_word(0x824f0, 2) == 0x30 &&
               get_word(0x82630, 2) == 0x20 && get_word(0x82710, 2) == 0xab);
        assert(hpclang_stage_return_roots(&stage, pc, stack, cursor, roots + 1) == 3);
    }
}

static void test_call_return_relocation(void)
{
    const struct hpclang_stage_stack_io stage = {NULL, stage_read_word, NULL};
    for (unsigned kind = 0; kind < 3; ++kind)
        for (unsigned cursor = 0; cursor < 8; ++cursor) {
            struct hpclang_rpl_mutation_io io = setup_catalog_growth();
            uint32_t pc = 0x82400, stack[8], *roots[9] = {&pc};
            for (unsigned i = 0; i < 8; ++i)
                stack[i] = 0x82600;
            unsigned prefix = kind ? 2 : 1;
            unsigned width = kind == 0 ? 3 : kind == 1 ? 4 : 5;
            put_word(pc, prefix, kind == 0 ? 7 : kind == 1 ? 0xe8 : 0xf8);
            put_word(pc + prefix, width, kind == 2 ? 0x82500 : 0x100 - prefix - width);
            put_word(pc + prefix + width, 2, 0x10);
            put_word(0x82500, 2, 0x10);
            put_word(0x82600, 2, 0xab);
            assert(hpclang_stage_return_roots(&stage, pc, stack, cursor, roots + 1) == 1);
            assert(roots[1] == stack + ((cursor + 7) & 7));
            io.native_roots = roots;
            io.native_root_count = 2;
            const struct hpclang_rpl_reference_edit edit = {1, pc + prefix, 0x82500, 0x82510, 5};
            const struct hpclang_rpl_catalog_repairs repairs = {1,    &edit, kind == 2, NULL, 0,
                                                                NULL, 0,     NULL,      NULL, 0};
            assert(!hpclang_rpl_mutation_catalog_grow_repaired(&io, 0x82013, &repairs));
            assert(pc == 0x82410);
            for (unsigned i = 0; i < 8; ++i)
                assert(stack[i] == (i == ((cursor + 7) & 7) ? 0x82610 : 0x82600));
            assert(get_word(pc + prefix, width) == (kind == 2 ? 0x82510 : 0x100 - prefix - width));
            assert(hpclang_stage_return_roots(&stage, pc, stack, cursor, roots + 1) == 1);
        }
}

static void test_catalog_merged_repairs(void)
{
    for (unsigned shrink = 0; shrink < 2; ++shrink)
        for (unsigned offset = 0; offset < 5; ++offset)
            for (unsigned width = 1; width <= 5 - offset; ++width)
                for (unsigned fault = 0; fault < 3; ++fault) {
                    struct hpclang_rpl_mutation_io io = setup_catalog_growth();
                    put_word(0x8200b, 5, 0x82555);
                    if (shrink)
                        assert(!hpclang_rpl_mutation_catalog_grow_repaired(&io, 0x82013, NULL));
                    uint32_t old = shrink ? 0x82565 : 0x82555;
                    uint32_t next = shrink ? 0x82555 : 0x82565;
                    uint32_t mask = (1u << (4 * width)) - 1;
                    struct hpclang_rpl_reference_edit edit = {7, 0x8200b + offset,
                                                              (old >> (4 * offset)) & mask,
                                                              (next >> (4 * offset)) & mask, width};
                    if (fault == 1)
                        edit.expected ^= 1;
                    if (fault == 2)
                        edit.value ^= 1;
                    const struct hpclang_rpl_catalog_repairs repairs = {
                        .main_mapping = 7, .edits = &edit, .edit_count = 1};
                    static uint8_t before[NIBBLES];
                    memcpy(before, memory, sizeof memory);
                    writes = 0;
                    watched_field = 0x8200b;
                    watched_writes = 0;
                    int result =
                        shrink
                            ? hpclang_rpl_mutation_catalog_shrink_repaired(&io, 0x82013, &repairs)
                            : hpclang_rpl_mutation_catalog_grow_repaired(&io, 0x82013, &repairs);
                    if (fault) {
                        assert(result < 0 && !writes && !memcmp(before, memory, sizeof memory));
                    } else {
                        assert(!result && get_word(0x8200b, 5) == next && watched_writes == 1);
                    }
                }
    for (unsigned width = 1; width <= 5; ++width) {
        struct hpclang_rpl_mutation_io io = setup_catalog_growth();
        uint32_t first = 0x82555, second = first;
        uint32_t *roots[] = {&first, &second, &first};
        io.native_roots = roots;
        io.native_root_count = 3;
        put_word(0x8200b, 5, 0x82555);
        put_word(0x82500, width, 3);
        /* Two native discovery paths plus two caller discoveries name one cell. */
        put_word(TOUCHTAB, 5, 0x806d7);
        put_word(0x806da, 5, 0x82555);
        watched_field = 0x806da;
        watched_writes = 0;
        const struct hpclang_rpl_reference_edit edits[] = {
            {7, 0x8200b, 0x82555, 0x82565, 5},
            {7, 0x82500, 3, 4, width},
            {7, 0x806da, 0x82555, 0x82565, 5},
            {7, 0x806da, 0x82555, 0x82565, 5},
        };
        const struct hpclang_rpl_reference_guard guards[] = {{7, 0x82000, 2, 3},
                                                             {7, 0x82500, 3, width}};
        const struct hpclang_rpl_catalog_repairs repairs = {7,    edits, 4,    guards, 2,
                                                            NULL, 0,     NULL, NULL,   0};
        assert(!hpclang_rpl_mutation_catalog_grow_repaired(&io, 0x82013, &repairs));
        assert(get_word(0x8200b, 5) == 0x82565);
        assert(get_word(0x806da, 5) == 0x82565 && watched_writes == 1);
        assert(get_word(0x82510, width) == 4);
        assert(first == 0x82565 && second == first);
        assert(get_word(RSKTOP, 5) == 0x8301f);
    }
    watched_field = UINT32_MAX;
    /* All faults must reject the complete operation, including native roots and
     * memory that would otherwise have been moved before the extra repair. */
    for (unsigned fault = 0; fault < 16; ++fault) {
        struct hpclang_rpl_mutation_io io = setup_catalog_growth();
        uint32_t native = 0x82555, *roots[] = {&native};
        io.native_roots = roots;
        io.native_root_count = 1;
        put_word(0x8200b, 5, 0x82555);
        put_word(0x82500, 3, 3);
        struct hpclang_rpl_reference_edit edits[] = {{7, 0x8200b, 0x82555, 0x82565, 5},
                                                     {7, 0x82500, 3, 4, 3}};
        struct hpclang_rpl_reference_guard guard = {7, 0x82000, 2, 3};
        struct hpclang_rpl_catalog_repairs repairs = {7,    edits, 2,    &guard, 1,
                                                      NULL, 0,     NULL, NULL,   0};
        switch (fault) {
        case 0:
            ++edits[0].value;
            break; /* Conflicting native switch repair. */
        case 1:
            --edits[0].width;
            break; /* Partial root overlap. */
        case 2:
            ++edits[1].expected;
            break;
        case 3:
            ++edits[1].mapping;
            break;
        case 4:
            ++guard.expected;
            break;
        case 5:
            ++guard.mapping;
            break;
        case 6:
            rejected_read = 0x82501;
            break;
        case 7:
            edits[1].field = 0x82012;
            break; /* Split by insertion. */
        case 8:
            edits[1].field = 0x8300f;
            break; /* Overwritten destination. */
        case 9:
            edits[1].field = 0x8300e;
            break; /* Split by movement end. */
        case 10:
            edits[1].field = 0x82000;
            break; /* Catalog count belongs to caller. */
        case 11:
            edits[1] = (struct hpclang_rpl_reference_edit){7, 0x806df, 0, 1, 5};
            break;
        case 12:
            edits[1] = (struct hpclang_rpl_reference_edit){7, RSKTOP, 0x8300f, 1, 5};
            break;
        case 13:
            repairs.edits = NULL;
            break;
        case 14:
            guard.width = 9;
            break;
        case 15:
            guard.field = rejected_read = 0x95000; /* Late guard outside the move. */
            guard.expected = 0;
            break;
        }
        uint8_t *before = malloc(sizeof memory);
        assert(before);
        memcpy(before, memory, sizeof memory);
        assert(hpclang_rpl_mutation_catalog_grow_repaired(&io, 0x82013, &repairs) < 0);
        assert(!writes && native == 0x82555 && !memcmp(before, memory, sizeof memory));
        free(before);
    }
}

struct identity_guard_fixture
{
    uint32_t address, calls, fail;
    uint8_t nibbles[8];
};

static int identity_guard_read(void *context, uint32_t mapping, uint32_t at, uint8_t *value)
{
    struct identity_guard_fixture *fixture = context;
    ++fixture->calls;
    if (mapping != 11 || at < fixture->address || at - fixture->address >= 8 || at == fixture->fail)
        return 0;
    *value = fixture->nibbles[at - fixture->address];
    return 1;
}

static void test_catalog_identity_guards(void)
{
    /* Full-width dependencies must reject every stale or unreadable digit
     * before touching moved memory or native registers, in either mapping. */
    for (unsigned external = 0; external < 2; ++external) {
        for (unsigned fault = 0; fault < 17; ++fault) {
            struct hpclang_rpl_mutation_io io = setup_catalog_growth();
            struct identity_guard_fixture fixture = {
                0x95000, 0, UINT32_MAX, {15, 15, 15, 15, 15, 15, 15, 15}};
            struct hpclang_rpl_reference_reader reader = {identity_guard_read, &fixture};
            put_word(fixture.address, 8, UINT32_MAX);
            struct hpclang_rpl_reference_guard guard = {external ? 11 : 7, fixture.address,
                                                        UINT32_MAX, 8};
            uint32_t reg = 0xabc82555;
            const struct hpclang_rpl_register_repair repair = {&reg, reg};
            const struct hpclang_rpl_catalog_repairs repairs = {.main_mapping = 7,
                                                                .guards = &guard,
                                                                .guard_count = 1,
                                                                .registers = &repair,
                                                                .register_count = 1,
                                                                .guard_reader = &reader};
            if (fault && fault <= 8) {
                if (external)
                    fixture.nibbles[fault - 1] ^= 1;
                else
                    put_word(fixture.address + fault - 1, 1, 14);
            } else if (fault > 8) {
                if (external)
                    fixture.fail = fixture.address + fault - 9;
                else
                    rejected_read = fixture.address + fault - 9;
            }
            uint8_t *before = malloc(sizeof memory);
            assert(before);
            memcpy(before, memory, sizeof memory);
            int result = hpclang_rpl_mutation_catalog_grow_repaired(&io, 0x82013, &repairs);
            if (!fault)
                assert(!result && writes && reg == 0xabc82565);
            else {
                assert(result < 0 && !writes && reg == 0xabc82555);
                assert(!memcmp(before, memory, sizeof memory));
            }
            free(before);
        }
    }
    for (unsigned location = 0; location < 2; ++location) {
        for (unsigned fault = 0; fault < 10; ++fault) {
            struct hpclang_rpl_mutation_io io = setup_catalog_growth();
            uint32_t reg = 0xabc82555;
            struct identity_guard_fixture fixture = {
                location ? 0x82555 : 0x37258, 0, UINT32_MAX, {1, 2, 3, 4, 5}};
            struct hpclang_rpl_reference_reader reader = {identity_guard_read, &fixture};
            struct hpclang_rpl_reference_guard guards[] = {{7, io.library_table, 2, 3},
                                                           {11, fixture.address, 0x54321, 5}};
            const struct hpclang_rpl_register_repair repair = {&reg, reg};
            struct hpclang_rpl_catalog_repairs repairs = {.main_mapping = 7,
                                                          .guards = guards,
                                                          .guard_count = 2,
                                                          .registers = &repair,
                                                          .register_count = 1,
                                                          .guard_reader = &reader};
            if (fault == 1)
                fixture.nibbles[4] ^= 1;
            if (fault == 2)
                fixture.fail = fixture.address + 4;
            if (fault == 3)
                fixture.nibbles[4] = 16;
            if (fault == 4)
                repairs.guard_reader = NULL;
            if (fault == 5)
                reader.read_nibble = NULL;
            if (fault == 6)
                guards[1].field = 0xffffc;
            if (fault == 7)
                guards[0].expected ^= 1;
            if (fault == 8)
                rejected_read = io.library_table;
            if (fault == 9)
                guards[1].mapping = 12;
            uint8_t *before = malloc(sizeof memory);
            assert(before);
            memcpy(before, memory, sizeof memory);
            int result = hpclang_rpl_mutation_catalog_grow_repaired(&io, 0x82013, &repairs);
            if (!fault) {
                assert(!result && writes && reg == 0xabc82565 && fixture.calls == 5);
                /* Equal numeric coordinates in a disjoint mapping are never edited. */
                assert(!memcmp(fixture.nibbles, (uint8_t[]){1, 2, 3, 4, 5}, 5));
            } else {
                assert(result == (fault == 2 || fault == 8 || fault == 9
                                      ? HPCLANG_RPL_MUTATION_IO
                                      : HPCLANG_RPL_MUTATION_MALFORMED));
                assert(!writes && reg == 0xabc82555);
                assert(!memcmp(before, memory, sizeof memory));
                if (fault == 7 || fault == 8)
                    assert(!fixture.calls);
            }
            free(before);
        }
    }
}

static void test_catalog_register_repairs(void)
{
    const uint32_t addresses[] = {0, 0x82012, 0x82013, 0x82555, 0x8300e, 0x8300f, 0xfffff};
    const uint32_t tags[] = {0, 1, 0x800, 0xabc, 0xfff};
    for (unsigned a = 0; a < sizeof addresses / sizeof addresses[0]; ++a) {
        for (unsigned t = 0; t < sizeof tags / sizeof tags[0]; ++t) {
            struct hpclang_rpl_mutation_io io = setup_catalog_growth();
            uint32_t reg[2] = {(tags[t] << 20) | addresses[a], 0xdeadbeef};
            uint32_t scalar = reg[0];
            const struct hpclang_rpl_register_repair registers[] = {
                {reg, reg[0]},
                {reg, reg[0]},
            };
            const struct hpclang_rpl_catalog_repairs repairs = {.registers = registers,
                                                                .register_count = 2};
            uint32_t *roots[] = {reg};
            /* A proven full-word root and the low-address field may agree. */
            if (!tags[t]) {
                io.native_roots = roots;
                io.native_root_count = 1;
            }
            assert(!hpclang_rpl_mutation_catalog_grow_repaired(&io, 0x82013, &repairs));
            uint32_t moved = addresses[a] >= 0x82013 && addresses[a] < 0x8300f;
            assert(reg[0] == ((tags[t] << 20) | (addresses[a] + 16 * moved)));
            assert(reg[1] == 0xdeadbeef && scalar == registers[0].expected);
        }
    }
    for (unsigned fault = 0; fault < 7; ++fault) {
        struct hpclang_rpl_mutation_io io = setup_catalog_growth();
        uint32_t reg[2] = {0xabc82555, 0xdeadbeef};
        uint32_t *roots[] = {reg};
        struct hpclang_rpl_register_repair registers[] = {
            {reg, reg[0]},
            {reg, reg[0]},
        };
        struct hpclang_rpl_catalog_repairs repairs = {.registers = registers, .register_count = 2};
        switch (fault) {
        case 0:
            registers[0].expected ^= 0x100000; /* Non-address bits are guarded. */
            break;
        case 1:
            registers[1].expected++; /* Conflicting discoveries of one word. */
            break;
        case 2:
            registers[0].word = NULL;
            break;
        case 3:
            repairs.registers = NULL;
            break;
        case 4:
            registers[0].word = (uint32_t *)((unsigned char *)reg + 1);
            break;
        case 5:
            /* Existing whole-word root remains unchanged; masked repair moves. */
            io.native_roots = roots;
            io.native_root_count = 1;
            break;
        case 6:
            registers[0].expected = registers[1].expected = 0xabc82554;
            break;
        }
        uint8_t *before = malloc(sizeof memory);
        assert(before);
        memcpy(before, memory, sizeof memory);
        assert(hpclang_rpl_mutation_catalog_grow_repaired(&io, 0x82013, &repairs) ==
               HPCLANG_RPL_MUTATION_MALFORMED);
        assert(!writes && reg[0] == 0xabc82555 && reg[1] == 0xdeadbeef);
        assert(!memcmp(before, memory, sizeof memory));
        free(before);
    }
    struct hpclang_rpl_mutation_io io = setup_catalog_growth();
    uint32_t reg[2] = {0xabc82555, 0xdeadbeef};
    const struct hpclang_rpl_register_repair entry = {reg, reg[0]};
    const struct hpclang_rpl_catalog_repairs repairs = {.registers = &entry, .register_count = 1};
    rejected_commit_read = 0x82555;
    assert(hpclang_rpl_mutation_catalog_grow_repaired(&io, 0x82013, &repairs) ==
           HPCLANG_RPL_MUTATION_INCOMPLETE);
    assert(reg[0] == 0xabc82565 && reg[1] == 0xdeadbeef);
}

static void test_catalog_native_edits(void)
{
    /* One consumed address crosses two ARM words; another source shares the
     * first word. Neither complete word is itself a Saturn pointer. */
    for (unsigned variant = 0; variant < 4; ++variant) {
        struct hpclang_rpl_mutation_io io = setup_catalog_growth();
        uint32_t words[] = {0x55123456, 0xdeadb825, 0xcafebabe};
        uint32_t replacement = variant < 2 ? 0x65123456 : 0x45123456;
        struct hpclang_rpl_native_edit edits[] = {
            {words, words[0], replacement, 0xff000000},
            {words, words[0], 0x551234ab, 0xff},
            {words + 1, words[1], words[1], 0xfff},
            {words, words[0], replacement, 0xff000000},
        };
        if (variant & 1) {
            struct hpclang_rpl_native_edit temp = edits[0];
            edits[0] = edits[1];
            edits[1] = temp;
        }
        const struct hpclang_rpl_catalog_repairs repairs = {.native_edits = edits,
                                                            .native_edit_count = 4};
        int result = variant < 2
                         ? hpclang_rpl_mutation_catalog_grow_repaired(&io, 0x82013, &repairs)
                         : hpclang_rpl_mutation_catalog_shrink_repaired(&io, 0x82013, &repairs);
        assert(!result);
        assert(words[0] == ((replacement & ~0xffu) | 0xab) && words[1] == 0xdeadb825 &&
               words[2] == 0xcafebabe);
    }
    /* Independent low-address and high-digit sources merge with existing
     * masked roots and legacy register repairs, without shifting twice. */
    for (unsigned roots = 0; roots < 2; ++roots) {
        struct hpclang_rpl_mutation_io io = setup_catalog_growth();
        uint32_t word = 0xabc82555, *native[] = {&word}, masks[] = {0xfffff};
        if (roots) {
            io.native_roots = native;
            io.native_root_count = 1;
            io.native_root_masks = masks;
        }
        const struct hpclang_rpl_register_repair reg = {&word, word};
        const struct hpclang_rpl_native_edit edits[] = {{&word, word, 0xabc82565, 0xfffff},
                                                        {&word, word, 0xbbc82555, 0xf0000000}};
        const struct hpclang_rpl_catalog_repairs repairs = {
            .registers = &reg, .register_count = 1, .native_edits = edits, .native_edit_count = 2};
        assert(!hpclang_rpl_mutation_catalog_grow_repaired(&io, 0x82013, &repairs));
        assert(word == 0xbbc82565);
    }
    for (unsigned fault = 0; fault < 9; ++fault) {
        struct hpclang_rpl_mutation_io io = setup_catalog_growth();
        uint32_t words[] = {0x55123456, 0xdeadb825};
        struct hpclang_rpl_native_edit edits[] = {{words, words[0], 0x65123456, 0xff000000},
                                                  {words, words[0], 0x551234ab, 0xff},
                                                  {words + 1, words[1], words[1], 0xfff}};
        struct hpclang_rpl_catalog_repairs repairs = {.native_edits = edits,
                                                      .native_edit_count = 3};
        switch (fault) {
        case 0:
            edits[0].word = NULL;
            break;
        case 1:
            edits[0].word = (uint32_t *)((uint8_t *)words + 1);
            break;
        case 2:
            edits[0].mask = 0;
            break;
        case 3:
            edits[0].value ^= 1;
            break; /* Outside declared mask. */
        case 4:
            edits[1].expected ^= 0x100;
            edits[1].value ^= 0x100;
            break;
        case 5:
            edits[1] = edits[0];
            edits[1].value ^= 0x10000000;
            break;
        case 6:
            edits[2].expected ^= 0x1000;
            edits[2].value ^= 0x1000;
            break;
        case 7:
            repairs.native_edits = NULL;
            break;
        case 8:
            edits[2].expected ^= 1;
            edits[2].value ^= 1;
            break;
        }
        uint8_t *before = malloc(sizeof memory);
        assert(before);
        memcpy(before, memory, sizeof memory);
        assert(hpclang_rpl_mutation_catalog_grow_repaired(&io, 0x82013, &repairs) ==
               HPCLANG_RPL_MUTATION_MALFORMED);
        assert(!writes && words[0] == 0x55123456 && words[1] == 0xdeadb825);
        assert(!memcmp(before, memory, sizeof memory));
        free(before);
    }
    struct hpclang_rpl_mutation_io io = setup_catalog_growth();
    uint32_t word = 0x55123456;
    const struct hpclang_rpl_native_edit edit = {&word, word, 0x65123456, 0xff000000};
    const struct hpclang_rpl_catalog_repairs repairs = {.native_edits = &edit,
                                                        .native_edit_count = 1};
    rejected_commit_read = 0x82555;
    assert(hpclang_rpl_mutation_catalog_grow_repaired(&io, 0x82013, &repairs) ==
           HPCLANG_RPL_MUTATION_INCOMPLETE);
    assert(word == 0x65123456);
}

static void test_catalog_commit_failures(void)
{
    struct hpclang_rpl_mutation_io io = setup_catalog_growth();
    uint32_t native = 0x82555, *roots[] = {&native};
    io.native_roots = roots;
    io.native_root_count = 1;
    assert(!hpclang_rpl_mutation_catalog_grow(&io, 0x82013));
    uint32_t total = writes;
    assert(total && total <= sizeof write_trace / sizeof write_trace[0]);
    uint32_t failures[7] = {0, total / 2, total - 1};
    const uint32_t publications[] = {0x806e9, TEMPTOP, RSKTOP, AVMEM};
    for (unsigned i = 0; i < 4; ++i) {
        unsigned at = 0;
        while (at < total && write_trace[at] != publications[i])
            ++at;
        assert(at < total);
        failures[3 + i] = at;
    }
    for (unsigned i = 0; i < sizeof failures / sizeof failures[0]; ++i) {
        io = setup_catalog_growth();
        native = 0x82555;
        io.native_roots = roots;
        io.native_root_count = 1;
        rejected_write = failures[i];
        assert(hpclang_rpl_mutation_catalog_grow(&io, 0x82013) == HPCLANG_RPL_MUTATION_INCOMPLETE);
        assert(writes == rejected_write);
        /* Even failing the first nibble write can follow an ARM-root update. */
        assert(native == 0x82565);
    }
    io = setup_catalog_growth();
    native = 0x82555;
    io.native_roots = roots;
    io.native_root_count = 1;
    rejected_commit_read = 0x82555;
    assert(hpclang_rpl_mutation_catalog_grow(&io, 0x82013) == HPCLANG_RPL_MUTATION_INCOMPLETE);
    assert(writes && native == 0x82565);
}

#ifdef HPCLANG_TEST_WRAP_ALLOC
static void test_catalog_allocation_lifetime(void)
{
    for (unsigned failure = 0; failure < 4; ++failure) {
        struct hpclang_rpl_mutation_io io = setup_catalog_growth();
        uint32_t native = 0x82555, *roots[] = {&native};
        io.native_roots = roots;
        io.native_root_count = 1;
        struct hpclang_rpl_reference_guard guard = {1, io.library_table, 2, 3};
        const struct hpclang_rpl_catalog_repairs repairs = {1,    NULL, 0,    &guard, 1,
                                                            NULL, 0,    NULL, NULL,   0};
        if (failure == 1)
            ++guard.expected;
        if (failure == 3)
            rejected_write = 0;
        uint8_t *before = malloc(sizeof memory);
        assert(before);
        memcpy(before, memory, sizeof memory);
        assert(!tracked_allocation);
        reject_allocation = failure == 0;
        allocation_attempts = allocation_frees = 0;
        track_allocation = 1;
        int result = hpclang_rpl_mutation_catalog_grow_repaired(&io, 0x82013, &repairs);
        track_allocation = reject_allocation = 0;
        const int expected[] = {HPCLANG_RPL_MUTATION_NOMEM, HPCLANG_RPL_MUTATION_MALFORMED,
                                HPCLANG_RPL_MUTATION_OK, HPCLANG_RPL_MUTATION_INCOMPLETE};
        assert(result == expected[failure]);
        assert(allocation_attempts == 1 && allocation_frees == (failure != 0));
        assert(!tracked_allocation);
        if (failure < 2)
            assert(!writes && native == 0x82555 && !memcmp(before, memory, sizeof memory));
        else
            assert(native == 0x82565);
        free(before);
    }
}
#endif

static void test_cache_acptr(void)
{
    struct hpclang_rpl_mutation_io io = setup_catalog_growth();
    uint8_t before[NIBBLES];
    memcpy(before, memory, sizeof before);
    uint32_t native = 0x83001, *roots[] = {&native};
    io.native_roots = roots;
    io.native_root_count = 1;
    assert(!hpclang_rpl_mutation_cache_acptr_insert(&io, 0x83000, 0x6ffe1, 0x22f5a, NULL));
    assert(native == 0x83010);
    assert(get_word(0x83000, 5) == 0x02baa);
    assert(get_word(0x83005, 5) == 0x6ffe1);
    assert(get_word(0x8300a, 5) == 0x22f5a);
    assert(get_word(0x806e9, 5) == 0x8300f);
    assert(get_word(TEMPTOP, 5) == 0x83014);
    assert(get_word(RSKTOP, 5) == 0x8301e);
    assert(get_word(io.library_table, 3) == 2);
    assert(get_word(0x82006, 5) == 0x83010);
    assert(get_word(0x90000, 5) == 0x83011);
    assert(!hpclang_rpl_mutation_cache_acptr_remove(&io, 0x83000, 0x6ffe1, 0x22f5a, NULL));
    assert(native == 0x83001);
    /* Vacated scratch bytes are not part of the restored live extent. */
    assert(!memcmp(memory, before, 0x8300f));
    assert(!memcmp(memory + 0x90000, before + 0x90000, NIBBLES - 0x90000));

    /* Removing the first of two objects must retain the complete second one. */
    io = setup_catalog_growth();
    assert(!hpclang_rpl_mutation_cache_acptr_insert(&io, 0x83000, 0x6ffe1, 0x22f5a, NULL));
    assert(!hpclang_rpl_mutation_cache_acptr_insert(&io, 0x8300f, 0x6fd6b, 0x22f5a, NULL));
    native = 0x8300f;
    io.native_roots = roots;
    io.native_root_count = 1;
    assert(!hpclang_rpl_mutation_cache_acptr_remove(&io, 0x83000, 0x6ffe1, 0x22f5a, NULL));
    assert(native == 0x83000);
    assert(get_word(0x83000, 5) == 0x02baa);
    assert(get_word(0x83005, 5) == 0x6fd6b);
    assert(get_word(0x8300a, 5) == 0x22f5a);
    for (unsigned offset = 0; offset < 15; ++offset) {
        native = 0x83000 + offset;
        writes = 0;
        assert(hpclang_rpl_mutation_cache_acptr_remove(&io, 0x83000, 0x6fd6b, 0x22f5a, NULL) ==
               HPCLANG_RPL_MUTATION_BUSY);
        assert(!writes);
    }
    io.native_root_count = 0;
    assert(!hpclang_rpl_mutation_cache_acptr_remove(&io, 0x83000, 0x6fd6b, 0x22f5a, NULL));

    for (unsigned fault = 0; fault < 8; ++fault) {
        io = setup_catalog_growth();
        uint32_t position = 0x83000, target = 0x6ffe1, bank = 0x22f5a;
        if (fault == 0)
            --position;
        if (fault == 1)
            ++position;
        if (fault == 2)
            target = 0x100000;
        if (fault == 3)
            bank = 0x100000;
        if (fault == 4)
            io.temp_limit = 0x83022;
        if (fault == 5)
            rejected_read = 0x8300e;
        if (fault == 6)
            rejected_read = 0x8301d;
        if (fault == 7)
            put_word(0x806e9, 5, 0x82010);
        memcpy(before, memory, sizeof before);
        assert(hpclang_rpl_mutation_cache_acptr_insert(&io, position, target, bank, NULL) < 0);
        assert(!writes && !memcmp(memory, before, sizeof before));
    }
    for (unsigned fault = 0; fault < 6; ++fault) {
        io = setup_catalog_growth();
        assert(!hpclang_rpl_mutation_cache_acptr_insert(&io, 0x83000, 0x6ffe1, 0x22f5a, NULL));
        uint32_t position = 0x83000;
        if (fault < 3)
            memory[position + 5 * fault] ^= 1;
        if (fault == 3)
            position = 0x82022;
        if (fault == 4)
            ++position;
        if (fault == 5)
            rejected_read = position + 14;
        writes = 0;
        memcpy(before, memory, sizeof before);
        assert(hpclang_rpl_mutation_cache_acptr_remove(&io, position, 0x6ffe1, 0x22f5a, NULL) < 0);
        assert(!writes && !memcmp(memory, before, sizeof before));
    }
    /* The first nibble beyond the 15-nibble destination is not overwritten. */
    io = setup_catalog_growth();
    struct hpclang_rpl_reference_edit edge = {
        .mapping = 7, .field = 0x8301e, .expected = 0, .value = 9, .width = 1};
    uint32_t reg = 0xabc83001;
    struct hpclang_rpl_register_repair register_repair = {&reg, reg};
    struct hpclang_rpl_catalog_repairs repairs = {.main_mapping = 7,
                                                  .edits = &edge,
                                                  .edit_count = 1,
                                                  .registers = &register_repair,
                                                  .register_count = 1};
    assert(!hpclang_rpl_mutation_cache_acptr_insert(&io, 0x83000, 0x6ffe1, 0x22f5a, &repairs));
    assert(memory[0x8301e] == 9 && reg == 0xabc83010);
    /* A surviving field ending at the removed object's start stays intact. */
    edge = (struct hpclang_rpl_reference_edit){
        .mapping = 7, .field = 0x82ffb, .expected = 0, .value = 7, .width = 5};
    register_repair.expected = reg;
    assert(!hpclang_rpl_mutation_cache_acptr_remove(&io, 0x83000, 0x6ffe1, 0x22f5a, &repairs));
    assert(get_word(0x82ffb, 5) == 7 && reg == 0xabc83001);
    for (unsigned remove = 0; remove < 2; ++remove) {
        io = setup_catalog_growth();
        if (remove)
            assert(!hpclang_rpl_mutation_cache_acptr_insert(&io, 0x83000, 0x6ffe1, 0x22f5a, NULL));
        writes = 0;
        reg = 0xabc83001;
        register_repair.expected = reg;
        repairs.edits = NULL;
        repairs.edit_count = 0;
        if (remove) {
            assert(hpclang_rpl_mutation_cache_acptr_remove(&io, 0x83000, 0x6ffe1, 0x22f5a,
                                                           &repairs) == HPCLANG_RPL_MUTATION_BUSY);
            assert(!writes && reg == 0xabc83001);
        } else {
            rejected_commit_read = 0x8300e;
            assert(
                hpclang_rpl_mutation_cache_acptr_insert(&io, 0x83000, 0x6ffe1, 0x22f5a, &repairs) ==
                HPCLANG_RPL_MUTATION_INCOMPLETE);
            assert(writes && reg == 0xabc83010);
        }
    }
    /* Every write cut, including wrapper initialization and geometry publication. */
    for (unsigned remove = 0; remove < 2; ++remove) {
        io = setup_catalog_growth();
        assert(!hpclang_rpl_mutation_cache_acptr_insert(&io, 0x83000, 0x6ffe1, 0x22f5a, NULL));
        uint32_t total = writes;
        if (remove) {
            writes = 0;
            assert(!hpclang_rpl_mutation_cache_acptr_remove(&io, 0x83000, 0x6ffe1, 0x22f5a, NULL));
            total = writes;
        }
        for (uint32_t cut = 0; cut < total; ++cut) {
            io = setup_catalog_growth();
            if (remove)
                assert(
                    !hpclang_rpl_mutation_cache_acptr_insert(&io, 0x83000, 0x6ffe1, 0x22f5a, NULL));
            writes = 0;
            rejected_write = cut;
            int result =
                remove
                    ? hpclang_rpl_mutation_cache_acptr_remove(&io, 0x83000, 0x6ffe1, 0x22f5a, NULL)
                    : hpclang_rpl_mutation_cache_acptr_insert(&io, 0x83000, 0x6ffe1, 0x22f5a, NULL);
            assert(result == HPCLANG_RPL_MUTATION_INCOMPLETE && writes == cut);
        }
    }
}

static void test_catalog_growth(void)
{
    struct hpclang_rpl_mutation_io io = setup_catalog_growth();
    uint32_t native = 0x83003, *roots[] = {&native};
    io.native_roots = roots;
    io.native_root_count = 1;
    uint32_t before_avmem = get_word(AVMEM, 5);
    assert(hpclang_rpl_mutation_catalog_grow(&io, 0x82013) == 0);
    assert(get_word(io.library_table, 3) == 2); /* Caller publishes the new entry/count. */
    assert(get_word(0x82006, 5) == 0x83011);
    assert(get_word(0x82023, 3) == 20 && get_word(0x82026, 5) == 0x83012);
    assert(memory[0x82565] == 11);
    assert(get_word(0x83015, 5) == 0 && get_word(0x8301a, 5) == 0x83011);
    assert(get_word(0x90000, 5) == 0x83012 && native == 0x83013);
    assert(get_word(0x806e9, 5) == 0x83010 && get_word(TEMPTOP, 5) == 0x83015);
    assert(get_word(RSKTOP, 5) == 0x8301f);
    assert(get_word(AVMEM, 5) ==
           before_avmem - ((0x90000 - 0x8300f) / 5 - (0x90000 - 0x8301f) / 5));

    /* Independent discovery paths may name the same ARM-side cell. Move each
     * cell once, while retaining distinct cells pointing at the same object. */
    io = setup_catalog_growth();
    uint32_t first = 0x82555, second = first, fixed = 0x12345;
    uint32_t *repeated[] = {&first, &second, &first, &fixed, &second};
    io.native_roots = repeated;
    io.native_root_count = sizeof repeated / sizeof repeated[0];
    assert(hpclang_rpl_mutation_catalog_grow(&io, 0x82013) == 0);
    assert(first == 0x82565 && second == first && fixed == 0x12345);
    assert(memory[first] == 11 && get_word(0x90000, 5) == 0x83012);

    /* Interior unreadability, roots, native fences and bad record positions
     * must all fail before either RAM or ARM-side roots are modified. */
    uint32_t *invalid_roots[] = {&native, &native, NULL};
    for (unsigned failure = 0; failure < 9; ++failure) {
        io = setup_catalog_growth();
        native = 0x83003;
        io.native_roots = roots;
        io.native_root_count = 1;
        uint32_t position = 0x82013;
        if (failure == 0)
            rejected_read = 0x82555;
        if (failure == 1)
            rejected_read = 0x90000;
        if (failure == 2)
            io.temp_limit = 0x83023; /* Only 20 nibbles remain. */
        if (failure == 3)
            ++position;
        if (failure == 4)
            put_word(AVMEM, 5, 0);
        if (failure == 5)
            io.stack_reserve_nibbles = 0xd000;
        if (failure == 6)
            put_word(0x806e9, 5, 0x82022);
        if (failure == 7)
            put_word(io.library_table, 3, 0xfff);
        if (failure == 8) {
            io.native_roots = invalid_roots;
            io.native_root_count = sizeof invalid_roots / sizeof invalid_roots[0];
        }
        uint8_t *before = malloc(sizeof memory);
        assert(before);
        memcpy(before, memory, sizeof memory);
        assert(hpclang_rpl_mutation_catalog_grow(&io, position) < 0);
        assert(writes == 0 && native == 0x83003 && !memcmp(before, memory, sizeof memory));
        free(before);
    }
    io = setup_catalog_growth();
    put_word(0x8201b, 5, 1);      /* Bank-qualified binding is not a main-RAM address. */
    put_word(RSKTOP, 5, 0x83005); /* Empty RPL return stack: TEMPTOP == RSKTOP. */
    put_word(AVMEM, 5, (0x90000 - 0x83005) / 5);
    assert(hpclang_rpl_mutation_catalog_grow(&io, 0x82003) == 0);
    assert(get_word(TEMPTOP, 5) == 0x83015 && get_word(RSKTOP, 5) == 0x83015);
    assert(get_word(0x82026, 5) == 0x83002 && get_word(0x8202b, 5) == 1);
}

static void test_boolean_return_formats(void)
{
    int (*push[])(const struct hpclang_rpl_mutation_io *, int) = {
        hpclang_rpl_mutation_push_boolean, hpclang_rpl_mutation_push_real_boolean};
    const uint32_t references[2][2] = {{0x3ac0, 0x3a81}, {0x2f937, 0x2f94c}};
    for (unsigned format = 0; format < 2; ++format) {
        for (int value = 0; value <= 1; ++value) {
            struct hpclang_rpl_mutation_io io = setup(2);
            uint32_t top = get_word(DSKTOP, 5), free_cells = get_word(AVMEM, 5);
            uint32_t old_first = get_word(top, 5), old_second = get_word(top + 5, 5);
            uint32_t temp = get_word(TEMPTOP, 5);
            assert(push[format](&io, value) == HPCLANG_RPL_MUTATION_OK);
            assert(get_word(DSKTOP, 5) == top - 5);
            assert(get_word(top - 5, 5) == references[format][value]);
            assert(get_word(AVMEM, 5) == free_cells - 1);
            assert(get_word(top, 5) == old_first && get_word(top + 5, 5) == old_second);
            assert(get_word(TEMPTOP, 5) == temp && writes == 15);
        }
        for (int invalid = -1; invalid <= 2; invalid += 3) {
            struct hpclang_rpl_mutation_io io = setup(0);
            assert(push[format](&io, invalid) == HPCLANG_RPL_MUTATION_MALFORMED);
            assert(!writes);
        }
        struct hpclang_rpl_mutation_io io = setup(0);
        io.user_limit = get_word(DSKTOP, 5);
        assert(push[format](&io, 1) == HPCLANG_RPL_MUTATION_NOSPACE && !writes);
        io = setup(0);
        rejected_read = DSKTOP;
        assert(push[format](&io, 1) != HPCLANG_RPL_MUTATION_OK && !writes);
    }
}

struct masked_visit_state
{
    uint32_t expected, calls;
};

static int visit_masked_root(void *context, enum hpclang_rpl_root_source source, uint32_t slot,
                             uint32_t value)
{
    struct masked_visit_state *state = context;
    if (source == HPCLANG_RPL_ROOT_NATIVE) {
        assert(slot == 0 && value == state->expected);
        ++state->calls;
    }
    return 0;
}

static void test_masked_root_visit_and_removal(void)
{
    uint8_t *before = malloc(sizeof memory);
    assert(before);
    for (unsigned mode = 0; mode < 4; ++mode) {
        struct hpclang_rpl_mutation_io io = setup_catalog_growth();
        uint32_t root = 0xabc82500, *roots[] = {&root, &root};
        uint32_t masks[] = {mode == 1 ? UINT32_MAX : 0xfffff, 0xfffff};
        masks[1] = mode == 3 ? UINT32_MAX : masks[0];
        io.native_roots = roots;
        io.native_root_count = 2;
        io.native_root_masks = mode ? masks : NULL;
        struct masked_visit_state visit = {.expected = mode >= 2 ? 0x82500 : root};
        memcpy(before, memory, sizeof memory);
        int result = hpclang_rpl_mutation_visit_root_sources(&io, visit_masked_root, &visit);
        assert(result == (mode == 3 ? HPCLANG_RPL_MUTATION_MALFORMED : 0));
        assert(visit.calls == (mode == 3 ? 0u : 1u));
        assert(!writes && root == 0xabc82500 && !memcmp(before, memory, sizeof memory));
    }
    /* Both ends of the deleted cell and every interior nibble are live uses;
     * adjacent addresses are legal, and only the following one moves. */
    for (uint32_t at = 0x82012; at <= 0x82023; ++at) {
        struct hpclang_rpl_mutation_io io = setup_catalog_growth();
        uint32_t root = 0xabc00000u | at, *roots[] = {&root};
        const uint32_t masks[] = {0xfffff};
        io.native_roots = roots;
        io.native_root_count = 1;
        io.native_root_masks = masks;
        memcpy(before, memory, sizeof memory);
        int result = hpclang_rpl_mutation_catalog_shrink_repaired(&io, 0x82013, NULL);
        if (at >= 0x82013 && at < 0x82023) {
            assert(result == HPCLANG_RPL_MUTATION_BUSY && !writes);
            assert(root == (0xabc00000u | at) && !memcmp(before, memory, sizeof memory));
        } else {
            assert(!result && root == (0xabc00000u | (at == 0x82023 ? at - 16u : at)));
        }
    }
    free(before);
}

static void test_native_address_masks(void)
{
    for (unsigned mode = 0; mode < 4; ++mode) {
        struct hpclang_rpl_mutation_io io = setup(1);
        struct named_pair pair = prepare_two_named_chars();
        uint32_t first = 0xabc00000u | pair.object_b;
        uint32_t second = first;
        uint32_t *roots[] = {&first, &second, &first};
        uint32_t masks[] = {0xfffff, 0xfffff, 0xfffff};
        io.native_roots = roots;
        io.native_root_count = 3;
        io.native_root_masks = mode ? masks : NULL;
        if (mode == 2)
            masks[2] = UINT32_MAX;
        if (mode == 3)
            masks[1] = 0xffff;
        if (mode >= 2) {
            assert(hpclang_rpl_mutation_userob_shift_before(&io, pair.link_a, 5) ==
                   HPCLANG_RPL_MUTATION_MALFORMED);
            assert(!writes && first == second && first == (0xabc00000u | pair.object_b));
            continue;
        }
        assert(!hpclang_rpl_mutation_userob_shift_before(&io, pair.link_a, 5));
        assert(first == (0xabc00000u | (pair.object_b - (mode ? 5u : 0u))));
        assert(first == second);
        assert(!hpclang_rpl_mutation_userob_shift_before(&io, pair.link_a, -5));
        assert(first == (0xabc00000u | pair.object_b) && second == first);
    }
    for (unsigned mode = 0; mode < 3; ++mode) {
        struct hpclang_rpl_mutation_io io = setup_catalog_growth();
        uint32_t root = 0xabc82500, *roots[] = {&root, &root};
        uint32_t masks[] = {0xfffff, mode == 2 ? UINT32_MAX : 0xfffff};
        io.native_roots = roots;
        io.native_root_count = 2;
        io.native_root_masks = mode ? masks : NULL;
        int result = hpclang_rpl_mutation_catalog_grow_repaired(&io, 0x82013, NULL);
        if (mode == 2) {
            assert(result == HPCLANG_RPL_MUTATION_MALFORMED && !writes);
            assert(root == 0xabc82500);
        } else {
            assert(!result && root == (mode ? 0xabc82510u : 0xabc82500u));
        }
    }
}

int main(void)
{
    test_masked_root_visit_and_removal();
    test_native_address_masks();
    test_boolean_return_formats();
    test_jump_return_relocation();
    test_call_return_relocation();
    test_catalog_commit_failures();
#ifdef HPCLANG_TEST_WRAP_ALLOC
    test_catalog_allocation_lifetime();
#endif
    test_catalog_merged_repairs();
    test_catalog_identity_guards();
    test_catalog_register_repairs();
    test_catalog_native_edits();
    test_immediate_return_relocation();
    test_conditional_return_relocation();
    test_return_chain_relocation();
    test_catalog_growth();
    test_cache_acptr();
    test_catalog_observed_guards();
    test_catalog_alias_repairs();
    test_port0_registration_commit();
    test_port1_registration_commit();
    test_home_temp_cache_dependencies();
    test_catalog_switch_without_cache();
    test_port1_cache_registered_tables();
    test_catalog_insert_commit();
    test_catalog_remove_commit();
    test_catalog_attached_rejection();
    test_home_attach();
    test_port1_attach_cached();
    test_home_detach();
    test_catalog_switch_growth();
    test_temp_allocation_visit();
    test_toolbox_objects();
    test_toolbox_caller();
    test_port1_temp_references();
    test_read_only_root_visit();
    test_root_sources();
    test_display_root_relocation();
    test_attachment_relocation();
    test_port1_append_respects_native_pool();
    test_port1_library_append();
    test_port1_append_publication_failures();
    test_port1_edit_owned_suffix();
    test_port1_mapping_guard();
    test_port0_commit_failures();
    test_port0_create_library();
    test_port0_reinstall_program_library();
    test_library_table_reference_preservation();
    test_port0_backup_overlap();
    test_port_remove_preserves_backup_references();
    test_backup_overwrite_preserves_old_value_and_crc();
    test_overwrite_port_value_preserves_references();
    test_port0_create_preserves_home_and_library();
    test_stack_reorder();
    test_native_arena_pins_prefix_without_overwriting_payload();
    test_push_transaction();
    test_temp_allocation_retargets_existing_reference();
    test_avmem_reservation_is_preserved();
    test_named_preservation_accounting();
    test_stack_reserve_blocks_last_cell();
    test_nospace_is_non_mutating();
    test_drop_and_replace();
    test_named_same_size_replace();
    test_named_reference_preservation_nospace_is_non_mutating();
    test_named_create();
    test_recovery_reservation_create();
    test_recovery_reservation_discard_created();
    test_recovery_reservation_hidden_preflight();
    test_recovery_creation_commit();
    test_reservation_binds_ready_journal();
    test_recovery_reservation_binding();
    test_named_create_nospace_is_non_mutating();
    test_named_remove_oldest_preserves_reference();
    test_named_remove_newest();
    test_all_reference_families_survive_preservation();
    test_reference_preflight_rejects_before_writing();
    test_impossible_free_memory_is_rejected();
    test_nested_mutation_preserves_context_and_references();
    test_named_remove_missing_is_non_mutating();
    test_named_size_changing_replace();
    test_named_size_change_preserves_reference();
    test_userob_shift_roundtrip();
    test_userob_shift_rejects_removed_reference();
    test_retained_reference_does_not_hide_invalid_root();
    test_userob_shift_nospace_is_non_mutating();
    return 0;
}
