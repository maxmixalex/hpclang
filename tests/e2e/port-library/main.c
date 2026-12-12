#include <hpclang/device.h>
#include <hpclang/object-store.h>
#include <hpclang/port.h>
#include <hpclang/target.h>
#include <errno.h>
#include <string.h>
#include <stdlib.h>
#include "rpl-backup.h"
#include "rpl-flash-record.h"
#include "rpl-port.h"
#include "rpl-port-mutation.h"
#include "rpl-stock-memory.h"
#include "stock-flash.h"

volatile uint32_t hpclang_e2e_result;

/* Native library 123, title X, no executable tables. */
static const uint8_t encoding[] = {0x40, 0x2b, 0x60, 0x02, 0x00, 0x01, 0x58, 0x01,
                                   0x7b, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                   0x00, 0x00, 0x00, 0xd0, 0xc5, 0x02};

/* The same ID, title XY and an empty native configuration program. */
static const uint8_t renamed_encoding[] = {
    0x40, 0x2b, 0x20, 0x03, 0x00, 0x02, 0x58, 0x59, 0x02, 0x7b, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x05, 0x00, 0xd0, 0xd9, 0x02, 0x2b, 0x31, 0xe0, 0x12, 0x04};

static int matches_encoding(const struct hpclang_object *library, int renamed)
{
    uint8_t bytes[sizeof renamed_encoding];
    uint8_t title[2];
    int title_length = hpclang_port_library_title(library, title, sizeof title);
    if (title_length != (renamed ? 2 : 1) || memcmp(title, "XY", (size_t)title_length))
        return 0;
    int length = hpclang_port_library_export(library, bytes, sizeof bytes);
    return length == (renamed ? 55 : 43) &&
           !memcmp(bytes, renamed ? renamed_encoding : encoding,
                   renamed ? sizeof renamed_encoding : sizeof encoding);
}

/* Exercise both directions of a suffix shift through the public API. Stock
 * sees the final backup and original library on the next three launches. */
static unsigned check_port1_edits(unsigned phase, const struct hpclang_object *source,
                                  const struct hpclang_object *renamed)
{
    const uint8_t key[] = "HPCEDIT";
    uint32_t length = sizeof key - 1;
    struct hpclang_object *saved;
    if (!phase) {
        struct hpclang_object *a = NULL, *b = NULL;
        int created = !hpclang_object_create_character('A', &a) &&
                      !hpclang_object_create_character('B', &b) &&
                      !hpclang_port_backup_create(1, key, length, a);
        /* Checking clean Flash must not revoke the new ERAM allocations. */
        if (!created || hpclang_port2_recover() || hpclang_port_library_replace(1, renamed)) {
            hpclang_object_release(a);
            hpclang_object_release(b);
            return 0x50 + (unsigned)errno;
        }
        saved = hpclang_port_library_get(1, 123);
        int valid = saved && matches_encoding(saved, 1);
        hpclang_object_release(saved);
        valid = valid && !hpclang_port_backup_remove(1, key, length) &&
                !hpclang_port_backup_create(1, key, length, a) &&
                !hpclang_port_library_remove(1, 123) && !hpclang_port_library_create(1, source) &&
                !hpclang_port_backup_replace(1, key, length, b);
        hpclang_object_release(a);
        hpclang_object_release(b);
        if (!valid)
            return 0x100 + (unsigned)errno;
    }
    saved = hpclang_port_backup_get(1, key, length);
    uint8_t value;
    int valid = saved && !hpclang_object_character_value(saved, &value) && value == 'B';
    hpclang_object_release(saved);
    return valid ? 0 : 0x4a;
}

