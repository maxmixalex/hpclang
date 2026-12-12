#include "view.h"
#include <hpclang/device.h>
#include <hpclang/time.h>
#include <errno.h>
#include <stdlib.h>

extern const struct hpclang_font checklist_font;

enum
{
    ITEM_COUNT = 3
};

static void draw_help(struct hpclang_surface *page, int width, int height, const struct item *items)
{
    char progress[] = "0 / 3";
    for (size_t i = 0; i < ITEM_COUNT; ++i)
        progress[0] += items[i].checked;
    hpclang_surface_fill_rect(page, 0, 0, width, 10, 255);
    hpclang_surface_draw_text(page, &checklist_font, 4, 2, "Checklist", 0);
    hpclang_surface_draw_text(page, &checklist_font, width - 25, 2, progress, 0);
    hpclang_surface_draw_line(page, 0, height - 10, width - 1, height - 10, 255);
    hpclang_surface_draw_text(page, &checklist_font, 3, height - 8, "ENTER mark   2 flip   ON quit",
                              255);
}

static int run(struct hpclang_ui *ui, struct hpclang_ui_surface *renderer,
               const struct hpclang_device_info *device)
{
    struct item items[ITEM_COUNT] = {{7, "Keys", 0}, {17, "Cable", 0}, {41, "Notebook", 0}};
    struct hpclang_text_mode mode;
    if (hpclang_text_mode_init(&mode, device->model))
        return 1;
    const int width = (int)device->display_width;
    const int height = (int)device->display_height;
    const struct hpclang_ui_rect list = {0, 11, width, height - 22};
    hpclang_keyboard_events_reset();
    int changed = 1, publish = 0;
    for (;;) {
        if (changed) {
            if (checklist_view(ui, renderer, list, items, ITEM_COUNT))
                return 1;
            changed = 0;
        }
        int painted = hpclang_ui_surface_render(renderer, ui);
        if (painted < 0)
            return 1;
        if (painted || publish) {
            struct hpclang_surface *page = hpclang_display_surface();
            if (hpclang_ui_surface_copy(renderer, page))
                return 1;
            draw_help(page, width, height, items);
            publish = hpclang_display_present(100000) != 0;
            if (publish && errno != ETIMEDOUT)
                return 1;
        }
        struct hpclang_keyboard_event key;
        int available = hpclang_keyboard_event_poll(&key);
        if (available < 0)
            return 1;
        if (available) {
            struct hpclang_ui_event event;
            int emitted = hpclang_ui_key(ui, &mode, &key, &event);
            if (emitted < 0)
                return 1;
            if (key.type == HPCLANG_KEYBOARD_EVENT_DOWN && key.key == HPCLANG_KEY_ON)
                break;
            // Reverse the three rows without changing their IDs.
            if (key.type == HPCLANG_KEYBOARD_EVENT_DOWN && key.key == HPCLANG_KEY_2) {
                struct item first = items[0];
                items[0] = items[ITEM_COUNT - 1];
                items[ITEM_COUNT - 1] = first;
                changed = 1;
            }
            if (emitted && event.kind == HPCLANG_UI_CHANGE && event.action.type == CHECK_ITEM) {
                for (size_t i = 0; i < ITEM_COUNT; ++i)
                    if (items[i].id == event.action.arg)
                        items[i].checked = (int)event.value;
                changed = 1;
            }
        }
        hpclang_delay_us(20000);
    }
    return hpclang_keyboard_wait_release(2000000) ? 1 : 0;
}

int main(void)
{
    const struct hpclang_device_info *device = hpclang_device_info();
    const struct hpclang_ui_config cfg = {1 + 2 * ITEM_COUNT, 64, 0};
    const size_t size = hpclang_ui_storage_size(cfg);
    void *storage = malloc(size);
    struct hpclang_ui *ui = storage ? hpclang_ui_init(storage, size, cfg) : NULL;
    const struct hpclang_ui_surface_style style = {.font = &checklist_font,
                                                   .foreground = 255,
                                                   .background = 0,
                                                   .disabled = 0,
                                                   .accent = 255,
                                                   .padding_x = 3,
                                                   .padding_y = 2,
                                                   .gap = 2};
    struct hpclang_ui_surface *renderer =
        hpclang_ui_surface_create(device->display_width, device->display_height, 2, &style, 1, 0);
    int status = 1;
    if (ui && renderer && hpclang_display_begin(2) == 0) {
        status = run(ui, renderer, device);
        hpclang_display_end();
    }
    if (ui)
        hpclang_ui_shutdown(ui);
    hpclang_ui_surface_destroy(renderer);
    free(storage);
    return status;
}
