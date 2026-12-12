#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <hpclang/object-store.h>
#include <hpclang/port.h>
#include "object-snapshot.h"
#include "rpl-backup.h"
#include "rpl-port.h"
#include "rpl-port-mutation.h"
#include "rpl-stack-view.h"
#include "rpl-reference.h"
#include "rpl-stock-memory.h"
#include "rpl-stock-view.h"
#include "saturn-view.h"

static const uint8_t first_name[] = "HPCE1A", tail_name[] = "HPCE1B";

enum stack_fixture
{
    DIRECT_ACPTR,
    PROGRAM,
    ARRAY,
    TAGGED_LIST,
    ROM_POINTER,
    SAVED_DIRECTORY
};

struct owned_tail
{
    uint32_t first, end, calls;
    uint32_t test_stack_slot, test_stack_target, test_acptr;
    enum stack_fixture fixture;
    uint32_t test_last_rstk;
};

static int stock_nibble(void *context, uint32_t address, uint8_t *value)
{
    const struct owned_tail *owned = context;
    /* Overlay one slot only for the live-reference refusal test. */
    if (owned && owned->test_stack_slot && address >= owned->test_stack_slot &&
        address - owned->test_stack_slot < 5u) {
        *value = (owned->test_stack_target >> (4u * (address - owned->test_stack_slot))) & 15u;
        return 1;
    }
    if (owned && owned->test_acptr && address >= owned->test_acptr &&
        address - owned->test_acptr < (owned->fixture == SAVED_DIRECTORY ? 35u
                                       : owned->fixture == TAGGED_LIST   ? 44u
                                       : owned->fixture == ARRAY         ? 35u
                                                                         : 15u)) {
        uint32_t offset = address - owned->test_acptr;
        if (owned->fixture == SAVED_DIRECTORY) {
            /* DORRP, saved-directory header, link to the first item, zero
             * backlink, anonymous name. Its value is the ACPTR below. */
            static const uint8_t header[10] = {0x96, 0x2a, 0xf0, 0x7f, 0x0a};
            if (offset < 20u) {
                *value = (header[offset / 2] >> (4u * (offset % 2))) & 15;
                return 1;
            }
            offset -= 20u;
        }
        if (owned->fixture == ROM_POINTER) {
            /* ROMPTR for library 123, command zero. */
            const uint32_t fields[] = {0x2e92u, 123u, 0};
            *value = (fields[offset / 5u] >> (4u * (offset % 5u))) & 15u;
            return 1;
        }
        if (owned->fixture == ARRAY) {
            const uint32_t array[] = {0x29e8u, 30u, 0x2baau, 1u, 1u, owned->test_stack_target,
                                      0x23c21u};
            *value = (array[offset / 5u] >> (4u * (offset % 5u))) & 15u;
            return 1;
        }
        if (owned->fixture == PROGRAM) {
            const uint32_t program[] = {0x2d9du, owned->test_stack_target, 0x312bu};
            *value = (program[offset / 5u] >> (4u * (offset % 5u))) & 15u;
            return 1;
        }
        /* One-character DOTAG prefix around the existing nested list. */
        if (owned->fixture == TAGGED_LIST) {
            if (offset < 9u) {
                uint32_t header = offset < 5u ? 0x2afcu : (('X' << 8) | 1u);
                *value = (header >> (4u * (offset % 5u))) & 15u;
                return 1;
            }
            offset -= 9u;
        }
        const uint32_t fields[] = {0x2a74u,  0x2a74u, 0x02baau, owned->test_stack_target,
                                   0x23c21u, 0x312bu, 0x312bu};
        if (owned->fixture != TAGGED_LIST)
            offset += 10u;
        *value = (fields[offset / 5u] >> (4u * (offset % 5u))) & 15u;
        return 1;
    }
    return hpclang_saturn_read_nibble(hpclang_saturn_address_make(address), value);
}

struct cpu_source
{
    struct hpclang_rpl_stock_view view;
    uint32_t test_last_rstk;
};

static int cpu_nibble(void *context, uint32_t address, uint8_t *value)
{
    struct cpu_source *cpu = context;
    /* Overlay the last hardware RSTK slot only for the refusal test. */
    unsigned field = 2u * 0x994u;
    if (cpu->test_last_rstk && address >= field && address < field + 5u) {
        *value = (cpu->test_last_rstk >> (4u * (address - field))) & 15u;
        return 1;
    }
    return hpclang_rpl_stock_view_native(&cpu->view, address, value);
}