/* Library 0x6ec, title X, with an empty native configuration program. */
static int check_port1_config_library(unsigned phase)
{
    static const uint8_t config[] = {0x40, 0x2b, 0x00, 0x03, 0x00, 0x01, 0x58, 0x01, 0xec,
                                     0x06, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x05,
                                     0x00, 0xd0, 0xd9, 0x02, 0x2b, 0x31, 0xa0, 0x44, 0x06};
    struct hpclang_object *library = hpclang_port_library_import(config, 53);
    int valid = library && (phase || !hpclang_port_library_create(1, library)) &&
                !hpclang_port_library_replace(1, library);
    hpclang_object_release(library);
    library = hpclang_port_library_get(1, 0x6ec);
    uint8_t bytes[sizeof config];
    valid = valid && hpclang_port_library_export(library, bytes, sizeof bytes) == 53 &&
            !memcmp(bytes, config, sizeof config);
    hpclang_object_release(library);
    return valid;
}

/* Library 0x6ed has a nonempty configuration program containing a character, a real and a complex
 * literal. */
static int check_port0_program_reinstall(void)
{
    static const uint8_t config[] = {
        0x40, 0x2b, 0x10, 0x07, 0x00, 0x01, 0x58, 0x01, 0xed, 0x06, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x05, 0x00, 0xd0, 0xd9, 0x02, 0xbf, 0x29, 0x10, 0x34, 0x93, 0x02, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x77, 0x29, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xb0, 0x12, 0x03, 0x2e, 0xc1};
    uint8_t file[8 + sizeof config] = "HPHP49-C";
    memcpy(file + 8, config, sizeof config);
    struct hpclang_object *library = hpclang_port_library_import_file(file, sizeof file);
    int valid = library && !hpclang_port_library_create(0, library) &&
                !hpclang_port_library_replace(0, library);
    hpclang_object_release(library);
    library = hpclang_port_library_get(0, 0x6ed);
    uint8_t bytes[sizeof file];
    valid = valid &&
            hpclang_port_library_export_file(library, bytes, sizeof bytes) == sizeof file &&
            !memcmp(bytes, file, sizeof file);
    hpclang_object_release(library);
    /* Same ID and program, title Y with its independently encoded CRC. */
    file[8 + 6] = 'Y';
    file[sizeof file - 2] = 0x92;
    file[sizeof file - 1] = 0xc4;
    library = hpclang_port_library_import_file(file, sizeof file);
    valid = valid && library && !hpclang_port_library_replace(0, library);
    hpclang_object_release(library);
    library = hpclang_port_library_get(0, 0x6ed);
    valid = valid && library &&
            hpclang_port_library_export_file(library, bytes, sizeof bytes) == sizeof file &&
            !memcmp(bytes, file, sizeof file) && !hpclang_port_library_remove(0, 0x6ed);
    hpclang_object_release(library);
    return valid;
}

static int pointer_nibble(void *context, uint32_t offset, uint8_t *value)
{
    const uint32_t *words = context;
    if (offset >= 15)
        return 0;
    *value = (words[offset / 5] >> (4 * (offset % 5))) & 15;
    return 1;
}

/* A saved subdirectory with one unnamed child. Its chain points ten nibbles
 * past the offset field to the name; the ACPTR value starts at nibble 20. */
static int directory_pointer_nibble(void *context, uint32_t offset, uint8_t *value)
{
    static const uint32_t header[] = {0x2a96, 0x7ffu | (10u << 12), 0, 0};
    if (offset >= 20)
        return pointer_nibble(context, offset - 20, value);
    *value = (header[offset / 5] >> (4 * (offset % 5))) & 15u;
    return 1;
}

/* The array extent is readable even though the reference walker cannot
 * inspect its compact directory element type. */
static int directory_array_nibble(void *context, uint32_t offset, uint8_t *value)
{
    (void)context;
    static const uint32_t words[] = {0x29e8, 20, 0x2a96, 1, 0};
    if (offset >= 25)
        return 0;
    *value = (words[offset / 5] >> (4 * (offset % 5))) & 15u;
    return 1;
}

static int append_flash_backup(const struct hpclang_rpl_reader *reader, uint32_t span,
                               const char *name)
{
    uint8_t *packed = NULL;
    uint32_t bytes;
    int valid = !hpclang_rpl_flash_encode_backup(reader, 0, span, (const uint8_t *)name,
                                                 strlen(name), &packed, &bytes) &&
                !hpclang_stock_flash_create_backup(packed, bytes);
    free(packed);
    return valid;
}

