#include "../../examples/notebook/app.h"
#include <hpclang/bootstrap.h>
#include <hpclang/datetime.h>
#include <hpclang/device.h>
#include <hpclang/font-package.h>
#include <hpclang/port.h>
#include <assert.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>

static char saved[NOTEBOOK_CAPACITY];
static int load_error, save_error, clock_error;
static unsigned port_mask;
static int storage_available;
static int export_error = EEXIST;
const struct hpclang_boot_info *hpclang_boot_info(void)
{
    return NULL;
}
int hpclang_device_capability(enum hpclang_capability capability)
{
    assert(capability == HPCLANG_CAPABILITY_STREAM_STORAGE);
    return storage_available ? HPCLANG_CAPABILITY_SUPPORTED : HPCLANG_CAPABILITY_UNSUPPORTED;
}
int hpclang_port_query(uint32_t port, struct hpclang_port_info *info)
{
    assert(port < 3);
    info->available =
        port_mask & (1u << port) ? HPCLANG_PORT_READ_BACKUP | HPCLANG_PORT_CREATE_BACKUP : 0;
    return 0;
}
int hpclang_datetime_read(struct hpclang_datetime *out)
{
    if (clock_error) {
        errno = clock_error;
        return -1;
    }
    *out = (struct hpclang_datetime){2006, 1, 14, 0, 34, 5};
    return 0;
}
int notebook_load(char text[NOTEBOOK_CAPACITY])
{
    if (load_error) {
        errno = load_error;
        return -1;
    }
    strcpy(text, saved);
    return 0;
}
int notebook_save(const char *text)
{
    if (save_error) {
        errno = save_error;
        return -1;
    }
    strcpy(saved, text);
    return 0;
}
int notebook_backup_load(unsigned port, char text[NOTEBOOK_CAPACITY])
{
    assert(port < 3);
    return notebook_load(text);
}
int notebook_backup_save(unsigned port, const char *text)
{
    assert(port < 3);
    return notebook_save(text);
}
int notebook_export_file(const char *path, const char *text)
{
    assert(!strcmp(path, "/HPCNOTE.TXT") && text);
    errno = export_error;
    return export_error ? -1 : 0;
}

static uint32_t control(struct hpclang_ui *ui, unsigned action)
{
    for (size_t i = 0; i < hpclang_ui_node_count(ui); ++i) {
        const struct hpclang_ui_node *node = hpclang_ui_node_at(ui, i);
        if (node->action.type == action)
            return node->id;
    }
    assert(0);
    return 0;
}
static int activate(struct notebook *note, struct hpclang_ui *ui, unsigned action)
{
    assert(hpclang_ui_focus(ui, control(ui, action)) == 0);
    struct hpclang_ui_event event;
    assert(hpclang_ui_activate(ui, &event) == 1);
    return notebook_update(note, &event);
}

