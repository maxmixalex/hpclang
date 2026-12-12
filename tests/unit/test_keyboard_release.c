#include <assert.h>
#include <errno.h>
#include <hpclang/device.h>
#include <hpclang/keyboard.h>
#include <hpclang/time.h>

static uint64_t now;
static unsigned samples;
static uint64_t held, bounce;
static int fail_clock;

const struct hpclang_device_info *hpclang_device_info(void)
{
    static const struct hpclang_device_info device = {.model = HPCLANG_MODEL_HP50G};
    return &device;
}

void hpclang_keyboard_read(struct hpclang_keyboard_state *state)
{
    assert(++samples < 100);
    state->bits = held;
    if (bounce && now == bounce)
        state->bits |= UINT64_C(1) << HPCLANG_KEYBOARD_GPF6;
}

uint64_t hpclang_time_monotonic_us(void)
{
    return now;
}

int hpclang_time_read_us(uint64_t *us)
{
    if (fail_clock) {
        errno = EIO;
        return -1;
    }
    *us = now;
    return 0;
}

void hpclang_delay_us(uint64_t us)
{
    assert(us > 0 && us <= 1000);
    now += us;
}

int main(void)
{
    /* Instant checks work even without a running clock. */
    fail_clock = 1;
    assert(!hpclang_keyboard_wait_release(0) && samples == 1);
    held = UINT64_C(1) << HPCLANG_KEYBOARD_ON;
    assert(hpclang_keyboard_wait_release(0) == -1 && errno == ETIMEDOUT && samples == 2);
    assert(hpclang_keyboard_wait_release(10000) == -1 && errno == EIO && now == 0);
    fail_clock = 0;
    assert(hpclang_keyboard_wait_release(2500) == -1 && errno == ETIMEDOUT && now == 2500);

    /* A late modifier press restarts the default 20 ms release interval. */
    held = 0;
    bounce = now + 17000;
    assert(!hpclang_keyboard_wait_release(40000) && now == bounce + 21000);
    bounce = 0;

    /* A release wait must not consume an event from an existing session. */
    hpclang_keyboard_events_set_timing(2000, 0, 0);
    held = 1;
    hpclang_keyboard_events_reset();
    struct hpclang_keyboard_event key;
    held = 0;
    assert(!hpclang_keyboard_event_poll(&key));
    uint64_t start = now;
    assert(!hpclang_keyboard_wait_release(2000) && now == start + 2000);
    assert(hpclang_keyboard_event_poll(&key) == 1 && key.type == HPCLANG_KEYBOARD_EVENT_UP &&
           key.scan_code == 0);
    held = 1;
    assert(hpclang_keyboard_wait_release(500) == -1 && errno == ETIMEDOUT);
    held = 0;
    hpclang_keyboard_events_set_timing(0, 0, 0);
    start = now;
    assert(!hpclang_keyboard_wait_release(1) && now == start);
    return 0;
}