static void put_nibbles(uint8_t *data, unsigned at, uint32_t value, unsigned count)
{
    for (unsigned i = 0; i < count; ++i, ++at, value >>= 4) {
        unsigned shift = 4 * (at % 2);
        data[at / 2] = (uint8_t)((data[at / 2] & ~(15u << shift)) | ((value & 15u) << shift));
    }
}

/* DOCOL, ACPTR to the current ERAM record, SEMI. */
static int append_library_reference(unsigned port, uint32_t target, unsigned export_offset)
{
    uint8_t config[42] = {0x40, 0x2b, 0xf0, 0x03, 0x00, 0x01, 0x58, 0x01, 0xee, 0x06, 0x00, 0x00,
                          0x00, 0x00, 0x00, 0x00, 0x00, 0x05, 0x00, 0xd0, 0xd9, 0x02, 0xaa, 0x2b,
                          0x00, 0x00, 0x00, 0x00, 0x00, 0xb0, 0x12, 0x03, 0x00, 0x00};
    /* Keep each fixture independently identifiable in the native catalogs. */
    static const uint8_t ids[] = {0xef, 0xeb, 0xee};
    config[8] = ids[port];
    put_nibbles(config, 49, target, 5);
    unsigned span = 68;
    if (export_offset) {
        span = 83;
        config[8] = export_offset == 39 ? 0xea : 0xe9;
        put_nibbles(config, 5, span - 5, 5);
        put_nibbles(config, 29, 64 - 29, 5);
        put_nibbles(config, 34, 0, 5);
        put_nibbles(config, 64, 0x2a4e, 5);
        put_nibbles(config, 69, 10, 5);
        put_nibbles(config, 74, export_offset - 74u, 5);
    }
    uint32_t crc = 0;
    for (unsigned n = 5; n < span - 4; ++n) {
        unsigned digit = config[n / 2] >> (4 * (n % 2));
        crc = (crc >> 4) ^ (((crc ^ digit) & 15) * 0x1081);
    }
    put_nibbles(config, span - 4, crc, 4);
    struct hpclang_object *library = hpclang_port_library_import(config, span);
    int valid = library && !hpclang_port_library_create(port, library);
    hpclang_object_release(library);
    return valid;
}

enum reference_fixture
{
    ERAM_BACKUP,
    FLASH_BACKUP,
    FLASH_CONFIG,
    PORT0_CONFIG,
    PORT1_CONFIG,
    PORT0_EXPORT,
    PORT0_POINTER_EXPORT
};

/* Seed an actual banked pointer in the emulator's native backup chain. */
static int append_port1_reference(const uint8_t *name, uint32_t length,
                                  enum reference_fixture fixture)
{
    struct hpclang_rpl_mutation_io io;
    uint32_t limit;
    if (!hpclang_rpl_stock_port1_mutation_io(&io, &limit))
        return 0;
    struct hpclang_rpl_reader reader = {io.read_nibble, io.context};
    struct hpclang_rpl_port_cursor cursor = {.end = limit};
    struct hpclang_rpl_port_entry entry;
    while (hpclang_rpl_port_next(&reader, &cursor, &entry) == 1) {
        if (entry.prologue != 0x2b62 || entry.name_length != length ||
            memcmp(entry.name, name, length))
            continue;
        uint32_t words[] = {0x2baa, 0x40000 + entry.value_address, 0};
        struct hpclang_rpl_reader pointer = {pointer_nibble, words};
        if (fixture == FLASH_CONFIG || fixture == PORT0_CONFIG || fixture == PORT0_EXPORT ||
            fixture == PORT0_POINTER_EXPORT)
            return append_library_reference(fixture == FLASH_CONFIG ? 2 : 0, words[1],
                                            fixture == PORT0_POINTER_EXPORT ? 44
                                            : fixture == PORT0_EXPORT       ? 39
                                                                            : 0);
        if (fixture == FLASH_BACKUP) {
            const struct hpclang_rpl_reader array = {directory_array_nibble, NULL};
            pointer.read_nibble = directory_pointer_nibble;
            return append_flash_backup(&array, 25, "HPCARR") &&
                   append_flash_backup(&pointer, 35, "HPCREF");
        }
        uint8_t *packed = NULL;
        uint32_t span;
        int valid = !hpclang_rpl_backup_encode(&pointer, 0, 15, (const uint8_t *)"HPCREF", 6,
                                               &packed, &span) &&
                    !hpclang_rpl_port1_create_backup(&io, limit, packed, span);
        free(packed);
        return valid;
    }
    return 0;
}

