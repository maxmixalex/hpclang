#include <hpclang/object-store.h>
#include <hpclang/port.h>
#include <string.h>

/* HPHP49-C transfer file for library 123, title X. */
static const uint8_t file[] = {'H',  'P',  'H',  'P',  '4',  '9',  '-',  'C',  0x40, 0x2b,
                               0x60, 0x02, 0x00, 0x01, 0x58, 0x01, 0x7b, 0x00, 0x00, 0x00,
                               0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xd0, 0xc5, 0x02};

int main()
{
    auto *library = hpclang_port_library_import_file(file, sizeof file);
    if (!library)
        return 1;
    uint8_t copy[sizeof file];
    int length = hpclang_port_library_export_file(library, copy, sizeof copy);
    hpclang_object_release(library);
    return length != sizeof file || memcmp(file, copy, sizeof file);
}