/* Test-only ownership proof: these records are appended during this invocation,
 * referenced only by controlled fixtures and never exposed to resumed Stock.
 * This is not the production live-reference collector needed by public edits. */
static int check_owned_tail(void *context, uint32_t first, uint32_t end)
{
    struct owned_tail *owned = context;
    ++owned->calls;
    if (first < owned->first || first >= end || end > owned->end)
        return HPCLANG_RPL_MUTATION_MALFORMED;
    const struct hpclang_rpl_reader stock = {stock_nibble, owned};
    int tables = hpclang_rpl_port1_stock_directory_overlap(&stock, first, end);
    if (tables < 0)
        return tables == HPCLANG_RPL_SPAN_UNSUPPORTED ? HPCLANG_RPL_MUTATION_UNSUPPORTED
                                                      : HPCLANG_RPL_MUTATION_UNAVAILABLE;
    int backups = hpclang_rpl_port0_record_overlap(&stock, 0x40000u + first, 0x40000u + end);
    if (backups < 0)
        return backups == HPCLANG_RPL_SPAN_UNSUPPORTED ? HPCLANG_RPL_MUTATION_UNSUPPORTED
                                                       : HPCLANG_RPL_MUTATION_UNAVAILABLE;
    /* A stack reference into the bank window may designate ERAM. */
    int stack = hpclang_rpl_stack_reference_overlap(&stock, 0x40000u + first, 0x40000u + end,
                                                    hpclang_rpl_reference_composite_overlap);
    if (stack < 0)
        return HPCLANG_RPL_MUTATION_UNAVAILABLE;
    if (tables || backups || stack)
        return HPCLANG_RPL_MUTATION_BUSY;
    struct cpu_source cpu = {.test_last_rstk = owned->test_last_rstk};
    if (hpclang_rpl_stock_view_reader(&cpu.view))
        return HPCLANG_RPL_MUTATION_UNAVAILABLE;
    const struct hpclang_rpl_reader state = {cpu_nibble, &cpu};
    int address = hpclang_rpl_stock_cpu_address_overlap(&state, 0x40000u + first, 0x40000u + end);
    if (address < 0)
        return HPCLANG_RPL_MUTATION_UNAVAILABLE;
    if (address)
        return HPCLANG_RPL_MUTATION_BUSY;
    struct hpclang_rpl_stock_memory memory;
    struct hpclang_rpl_mutation_io roots;
    if (!hpclang_rpl_stock_mutation_io(&roots, &memory))
        return HPCLANG_RPL_MUTATION_UNAVAILABLE;
    return hpclang_rpl_mutation_check_root_range(&roots, 0x40000u + first, 0x40000u + end);
}

static int chain_end(const struct hpclang_rpl_reader *reader, uint32_t *end)
{
    struct hpclang_rpl_port_cursor cursor = {0, 0x40000u, 0};
    struct hpclang_rpl_port_entry entry;
    int result;
    while ((result = hpclang_rpl_port_next(reader, &cursor, &entry)) > 0)
        ;
    if (result)
        return 0;
    *end = cursor.address;
    return 1;
}

static int fingerprint(const struct hpclang_rpl_reader *reader, uint32_t end, uint32_t *hash)
{
    uint32_t value = 2166136261u;
    for (uint32_t at = 0; at < end; ++at) {
        uint8_t nibble;
        if (!reader->read_nibble(reader->context, at, &nibble))
            return 0;
        value = (value ^ nibble) * 16777619u;
    }
    *hash = value;
    return 1;
}

static int object_read(void *context, uint32_t at, uint8_t *value)
{
    return hpclang_object_snapshot_read_nibble(context, at, value);
}

static int encode(const uint8_t *name, struct hpclang_object *object, uint8_t **packed,
                  uint32_t *span)
{
    const struct hpclang_rpl_reader reader = {object_read, object};
    return hpclang_rpl_backup_encode(&reader, 0, object->nibble_count, name, 6, packed, span) == 0;
}

static int matches(const uint8_t *name, const struct hpclang_object *expected)
{
    struct hpclang_object *value = hpclang_port_backup_get(1, name, 6);
    int equal =
        value && value->kind == expected->kind && value->nibble_count == expected->nibble_count &&
        !memcmp(value->data, expected->data, value->nibble_count / 2u) &&
        (!(value->nibble_count & 1u) ||
         !((value->data[value->nibble_count / 2u] ^ expected->data[value->nibble_count / 2u]) &
           15u));
    hpclang_object_release(value);
    return equal;
}