static int check_port1_reference(void)
{
    static const uint8_t name[] = "HPCTGT";
    const uint32_t length = sizeof name - 1;
    struct hpclang_object *old = NULL, *changed = NULL;
    int valid = !hpclang_object_create_character('A', &old) &&
                !hpclang_object_create_character('B', &changed) &&
                !hpclang_port_backup_create(1, name, length, old) &&
                append_port1_reference(name, length, FLASH_BACKUP) &&
                hpclang_port_backup_replace(1, name, length, changed) == -1 && errno == EBUSY &&
                hpclang_port_backup_remove(1, name, length) == -1 && errno == EBUSY &&
                !hpclang_port_backup_remove(2, (const uint8_t *)"HPCREF", 6) &&
                !hpclang_port_backup_remove(2, (const uint8_t *)"HPCARR", 6) &&
                append_port1_reference(name, length, ERAM_BACKUP) &&
                hpclang_port_backup_replace(1, name, length, changed) == -1 && errno == EBUSY &&
                hpclang_port_backup_remove(1, name, length) == -1 && errno == EBUSY;
    hpclang_object_release(old);
    hpclang_object_release(changed);
    struct hpclang_object *saved = hpclang_port_backup_get(1, name, length);
    uint8_t value;
    valid = valid && saved && !hpclang_object_character_value(saved, &value) && value == 'A';
    hpclang_object_release(saved);
    return valid;
}

static int check_library_reference(enum reference_fixture fixture)
{
    const uint8_t *name = (const uint8_t *)(fixture == FLASH_CONFIG           ? "HPCCFG"
                                            : fixture == PORT0_POINTER_EXPORT ? "HPCPTR"
                                            : fixture == PORT0_EXPORT         ? "HPCEXP"
                                            : fixture == PORT0_CONFIG         ? "HPCCF0"
                                                                              : "HPCCF1");
    if (fixture == PORT1_CONFIG) {
        /* Install the 68-nibble library first so the later backup can be
         * removed without relocating the configuration program itself. */
        int at = hpclang_port1_append_offset();
        if (at < 0 || !append_library_reference(1, 0x40000u + (unsigned)at + 68u, 0))
            return 0;
    }
    struct hpclang_object *old = NULL, *changed = NULL;
    int valid = !hpclang_object_create_character('A', &old) &&
                !hpclang_object_create_character('B', &changed) &&
                !hpclang_port_backup_create(1, name, 6, old) &&
                (fixture == PORT1_CONFIG || append_port1_reference(name, 6, fixture)) &&
                hpclang_port_backup_replace(1, name, 6, changed) == -1 && errno == EBUSY &&
                hpclang_port_backup_remove(1, name, 6) == -1 && errno == EBUSY;
    struct hpclang_object *saved = hpclang_port_backup_get(1, name, 6);
    uint8_t value;
    valid = valid && saved && !hpclang_object_character_value(saved, &value) && value == 'A';
    hpclang_object_release(saved);
    hpclang_object_release(changed);
    hpclang_object_release(old);
    return valid;
}

static void hold(void)
{
    for (volatile unsigned n = 12000000; n; --n)
        __asm__ volatile("nop");
}

