#ifndef CHECKLIST_VIEW_H
#define CHECKLIST_VIEW_H

#include <hpclang/ui-surface.h>

struct item
{
    uint32_t id;
    const char *label;
    int checked;
};

enum
{
    CHECK_ITEM = 1
};

static void item_row(struct hpclang_ui *ui, const struct item *item)
{
    HPCLANG_UI_WITH(ui, item->id, HPCLANG_UI_COMPONENT, 0)
    {
        struct hpclang_ui_action action = {CHECK_ITEM, item->id};
        hpclang_ui_toggle(ui, 1, 0, item->label, item->checked, action, 1);
    }
}

static int checklist_view(struct hpclang_ui *ui, struct hpclang_ui_surface *renderer,
                          struct hpclang_ui_rect viewport, const struct item *items, size_t count)
{
    if (hpclang_ui_begin(ui))
        return -1;
    HPCLANG_UI_SCOPE(hpclang_ui_scroll_begin(ui, 1, 0, viewport.height))
    {
        for (size_t i = 0; i < count; ++i)
            item_row(ui, &items[i]);
    }
    if (hpclang_ui_layout(ui, viewport, hpclang_ui_surface_measure, renderer)) {
        hpclang_ui_abort(ui);
        return -1;
    }
    return hpclang_ui_commit(ui);
}

#endif
