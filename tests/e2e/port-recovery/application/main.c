/* Exercise only the installed SDK's public API. A second launch replaces the
 * same backup. The test verifies both versions from the original OS. */
#include <errno.h>
#include <hpclang/port.h>
#include <string.h>

int main(void)
{
    static const uint8_t name[] = "HPCNOTE";
    static uint8_t text[1024];
    if (hpclang_port2_enroll() && errno != EEXIST)
        return 100 + errno;
    struct hpclang_object *old = hpclang_port_backup_get(2, name, sizeof name - 1);
    if (!old && errno != ENOENT)
        return 200 + errno;
    int replace = old != NULL;
    if (old)
        hpclang_object_release(old);
    memset(text, replace ? 'B' : 'A', sizeof text);
    struct hpclang_object *snapshot = NULL;
    if (hpclang_object_create_string(text, sizeof text, &snapshot))
        return 300 + errno;
    /* A Port 1 resident launcher owns the mapping. An ordinary launcher
     * can also check RAM editing after the Flash write invalidates its cache. */
    if (!replace) {
        int created = hpclang_port_backup_create(1, name, sizeof name - 1, snapshot);
        int saved = errno;
#ifdef HPCLANG_PORT1_RESIDENT
        if (!created || saved != ENOSYS) {
#else
        if (created) {
#endif
            hpclang_object_release(snapshot);
            return 500 + saved;
        }
    }
    int result = replace ? hpclang_port_backup_replace(2, name, sizeof name - 1, snapshot)
                         : hpclang_port_backup_create(2, name, sizeof name - 1, snapshot);
    int error = result ? 400 + errno : 0;
    hpclang_object_release(snapshot);
#ifndef HPCLANG_PORT1_RESIDENT
    if (!error && !replace && hpclang_port_backup_remove(1, name, sizeof name - 1))
        return 600 + errno;
#endif
    return error;
}