static void run(unsigned height, unsigned ports, int files, unsigned expected_nodes)
{
    port_mask = ports;
    storage_available = files;
    static const uint8_t bits[] = {0xe0, 0xa0, 0xe0};
    static const struct hpclang_bitmap_glyph glyph = {
        .codepoint = '?', .bitmap = bits, .width = 3, .height = 3, .advance = 4, .stride = 1};
    static const struct hpclang_bitmap_glyph *const glyphs[] = {&glyph};
    static const struct hpclang_bitmap_font_data data = {.glyphs = glyphs,
                                                         .glyph_count = 1,
                                                         .fallback_codepoint = '?',
                                                         .ascent = 3,
                                                         .line_height = 4,
                                                         .nominal_advance = 4};
    static const struct hpclang_font font = HPCLANG_BITMAP_FONT(data);
    struct hpclang_ui_surface_style style = {
        .font = &font, .foreground = 255, .accent = 255, .gap = 2};
    struct hpclang_ui_surface *renderer = hpclang_ui_surface_create(131, height, 2, &style, 1, 0);
    const struct hpclang_ui_config config = notebook_ui_config();
    assert(config.nodes == expected_nodes);
    size_t bytes = hpclang_ui_storage_size(config);
    void *storage = malloc(bytes);
    struct hpclang_ui *ui = hpclang_ui_init(storage, bytes, config);
    assert(renderer && ui);
    strcpy(saved, "saved");
    load_error = save_error = clock_error = 0;
    struct notebook note;
    notebook_init(&note);
    assert(!strcmp(note.text, "saved") && !strcmp(note.clock, "2006-01-14 00:34:05"));
    memset(note.text, 'x', sizeof(note.text) - 1);
    note.text[sizeof(note.text) - 1] = 0;
    assert(notebook_view(ui, renderer, &note, 131, (int)height) == 0);
    assert(hpclang_ui_node_count(ui) == expected_nodes);
    assert(hpclang_ui_surface_render(renderer, ui) == 1);
    assert(!activate(&note, ui, SAVE) && !strcmp(saved, note.text));
    if (files)
        assert(!activate(&note, ui, EXPORT) && !strcmp(note.status, "HPCNOTE.TXT already exists"));
    load_error = EIO;
    assert(!activate(&note, ui, LOAD) && strlen(note.text) == NOTEBOOK_CAPACITY - 1);
    load_error = 0;
    strcpy(saved, "restored");
    assert(!activate(&note, ui, ports ? RESTORE : LOAD) && !strcmp(note.text, "restored"));
    assert(notebook_view(ui, renderer, &note, 131, (int)height) == 0);
    assert(hpclang_ui_focus(ui, control(ui, EDIT)) == 0);
    struct hpclang_ui_event event;
    assert(hpclang_ui_edit(ui, HPCLANG_INPUT_INSERT, '!', &event) == 1);
    assert(!notebook_update(&note, &event) && !strcmp(note.text, "restored!"));
    assert(!strcmp(saved, "restored"));
    assert(notebook_view(ui, renderer, &note, 131, (int)height) == 0);
    save_error = ENOSPC;
    assert(!activate(&note, ui, SAVE) && !strcmp(saved, "restored"));
    assert(!strcmp(note.text, "restored!"));
    assert(!strcmp(note.status, "Save: storage full"));
    const int errors[] = {ENOMEM, EROFS, ENODEV, ENOSYS, EIO, EILSEQ};
    const char *reasons[] = {"not enough memory",  "read-only storage", "storage unavailable",
                             "not supported here", "storage I/O error", "foreign or invalid data"};
    for (unsigned i = 0; i < sizeof(errors) / sizeof(errors[0]); ++i) {
        save_error = errors[i];
        assert(!activate(&note, ui, SAVE) && strstr(note.status, reasons[i]));
        assert(!strcmp(note.text, "restored!") && !strcmp(saved, "restored"));
        load_error = errors[i];
        assert(!activate(&note, ui, LOAD));
        if (load_error == EILSEQ)
            assert(!strcmp(note.status, "Foreign data; save refused"));
        else
            assert(strstr(note.status, reasons[i]) && strstr(note.status, "edit retained"));
        assert(!strcmp(note.text, "restored!") && !strcmp(saved, "restored"));
        if (ports) {
            assert(!activate(&note, ui, BACKUP) && strstr(note.status, reasons[i]));
            assert(!activate(&note, ui, RESTORE) && strstr(note.status, reasons[i]));
            assert(!strcmp(note.text, "restored!") && !strcmp(saved, "restored"));
        }
        if (files) {
            export_error = errors[i];
            assert(!activate(&note, ui, EXPORT) && strstr(note.status, reasons[i]));
            assert(!strcmp(note.text, "restored!") && !strcmp(saved, "restored"));
        }
        assert(!notebook_view(ui, renderer, &note, 131, (int)height));
        assert(hpclang_ui_surface_render(renderer, ui) >= 0);
    }
    load_error = 12345;
    assert(!activate(&note, ui, LOAD) && !strcmp(note.status, "Load error 12345; edit retained"));
    assert(!strcmp(note.text, "restored!"));
    save_error = 12345;
    assert(!activate(&note, ui, SAVE) && !strcmp(note.status, "Save error 12345"));
    if (ports) {
#ifdef HPCLANG_FLASH_RECOVERY
        struct hpclang_ui_event backup = {.action = {BACKUP, 2}};
        save_error = ENOENT;
        assert(!notebook_update(&note, &backup) &&
               !strcmp(note.status, "Port 2 recovery unavailable"));
        save_error = EBUSY;
        assert(!notebook_update(&note, &backup) && !strcmp(note.status, "Port 2 recovery blocked"));
        assert(!strcmp(note.text, "restored!") && !strcmp(saved, "restored"));
#endif
        save_error = EEXIST;
        assert(!activate(&note, ui, BACKUP) && !strcmp(note.status, "Backup already exists"));
        load_error = ENOENT;
        assert(!activate(&note, ui, RESTORE) && !strcmp(note.status, "No backup on this port"));
        assert(!strcmp(note.text, "restored!") && !strcmp(saved, "restored"));
    }
    save_error = load_error = 0;
    assert(!activate(&note, ui, SAVE) && !strcmp(saved, "restored!"));
    assert(!strcmp(note.status, "Saved; exit normally"));
    if (files) {
        export_error = 0;
        assert(!activate(&note, ui, EXPORT) && !strcmp(note.status, "Exported HPCNOTE.TXT"));
    }
    export_error = EEXIST;
    clock_error = EIO;
    assert(!activate(&note, ui, CLOCK) && strstr(note.clock, "Clock error"));
    assert(activate(&note, ui, EXIT) == 1);
    hpclang_ui_shutdown(ui);
    hpclang_ui_surface_destroy(renderer);
    free(storage);
}
int main(void)
{
    run(64, 0, 0, 10);
    run(64, 1, 0, 12);
    run(64, 7, 1, 17);
    run(80, 7, 1, 17);
    return 0;
}