static int check_inventory(int launcher_state)
{
    int count = hpclang_library_list(NULL, 0);
    if (count <= 0)
        return 0;
    struct hpclang_library_info *entries = malloc((unsigned)count * sizeof(*entries));
    if (!entries)
        return 0;
    int valid = hpclang_library_list(entries, (unsigned)count) == count;
    int found = 0;
    for (int i = 0; valid && i < count; i++) {
        valid = (!i || entries[i - 1].number < entries[i].number) && entries[i].number != 123;
        if (entries[i].number == 275)
            found = entries[i].flags == launcher_state;
    }
    free(entries);
    return valid && found;
}

/* Exercise the public entry on the genuine library installed by Stock.
 * Restore its initial HOME state before the next launcher invocation. */
static int check_hp48_attachment(int original)
{
    if (hpclang_port_library_is_registered(0, 275) != 1)
        return 0;
    int attached = original & HPCLANG_LIBRARY_HOME_ATTACHED;
    if (attached && hpclang_port_library_detach(0, 275))
        return 0;
    if (hpclang_port_library_detach(0, 275) != -1 || errno != ENOENT ||
        hpclang_library_query(275) != HPCLANG_LIBRARY_REGISTERED ||
        hpclang_port_library_attach(0, 275) ||
        hpclang_library_query(275) !=
            (HPCLANG_LIBRARY_REGISTERED | HPCLANG_LIBRARY_HOME_ATTACHED) ||
        hpclang_port_library_attach(0, 275) != -1 || errno != EEXIST)
        return 0;
    return attached || !hpclang_port_library_detach(0, 275);
}

