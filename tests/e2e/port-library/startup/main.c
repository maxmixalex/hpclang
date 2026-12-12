/* Original-ROM test only. The harness supplies three small HPHP49-C files
 * in a single binary string. No application code invokes their CONFIG words. */
#include <hpclang/object.h>
#include <hpclang/port.h>
#include <errno.h>
#include <string.h>

static int check_port(unsigned port, const uint8_t *file, size_t size, int active)
{
    unsigned id = 1024 + port;
    const int attached = HPCLANG_LIBRARY_REGISTERED | HPCLANG_LIBRARY_HOME_ATTACHED;
    if (hpclang_library_query(id) != (active ? attached : 0))
        return 0;
    if (!active) {
        struct hpclang_object *library = hpclang_port_library_import_file(file, size);
        int created = library && hpclang_port_library_number(library) == (int)id &&
                      !hpclang_port_library_create(port, library);
        hpclang_object_release(library);
        if (!created || hpclang_library_query(id) != 0)
            return 0;
    } else {
        if (port < 2 && hpclang_port_library_is_registered(port, id) != 1)
            return 0;
        errno = 0;
        if (hpclang_port_library_remove(port, id) != -1 || errno != EBUSY)
            return 0;
    }

    uint8_t copy[128];
    struct hpclang_object *stored = hpclang_port_library_get(port, id);
    int matches = stored &&
                  hpclang_port_library_export_file(stored, copy, sizeof copy) == (int)size &&
                  !memcmp(file, copy, size);
    hpclang_object_release(stored);
    return matches;
}

static const char *check_libraries(void)
{
    struct hpclang_object *input = NULL;
    uint8_t bytes[3 * 128];
    size_t length;
    if (hpclang_stack_pop(&input))
        return "Missing input";
    int valid = !hpclang_object_string_size(input, &length) && length && !(length % 3) &&
                length <= sizeof bytes && !hpclang_object_string_copy(input, bytes, sizeof bytes);
    hpclang_object_release(input);
    if (!valid)
        return "Invalid input";
    int active = hpclang_library_query(1024) > 0;
    size_t size = length / 3;
    for (unsigned port = 0; port < 3; ++port)
        if (!check_port(port, bytes + port * size, size, active))
            return (const char *[]){"Port 0 failed", "Port 1 failed", "Port 2 failed"}[port];
    return active ? "Active" : "Stored";
}

int main(void)
{
    const char *status = check_libraries();
    struct hpclang_object *message = NULL;
    if (hpclang_object_create_string((const uint8_t *)status, strlen(status), &message))
        return 1;
    int failed = hpclang_stack_push(message);
    hpclang_object_release(message);
    return failed != 0;
}