static int check_home_and_owned_tail(void *context, uint32_t first, uint32_t end)
{
    const struct hpclang_rpl_reader stock = {stock_nibble, NULL};
    int result = hpclang_rpl_port1_home_value_overlap(&stock, first, end);
    if (result < 0)
        return HPCLANG_RPL_MUTATION_UNSUPPORTED;
    return result ? HPCLANG_RPL_MUTATION_BUSY : check_owned_tail(context, first, end);
}

static int home_pins_backup(struct owned_tail *owned, struct hpclang_rpl_mutation_io *io,
                            uint32_t limit, const struct hpclang_rpl_reader *reader)
{
    const uint8_t name[] = "HPCPIN";
    struct hpclang_rpl_port_cursor cursor = {owned->first, limit, 0};
    struct hpclang_rpl_port_entry entry;
    if (hpclang_rpl_port_next(reader, &cursor, &entry) != 1 || !chain_end(reader, &owned->end))
        return 0;
    const struct hpclang_rpl_reader stock = {stock_nibble, NULL};
    int baseline = hpclang_rpl_port1_home_value_overlap(&stock, entry.address, owned->end);
    if (baseline != 0 && baseline != HPCLANG_RPL_SPAN_UNSUPPORTED)
        return 0;
    struct owned_tail pointer = {.fixture = TAGGED_LIST,
                                 .test_acptr = 1,
                                 .test_stack_target = 0x40000u + entry.value_address};
    const struct hpclang_rpl_reader fixture = {stock_nibble, &pointer};
    struct hpclang_object *tagged = NULL;
    if (hpclang_object_snapshot_copy_encoded(&fixture, 1, 44, &tagged))
        return 0;
    /* Keep the bank pointer only in Port 0 before putting it on the Stock stack. */
    if (hpclang_port_backup_create(0, name, sizeof name - 1, tagged)) {
        hpclang_object_release(tagged);
        return 0;
    }
    uint32_t before_pin, after_pin;
    int pinned = fingerprint(reader, owned->end + 6u, &before_pin) &&
                 hpclang_port_backup_replace(1, first_name, 6, tagged) == -1 && errno == EBUSY &&
                 hpclang_port_backup_remove(1, first_name, 6) == -1 && errno == EBUSY &&
                 fingerprint(reader, owned->end + 6u, &after_pin) && before_pin == after_pin;
    if (hpclang_port_backup_remove(0, name, sizeof name - 1) || !pinned) {
        hpclang_object_release(tagged);
        return 0;
    }
    /* The stack holds the TEMP object, while its nested ACPTR pins the ERAM backup. */
    uint32_t before_temp, after_temp;
    int temp_ok = !hpclang_stack_push(tagged);
    if (temp_ok) {
        struct hpclang_object *snapshot = hpclang_port_backup_get(1, first_name, 6);
        temp_ok = snapshot && fingerprint(reader, owned->end + 6u, &before_temp) &&
                  !hpclang_port_backup_replace(1, first_name, 6, snapshot) &&
                  hpclang_port_backup_replace(1, first_name, 6, tagged) == -1 && errno == EBUSY &&
                  hpclang_port_backup_remove(1, first_name, 6) == -1 && errno == EBUSY &&
                  fingerprint(reader, owned->end + 6u, &after_temp) && before_temp == after_temp;
        hpclang_object_release(snapshot);
        if (hpclang_stack_drop(1))
            temp_ok = 0;
    }
    if (!temp_ok) {
        hpclang_object_release(tagged);
        return 0;
    }
    struct hpclang_object_store *home = hpclang_object_store_home();
    int ok = home && !hpclang_object_store_put(home, name, sizeof name - 1, tagged,
                                               HPCLANG_OBJECT_STORE_CREATE_ONLY);
    hpclang_object_release(tagged);
    if (ok) {
        uint32_t before, after;
        const struct hpclang_rpl_port1_guard guard = {check_home_and_owned_tail, owned};
        ok = fingerprint(reader, owned->end + 6u, &before) &&
             hpclang_port_backup_remove(1, first_name, 6) == -1 && errno == EBUSY &&
             hpclang_rpl_port1_remove_backup(io, limit, first_name, 6, &guard) ==
                 HPCLANG_RPL_MUTATION_BUSY &&
             fingerprint(reader, owned->end + 6u, &after) && before == after;
        if (hpclang_object_store_remove(home, name, sizeof name - 1) ||
            hpclang_rpl_port1_home_value_overlap(&stock, entry.address, owned->end) != baseline)
            ok = 0;
    }
    hpclang_object_store_close(home);
    return ok;
}

