#include <errno.h>
#include <stdint.h>

#include <hpclang/device.h>
#include <hpclang/keyboard.h>
#include <hpclang/time.h>

#include "keyboard-event-engine.h"
#include "keyboard-key-map.h"

static struct hpclang_keyboard_event_engine event_engine;
static uint32_t debounce_us = 20000u;
static uint32_t repeat_delay_us = 500000u;
static uint32_t repeat_interval_us = 80000u;

void hpclang_keyboard_events_reset(void)
{
    struct hpclang_keyboard_state state;
    hpclang_keyboard_read(&state);
    hpclang_keyboard_event_engine_init(&event_engine, state.bits, hpclang_time_monotonic_us());
    hpclang_keyboard_event_engine_set_timing(&event_engine, debounce_us, repeat_delay_us,
                                             repeat_interval_us);
}

void hpclang_keyboard_events_set_timing(uint32_t new_debounce_us, uint32_t new_repeat_delay_us,
                                        uint32_t new_repeat_interval_us)
{
    debounce_us = new_debounce_us;
    repeat_delay_us = new_repeat_delay_us;
    repeat_interval_us = new_repeat_interval_us;

    if (event_engine.initialized)
        hpclang_keyboard_event_engine_set_timing(&event_engine, debounce_us, repeat_delay_us,
                                                 repeat_interval_us);
}

int hpclang_keyboard_wait_release(uint32_t timeout_us)
{
    uint64_t start, released_at = 0;
    int released = 0;
    if (timeout_us && hpclang_time_read_us(&start))
        return -1;
    for (;;) {
        struct hpclang_keyboard_state state;
        hpclang_keyboard_read(&state);
        if (!timeout_us) {
            if (!state.bits)
                return 0;
            break;
        }
        uint64_t now;
        if (hpclang_time_read_us(&now))
            return -1;
        if (state.bits)
            released = 0;
        else {
            if (!released) {
                released = 1;
                released_at = now;
            }
            if (now - released_at >= debounce_us)
                return 0;
        }
        uint64_t elapsed = now - start;
        if (elapsed >= timeout_us)
            break;
        uint64_t left = timeout_us - elapsed;
        hpclang_delay_us(left < 1000u ? left : 1000u);
    }
    errno = ETIMEDOUT;
    return -1;
}

int hpclang_keyboard_event_poll(struct hpclang_keyboard_event *event)
{
    struct hpclang_keyboard_state state;
    hpclang_keyboard_read(&state);

    uint64_t now_us = hpclang_time_monotonic_us();
    if (!event_engine.initialized) {
        hpclang_keyboard_event_engine_init(&event_engine, state.bits, now_us);
        hpclang_keyboard_event_engine_set_timing(&event_engine, debounce_us, repeat_delay_us,
                                                 repeat_interval_us);
        return 0;
    }

    if (!hpclang_keyboard_event_engine_step(&event_engine, state.bits, now_us, event))
        return 0;

    uint32_t model = hpclang_device_info()->model;
    event->key = hpclang_keyboard_key_from_scan(model, event->scan_code);
    event->modifiers = hpclang_keyboard_modifiers_from_bits(model, event_engine.stable_bits);
    return 1;
}
