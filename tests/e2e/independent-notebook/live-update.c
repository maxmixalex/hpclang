#include "app.h"
#include <hpclang/display.h>
#include <hpclang/keyboard.h>
#include <hpclang/port.h>
#include <stdlib.h>

/* Only the live-editor fixture redirects the main loop's update call here. */
int notebook_live_update(struct notebook *note, const struct hpclang_ui_event *event)
{
    static int resumed;
    int result = notebook_update(note, event);
    if (!resumed && event->action.type == EDIT && event->kind == HPCLANG_UI_CHANGE) {
        struct hpclang_port_info info = {.size = sizeof(info),
                                         .version = HPCLANG_PORT_INFO_VERSION};
        if (hpclang_port_query(1, &info) || !(info.available & HPCLANG_PORT_READ_BACKUP) ||
            (info.available & (HPCLANG_PORT_CREATE_BACKUP | HPCLANG_PORT_REPLACE_BACKUP |
                               HPCLANG_PORT_REMOVE_BACKUP | HPCLANG_PORT_EDIT_NEW_RECORDS |
                               HPCLANG_PORT_CREATE_LIBRARY | HPCLANG_PORT_REPLACE_LIBRARY |
                               HPCLANG_PORT_REMOVE_LIBRARY)))
            exit(1);
        resumed = 1;
        hpclang_display_end();
        typedef void (*yield_fn)(void *);
        void *control = *(void *volatile *)0x01100010;
        ((yield_fn)0x0121f804)(control);
        if (hpclang_display_begin(2))
            exit(1);
        hpclang_keyboard_events_reset();
    }
    return result;
}
