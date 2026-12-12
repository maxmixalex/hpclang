/* Original-ROM test only. The harness supplies three small HPHP49-C files
 * in a single binary string. No application code invokes their CONFIG words. */
#include "library.h"
#include <hpclang/object.h>
#include <hpclang/port.h>
#include <errno.h>
#include <string.h>

static int check_message_library(void)
{
    uint8_t data[sizeof library_file];
    struct hpclang_object *copy = hpclang_port_library_get(0, LIBRARY_NUMBER);
    int valid = copy && hpclang_port_library_export_file(copy, data, sizeof data) == sizeof data &&
                !memcmp(data, library_file, sizeof data);
    hpclang_object_release(copy);
    return valid;
}

static const char *edit_older_backup(void)
{
    static const uint8_t name[] = "OLDNOTE";
    const char *error = "Setup failed";
    struct hpclang_object *small = NULL, *large = NULL, *readback = NULL;
    struct hpclang_object *library =
        hpclang_port_library_import_file(library_file, sizeof library_file);
    uint8_t text[8];
    if (!library || hpclang_object_create_string((const uint8_t *)"A", 1, &small) ||
        hpclang_object_create_string((const uint8_t *)"notebook", 8, &large) ||
        hpclang_port_backup_create(0, name, 7, small) || hpclang_port_library_create(0, library))
        goto done;
    error = "Registration failed";
    if (hpclang_port_library_register(0, LIBRARY_NUMBER))
        goto done;
    error = "Active library moved";
    if (hpclang_port_backup_remove(0, name, 7) != -1 || errno != EBUSY ||
        hpclang_port_backup_replace(0, name, 7, large) != -1 || errno != EBUSY ||
        !check_message_library())
        goto done;
    error = "Unregister failed";
    if (hpclang_port_library_unregister(0, LIBRARY_NUMBER))
        goto done;
    error = "Grow failed";
    if (hpclang_port_backup_replace(0, name, 7, large) || !check_message_library())
        goto done;
    error = "Backup changed";
    readback = hpclang_port_backup_get(0, name, 7);
    if (!readback || hpclang_object_string_copy(readback, text, sizeof text) ||
        memcmp(text, "notebook", sizeof text))
        goto done;
    error = "Shrink failed";
    if (hpclang_port_backup_replace(0, name, 7, small) || !check_message_library())
        goto done;
    error = "Remove failed";
    if (hpclang_port_backup_remove(0, name, 7) || !check_message_library() ||
        hpclang_port_library_remove(0, LIBRARY_NUMBER))
        goto done;
    error = NULL;
done:
    hpclang_object_release(small);
    hpclang_object_release(large);
    hpclang_object_release(readback);
    hpclang_object_release(library);
    return error;
}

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
    if (!active) {
        const char *error = edit_older_backup();
        if (error)
            return error;
    }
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
