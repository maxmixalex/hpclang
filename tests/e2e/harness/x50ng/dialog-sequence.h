#ifndef HPCLANG_DIALOG_SEQUENCE_H
#define HPCLANG_DIALOG_SEQUENCE_H

#include <stdio.h>
#include <stdlib.h>
#include "emulator_api.h"
#include "hdw.h"
#include "timer.h"
#include "event-queue.h"
#include "view-tap.h"
#include "lcd-quiescence.h"
#include "s3c2410/s3c2410_lcd.h"

struct hpclang_dialog_event
{
    hdw_t *hdw;
    int lcd_height;
    void (*fail)(void *, const char *);
    void *context;
    int key;
    int seek;
    struct hpclang_view_tap tap;
    unsigned char pattern[131 * 80];
};

/* Scrolling changes the row of a focused button. Match its complete label and
 * outline wherever the application displays them. */
static int hpclang_focus_visible(const struct hpclang_dialog_event *event)
{
    for (int top = 0; top + 6 <= event->lcd_height; ++top) {
        int i;
        for (i = 0; i < 6 * 131; ++i) {
            int level = s3c2410_get_pixel_color(event->hdw->s3c2410_lcd, i % 131, top + i / 131);
            if (level < 0 || level > 15 || event->pattern[i] != 255 - 17 * level)
                break;
        }
        if (i == 6 * 131)
            return 1;
    }
    return 0;
}

static int64_t hpclang_dismiss_dialog(void *arg)
{
    struct hpclang_dialog_event *event = arg;
    int nonblank = 0;
    int matches = 1;
    uint64_t frame = UINT64_C(1469598103934665603);
    if (event->seek) {
        matches = hpclang_focus_visible(event);
        hpclang_lcd_measure(event->hdw, 131, event->lcd_height, &nonblank);
    } else {
        for (int y = 0; y < event->lcd_height; ++y)
            for (int x = 0; x < 131; ++x) {
                unsigned char expected = event->pattern[y * 131 + x];
                if (expected == 128)
                    continue;
                int level = s3c2410_get_pixel_color(event->hdw->s3c2410_lcd, x, y);
                if (level < 0 || level > 15 || expected != 255 - 17 * level)
                    matches = 0;
                nonblank |= level > 0;
                frame ^= (uint8_t)level;
                frame *= UINT64_C(1099511628211);
            }
    }
    int ready = emulator_key_ready(event->key);
    int sampled = emulator_key_observed(event->key) != 0;
    int released = !is_key_pressed(event->key);
    int64_t now = timer_get_clock();
    int step = event->seek ? hpclang_focus_tap_step(&event->tap, now, matches, nonblank, ready,
                                                    sampled, released)
                           : hpclang_view_tap_step(&event->tap, now, frame, nonblank, matches,
                                                   ready, sampled, released);
    if (step == HPCLANG_VIEW_DOWN)
        press_key(event->key);
    else if (step == HPCLANG_VIEW_UP)
        release_key(event->key);
    if (step < 0) {
        release_key(event->key);
        event->fail(event->context, event->tap.failure);
    }
    if (step < 0 || step == HPCLANG_VIEW_DONE) {
        free(event);
        return step < 0 ? -1 : 0;
    }
    return 50000LL;
}

static inline int hpclang_dialog_add(struct hpclang_event_queue *queue, hdw_t *hdw, int height,
                                     int key, int64_t us, const char *pattern, int seek,
                                     void (*fail)(void *, const char *), void *context)
{
    if (height != 64 && height != 80)
        return 0;
    struct hpclang_dialog_event *event = calloc(1, sizeof(*event));
    if (!event)
        return 0;
    event->hdw = hdw;
    event->lcd_height = height;
    event->fail = fail;
    event->context = context;
    event->key = key;
    event->seek = seek;
    FILE *file = fopen(pattern, "rb");
    int width, pattern_height, maximum;
    int expected_height = seek ? 6 : event->lcd_height;
    size_t size = (size_t)131 * expected_height;
    int valid = file && fscanf(file, "P5 %d %d %d", &width, &pattern_height, &maximum) == 3 &&
                width == 131 && pattern_height == expected_height && maximum == 255 &&
                fgetc(file) == '\n' && fread(event->pattern, 1, size, file) == size &&
                fgetc(file) == EOF;
    if (file)
        fclose(file);
    if (!valid) {
        fprintf(stderr, "invalid dialog pattern: %s\n", pattern);
        free(event);
        return 0;
    }
    if (!hpclang_event_add(queue, us, hpclang_dismiss_dialog, event)) {
        free(event);
        return 0;
    }
    return 1;
}

#endif
