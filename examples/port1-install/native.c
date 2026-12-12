#include "library.h"

#include <hpclang/object.h>
#include <hpclang/port.h>
#include <errno.h>
#include <string.h>

/* Only resume a partial installation of our exact file on Port 1. A stored
 * object need not be registered, and a catalog ID can name another port. */
static int check_copy(void)
{
    int found = 0;
    for (uint32_t port = 0; port <= 2; ++port) {
        struct hpclang_object *copy = hpclang_port_library_get(port, LIBRARY_NUMBER);
        if (!copy) {
            if (errno != ENOENT)
                return -1;
            continue;
        }
        uint8_t file[sizeof library_file];
        int matches =
            port == 1 &&
            hpclang_port_library_export_file(copy, file, sizeof file) == (int)sizeof file &&
            !memcmp(file, library_file, sizeof file);
        hpclang_object_release(copy);
        if (!matches)
            return -1;
        found = 1;
    }
    return found;
}

static const char *update_library(void)
{
    struct hpclang_port_info info = {.size = sizeof info, .version = HPCLANG_PORT_INFO_VERSION};
#ifdef PORT1_UNINSTALL
    const uint32_t needed =
        HPCLANG_PORT_REMOVE_LIBRARY | HPCLANG_PORT_UNREGISTER_LIBRARY | HPCLANG_PORT_DETACH_LIBRARY;
#else
    const uint32_t needed =
        HPCLANG_PORT_CREATE_LIBRARY | HPCLANG_PORT_REGISTER_LIBRARY | HPCLANG_PORT_ATTACH_LIBRARY;
#endif
    if (hpclang_port_query(1, &info) || (info.available & needed) != needed)
        return "Port 1 unavailable";

    int stored = check_copy();
    int state = hpclang_library_query(LIBRARY_NUMBER);
    if (stored < 0 || state < 0 ||
        (state && (!stored || hpclang_port_library_is_registered(1, LIBRARY_NUMBER) != 1)))
        return "Check library 1023";
#ifdef PORT1_UNINSTALL
    if (!stored)
        return "Already removed";
    if ((state & HPCLANG_LIBRARY_HOME_ATTACHED) && hpclang_port_library_detach(1, LIBRARY_NUMBER))
        return "Still attached";
    if ((state & HPCLANG_LIBRARY_REGISTERED) && hpclang_port_library_unregister(1, LIBRARY_NUMBER))
        return "Still registered";
    if (hpclang_port_library_remove(1, LIBRARY_NUMBER))
        return "Still stored";
    return "Removed";
#else
    if (state & HPCLANG_LIBRARY_HOME_ATTACHED)
        return "Already attached";

    if (!stored) {
        struct hpclang_object *library =
            hpclang_port_library_import_file(library_file, sizeof library_file);
        int created = library && hpclang_port_library_number(library) == LIBRARY_NUMBER &&
                      !hpclang_port_library_create(1, library);
        hpclang_object_release(library);
        if (!created)
            return "Not stored";
    }
    if (!(state & HPCLANG_LIBRARY_REGISTERED) && hpclang_port_library_register(1, LIBRARY_NUMBER))
        return "Stored only";
    if (hpclang_port_library_attach(1, LIBRARY_NUMBER))
        return "Registered only";
    return "Installed";
#endif
}

int main(void)
{
    const char *status = update_library();
    struct hpclang_object *message = NULL;
    if (hpclang_object_create_string((const uint8_t *)status, strlen(status), &message))
        return 1;
    int failed = hpclang_stack_push(message);
    hpclang_object_release(message);
    return failed != 0;
}
