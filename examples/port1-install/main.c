#include <hpclang/object.h>
#include <hpclang/port.h>
#include <errno.h>
#include <stdint.h>
#include <string.h>

enum
{
    LIBRARY_NUMBER = 1023
};

/* Complete HPHP49-C transfer file. Library X has one message, no commands
 * and no configuration program. The UserRPL wrapper uses the same number. */
static const uint8_t library_file[] = {
    0x48, 0x50, 0x48, 0x50, 0x34, 0x39, 0x2d, 0x43, 0x40, 0x2b, 0x20, 0x07, 0x00, 0x01,
    0x58, 0x01, 0xff, 0x03, 0x00, 0x00, 0x0f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80,
    0x9e, 0x02, 0x47, 0x00, 0xc0, 0xa2, 0x02, 0x01, 0x00, 0x10, 0x00, 0x00, 0x33, 0x00,
    0x80, 0x06, 0x37, 0xc6, 0x16, 0xe6, 0x76, 0x06, 0xc2, 0x96, 0x26, 0x26, 0x17, 0x26,
    0x97, 0x07, 0xd2, 0x56, 0x36, 0x37, 0x17, 0x76, 0x56, 0xb6, 0xea, 0x0d,
};

static int wrapper_present(void)
{
    static const char marker[] = "HPCP1";
    uint8_t bytes[sizeof marker - 1];
    struct hpclang_object *flag = NULL, *label = NULL;
    double value;
    size_t length;
    int valid = hpclang_stack_peek(1, &flag) == 0 && hpclang_object_real_f64(flag, &value) == 0 &&
                value == 0.0 && hpclang_stack_peek(2, &label) == 0 &&
                hpclang_object_string_size(label, &length) == 0 && length == sizeof bytes &&
                hpclang_object_string_copy(label, bytes, sizeof bytes) == 0 &&
                memcmp(bytes, marker, sizeof bytes) == 0;
    hpclang_object_release(label);
    hpclang_object_release(flag);
    return valid;
}

static int number_available(void)
{
    if (hpclang_library_query(LIBRARY_NUMBER) != 0)
        return 0;

    /* Stored copies may be absent from both the catalog and HOME. */
    for (uint32_t port = 0; port <= 2; ++port) {
        struct hpclang_object *existing = hpclang_port_library_get(port, LIBRARY_NUMBER);
        if (existing) {
            hpclang_object_release(existing);
            return 0;
        }
        if (errno != ENOENT)
            return 0;
    }
    return 1;
}

int main(void)
{
    if (!wrapper_present() || !number_available())
        return 1;

    struct hpclang_object *library =
        hpclang_port_library_import_file(library_file, sizeof library_file);
    struct hpclang_object *ready = NULL;
    /* Set the flag last. If either replacement fails, the wrapper consumes
     * its original zero and drops the marker or the prepared library. */
    int prepared = library && hpclang_port_library_number(library) == LIBRARY_NUMBER &&
                   hpclang_object_create_real_f64(1.0, &ready) == 0 &&
                   hpclang_stack_replace(2, library) == 0 && hpclang_stack_replace(1, ready) == 0;
    hpclang_object_release(ready);
    hpclang_object_release(library);
    return prepared ? 0 : 1;
}