static int stack_library_pins_eram(const struct hpclang_rpl_reader *stock)
{
    /* The sole function in this DOLIB exports a tagged ACPTR to 0x40005.
     * Push a copy into Stock TEMP and inspect the actual stack slot. */
    static const uint8_t library[] = {
        0x40, 0x2b, 0xe0, 0x04, 0x00, 0x01, 0x58, 0x01, 0x7b, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x30, 0x02, 0x00, 0x00, 0x00, 0xc0, 0xaf, 0x02, 0x01, 0x58, 0xaa, 0x2b, 0x50, 0x00,
        0x40, 0x21, 0x3c, 0x02, 0x4e, 0x2a, 0xa0, 0x00, 0x00, 0xdd, 0xff, 0x1f, 0xc9, 0x08};
    struct hpclang_object *object = hpclang_port_library_import(library, 83);
    if (!object)
        return 0;
    int pushed = !hpclang_stack_push(object);
    hpclang_object_release(object);
    if (!pushed)
        return 0;
    uint32_t address;
    int pinned =
        !hpclang_rpl_stack_object_address(stock, 1, &address) &&
        hpclang_rpl_reference_composite_overlap(stock, address, 0x2b40, 0x40005, 0x40006) == 1 &&
        hpclang_rpl_stack_reference_overlap(stock, 0x40005, 0x40006,
                                            hpclang_rpl_reference_composite_overlap) == 1;
    return !hpclang_stack_drop(1) && pinned;
}

static const uint8_t original_library[] = {0x40, 0x2b, 0x60, 0x02, 0x00, 0x01, 0x58, 0x01,
                                           0x7b, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                           0x00, 0x00, 0x00, 0xd0, 0xc5, 0x02};
static const uint8_t renamed_library[] = {0x40, 0x2b, 0x80, 0x02, 0x00, 0x02, 0x58, 0x59,
                                          0x02, 0x7b, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                          0x00, 0x00, 0x00, 0x00, 0x90, 0x59, 0x02};

/* PORTONE was created by Stock. Leave a backup and inactive library in
 * front of PORTMADE so each relaunch tests a shift with a live neighbour. */
uint32_t hpclang_e2e_port1_existing_edits(uint32_t phase)
{
    static const uint8_t name[] = "HPCOLD", stock[] = "PORTONE";
    static const uint8_t text[] = "A larger backup after a native relaunch";
    struct hpclang_object *value = NULL, *copy = NULL;
    int result;
    if (!phase) {
        if (hpclang_object_create_character('A', &value))
            return 0x700;
        result = hpclang_port_backup_create(1, name, sizeof name - 1, value);
        hpclang_object_release(value);
        value = hpclang_port_library_import(original_library, 43);
        if (result || !value || hpclang_port_library_create(1, value)) {
            hpclang_object_release(value);
            return 0x710;
        }
        hpclang_object_release(value);
        return 0;
    }
    if (phase == 1) {
        copy = hpclang_port_backup_get(1, stock, sizeof stock - 1);
        if (!copy || hpclang_object_create_string(text, sizeof text - 1, &value)) {
            hpclang_object_release(copy);
            return 0x720;
        }
        result = 0;
        if (hpclang_port_backup_replace(1, stock, sizeof stock - 1, value))
            result = 0x800 + errno;
        else if (hpclang_port_backup_replace(1, stock, sizeof stock - 1, copy))
            result = 0x900 + errno;
        else if (hpclang_port_backup_replace(1, name, sizeof name - 1, value))
            result = 0xa00 + errno;
        hpclang_object_release(copy);
        hpclang_object_release(value);
        if (result)
            return (uint32_t)result;
        value = hpclang_port_library_import(renamed_library, 45);
        result = !value || hpclang_port_library_replace(1, value);
        hpclang_object_release(value);
        if (result)
            return 0xb00u + (uint32_t)errno;
    }
    copy = hpclang_port_backup_get(1, name, sizeof name - 1);
    uint8_t bytes[sizeof text] = {0};
    size_t length;
    int valid = copy && !hpclang_object_string_size(copy, &length) && length == sizeof text - 1 &&
                !hpclang_object_string_copy(copy, bytes, sizeof bytes) &&
                !memcmp(bytes, text, length);
    hpclang_object_release(copy);
    copy = hpclang_port_library_get(1, 123);
    valid = valid && copy && hpclang_port_library_export(copy, bytes, sizeof bytes) == 45 &&
            !memcmp(bytes, renamed_library, sizeof renamed_library);
    hpclang_object_release(copy);
    if (!valid)
        return 0x730;
    if (phase == 2) {
        if (hpclang_port_backup_remove(1, name, sizeof name - 1))
            return 0xc00u + (uint32_t)errno;
        if (hpclang_port_library_remove(1, 123))
            return 0xd00u + (uint32_t)errno;
        copy = hpclang_port_backup_get(1, name, sizeof name - 1);
        valid = !copy && errno == ENOENT;
        hpclang_object_release(copy);
        copy = hpclang_port_library_get(1, 123);
        valid = valid && !copy && errno == ENOENT;
        hpclang_object_release(copy);
        if (!valid)
            return 0x740;
    }
    return 0;
}

