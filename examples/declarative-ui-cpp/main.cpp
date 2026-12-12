#include "app.hpp"
#include <hpclang/ui-surface.hpp>
#include <hpclang/device.h>
#include <hpclang/time.hpp>
#include <cerrno>
#include <cstdlib>

extern "C" const hpclang_font counter_font;

static int run(hpclang_ui *ui, hpclang_ui_surface *renderer,
               const struct hpclang_device_info *device)
{
    hpclang_text_mode mode;
    if (hpclang_text_mode_init(&mode, device->model))
        return 1;
    hpclang_keyboard_events_reset();
    unsigned value = 0;
    bool changed = true, publish = false;
    while (true) {
        if (changed) {
            if (counter_view(ui, renderer,
                             {0, 0, static_cast<int32_t>(device->display_width),
                              static_cast<int32_t>(device->display_height)},
                             value))
                return 1;
            changed = false;
        }
        const int painted = hpclang_ui_surface_render(renderer, ui);
        if (painted < 0)
            return 1;
        publish |= painted > 0;
        if (publish) {
            if (hpclang_ui_surface_copy(renderer, hpclang_display_surface()))
                return 1;
            if (!hpclang_display_present(100000))
                publish = false;
            else if (errno != ETIMEDOUT)
                return 1;
        }
        hpclang_keyboard_event key;
        const int available = hpclang_keyboard_event_poll(&key);
        if (available < 0)
            return 1;
        if (available) {
            hpclang_ui_event event;
            const int emitted = hpclang_ui_key(ui, &mode, &key, &event);
            if (emitted < 0)
                return 1;
            if (key.key == HPCLANG_KEY_ON && key.type == HPCLANG_KEYBOARD_EVENT_DOWN)
                break;
            if (emitted > 0 && event.kind == HPCLANG_UI_ACTIVATE) {
                if (event.action.type == 3)
                    break;
                value = event.action.type == 1 ? value + 1 : 0;
                changed = true;
            }
        }
        hpclang::delay(hpclang::microseconds{20000});
    }
    // Keep the exit key from reaching the calculator's next command.
    return hpclang_keyboard_wait_release(2000000) ? 1 : 0;
}

int main()
{
    const auto *device = hpclang_device_info();
    const hpclang_ui_config capacity{8, 96, 0};
    const auto bytes = hpclang_ui_storage_size(capacity);
    void *storage = std::malloc(bytes);
    auto *ui = storage ? hpclang_ui_init(storage, bytes, capacity) : nullptr;
    // Only the focused button has a visible outline on a two-level display.
    const hpclang_ui_surface_style style{&counter_font, 255, 0, 0, 255, 1, 1, 1, 0, 0, 0};
    hpclang::owned_ui_surface renderer{
        hpclang_ui_surface_create(device->display_width, device->display_height, 2, &style, 1, 0)};
    int result = 1;
    if (ui && renderer && hpclang_display_begin(2) == 0) {
        result = run(ui, renderer.get(), device);
        hpclang_display_end();
    }
    if (ui)
        hpclang_ui_shutdown(ui);
    renderer.reset();
    std::free(storage);
    return result;
}