int main(void)
{
    struct hpclang_object *source = NULL, *renamed = NULL, *copy = NULL, *witness = NULL;
    struct hpclang_object_store *home = NULL;
    unsigned failure = 1, phase = 0;
    failure = 0x40;
    int launcher_state = hpclang_library_query(275);
    if (launcher_state < 0 || !(launcher_state & HPCLANG_LIBRARY_REGISTERED))
        goto done;
    if (hpclang_device_info()->model == HPCLANG_MODEL_HP48GII &&
        !check_hp48_attachment(launcher_state))
        goto done;
    failure = 1;
    source = hpclang_port_library_import(encoding, 43);
    int number = hpclang_port_library_number(source);
    renamed = hpclang_port_library_import(renamed_encoding, 55);
    if (number != 123 || !renamed)
        goto done;
    for (uint32_t port = 0; port < 3; ++port) {
        failure = 1 + 16 * port;
        struct hpclang_port_info info = {.size = sizeof info, .version = HPCLANG_PORT_INFO_VERSION};
        if (hpclang_port_query(port, &info))
            goto done;
        if (port && info.medium == HPCLANG_PORT_ABSENT)
            continue;
        if (!(info.available & HPCLANG_PORT_CREATE_LIBRARY) ||
            (port == 1 && !(info.available & HPCLANG_PORT_EDIT_NEW_RECORDS)))
            goto done;
        failure = 2 + 16 * port;
        copy = hpclang_port_library_get(port, (uint32_t)number);
        if (!copy && errno != ENOENT)
            goto done;
        if (!port) {
            if (copy)
                phase = matches_encoding(copy, 1) ? 2 : 1;
            else {
                home = hpclang_object_store_home();
                if (!home)
                    goto done;
                if (!hpclang_object_store_get(home, (const uint8_t *)"HPCWIT", 6, &witness)) {
                    if (!matches_encoding(witness, 1))
                        goto done;
                    phase = 3;
                    hpclang_object_release(witness);
                    witness = NULL;
                } else if (errno != ENOENT)
                    goto done;
            }
        }
        int expect_renamed = phase >= 2 && port != 1;
        if (!phase) {
            if (port == 1 && (hpclang_port_library_replace(1, source) != -1 || errno != ENOENT ||
                              hpclang_port_library_remove(1, 123) != -1 || errno != ENOENT))
                goto done;
            int before = port == 1 ? hpclang_port1_append_offset() : 0;
            if (before < 0 || copy || hpclang_port_library_create(port, source))
                goto done;
            if (port == 1 && hpclang_port1_append_offset() !=
                                 before + hpclang_port_library_export(source, NULL, 0))
                goto done;
            failure = 0x41 + port;
            if (hpclang_library_query(123) != 0 ||
                (port < 2 && hpclang_port_library_is_registered(port, 123) != 0))
                goto done;
            copy = hpclang_port_library_get(port, 123);
        } else {
            failure = 3 + 16 * port;
            if (!home)
                home = hpclang_object_store_home();
            const uint8_t *key = (const uint8_t *)(port == 2 ? "HPCWIT2"
                                                   : port    ? "HPCWIT1"
                                                             : "HPCWIT");
            if (!home || hpclang_object_store_get(home, key, port ? 7 : 6, &witness) ||
                !matches_encoding(witness, expect_renamed))
                goto done;
        }
        failure = 4 + 16 * port;
        if (phase == 3 && port != 1) {
            if (copy || hpclang_port_library_remove(port, 123) != -1 || errno != ENOENT)
                goto done;
            hpclang_object_release(witness);
            witness = NULL;
            continue;
        }
        if (!matches_encoding(copy, expect_renamed))
            goto done;
        failure = 5 + 16 * port;
        if (hpclang_port_library_create(port, source) != -1 || errno != EEXIST)
            goto done;
        if (port == 1) {
            failure = check_port1_edits(phase, source, renamed);
            if (failure)
                goto done;
            failure = 5 + 16 * port;
        }
        if (port == 1 && phase <= 1 && !check_port1_config_library(phase))
            goto done;
        if (phase == 1 && port == 1) {
            failure = 0x48;
            if (!check_port1_reference() || !check_library_reference(FLASH_CONFIG))
                goto done;
            failure = 5 + 16 * port;
            if (hpclang_port_library_replace(1, source) ||
                hpclang_port_library_remove(1, 275) != -1 || errno != EBUSY ||
                hpclang_port_library_replace(1, renamed) != -1 ||
                (errno != EBUSY && errno != ENOTSUP))
                goto done;
            hpclang_object_release(copy);
            copy = hpclang_port_library_get(1, 123);
            if (!matches_encoding(copy, 0))
                goto done;
        }
        if (phase == 1 && (port == 0 || port == 2)) {
            failure = 0x46;
            int replaced = (info.available & HPCLANG_PORT_REPLACE_LIBRARY) &&
                           (port != 2 || !hpclang_port_library_replace(port, source)) &&
                           !hpclang_port_library_replace(port, renamed);
            hpclang_object_release(copy);
            copy = replaced ? hpclang_port_library_get(port, 123) : NULL;
            replaced = replaced && matches_encoding(copy, 1);
            if (!replaced)
                goto done;
        }
        if (phase == 3 && port == 1) {
            failure = 0x49;
            if (!check_library_reference(PORT0_CONFIG) || !check_library_reference(PORT1_CONFIG) ||
                !check_library_reference(PORT0_EXPORT) ||
                !check_library_reference(PORT0_POINTER_EXPORT))
                goto done;
        }
        if (phase == 2 && port != 1) {
            failure = 0x47;
            if (!(info.available & HPCLANG_PORT_REMOVE_LIBRARY) ||
                hpclang_port_library_remove(port, 275) != -1 || errno != EBUSY ||
                hpclang_port_library_remove(port, 123) ||
                (port == 0 && !check_port0_program_reinstall()))
                goto done;
        }
        hpclang_object_release(copy);
        copy = NULL;
        hpclang_object_release(witness);
        witness = NULL;
    }
    failure = 0x45;
    if (!check_inventory(launcher_state))
        goto done;
    hpclang_e2e_result = 0x4f53d000u | phase;
    hold();
    failure = 0;
done:
    hpclang_object_release(renamed);
    hpclang_object_release(source);
    hpclang_object_release(copy);
    hpclang_object_release(witness);
    hpclang_object_store_close(home);
    hpclang_e2e_result = failure ? 0x46410000u | failure : 0x50415353;
    if (failure)
        for (;;)
            __asm__ volatile("nop");
    hold();
    return 0;
}