uint32_t hpclang_e2e_port1_owned_edits(void)
{
    struct hpclang_rpl_mutation_io io;
    uint32_t limit, original_hash, hash, span, end;
    struct hpclang_object *value = NULL, *tail = NULL;
    uint8_t *packed = NULL;
    struct owned_tail owned = {0};
    const struct hpclang_rpl_port1_guard guard = {check_owned_tail, &owned};
    unsigned step = 0;
    const struct hpclang_rpl_reader stock = {stock_nibble, NULL};
    uint32_t level_one, stack_slot = 0;
    if (!stack_library_pins_eram(&stock))
        return 0x1e1u;
    /* The original calculator stack may be empty. Own one real slot for the probe. */
    if (hpclang_stack_push_boolean(1))
        return 0x1e0u;
    if (hpclang_rpl_stack_object_address(&stock, 1, &level_one) ||
        hpclang_rpl_stack_reference_overlap(&stock, level_one, level_one + 1u, NULL) != 1)
        goto done;
    if (!hpclang_rpl_stock_port1_mutation_io(&io, &limit))
        goto done;
    const struct hpclang_rpl_reader reader = {io.read_nibble, io.context};
    if (!chain_end(&reader, &owned.first) || !fingerprint(&reader, owned.first, &original_hash))
        goto done;
    step = 1;
    if (hpclang_object_create_integer_i64(1, &value) ||
        !encode(first_name, value, &packed, &span) ||
        hpclang_rpl_port1_create_backup(&io, limit, packed, span))
        goto done;
    free(packed);
    packed = NULL;
    step = 2;
    if (hpclang_object_create_integer_i64(321, &tail) || !encode(tail_name, tail, &packed, &span) ||
        hpclang_rpl_port1_create_backup(&io, limit, packed, span))
        goto done;
    free(packed);
    packed = NULL;

    /* Store a real reference in Port 0, then try to remove its Port 1 target. */
    struct hpclang_rpl_port_cursor cursor = {owned.first, limit, 0};
    struct hpclang_rpl_port_entry target;
    if (hpclang_rpl_port_next(&reader, &cursor, &target) != 1 || !chain_end(&reader, &owned.end))
        goto done;
    /* Hold a direct ERAM reference in an actual suspended-launcher root until
     * both public operations return. Restore it before any Stock resumption. */
    struct hpclang_rpl_stock_memory main_memory;
    struct hpclang_rpl_mutation_io main_io;
    if (!hpclang_rpl_stock_mutation_io(&main_io, &main_memory) || !main_io.native_root_count ||
        !main_io.native_roots[0])
        goto done;
    uint32_t before_root, after_root;
    if (!fingerprint(&reader, owned.end + 6u, &before_root))
        goto done;
    uint32_t *root = main_io.native_roots[0];
    uint32_t saved = *root;
    uint32_t mask = main_io.native_root_masks ? main_io.native_root_masks[0] : UINT32_MAX;
    *root = (saved & ~mask) | (0x40000u + target.value_address);
    int edits_refused = hpclang_port_backup_replace(1, first_name, 6, tail) == -1 &&
                        errno == EBUSY && hpclang_port_backup_remove(1, first_name, 6) == -1 &&
                        errno == EBUSY;
    *root = saved;
    if (!edits_refused || !fingerprint(&reader, owned.end + 6u, &after_root) ||
        after_root != before_root)
        goto done;
    /* RSTK is part of the suspended CPU and resumes only after this fixture
     * restores the full word, including its non-address bits. */
    struct hpclang_rpl_stock_view view;
    if (hpclang_rpl_stock_view_reader(&view))
        goto done;
    volatile uint32_t *return_slot =
        (volatile uint32_t *)(uintptr_t)(view.sram + view.state_offset + 0x994u);
    uint32_t saved_return = *return_slot;
    *return_slot = (saved_return & ~0xfffffu) | (0x40000u + target.value_address);
    edits_refused = hpclang_port_backup_replace(1, first_name, 6, tail) == -1 && errno == EBUSY &&
                    hpclang_port_backup_remove(1, first_name, 6) == -1 && errno == EBUSY;
    *return_slot = saved_return;
    if (!edits_refused || !fingerprint(&reader, owned.end + 6u, &after_root) ||
        after_root != before_root)
        goto done;
    struct owned_tail pointer = {.fixture = SAVED_DIRECTORY,
                                 .test_acptr = 1,
                                 .test_stack_target = 0x40000u + target.value_address};
    const struct hpclang_rpl_reader fixture = {stock_nibble, &pointer};
    struct hpclang_object *directory = NULL;
    const uint8_t reference_name[] = "HPCE0R";
    if (hpclang_object_snapshot_copy_embedded(&fixture, 1, 35, &directory))
        goto done;
    int stored = hpclang_port_backup_create(0, reference_name, 6, directory);
    hpclang_object_release(directory);
    if (stored)
        goto done;
    uint32_t saved_hash;
    if (!fingerprint(&reader, owned.end + 6, &saved_hash) ||
        hpclang_rpl_port1_remove_backup(&io, limit, first_name, 6, &guard) !=
            HPCLANG_RPL_MUTATION_BUSY ||
        !fingerprint(&reader, owned.end + 6, &hash) || hash != saved_hash)
        goto done;
    /* Copy the same directory between ports using owned SDK values. Once
     * the original is gone, its Port 1 copy must still pin the target. */
    directory = hpclang_port_backup_get(0, reference_name, 6);
    int copied = directory && directory->kind == HPCLANG_OBJECT_DIRECTORY &&
                 directory->nibble_count == 35 &&
                 !hpclang_port_backup_create(1, reference_name, 6, directory) &&
                 matches(reference_name, directory);
    hpclang_object_release(directory);
    if (!copied || hpclang_port_backup_remove(0, reference_name, 6) ||
        !chain_end(&reader, &owned.end) || !fingerprint(&reader, owned.end + 6, &saved_hash) ||
        hpclang_rpl_port1_remove_backup(&io, limit, first_name, 6, &guard) !=
            HPCLANG_RPL_MUTATION_BUSY ||
        !fingerprint(&reader, owned.end + 6, &hash) || hash != saved_hash ||
        hpclang_rpl_port1_remove_backup(&io, limit, reference_name, 6, &guard))
        goto done;

    if (!home_pins_backup(&owned, &io, limit, &reader))
        goto done;

    /* Same-size replacement, growth and contraction each preserve the tail. */
    for (unsigned variant = 0; variant < 3; ++variant) {
        static const uint8_t large[] = "A longer replacement moves the following owned backup";
        static const uint8_t small[] = "x";
        step = 3 + variant;
        hpclang_object_release(value);
        value = NULL;
        int result =
            variant == 0
                ? hpclang_object_create_integer_i64(2, &value)
                : hpclang_object_create_string(variant == 1 ? large : small,
                                               variant == 1 ? sizeof(large) - 1 : 1, &value);
        if (result || !encode(first_name, value, &packed, &span) || !chain_end(&reader, &owned.end))
            goto done;
        if (variant == 0) {
            uint32_t before;
            if (!fingerprint(&reader, owned.end + 6u, &before))
                goto done;
            for (unsigned i = 0; i < 5; ++i) {
                uint8_t nibble;
                if (!stock_nibble(NULL, 0x806f8u + i, &nibble))
                    goto done;
                stack_slot |= (uint32_t)nibble << (4u * i);
            }
            owned.test_stack_slot = stack_slot;
            owned.test_stack_target = 0x40000u + owned.first;
            result = hpclang_rpl_port1_replace_backup(&io, limit, packed, span, &guard);
            owned.test_stack_slot = 0;
            if (result != HPCLANG_RPL_MUTATION_BUSY ||
                !fingerprint(&reader, owned.end + 6u, &hash) || hash != before)
                goto done;
            /* Present different level-one objects without changing Stock RAM. */
            owned.test_acptr = level_one;
            const enum stack_fixture fixtures[] = {DIRECT_ACPTR, PROGRAM, ARRAY, TAGGED_LIST};
            for (unsigned j = 0; j < sizeof fixtures / sizeof *fixtures; ++j) {
                owned.fixture = fixtures[j];
                result = hpclang_rpl_port1_replace_backup(&io, limit, packed, span, &guard);
                if (result != HPCLANG_RPL_MUTATION_BUSY ||
                    !fingerprint(&reader, owned.end + 6u, &hash) || hash != before)
                    goto done;
            }
            owned.fixture = ROM_POINTER;
            result = hpclang_rpl_port1_replace_backup(&io, limit, packed, span, &guard);
            if (result != HPCLANG_RPL_MUTATION_UNAVAILABLE ||
                !fingerprint(&reader, owned.end + 6u, &hash) || hash != before)
                goto done;
            owned.test_acptr = 0;
        }
        if (hpclang_rpl_port1_replace_backup(&io, limit, packed, span, &guard) ||
            !matches(first_name, value) || !matches(tail_name, tail))
            goto done;
        free(packed);
        packed = NULL;
    }
    step = 6;
    if (!chain_end(&reader, &owned.end) ||
        hpclang_rpl_port1_remove_backup(&io, limit, first_name, 6, &guard) ||
        !matches(tail_name, tail) || !chain_end(&reader, &owned.end) ||
        hpclang_rpl_port1_remove_backup(&io, limit, tail_name, 6, &guard))
        goto done;
    step = 7;
    if (owned.calls != 14 || !chain_end(&reader, &end) || end != owned.first ||
        !fingerprint(&reader, end, &hash) || hash != original_hash)
        goto done;
    /* Store the unregistered header-only library 123 ahead of a named backup. */
    step = 9;
    if (hpclang_library_query(123) != 0 ||
        hpclang_rpl_port1_create_library(&io, limit, original_library, 43) ||
        !encode(tail_name, tail, &packed, &span) ||
        hpclang_rpl_port1_create_backup(&io, limit, packed, span) ||
        !chain_end(&reader, &owned.end))
        goto done;
    step = 10;
    uint32_t before;
    if (!fingerprint(&reader, owned.end + 6u, &before))
        goto done;
    owned.test_stack_slot = stack_slot;
    owned.test_stack_target = 0x40000u + owned.first;
    int refused = hpclang_rpl_port1_remove_library(&io, limit, 123, &guard);
    int replace_refused =
        hpclang_rpl_port1_replace_library(&io, limit, 123, renamed_library, 45, &guard);
    owned.test_stack_slot = 0;
    if (replace_refused != HPCLANG_RPL_MUTATION_BUSY || refused != HPCLANG_RPL_MUTATION_BUSY ||
        !fingerprint(&reader, owned.end + 6u, &hash) || hash != before)
        goto done;
    step = 11;
    if (hpclang_rpl_port1_replace_library(&io, limit, 123, renamed_library, 45, &guard) ||
        !matches(tail_name, tail) || !chain_end(&reader, &owned.end))
        goto done;
    struct hpclang_object *copy = hpclang_port_library_get(1, 123);
    int renamed_ok = copy && copy->nibble_count == 45 && !memcmp(copy->data, renamed_library, 22) &&
                     (copy->data[22] & 15) == renamed_library[22];
    hpclang_object_release(copy);
    if (!renamed_ok ||
        hpclang_rpl_port1_replace_library(&io, limit, 123, original_library, 43, &guard) ||
        !matches(tail_name, tail) || !chain_end(&reader, &owned.end))
        goto done;
    step = 12;
    if (hpclang_rpl_port1_remove_library(&io, limit, 123, &guard) || !matches(tail_name, tail) ||
        !chain_end(&reader, &owned.end) ||
        hpclang_rpl_port1_remove_library(&io, limit, 123, &guard) !=
            HPCLANG_RPL_MUTATION_NOT_FOUND ||
        hpclang_rpl_port1_remove_backup(&io, limit, tail_name, 6, &guard) ||
        !chain_end(&reader, &end) || end != owned.first || !fingerprint(&reader, end, &hash) ||
        hash != original_hash)
        goto done;
    /* A never-executed library with an inline binary integer, before a live backup. */
    static const uint8_t with_body[] = {0x40, 0x2b, 0x0,  0x3, 0x0, 0x1, 0x58, 0x1,  0x7b,
                                        0x0,  0x0,  0x0,  0x0, 0x0, 0x0, 0x0,  0x0,  0x0,
                                        0x0,  0x10, 0xa1, 0x2, 0x1, 0x0, 0xa0, 0x29, 0x5};
    step = 13;
    if (hpclang_rpl_port1_create_library(&io, limit, with_body, 53u) ||
        hpclang_rpl_port1_create_backup(&io, limit, packed, span) ||
        !chain_end(&reader, &owned.end) || owned.end != owned.first + 53u + span)
        goto done;
    owned.test_stack_slot = stack_slot;
    owned.test_stack_target = 0x40000u + owned.first + 39u;
    refused = hpclang_rpl_port1_remove_library(&io, limit, 123, &guard);
    owned.test_stack_slot = 0;
    if (refused != HPCLANG_RPL_MUTATION_BUSY || !fingerprint(&reader, owned.end + 6u, &before))
        goto done;
    owned.test_last_rstk = 0x40000u + owned.first + 53u;
    refused = hpclang_rpl_port1_remove_library(&io, limit, 123, &guard);
    owned.test_last_rstk = 0;
    if (refused != HPCLANG_RPL_MUTATION_BUSY || !fingerprint(&reader, owned.end + 6u, &hash) ||
        hash != before || hpclang_rpl_port1_remove_library(&io, limit, 123, &guard) ||
        !matches(tail_name, tail) || !chain_end(&reader, &owned.end) ||
        owned.end != owned.first + span ||
        hpclang_rpl_port1_remove_backup(&io, limit, tail_name, 6, &guard) ||
        !chain_end(&reader, &end) || end != owned.first || !fingerprint(&reader, end, &hash) ||
        hash != original_hash)
        goto done;
    step = 14;
    if (hpclang_rpl_port1_create_library(&io, limit, with_body, 53u) ||
        hpclang_rpl_port1_create_backup(&io, limit, packed, span) ||
        !chain_end(&reader, &owned.end) ||
        hpclang_rpl_port1_replace_library(&io, limit, 123, renamed_library, 45, &guard) ||
        !matches(tail_name, tail) || !chain_end(&reader, &owned.end) ||
        owned.end != owned.first + 45u + span ||
        hpclang_rpl_port1_remove_library(&io, limit, 123, &guard) ||
        !chain_end(&reader, &owned.end) ||
        hpclang_rpl_port1_remove_backup(&io, limit, tail_name, 6, &guard) ||
        !chain_end(&reader, &end) || end != owned.first || !fingerprint(&reader, end, &hash) ||
        hash != original_hash)
        goto done;
    /* Replace the empty library with an inline message table. Deleting the
     * preceding backup then shifts every library byte to a new address. */
    static const uint8_t message_library[] = {
        0x40, 0x2b, 0x20, 0x07, 0x00, 0x01, 0x58, 0x01, 0x7b, 0x00, 0x00, 0x00, 0x0f, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x80, 0x9e, 0x02, 0x47, 0x00, 0xc0, 0xa2, 0x02, 0x01, 0x00, 0x10,
        0x00, 0x00, 0x33, 0x00, 0x80, 0x06, 0x37, 0xc6, 0x16, 0xe6, 0x76, 0x06, 0xc2, 0x96, 0x26,
        0x26, 0x17, 0x26, 0x97, 0x07, 0xd2, 0x56, 0x36, 0x37, 0x17, 0x76, 0x56, 0xf6, 0x71, 0x0d};
    const uint32_t message_span = 119;
    step = 15;
    if (hpclang_rpl_port1_create_backup(&io, limit, packed, span) ||
        hpclang_rpl_port1_create_library(&io, limit, original_library, 43) ||
        !chain_end(&reader, &owned.end) ||
        hpclang_rpl_port1_replace_library(&io, limit, 123, message_library, message_span, &guard) ||
        !chain_end(&reader, &owned.end) || owned.end != owned.first + span + message_span)
        goto done;
    owned.test_stack_slot = stack_slot;
    owned.test_stack_target = 0x40000u + owned.first + span + 39u;
    refused = hpclang_rpl_port1_remove_backup(&io, limit, tail_name, 6, &guard);
    owned.test_stack_slot = 0;
    if (refused != HPCLANG_RPL_MUTATION_BUSY ||
        hpclang_rpl_port1_remove_backup(&io, limit, tail_name, 6, &guard) ||
        !chain_end(&reader, &owned.end) || owned.end != owned.first + message_span)
        goto done;
    copy = hpclang_port_library_get(1, 123);
    int intact = copy && copy->nibble_count == message_span &&
                 !memcmp(copy->data, message_library, message_span / 2) &&
                 (copy->data[message_span / 2] & 15) == message_library[message_span / 2];
    hpclang_object_release(copy);
    if (!intact || hpclang_rpl_port1_remove_library(&io, limit, 123, &guard) ||
        !chain_end(&reader, &end) || end != owned.first || !fingerprint(&reader, end, &hash) ||
        hash != original_hash)
        goto done;
    free(packed);
    hpclang_object_release(value);
    hpclang_object_release(tail);
    return hpclang_stack_drop(1) ? 0x1e8u : 0;
done:
    free(packed);
    hpclang_object_release(value);
    hpclang_object_release(tail);
    hpclang_stack_drop(1);
    return 0x1e0u + step;
}
