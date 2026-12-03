#include "../../../examples/notebook/app.h"
#include <hpclang/aplet.h>
#include <hpclang/device.h>
#include <hpclang/object-store.h>
#include <hpclang/port.h>
#include <errno.h>
#include <string.h>

volatile uint32_t hpclang_e2e_result;

static void hold(void)
{
    for (volatile uint32_t n = 12000000u; n; --n)
        __asm__ volatile("nop");
}

static int cleanup(void)
{
    if (hpclang_device_capability(HPCLANG_CAPABILITY_APLET_DATA) == HPCLANG_CAPABILITY_SUPPORTED)
        return hpclang_aplet_data_clear();
    struct hpclang_object_store *home = hpclang_object_store_home();
    if (!home)
        return -1;
    int result = hpclang_object_store_remove(home, (const uint8_t *)"HPCNOTE", 7);
    hpclang_object_store_close(home);
    return result;
}

static int backup_cycle(struct notebook *note, unsigned phase, unsigned index)
{
    const char *first = index == 2 ? "First flash backup" : "First saved note";
    const char *second = index == 2 ? "Second flash backup" : "Second saved note";
    struct hpclang_port_info port = {.size = sizeof(port), .version = HPCLANG_PORT_INFO_VERSION};
    if (hpclang_port_query(index, &port))
        return -1;
    if (port.medium == HPCLANG_PORT_ABSENT)
        return -1;
    unsigned required = HPCLANG_PORT_READ_BACKUP | HPCLANG_PORT_CREATE_BACKUP |
                        HPCLANG_PORT_REPLACE_BACKUP | HPCLANG_PORT_REMOVE_BACKUP;
    if ((port.available & required) != required)
        return -1;
    char value[NOTEBOOK_CAPACITY];
    if (phase == 2) {
        if (notebook_backup_load(index, value) || strcmp(value, second) ||
            hpclang_port_backup_remove(index, (const uint8_t *)"HPCNOTE", 7))
            return -1;
        return notebook_backup_load(index, value) == -1 && errno == ENOENT ? 0 : -1;
    }
    if (phase == 1) {
        struct hpclang_ui_event restore = {.kind = HPCLANG_UI_ACTIVATE, .action = {RESTORE, index}};
        if (notebook_update(note, &restore) || strcmp(note->text, first) || notebook_load(value) ||
            strcmp(value, "Second saved note"))
            return -1;
        /* Restore changes the edit buffer, while the primary save survives. */
        struct hpclang_ui_event reload = {.kind = HPCLANG_UI_ACTIVATE, .action = {LOAD, 0}};
        if (notebook_update(note, &reload) || strcmp(note->text, "Second saved note"))
            return -1;
    }
    if (index == 2)
        strcpy(note->text, phase ? second : first);
    struct hpclang_ui_event backup = {.kind = HPCLANG_UI_ACTIVATE, .action = {BACKUP, index}};
    if (notebook_update(note, &backup) || strcmp(note->status, "Backup saved"))
        return -1;
    if (notebook_update(note, &backup) || strcmp(note->status, "Backup saved") ||
        notebook_backup_load(index, value) || strcmp(value, note->text))
        return -1;
    return 0;
}

static int retained_port1_backup(struct notebook *note, unsigned phase)
{
    const char *text = "Port 1 copy";
    char value[NOTEBOOK_CAPACITY];
    if (!phase) {
        const struct hpclang_ui_event restore = {.kind = HPCLANG_UI_ACTIVATE,
                                                 .action = {RESTORE, 1}};
        strcpy(note->text, "Unsaved draft");
        if (notebook_update(note, &restore) || strcmp(note->status, "No backup on this port") ||
            strcmp(note->text, "Unsaved draft"))
            return -1;
    }
    if (phase && (notebook_backup_load(1, value) || strcmp(value, text)))
        return -1;
    if (notebook_backup_save(1, text))
        return -1;
    if (phase == 1) {
        struct hpclang_port_info info = {.size = sizeof info, .version = HPCLANG_PORT_INFO_VERSION};
        if (hpclang_port_query(1, &info))
            return -1;
        if (!(info.available & HPCLANG_PORT_REPLACE_BACKUP)) {
            const struct hpclang_ui_event backup = {.kind = HPCLANG_UI_ACTIVATE,
                                                    .action = {BACKUP, 1}};
            strcpy(note->text, "Changed draft");
            if (notebook_update(note, &backup) || strcmp(note->status, "Backup already exists") ||
                strcmp(note->text, "Changed draft"))
                return -1;
        }
    }
    return notebook_backup_load(1, value) || strcmp(value, text) ? -1 : 0;
}

int main(void)
{
    struct notebook note;
    notebook_init(&note);
    unsigned phase = 0, failure = 1;
    char previous[NOTEBOOK_CAPACITY];
    if (notebook_load(previous)) {
        if (errno != ENOENT)
            goto done;
        strcpy(note.text, "First saved note");
    } else if (!strcmp(previous, "First saved note")) {
        phase = 1;
        strcpy(note.text, "Second saved note");
    } else if (!strcmp(previous, "Second saved note")) {
        phase = 2;
    } else {
        goto done;
    }
    failure = 2;
    if (phase < 2) {
        struct hpclang_ui_event save = {.kind = HPCLANG_UI_ACTIVATE, .action = {SAVE, 0}};
        if (notebook_update(&note, &save) || strcmp(note.status, "Saved; exit normally"))
            goto done;
    }
    failure = 3;
    if (backup_cycle(&note, phase, 0) ||
        (hpclang_device_info()->family == HPCLANG_FAMILY_HP4950 &&
         (retained_port1_backup(&note, phase) || backup_cycle(&note, phase, 2))))
        goto done;
    failure = 4;
    if (notebook_load(previous) ||
        strcmp(previous, phase ? "Second saved note" : "First saved note"))
        goto done;
    if (phase == 2 && cleanup())
        goto done;
    hpclang_e2e_result = UINT32_C(0x4f53b000) | phase;
    hold();
    failure = 0;
done:
    hpclang_e2e_result = failure ? UINT32_C(0x46410000) | failure : UINT32_C(0x50415353);
    if (failure)
        for (;;)
            __asm__ volatile("nop");
    hold();
    return 0;
}
