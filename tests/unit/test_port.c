#include <assert.h>
#include <errno.h>
#include <setjmp.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <hpclang/abi.h>
#include <hpclang/bootstrap.h>
#include <hpclang/device.h>
#include <hpclang/port.h>
#include <hpclang/target.h>
#include "saturn-view.h"
#include "rpl-stock-memory.h"
#include "rpl-stock-view.h"
#include "rpl-stack-view.h"
#include "rpl-reference.h"
#include "rpl-flash-write.h"
#include "object-snapshot.h"
#include "runtime-stop.h"
#include "irq.h"
#include "rpl-stock-shift.h"
#include "rpl-shift-ports.h"

/* Replace hardware qualification with a controllable Stock snapshot. The
 * catalog, cache, reference planner and publication logic are production code. */
static int shift_status = HPCLANG_RPL_MUTATION_UNSUPPORTED;
static unsigned irq_locked;
struct hpclang_rpl_stock_shift
{
    int active;
};
static struct hpclang_rpl_stock_shift qualification;

uint32_t hpclang_irq_save_disable(void)
{
    assert(!irq_locked);
    irq_locked = 1;
    return 42;
}
void hpclang_irq_restore(uint32_t state)
{
    assert(state == 42 && irq_locked && !qualification.active);
    irq_locked = 0;
}

int hpclang_rpl_stock_shift_begin(struct hpclang_rpl_stock_shift **out,
                                  const struct hpclang_rpl_mutation_io *io)
{
    assert(io && irq_locked && !qualification.active);
    if (shift_status)
        return shift_status;
    qualification.active = 1;
    *out = &qualification;
    return 0;
}

int hpclang_rpl_stock_shift_switch(struct hpclang_rpl_stock_shift *shift, uint32_t entry)
{
    assert(irq_locked && shift == &qualification && shift->active);
    return entry == 0x23c21 ? 0 : HPCLANG_RPL_SPAN_UNSUPPORTED;
}

void hpclang_rpl_stock_shift_end(struct hpclang_rpl_stock_shift *shift)
{
    if (shift) {
        assert(shift == &qualification && shift->active && irq_locked);
        shift->active = 0;
    }
}

static uint8_t memory[0x100000];
static int unavailable;
static int writable = 1;
static int port1_available;
static int port2_available;
static uint8_t flash[HPCLANG_RPL_PORT2_BANKS][HPCLANG_RPL_FLASH_BANK_NIBBLES];
static uint32_t missing_flash_bank = UINT32_MAX;
static uint32_t *port1_test_root;
static uint32_t port1_test_root_mask;
static uint32_t port1_cpu_address;

/* The port test substitutes host storage for the live calculator state.
 * The field decoder itself is exercised in test_rpl_stock_memory. */
int hpclang_rpl_stock_view_reader(struct hpclang_rpl_stock_view *view)
{
    *view = (struct hpclang_rpl_stock_view){0};
    return 0;
}

int hpclang_rpl_stock_view_native(void *context, uint32_t address, uint8_t *value)
{
    (void)context;
    (void)address;
    (void)value;
    return 0;
}

int hpclang_rpl_stock_cpu_address_overlap(const struct hpclang_rpl_reader *state, uint32_t first,
                                          uint32_t end)
{
    assert(state->context && state->read_nibble == hpclang_rpl_stock_view_native);
    return port1_cpu_address >= first && port1_cpu_address < end;
}

static uint32_t port1_limit = 0x2000u;
struct hpclang_rpl_port1_tail hpclang_rpl_stock_port1_tail;
static unsigned flash_writes;
static struct hpclang_boot_info boot = {.saturn_state = 1};
static struct hpclang_device_info device = {.family = HPCLANG_FAMILY_HP4950};

static uint32_t failed_write = UINT32_MAX;
static int expect_terminal;
static int reject_next_write;
static jmp_buf terminal_context;

__attribute__((noreturn)) void hpclang_runtime_stop(void)
{
    assert(expect_terminal);
    longjmp(terminal_context, 1);
}

static int flash_word_read(void *context, uint32_t address, uint16_t *value)
{
    (void)context;
    assert(address >= 0x140000u && address < 0x200000u && !(address & 1u));
    uint32_t bank = (address - 0x140000u) / 0x20000u;
    if (!port2_available || bank == missing_flash_bank)
        return 0;
    uint32_t offset = (address & 0x1ffffu) * 2u;
    *value = 0;
    for (unsigned i = 0; i < 4; ++i)
        *value |= (uint16_t)flash[bank][offset + i] << (4u * i);
    return 1;
}

static int flash_word_program(void *context, uint32_t address, uint16_t value)
{
    hpclang_rpl_stock_port1_tail.end = 0;
    ++flash_writes;
    uint16_t old;
    assert(flash_word_read(context, address, &old) && (old & value) == value);
    uint32_t bank = (address - 0x140000u) / 0x20000u;
    uint32_t offset = (address & 0x1ffffu) * 2u;
    for (unsigned i = 0; i < 4; ++i)
        flash[bank][offset + i] = (value >> (4u * i)) & 15u;
    return 1;
}

static unsigned recovery_checks;

int hpclang_stock_flash_recover_tails(void)
{
    ++recovery_checks;
    if (!port2_available)
        return HPCLANG_RPL_FLASH_UNSUPPORTED;
    const struct hpclang_rpl_flash_io io = {0, flash_word_read, flash_word_program, 0x140000u,
                                            0x200000u};
    return hpclang_rpl_flash_prepare_write(&io);
}

int hpclang_stock_flash_create_backup(const uint8_t *record, uint32_t bytes)
{
    if (!port2_available)
        return HPCLANG_RPL_FLASH_UNSUPPORTED;
    const struct hpclang_rpl_flash_io io = {0, flash_word_read, flash_word_program, 0x140000u,
                                            0x200000u};
    return hpclang_rpl_flash_create_owned(&io, record, bytes, 0, NULL);
}
int hpclang_stock_flash_create_library(const uint8_t *record, uint32_t bytes)
{
    if (!port2_available)
        return HPCLANG_RPL_FLASH_UNSUPPORTED;
    const struct hpclang_rpl_flash_io io = {0, flash_word_read, flash_word_program, 0x140000u,
                                            0x200000u};
    return hpclang_rpl_flash_create_owned(&io, record, bytes, 1, NULL);
}
int hpclang_stock_flash_remove_backup(const uint8_t *name, uint32_t name_length)
{
    if (!port2_available)
        return HPCLANG_RPL_FLASH_UNSUPPORTED;
    const struct hpclang_rpl_flash_io io = {0, flash_word_read, flash_word_program, 0x140000u,
                                            0x200000u};
    return hpclang_rpl_flash_remove_backup(&io, name, name_length, NULL);
}
int hpclang_stock_flash_remove_library(uint32_t number)
{
    const struct hpclang_rpl_flash_io io = {0, flash_word_read, flash_word_program, 0x140000u,
                                            0x200000u};
    return hpclang_rpl_flash_remove_library(&io, number, NULL);
}
int hpclang_stock_flash_replace_backup(const uint8_t *record, uint32_t bytes)
{
    if (!port2_available)
        return HPCLANG_RPL_FLASH_UNSUPPORTED;
    const struct hpclang_rpl_flash_io io = {0, flash_word_read, flash_word_program, 0x140000u,
                                            0x200000u};
    struct hpclang_rpl_flash_replacement transaction = {UINT32_MAX, UINT32_MAX, 0};
    return hpclang_rpl_flash_replace_backup(&io, record, bytes, &transaction);
}
int hpclang_stock_flash_replace_library(const uint8_t *record, uint32_t bytes)
{
    const struct hpclang_rpl_flash_io io = {0, flash_word_read, flash_word_program, 0x140000u,
                                            0x200000u};
    struct hpclang_rpl_flash_replacement transaction = {0};
    return hpclang_rpl_flash_replace_library(&io, record, bytes, &transaction);
}
const struct hpclang_boot_info *hpclang_boot_info(void)
{
    return &boot;
}
const struct hpclang_device_info *hpclang_device_info(void)
{
    return &device;
}
int hpclang_saturn_read_nibble(struct hpclang_saturn_address address, uint8_t *value)
{
    if (unavailable || address.nibble >= sizeof(memory))
        return 0;
    *value = memory[address.nibble];
    return 1;
}

static int mapped_read(void *context, uint32_t address, uint8_t *value)
{
    (void)context;
    return hpclang_saturn_read_nibble(hpclang_saturn_address_make(address), value);
}

static int mapped_write(void *context, uint32_t address, uint8_t value)
{
    (void)context;
    if (reject_next_write) {
        reject_next_write = 0;
        return 0;
    }
    if (address >= sizeof(memory) || address == failed_write)
        return 0;
    hpclang_rpl_stock_port1_tail.end = 0;
    memory[address] = value;
    return 1;
}

static int port1_read(void *context, uint32_t address, uint8_t *value)
{
    return address < HPCLANG_RPL_PORT1_NIBBLES && mapped_read(context, address, value);
}

int hpclang_rpl_stock_port1_reader(struct hpclang_rpl_reader *reader)
{
    if (!port1_available)
        return 0;
    *reader = (struct hpclang_rpl_reader){port1_read, NULL};
    return 1;
}

static int flash_read(void *context, uint32_t address, uint8_t *value)
{
    if (!port2_available || address >= HPCLANG_RPL_FLASH_BANK_NIBBLES)
        return 0;
    *value = ((const uint8_t *)context)[address];
    return 1;
}

int hpclang_rpl_stock_port2_reader(uint32_t bank, struct hpclang_rpl_reader *reader)
{
    if (!port2_available || bank >= HPCLANG_RPL_PORT2_BANKS || bank == missing_flash_bank)
        return 0;
    *reader = (struct hpclang_rpl_reader){flash_read, flash[bank]};
    return 1;
}

int hpclang_rpl_stock_port1_mutation_io(struct hpclang_rpl_mutation_io *io, uint32_t *limit)
{
    if (!port1_available || !writable)
        return 0;
    *io = (struct hpclang_rpl_mutation_io){.read_nibble = port1_read, .write_nibble = mapped_write};
    *limit = port1_limit;
    return 1;
}

int hpclang_rpl_stock_mutation_io(struct hpclang_rpl_mutation_io *io,
                                  struct hpclang_rpl_stock_memory *view)
{
    (void)view;
    *io = (struct hpclang_rpl_mutation_io){.read_nibble = mapped_read,
                                           .write_nibble = mapped_write,
                                           .library_table = 0x8611du,
                                           .temp_limit = 0x88000,
                                           .user_limit = 0x88000};
    if (port1_test_root) {
        io->native_roots = &port1_test_root;
        io->native_root_count = 1;
        io->native_root_masks = &port1_test_root_mask;
    }
    return writable;
}

static void put_word(uint32_t address, uint32_t value)
{
    for (uint32_t i = 0; i < 5; ++i)
        memory[address + i] = (value >> (4 * i)) & 15;
}

static void fixture(void)
{
    const char *hex = "26b20130008005f42545a55425f48041620900003210119200f9e3";
    memset(memory, 0, sizeof(memory));
    for (uint32_t i = 0; i < 5; ++i)
        memory[0x80716 + i] = (0xfffc0u >> (4 * i)) & 15;
    for (uint32_t i = 0; hex[i]; ++i)
        memory[0xfffc0 + i] = (uint8_t)(hex[i] <= '9' ? hex[i] - '0' : hex[i] - 'a' + 10);
}

static void format_empty_flash(void);

/* A reference in the final Flash bank must veto both an insertion and
 * removing the slot itself. Clearing just the status byte leaves the
 * reference intact, so neither case permits a RAM write. */
static void check_catalog_pin(uint32_t port, int removing)
{
    const struct hpclang_rpl_reader reader = {mapped_read, NULL};
    put_word(0x97000, 0x2baa);
    put_word(0x97005, 0x86120);
    put_word(0x9700a, 0x23c21);
    uint8_t *record;
    uint32_t bytes;
    assert(!hpclang_rpl_flash_encode_backup(&reader, 0x97000, 15, NULL, 0, &record, &bytes));
    for (uint32_t n = 0; n < bytes * 2u; ++n)
        flash[5][0x20au + n] = (record[n / 2u] >> (4u * (n & 1u))) & 15u;
    free(record);
    int (*operation)(uint32_t, uint32_t) =
        removing ? hpclang_port_library_unregister : hpclang_port_library_register;
    reject_next_write = 1;
    assert(operation(port, 123) == -1 && errno == EBUSY);
    flash[5][0x20a] = flash[5][0x20b] = 0;
    assert(operation(port, 123) == -1 && errno == EBUSY);
    assert(reject_next_write && !irq_locked && !qualification.active);
    reject_next_write = 0;
    format_empty_flash();
}

static void test_library_registration(void)
{
    assert(hpclang_port_library_register(3, 123) == -1 && errno == EINVAL);
    assert(hpclang_port_library_unregister(1, 4096) == -1 && errno == EINVAL);
    assert(hpclang_port_library_register(2, 123) == -1 && errno == ENOTSUP);
    assert(hpclang_port_library_unregister(2, 123) == -1 && errno == ENOTSUP);
    device.family = HPCLANG_FAMILY_HP4950;
    boot.model = device.model = HPCLANG_MODEL_HP50G;
    boot.saturn_state = writable = port1_available = port2_available = 1;
    format_empty_flash();
    assert(hpclang_port_library_unregister(1, 275) == -1 && errno == EBUSY);
    for (uint32_t port = 0; port < 2; ++port) {
        memset(memory, 0, sizeof(memory));
        put_word(0x26c39, 0x23c21);
        put_word(0x80711, 0x92000);
        put_word(0x8071b, 0x92000);
        put_word(0x92000, 0x2a96);
        put_word(0x80716, 0x93000);
        put_word(0x806e9, 0x86120);
        put_word(0x806ee, 0x86125);
        put_word(0x806f3, 0x86125);
        put_word(0x806f8, 0x90000);
        put_word(0x806fd, 0x90005);
        put_word(0x80e9b, (0x90000 - 0x86125) / 5 - 7);
        uint8_t bounds[15];
        memcpy(bounds, memory + 0x806e9, sizeof bounds);
        /* Library 123 with a one-dimensional string message array. */
        const char library[] =
            "04b2027000108510b7000000f000000000000008e92074000c2a20100001000033000860736c616e676"
            "02c696262716279702d6563737167656f17d";
        for (unsigned i = 0; i < sizeof library - 1; ++i)
            memory[(port ? 0 : 0x93000) + i] =
                library[i] <= '9' ? library[i] - '0' : library[i] - 'a' + 10;
        reject_next_write = 1;
        assert(hpclang_port_library_register(port, 124) == -1 && errno == ENOENT);
        shift_status = HPCLANG_RPL_MUTATION_UNSUPPORTED;
        assert(hpclang_port_library_register(port, 123) == -1 && errno == ENOTSUP);
        shift_status = 0;
        missing_flash_bank = 5;
        assert(hpclang_port_library_register(port, 123) == -1 && errno == EIO);
        missing_flash_bank = UINT32_MAX;
        assert(reject_next_write && !irq_locked && !memory[0x8611d]);
        check_catalog_pin(port, 0);
        assert(!hpclang_port_library_register(port, 123));
        assert(hpclang_port_library_is_registered(port, 123) == 1);
        assert(hpclang_port_library_register(port, 123) == -1 && errno == EEXIST);
        assert(!hpclang_port_library_attach(port, 123));
        assert(hpclang_port_library_unregister(port, 123) == -1 && errno == EBUSY);
        assert(!hpclang_port_library_detach(port, 123));
        check_catalog_pin(port, 1);
        if (port) {
            /* The detached message wrapper is still a real cache object.
             * A caller using it prevents both eviction and unregistration. */
            const uint32_t pins[] = {0xa0086135, 0xa0086122};
            for (unsigned i = 0; i < 2; ++i) {
                uint32_t pinned = pins[i];
                port1_test_root = &pinned;
                port1_test_root_mask = 0xfffff;
                reject_next_write = 1;
                assert(hpclang_port_library_unregister(1, 123) == -1 && errno == EBUSY);
                assert(reject_next_write && pinned == pins[i] &&
                       hpclang_port_library_is_registered(1, 123) == 1);
            }
            reject_next_write = 0;
            port1_test_root = NULL;
        }
        assert(!hpclang_port_library_unregister(port, 123));
        assert(!memcmp(memory + 0x806e9, bounds, sizeof bounds));
        assert(!hpclang_port_library_is_registered(port, 123));
        assert(hpclang_port_library_unregister(port, 123) == -1 && errno == ENOENT);
        assert(!irq_locked && !qualification.active && !memory[0x8611d]);
    }
    shift_status = HPCLANG_RPL_MUTATION_UNSUPPORTED;
}

static void test_ram_library_binding(void)
{
    struct hpclang_device_info saved_device = device;
    struct hpclang_boot_info saved_boot = boot;
    int saved_available = port1_available;
    device.family = HPCLANG_FAMILY_HP4950;
    boot.model = device.model = HPCLANG_MODEL_HP49GPLUS;
    port1_available = 1;
    memset(memory, 0, sizeof(memory));
    const uint32_t port0 = 0x94000;
    put_word(0x80716, port0);
    put_word(0x26c39, 0x23c21);
    const char library[] = "04b2003000108510b7000000f000000000000001192000000148b";
    for (unsigned i = 0; i < sizeof library - 1; ++i)
        memory[port0 + i] = memory[i] =
            library[i] <= '9' ? library[i] - '0' : library[i] - 'a' + 10;
    assert(hpclang_port_library_is_registered(0, 123) == 0);
    assert(hpclang_port_library_is_registered(1, 123) == 0);
    put_word(0x8611d, 1);
    put_word(0x86120, 123);
    put_word(0x86123, port0 + 16);
    assert(hpclang_port_library_is_registered(0, 123) == 1);
    assert(hpclang_port_library_is_registered(1, 123) == 0);
    assert(hpclang_port_library_detach(1, 123) == -1 && errno == ENOENT);
    device.family = HPCLANG_FAMILY_HP48;
    boot.model = device.model = HPCLANG_MODEL_HP48GII;
    assert(hpclang_port_library_is_registered(0, 123) == 1);
    assert(hpclang_port_library_is_registered(1, 123) == -1 && errno == ENOSYS);
    device.family = HPCLANG_FAMILY_HP4950;
    boot.model = device.model = HPCLANG_MODEL_HP50G;
    put_word(0x86123, 0x40010);
    put_word(0x86128, 0x23c21);
    assert(hpclang_port_library_is_registered(0, 123) == 0);
    assert(hpclang_port_library_is_registered(1, 123) == 1);
    /* Stock can already have this binding attached. No cache or write is
     * needed to report the existing HOME entry. */
    put_word(0x80711, 0x90000);
    put_word(0x90000, 0x2a96);
    put_word(0x806e9, 0x86130); /* Empty cache after the one catalog record. */
    /* No stack geometry was supplied for a first cache allocation. */
    assert(hpclang_port_library_attach(1, 123) == -1 && errno == EILSEQ);
    put_word(0x90005, 1);
    put_word(0x90008, 123);
    reject_next_write = 1;
    assert(hpclang_port_library_attach(1, 123) == -1 && errno == EEXIST);
    assert(reject_next_write);
    reject_next_write = 0;
    assert(hpclang_port_library_detach(0, 123) == -1 && errno == ENOENT);
    put_word(0x26c39, 0);
    assert(hpclang_port_library_is_registered(1, 123) == -1 && errno == ENOTSUP);
    assert(hpclang_port_library_attach(1, 123) == -1 && errno == ENOTSUP);
    memory[port0 + 42] ^= 1;
    assert(hpclang_port_library_is_registered(0, 123) == -1 && errno == EILSEQ);
    assert(hpclang_port_library_detach(0, 123) == -1 && errno == EILSEQ);
    assert(hpclang_port_library_is_registered(2, 123) == -1 && errno == EINVAL);
    assert(hpclang_port_library_is_registered(0, 4096) == -1 && errno == EINVAL);
    device = saved_device;
    boot = saved_boot;
    port1_available = saved_available;
}

static void test_library_query(void)
{
    struct hpclang_boot_info saved_boot = boot;
    struct hpclang_device_info saved_device = device;
    const uint32_t catalog = 0x8611du, home = 0x90000u, id = 0x345u;
    fixture();
    put_word(0x80711u, home);
    put_word(home, 0x2a96u);
    put_word(home + 8, id);
    put_word(catalog + 3, id);
    for (uint32_t model = HPCLANG_MODEL_HP48GII; model <= HPCLANG_MODEL_HP50G; ++model) {
        boot.model = device.model = model;
        for (unsigned registered = 0; registered <= 1; ++registered) {
            memory[catalog] = registered;
            for (unsigned attached = 0; attached <= 1; ++attached) {
                memory[home + 5] = attached;
                assert(hpclang_library_query(id) ==
                       (int)(registered * HPCLANG_LIBRARY_REGISTERED +
                             attached * HPCLANG_LIBRARY_HOME_ATTACHED));
                assert(hpclang_library_query(id + 1) == 0);
            }
        }
    }
    struct hpclang_library_info entries[3] = {{0}};
    memory[home + 5] = 3;
    put_word(home + 21, 0xfff);
    put_word(home + 34, 0xfff);
    memory[catalog] = 2;
    put_word(catalog + 3, 0);
    put_word(catalog + 19, id);
    assert(hpclang_library_list(NULL, 0) == 3);
    entries[0].flags = 99;
    assert(hpclang_library_list(entries, 2) == -1 && errno == ENOSPC && entries[0].flags == 99);
    assert(hpclang_library_list(NULL, 1) == -1 && errno == EINVAL);
    assert(hpclang_library_list(entries, 3) == 3);
    assert(entries[0].number == 0 && entries[0].flags == HPCLANG_LIBRARY_REGISTERED);
    assert(entries[1].number == id && entries[1].flags == hpclang_library_query(id));
    assert(entries[2].number == 0xfff && entries[2].flags == HPCLANG_LIBRARY_HOME_ATTACHED);
    put_word(catalog + 3, id);
    memory[catalog] = 1;
    memory[home + 5] = 1;
    memory[home] = 0;
    assert(hpclang_library_query(id) == -1 && errno == EILSEQ);
    put_word(home, 0x2a96u);
    memory[catalog] = 2;
    put_word(catalog + 19, id);
    assert(hpclang_library_query(id) == -1 && errno == EILSEQ);
    assert(hpclang_library_list(entries, 3) == -1 && errno == EILSEQ);
    unavailable = 1;
    assert(hpclang_library_list(NULL, 0) == -1 && errno == EIO);
    assert(hpclang_library_query(id) == -1 && errno == EIO);
    unavailable = 0;
    boot.model = device.model = HPCLANG_MODEL_HP39GS;
    assert(hpclang_library_query(id) == -1 && errno == ENOSYS);
    assert(hpclang_library_list(NULL, 0) == -1 && errno == ENOSYS);
    assert(hpclang_library_query(0x1000u) == -1 && errno == EINVAL);
    device = saved_device;
    boot = saved_boot;
}

static void test_discovery(void)
{
    struct hpclang_boot_info saved_boot = boot;
    struct hpclang_device_info saved_device = device;
    struct hpclang_port_info info = {.size = sizeof(info), .version = HPCLANG_PORT_INFO_VERSION};
    struct hpclang_rpl_memory_bounds bounds = {.magic = HPCLANG_RPL_BOUNDS_MAGIC,
                                               .temp_limit = 0xa0000u,
                                               .user_limit = 0xb0000u,
                                               .port1_limit = 0};
    const uint32_t catalog = HPCLANG_PORT_REGISTER_LIBRARY | HPCLANG_PORT_UNREGISTER_LIBRARY;
    const uint32_t edits = HPCLANG_PORT_REPLACE_BACKUP | HPCLANG_PORT_REMOVE_BACKUP |
                           HPCLANG_PORT_REPLACE_LIBRARY | HPCLANG_PORT_REMOVE_LIBRARY;
    uint32_t reads = HPCLANG_PORT_ENUMERATE | HPCLANG_PORT_READ_BACKUP | HPCLANG_PORT_READ_LIBRARY;
    for (uint32_t model = HPCLANG_MODEL_HP39GPLUS; model <= HPCLANG_MODEL_HP50G; ++model) {
        device.model = boot.model = model;
        boot.platform_cookie = (uintptr_t)&bounds | HPCLANG_PLATFORM_COOKIE_RPL_BOUNDS_TAG;
        for (uint32_t port = 0; port < 3; ++port) {
            int present =
                model >= HPCLANG_MODEL_HP48GII && (port == 0 || model != HPCLANG_MODEL_HP48GII);
            boot.saturn_state = 0;
            errno = EDOM;
            assert(hpclang_port_query(port, &info) == 0 && errno == EDOM);
            assert(info.port == port && info.available == 0);
            assert((info.medium != HPCLANG_PORT_ABSENT) == present);
            assert((info.implemented & reads) == (present ? reads : 0));
            assert(!!(info.implemented & HPCLANG_PORT_CREATE_LIBRARY) == present);
            assert(!!(info.implemented & HPCLANG_PORT_RECOVER) == (present && port == 2));
            assert(!!(info.implemented & HPCLANG_PORT_ATTACH_LIBRARY) == (present && port < 2));
            assert(!!(info.implemented & HPCLANG_PORT_DETACH_LIBRARY) == (present && port < 2));
            assert(!!(info.implemented & HPCLANG_PORT_EDIT_NEW_RECORDS) == (present && port == 1));
            assert((info.implemented & catalog) ==
                   (present && port < 2 && model != HPCLANG_MODEL_HP48GII ? catalog : 0));
            if (present)
                assert(info.medium == port + HPCLANG_PORT_MAIN_RAM);
            boot.saturn_state = 1;
            assert(hpclang_port_query(port, &info) == 0);
            assert((info.implemented & edits) == (present ? edits : 0));
            assert(info.available == (info.implemented & ~(catalog | (port == 1 ? edits : 0))));
            if (present && port == 2)
                assert(info.available ==
                       (reads | HPCLANG_PORT_CREATE_BACKUP | HPCLANG_PORT_REMOVE_BACKUP |
                        HPCLANG_PORT_REPLACE_BACKUP | HPCLANG_PORT_CREATE_LIBRARY |
                        HPCLANG_PORT_RECOVER | HPCLANG_PORT_REMOVE_LIBRARY |
                        HPCLANG_PORT_REPLACE_LIBRARY));
        }
    }
    device.model = boot.model = HPCLANG_MODEL_HP48GII;
    device.family = HPCLANG_FAMILY_HP48;
    bounds.magic = HPCLANG_RPL_BOUNDS_PORT0_RESIDENT;
    assert(!hpclang_port_query(0, &info) && info.available == reads && info.implemented != reads);
    struct hpclang_object library = {.kind = HPCLANG_OBJECT_LIBRARY};
    assert(hpclang_port_backup_create(0, NULL, 0, &library) == -1 && errno == ENOSYS);
    assert(hpclang_port_backup_replace(0, NULL, 0, &library) == -1 && errno == ENOSYS);
    assert(hpclang_port_backup_remove(0, NULL, 0) == -1 && errno == ENOSYS);
    assert(hpclang_port_library_create(0, &library) == -1 && errno == ENOSYS);
    assert(hpclang_port_library_remove(0, 123) == -1 && errno == ENOSYS);
    assert(hpclang_port_library_attach(0, 123) == -1 && errno == ENOSYS);
    assert(hpclang_port_library_detach(0, 123) == -1 && errno == ENOSYS);
    assert(hpclang_port_library_attach(0, 4096) == -1 && errno == EINVAL);
    assert(hpclang_port_library_attach(3, 123) == -1 && errno == EINVAL);
    assert(hpclang_port_library_attach(1, 123) == -1 && errno == ENOSYS);
    assert(hpclang_port_library_attach(2, 123) == -1 && errno == ENOTSUP);

    /* A normal launch with writable Port 0 must still reject both missing
     * ports on HP48gII, including requests through a runtime port number. */
    bounds.magic = HPCLANG_RPL_BOUNDS_MAGIC;
    assert(!hpclang_port_query(0, &info) && (info.available & HPCLANG_PORT_CREATE_BACKUP));
    for (uint32_t port = 1; port <= 3; ++port) {
        int expected = port == 3 ? EINVAL : ENOSYS;
        errno = 0;
        assert(hpclang_port_backup_create(port, NULL, 0, &library) == -1 && errno == expected);
        errno = 0;
        assert(hpclang_port_backup_replace(port, NULL, 0, &library) == -1 && errno == expected);
        errno = 0;
        assert(hpclang_port_backup_remove(port, NULL, 0) == -1 && errno == expected);
    }
    device.model = boot.model = HPCLANG_MODEL_HP50G;
    device.family = HPCLANG_FAMILY_HP4950;
    bounds.magic = HPCLANG_RPL_BOUNDS_MAGIC;
    // Zero writable headroom means supported-but-full, not an unavailable API.
    assert(hpclang_port_query(1, &info) == 0 && (info.available & HPCLANG_PORT_CREATE_BACKUP));
    bounds.magic = HPCLANG_RPL_BOUNDS_MAGIC_V4;
    assert(hpclang_port_query(1, &info) == 0 && (info.available & HPCLANG_PORT_CREATE_BACKUP));
    assert(hpclang_port_query(0, &info) == 0 && info.available == (info.implemented & ~catalog));
    bounds.magic = HPCLANG_RPL_BOUNDS_MAGIC_V5;
    assert(!hpclang_port_query(1, &info) && !(info.available & (catalog | edits)));
    uint32_t pc = 0x86120;
    bounds.execution_pc = &pc;
    assert(!hpclang_port_query(1, &info) && info.available == info.implemented);
    assert(hpclang_port_query(1, &info) == 0 && (info.available & HPCLANG_PORT_CREATE_BACKUP));
    assert(hpclang_port_query(0, &info) == 0 && info.available == info.implemented);
    bounds.port1_limit = HPCLANG_RPL_PORT1_NIBBLES + 1;
    assert(hpclang_port_query(1, &info) == 0 &&
           info.available ==
               (reads | catalog | HPCLANG_PORT_ATTACH_LIBRARY | HPCLANG_PORT_DETACH_LIBRARY));
    bounds.port1_limit = 0;
    bounds.magic = HPCLANG_RPL_BOUNDS_MAGIC_V2;
    assert(hpclang_port_query(1, &info) == 0 &&
           info.available == (reads | HPCLANG_PORT_ATTACH_LIBRARY | HPCLANG_PORT_DETACH_LIBRARY));
    assert(hpclang_port_query(0, &info) == 0 && info.available == (info.implemented & ~catalog));
    size_t legacy_size = offsetof(struct hpclang_rpl_memory_bounds, port1_limit);
    void *legacy = malloc(legacy_size);
    assert(legacy);
    memcpy(legacy, &bounds, legacy_size);
    boot.platform_cookie = (uintptr_t)legacy | HPCLANG_PLATFORM_COOKIE_RPL_BOUNDS_TAG;
    assert(hpclang_port_query(1, &info) == 0 &&
           info.available == (reads | HPCLANG_PORT_ATTACH_LIBRARY | HPCLANG_PORT_DETACH_LIBRARY));
    assert(hpclang_port_query(0, &info) == 0 && info.available == (info.implemented & ~catalog));
    free(legacy);
    boot.platform_cookie = 0;
    assert(hpclang_port_query(0, &info) == 0 && info.available == reads);
    boot.model = HPCLANG_MODEL_HP39GPLUS;
    assert(hpclang_port_query(0, &info) == 0 && info.available == 0);
    info.size += 16;
    assert(hpclang_port_query(0, &info) == 0 && info.size == sizeof(info) + 16);
    struct hpclang_port_info previous = info;
    assert(hpclang_port_query(3, &info) == -1 && errno == EINVAL);
    assert(memcmp(&info, &previous, sizeof(info)) == 0);
    device.model = HPCLANG_MODEL_UNKNOWN;
    assert(hpclang_port_query(0, &info) == -1 && errno == ENOSYS);
    assert(memcmp(&info, &previous, sizeof(info)) == 0);
    info.version = 0;
    assert(hpclang_port_query(0, &info) == -1 && errno == EINVAL);
    assert(hpclang_port_query(0, NULL) == -1 && errno == EINVAL);
    info.version = HPCLANG_PORT_INFO_VERSION;
    info.size = sizeof(info) - 1;
    assert(hpclang_port_query(0, &info) == -1 && errno == EINVAL);
    boot = saved_boot;
    device = saved_device;
}

static int packed_flash_nibble(void *context, uint32_t address, uint8_t *value)
{
    const uint8_t *data = context;
    *value = (data[address / 2u] >> (4u * (address & 1u))) & 15u;
    return 1;
}

static void test_flash_read_recovery(const struct hpclang_object *original)
{
    const uint8_t integer[] = {0x14, 0x26, 0x90, 0, 0, 0x86, 0x09}; /* ZINT 986. */
    const struct hpclang_rpl_reader source = {packed_flash_nibble, (void *)integer};
    uint8_t *backup, *record;
    uint32_t span, bytes;
    assert(
        !hpclang_rpl_backup_encode(&source, 0, 14, (const uint8_t *)"PORTZERO", 8, &backup, &span));
    const struct hpclang_rpl_reader encoded = {packed_flash_nibble, backup};
    assert(!hpclang_rpl_flash_backup_record(&encoded, 0, span, &record, &bytes));
    free(backup);
    const struct hpclang_rpl_flash_io io = {0, flash_word_read, flash_word_program, 0x140000u,
                                            0x200000u};
    for (unsigned scenario = 0; scenario < 5; ++scenario) {
        struct hpclang_rpl_flash_replace_plan plan;
        assert(!hpclang_rpl_flash_publish_intent(&io, record, bytes, &plan));
        if (scenario == 1)
            assert(flash_word_program(NULL, (plan.intent.new_slot + 6u) & ~1u, 0));
        else if (scenario >= 2) {
            assert(!hpclang_rpl_flash_append(&io, plan.intent.new_slot, record, bytes));
            if (scenario == 3) {
                uint32_t bank = (plan.intent.new_slot - io.first) / 0x20000u;
                uint32_t at = (plan.intent.new_slot & 0x1ffffu) * 2u;
                flash[bank][at] = 15;
                flash[bank][at + 1u] = 7;
            }
        }
        if (scenario == 4) {
            flash[5][0x202] ^= 1u;
            unsigned before = flash_writes;
            assert(hpclang_port2_recover() == -1 && errno == EILSEQ && flash_writes == before);
            assert(!hpclang_port_backup_get(2, (const uint8_t *)"PORTZERO", 8));
            assert(errno == EILSEQ && flash_writes == before);
            flash[5][0x202] ^= 1u;
        }
        if (scenario == 0) {
            /* A create encountering an interrupted replacement must finish its
             * recovery before reporting the existing backup to the application. */
            unsigned before = flash_writes;
            assert(hpclang_port_backup_create(2, (const uint8_t *)"PORTZERO", 8, original) == -1 &&
                   errno == EEXIST);
            assert(flash_writes > before);
        }
        unsigned explicit_writes = 0;
        if (scenario == 2) {
            unsigned before = flash_writes;
            assert(!hpclang_port2_recover() && flash_writes > before);
            explicit_writes = flash_writes;
        }
        if (scenario == 1) {
            struct hpclang_port_iterator *iterator = hpclang_port_iterator_open(2);
            assert(iterator);
            hpclang_port_iterator_close(iterator);
        } else if (scenario == 3) {
            struct hpclang_object *library = hpclang_port_library_get(2, 123);
            assert(library);
            hpclang_object_release(library);
        }
        struct hpclang_object *value = hpclang_port_backup_get(2, (const uint8_t *)"PORTZERO", 8);
        int64_t number;
        assert(value && !hpclang_object_integer_i64(value, &number));
        assert(number == (scenario < 2 ? 123 : 986));
        if (scenario == 2)
            assert(flash_writes == explicit_writes);
        hpclang_object_release(value);
        unsigned recovered = flash_writes;
        assert(!hpclang_port2_recover() && flash_writes == recovered);
        value = hpclang_port_backup_get(2, (const uint8_t *)"PORTZERO", 8);
        assert(value && flash_writes == recovered);
        hpclang_object_release(value);
        assert(!hpclang_port_backup_replace(2, (const uint8_t *)"PORTZERO", 8, original));
    }
    free(record);
}

static void format_empty_flash(void)
{
    memset(flash, 15, sizeof(flash));
    for (uint32_t bank = 0; bank < HPCLANG_RPL_PORT2_BANKS; ++bank) {
        uint32_t header = 0xf0u | ((bank + 8u) << 8u);
        for (uint32_t i = 0; i < 4; ++i)
            flash[bank][0x200 + i] = (header >> (4u * i)) & 15u;
    }
}

static void test_flash(void)
{
    format_empty_flash();
    const char *records[] = {"35e3000104b2062000108510b7000000000000000000000d5c2",
                             "35e3000026b20130008005f42545a55425f48041620900003210119200f9e3"};
    const uint32_t banks[] = {1, 5};
    for (uint32_t j = 0; j < 2; ++j)
        for (uint32_t i = 0; records[j][i]; ++i)
            flash[banks[j]][0x20a + i] =
                records[j][i] <= '9' ? records[j][i] - '0' : records[j][i] - 'a' + 10;
    port2_available = 1;
    device.family = HPCLANG_FAMILY_HP48;
    assert(hpclang_port2_recover() == -1 && errno == ENOSYS);
    assert(!hpclang_port_iterator_open(2) && errno == ENOSYS);
    device.family = HPCLANG_FAMILY_HP4950;
    boot.saturn_state = 0;
    assert(hpclang_port2_recover() == -1 && errno == ENOSYS);
    assert(!hpclang_port_iterator_open(2) && errno == ENOSYS);
    boot.saturn_state = 1;
    unsigned before_open = recovery_checks;
    struct hpclang_port_iterator *iterator = hpclang_port_iterator_open(2);
    assert(iterator && recovery_checks == before_open + 1);
    struct hpclang_object *value = hpclang_port_backup_get(2, (const uint8_t *)"PORTZERO", 8);
    struct hpclang_object *library = hpclang_port_library_get(2, 123);
    assert(value && library && hpclang_object_kind(library) == HPCLANG_OBJECT_LIBRARY);
    test_flash_read_recovery(value);
    assert(!hpclang_port_backup_create(2, (const uint8_t *)"NEWFLASH", 8, value));
    struct hpclang_object *created = hpclang_port_backup_get(2, (const uint8_t *)"NEWFLASH", 8);
    int64_t number;
    assert(created && !hpclang_object_integer_i64(created, &number) && number == 123);
    hpclang_object_release(created);
    assert(hpclang_port_backup_create(2, (const uint8_t *)"NEWFLASH", 8, value) == -1 &&
           errno == EEXIST);
    assert(hpclang_port_backup_create(2, (const uint8_t *)"PORTZERO", 8, value) == -1 &&
           errno == EEXIST);
    assert(!hpclang_port_backup_remove(2, (const uint8_t *)"NEWFLASH", 8));
    assert(!hpclang_port_backup_get(2, (const uint8_t *)"NEWFLASH", 8) && errno == ENOENT);
    assert(hpclang_port_backup_remove(2, (const uint8_t *)"NEWFLASH", 8) == -1 && errno == ENOENT);
    assert(!hpclang_object_integer_i64(value, &number) && number == 123);
    assert(!hpclang_port_backup_create(2, (const uint8_t *)"NEWFLASH", 8, value));
    assert(!hpclang_port_backup_get(2, (const uint8_t *)"missing", 7) && errno == ENOENT);
    assert(hpclang_port_backup_replace(2, (const uint8_t *)"missing", 7, value) == -1 &&
           errno == ENOENT);
    struct hpclang_object *replacement = NULL;
    assert(!hpclang_object_create_string((const uint8_t *)"replacement", 11, &replacement));
    assert(!hpclang_port_backup_replace(2, (const uint8_t *)"NEWFLASH", 8, replacement));
    hpclang_object_release(replacement);
    replacement = hpclang_port_backup_get(2, (const uint8_t *)"NEWFLASH", 8);
    assert(replacement && hpclang_object_kind(replacement) == HPCLANG_OBJECT_STRING);
    hpclang_object_release(replacement);
    assert(!hpclang_port_backup_replace(2, (const uint8_t *)"NEWFLASH", 8, value));
    assert(!hpclang_object_integer_i64(value, &number) && number == 123);
    missing_flash_bank = 3;
    assert(hpclang_port_backup_remove(2, (const uint8_t *)"NEWFLASH", 8) == -1 && errno == EIO);
    assert(hpclang_port_backup_create(2, (const uint8_t *)"FAIL", 4, value) == -1 && errno == EIO);
    assert(!hpclang_port_iterator_open(2) && errno == EIO);
    missing_flash_bank = UINT32_MAX;
    flash[5][0x202] ^= 1;
    assert(hpclang_port_backup_remove(2, (const uint8_t *)"NEWFLASH", 8) == -1 && errno == EILSEQ);
    assert(hpclang_port_backup_create(2, (const uint8_t *)"FAIL", 4, value) == -1 &&
           errno == EILSEQ);
    assert(!hpclang_port_iterator_open(2) && errno == EILSEQ);
    flash[5][0x202] ^= 1;
    assert(!hpclang_port_backup_remove(2, (const uint8_t *)"PORTZERO", 8));
    assert(!hpclang_port_backup_get(2, (const uint8_t *)"PORTZERO", 8) && errno == ENOENT);
    uint8_t long_name[255];
    for (unsigned i = 0; i < sizeof long_name; ++i)
        long_name[i] = (uint8_t)(255 - i);
    long_name[127] = 0;
    assert(!hpclang_port_backup_create(2, long_name, sizeof long_name, value));
    assert(!hpclang_port_backup_create(2, NULL, 0, value));
    struct hpclang_port_iterator *mixed = hpclang_port_iterator_open(2);
    assert(mixed);
    port2_available = 0;
    memset(flash, 0, sizeof(flash));
    int64_t integer;
    assert(hpclang_object_integer_i64(value, &integer) == 0 && integer == 123);
    struct hpclang_port_entry entry = {.size = sizeof(entry),
                                       .version = HPCLANG_PORT_ENTRY_VERSION};
    assert(hpclang_port_iterator_read(iterator, &entry) == 1 && entry.library_number == 123);
    assert(hpclang_port_iterator_read(iterator, &entry) == 1 && entry.kind == HPCLANG_PORT_BACKUP);
    assert(hpclang_port_iterator_read(iterator, &entry) == 0);
    unsigned seen = 0;
    int next;
    while ((next = hpclang_port_iterator_read(mixed, &entry)) == 1) {
        if (entry.kind == HPCLANG_PORT_LIBRARY) {
            assert(entry.library_number == 123 && entry.name_length == 1 && entry.name[0] == 'X');
            seen |= 1;
        } else if (entry.name_length == sizeof long_name) {
            assert(!memcmp(entry.name, long_name, sizeof long_name));
            seen |= 2;
        } else if (entry.name_length == 0) {
            seen |= 4;
        } else {
            assert(entry.name_length == 8 && !memcmp(entry.name, "NEWFLASH", 8));
            seen |= 8;
        }
        assert(entry.name[entry.name_length] == 0);
    }
    assert(next == 0 && seen == 15);
    hpclang_port_iterator_close(mixed);
    hpclang_port_iterator_close(iterator);
    hpclang_object_release(value);
    hpclang_object_release(library);
}

void test_port_cpp(void (*invalidate)(void));
static void invalidate_cpp_fixture(void)
{
    memset(memory, 0, sizeof(memory));
    unavailable = 1;
}

static void check_port0_terminal(const struct hpclang_object *value,
                                 const struct hpclang_object *library)
{
    uint8_t *before = malloc(sizeof memory);
    assert(before);
    memcpy(before, memory, sizeof memory);
    struct hpclang_object *replacement = NULL;
    assert(!hpclang_object_create_string((const uint8_t *)"different", 9, &replacement));
    for (volatile unsigned operation = 0; operation < 4; ++operation) {
        memcpy(memory, before, sizeof memory);
        if (operation == 1 || operation == 2)
            assert(!hpclang_port_backup_create(0, (const uint8_t *)"CUT", 3, value));
        reject_next_write = expect_terminal = 1;
        if (!setjmp(terminal_context)) {
            if (operation == 0)
                (void)hpclang_port_backup_create(0, (const uint8_t *)"CUT", 3, value);
            else if (operation == 1)
                (void)hpclang_port_backup_replace(0, (const uint8_t *)"CUT", 3, replacement);
            else if (operation == 2)
                (void)hpclang_port_backup_remove(0, (const uint8_t *)"CUT", 3);
            else
                (void)hpclang_port_library_create(0, library);
            assert(!"Incomplete Port0 mutation returned to the application");
        }
        assert(!reject_next_write);
        assert(irq_locked == (operation == 1 || operation == 2));
        irq_locked = 0; /* The terminal-path mock returns to this harness. */
        expect_terminal = 0;
    }
    memcpy(memory, before, sizeof memory);
    hpclang_object_release(replacement);
    free(before);
}

static void check_port1_terminal(const struct hpclang_object *value,
                                 const struct hpclang_object *library)
{
    for (volatile unsigned kind = 0; kind < 2; ++kind) {
        /* Each prologue publication boundary must take the terminal path. */
        for (failed_write = 0; failed_write < 5; ++failed_write) {
            memset(memory, 0, port1_limit);
            expect_terminal = 1;
            if (!setjmp(terminal_context)) {
                if (kind)
                    (void)hpclang_port_library_create(1, library);
                else
                    (void)hpclang_port_backup_create(1, (const uint8_t *)"NEW", 3, value);
                assert(!"Partial native publication returned to the application");
            }
            expect_terminal = 0;
        }
        /* An unpublished-body fault remains an ordinary recoverable IO error. */
        memset(memory, 0, port1_limit);
        failed_write = 5;
        int result = kind ? hpclang_port_library_create(1, library)
                          : hpclang_port_backup_create(1, (const uint8_t *)"NEW", 3, value);
        assert(result == -1 && errno == EIO);
        for (unsigned i = 0; i < 5; ++i)
            assert(!memory[i]);
    }
    failed_write = UINT32_MAX;
    memset(memory, 0, port1_limit);
}

/* With a one-byte name, the string and both native envelopes add 22 bytes. */
static void test_maximum_flash_backup(void)
{
    enum
    {
        length = 130808 - 22
    };
    static uint8_t input[length + 1], output[length];
    for (size_t i = 0; i < sizeof input; ++i)
        input[i] = (uint8_t)(i * 13u);
    struct hpclang_object *value;
    const uint8_t name[] = {'M'};
    assert(!hpclang_object_create_string(input, length, &value));
    assert(!hpclang_port_backup_create(2, name, sizeof name, value));
    hpclang_object_release(value);
    unsigned before = flash_writes;
    assert(!hpclang_object_create_string(input, length + 1, &value));
    assert(hpclang_port_backup_replace(2, name, sizeof name, value) == -1 && errno == ENOSPC);
    assert(flash_writes == before);
    hpclang_object_release(value);
    value = hpclang_port_backup_get(2, name, sizeof name);
    size_t size;
    assert(value && !hpclang_object_string_size(value, &size) && size == length);
    assert(!hpclang_object_string_copy(value, output, sizeof output));
    assert(!memcmp(input, output, length));
    hpclang_object_release(value);
}

static void port1_edit_fixture(void)
{
    fixture();
    device.family = HPCLANG_FAMILY_HP4950;
    boot.saturn_state = writable = port1_available = port2_available = 1;
    format_empty_flash();
    put_word(0x26c39, 0x23c21);
    put_word(0x80711, 0x90000);
    put_word(0x8071b, 0x90000);
    put_word(0x90000, 0x2a96);
    put_word(0x806e9, 0x86120);
    put_word(0x806ee, 0x86125);
    put_word(0x806f3, 0x86125);
    put_word(0x806f8, 0x89000);
    put_word(0x806fd, 0x89005);
    hpclang_rpl_stock_port1_tail = (struct hpclang_rpl_port1_tail){0};
}

static void test_port0_backup_below_library(void)
{
    static const uint8_t name[] = "NOTE";
    static const uint8_t packed[] = {0x40, 0x2b, 0x60, 0x02, 0x00, 0x01, 0x58, 0x01,
                                     0x7b, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                     0x00, 0x00, 0x00, 0xd0, 0xc5, 0x02};
    /* The older library (124) can change title. Library 125 has an
     * executable CONFIG and must block movement, even when inactive. */
    static const uint8_t older[] = {0x40, 0x2b, 0x60, 0x02, 0x00, 0x01, 0x59, 0x01,
                                    0x7c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                    0x00, 0x00, 0x00, 0x20, 0x38, 0x09};
    static const uint8_t renamed[] = {0x40, 0x2b, 0x80, 0x02, 0x00, 0x02, 0x59, 0x58,
                                      0x02, 0x7c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                      0x00, 0x00, 0x00, 0x00, 0x20, 0x8a, 0x03};
    static const uint8_t executable[] = {0x40, 0x2b, 0xa0, 0x03, 0x00, 0x01, 0x5a, 0x01,
                                         0x7d, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                         0x00, 0x05, 0x00, 0xd0, 0xd9, 0x02, 0xb9, 0x89,
                                         0x43, 0x9d, 0x38, 0x2b, 0x31, 0x00, 0x38, 0x03};
    port1_edit_fixture();
    boot.model = device.model = HPCLANG_MODEL_HP50G;
    put_word(0x80716, 0x9000d);
    put_word(0x80e9b, (0x89000 - 0x86125) / 5 - 7);

    struct hpclang_object *small = NULL, *large = NULL;
    assert(!hpclang_object_create_string((const uint8_t *)"A", 1, &small));
    assert(!hpclang_object_create_string((const uint8_t *)"notebook", 8, &large));
    struct hpclang_object *library = hpclang_port_library_import(packed, 43);
    struct hpclang_object *other = hpclang_port_library_import(older, 43);
    assert(library && other);
    assert(!hpclang_port_backup_create(0, name, 4, small));
    assert(!hpclang_port_library_create(0, other));
    hpclang_object_release(other);
    assert(!hpclang_port_library_create(0, library));
    uint32_t first = 0;
    for (unsigned i = 0; i < 5; ++i)
        first |= (uint32_t)memory[0x80716 + i] << (4 * i);
    assert(memory[first] == 0 && memory[first + 1] == 4);
    /* Every failing case must precede the first RAM write. */
    reject_next_write = 1;
    shift_status = HPCLANG_RPL_MUTATION_UNSUPPORTED;
    assert(hpclang_port_backup_replace(0, name, 4, large) == -1 && errno == ENOTSUP);
    shift_status = 0;
    uint32_t tagged = 0x80000000u | (first + 9);
    port1_test_root = &tagged;
    port1_test_root_mask = 0xfffffu;
    assert(hpclang_port_backup_remove(0, name, 4) == -1 && errno == EBUSY);
    port1_test_root = NULL;
    port1_cpu_address = first + 42;
    assert(hpclang_port_backup_replace(0, name, 4, large) == -1 && errno == EBUSY);
    port1_cpu_address = 0;
    missing_flash_bank = 5;
    assert(hpclang_port_backup_remove(0, name, 4) == -1 && errno == EIO);
    missing_flash_bank = UINT32_MAX;
    /* A catalog binding in a different bank still makes this ID active. */
    put_word(0x8611d, 1);
    put_word(0x86120, 123);
    put_word(0x86123, 0x40100);
    put_word(0x86128, 0x23c21);
    assert(hpclang_port_backup_remove(0, name, 4) == -1 && errno == EBUSY);
    put_word(0x8611d, 0);
    memset(memory + 0x86120, 0, 16);
    /* A live pointer in a backup can pin the library from a different port. */
    const struct hpclang_rpl_reader reader = {mapped_read, NULL};
    put_word(0x97000, 0x2baa);
    put_word(0x97005, first + 10);
    put_word(0x9700a, 0x23c21);
    uint8_t *record;
    uint32_t bytes;
    assert(!hpclang_rpl_flash_encode_backup(&reader, 0x97000, 15, NULL, 0, &record, &bytes));
    for (uint32_t n = 0; n < bytes * 2u; ++n)
        flash[5][0x20au + n] = (record[n / 2u] >> (4u * (n & 1u))) & 15u;
    free(record);
    assert(hpclang_port_backup_replace(0, name, 4, large) == -1 && errno == EBUSY);
    format_empty_flash();
    /* The same alias in the incoming backup has no native slot to scan. */
    struct hpclang_object *alias = NULL;
    assert(!hpclang_object_snapshot_copy_encoded(&reader, 0x97000, 15, &alias));
    assert(hpclang_port_backup_replace(0, name, 4, alias) == -1 && errno == EBUSY);
    hpclang_object_release(alias);
    device.family = HPCLANG_FAMILY_HP48;
    boot.model = device.model = HPCLANG_MODEL_HP48GII;
    assert(hpclang_port_backup_remove(0, name, 4) == -1 && errno == ENOTSUP);
    boot.model = device.model = HPCLANG_MODEL_HP50G;
    device.family = HPCLANG_FAMILY_HP4950;
    assert(reject_next_write && !irq_locked && !qualification.active);
    reject_next_write = 0;
    assert(!hpclang_port_backup_replace(0, name, 4, large));
    struct hpclang_object *copy = hpclang_port_backup_get(0, name, 4);
    uint8_t text[8];
    assert(copy && !hpclang_object_string_copy(copy, text, sizeof text));
    assert(!memcmp(text, "notebook", sizeof text));
    hpclang_object_release(copy);
    assert(!hpclang_port_backup_replace(0, name, 4, small));
    assert(!hpclang_port_backup_remove(0, name, 4));
    assert(!hpclang_port_backup_get(0, name, 4) && errno == ENOENT);
    other = hpclang_port_library_import(renamed, 45);
    assert(other && !hpclang_port_library_replace(0, other));
    hpclang_object_release(other);
    copy = hpclang_port_library_get(0, 124);
    assert(copy && copy->nibble_count == 45 && !memcmp(copy->data, renamed, sizeof renamed));
    hpclang_object_release(copy);
    assert(!hpclang_port_library_remove(0, 124));
    copy = hpclang_port_library_get(0, 123);
    assert(copy && copy->nibble_count == 43 && !memcmp(copy->data, packed, sizeof packed));
    hpclang_object_release(copy);
    assert(!hpclang_port_library_remove(0, 123));
    other = hpclang_port_library_import(executable, 63);
    assert(other && !hpclang_port_backup_create(0, name, 4, small));
    assert(!hpclang_port_library_create(0, other));
    reject_next_write = 1;
    assert(hpclang_port_backup_remove(0, name, 4) == -1 && errno == ENOTSUP);
    assert(reject_next_write && !irq_locked && !qualification.active);
    reject_next_write = 0;
    hpclang_object_release(other);
    hpclang_object_release(small);
    hpclang_object_release(large);
    hpclang_object_release(library);
}

static void test_startup_order(void)
{
    port1_edit_fixture();
    const struct hpclang_rpl_reader ram = {mapped_read, NULL};
    /* Stock can rediscover library 1023 at boot even when there is no
     * current catalog binding. Its valid CONFIG is an empty DOCOL. */
    const char config[] =
        "04b2044000b0840534255636f667562797b0ff300000000000000050000d9d20b2130d4a3";
    const char data[] = "04b2062000108510b7000000000000000000000d5c2";
    put_word(0x80716, 0x94000);
    memset(memory + 0x94000, 0, 0x100);
    for (unsigned port = 0; port < 3; ++port) {
        uint8_t *start = !port ? memory + 0x94000 : port == 1 ? memory : flash[5] + 0x212;
        if (port == 2) {
            const char prefix[] = "35650001";
            for (unsigned i = 0; i < 8; ++i)
                flash[5][0x20a + i] = (uint8_t)(prefix[i] - '0');
        }
        for (unsigned i = 0; config[i]; ++i)
            start[i] = (uint8_t)(config[i] <= '9' ? config[i] - '0' : config[i] - 'a' + 10);
        assert(hpclang_rpl_startup_check_ports(&ram, 1701) == HPCLANG_RPL_MUTATION_BUSY);
        assert(!hpclang_rpl_startup_check_ports(&ram, 769));
        if (port < 2)
            assert(hpclang_rpl_startup_check_ports(&ram, 1023) == HPCLANG_RPL_MUTATION_BUSY);
        else {
            assert(!hpclang_rpl_startup_check_ports(&ram, 1023));
            flash[5][0x20a] = flash[5][0x20b] = 0;
            assert(!hpclang_rpl_startup_check_ports(&ram, 1701));
            flash[5][0x20a] = 3;
            flash[5][0x20b] = 5;
        }
        memset(start, 0, sizeof config);
        for (unsigned i = 0; data[i]; ++i)
            start[i] = (uint8_t)(data[i] <= '9' ? data[i] - '0' : data[i] - 'a' + 10);
        assert(!hpclang_rpl_startup_check_ports(&ram, 1701));
        memset(start, 0, sizeof config);
    }
    format_empty_flash();
    missing_flash_bank = 4;
    assert(hpclang_rpl_startup_check_ports(&ram, 1701) == HPCLANG_RPL_MUTATION_IO);
    missing_flash_bank = UINT32_MAX;
    assert(!hpclang_rpl_startup_check_ports(&ram, 1701));
}

static void test_port1_new_records(void)
{
    port1_edit_fixture();
    const uint8_t *a = (const uint8_t *)"A", *b = (const uint8_t *)"B";
    struct hpclang_object *short_value, *long_value;
    assert(!hpclang_object_create_character('a', &short_value));
    assert(!hpclang_object_create_string((const uint8_t *)"longer", 6, &long_value));
    assert(!hpclang_port_backup_create(1, a, 1, short_value));
    int first_end = hpclang_port1_append_offset();
    assert(first_end > 0 && hpclang_rpl_stock_port1_tail.end == (unsigned)first_end);
    assert(!hpclang_port_backup_create(1, b, 1, short_value));
    /* A reference to B also pins A when growing A would move B. Failed
     * preflights must preserve both records and the right to retry. */
    uint32_t limit = port1_limit;
    reject_next_write = 1;
    port1_cpu_address = 0x40000u + (unsigned)first_end;
    assert(hpclang_port_backup_replace(1, a, 1, long_value) == -1 && errno == EBUSY);
    assert(hpclang_port_backup_remove(1, a, 1) == -1 && errno == EBUSY);
    port1_cpu_address = 0;
    port1_limit = (unsigned)first_end * 2 + 6;
    assert(hpclang_port_backup_replace(1, a, 1, long_value) == -1 && errno == ENOSPC);
    port1_limit = limit;
    missing_flash_bank = 4;
    assert(hpclang_port_backup_remove(1, a, 1) == -1 && errno == EIO);
    missing_flash_bank = UINT32_MAX;
    assert(reject_next_write && hpclang_port1_append_offset() == 2 * first_end);
    reject_next_write = 0;
    assert(!hpclang_port2_recover());
    assert(!hpclang_port_backup_replace(1, a, 1, long_value));
    assert(hpclang_port1_append_offset() > 2 * first_end);
    assert(!hpclang_port_backup_remove(1, a, 1));
    assert(hpclang_port1_append_offset() == first_end);
    struct hpclang_object *copy = hpclang_port_backup_get(1, b, 1);
    uint8_t value;
    assert(copy && !hpclang_object_character_value(copy, &value) && value == 'a');
    hpclang_object_release(copy);
    assert(!hpclang_port_backup_remove(1, b, 1));
    assert(!hpclang_port1_append_offset() && !hpclang_rpl_stock_port1_tail.end);
    /* Simulate a new launch. A fresh append must not authorize edits to
     * an older record, even when both records contain identical values. */
    assert(!hpclang_port_backup_create(1, a, 1, short_value));
    hpclang_rpl_stock_port1_tail = (struct hpclang_rpl_port1_tail){0};
    assert(!hpclang_port_backup_create(1, b, 1, short_value));
    assert(hpclang_port_backup_remove(1, a, 1) == -1 && errno == ENOTSUP);
    assert(!hpclang_port_backup_replace(1, b, 1, long_value));
    assert(mapped_write(NULL, 0x9000a, 0));
    assert(hpclang_port_backup_remove(1, b, 1) == -1 && errno == ENOTSUP);
    const uint8_t *c = (const uint8_t *)"C";
    assert(!hpclang_port_backup_create(1, c, 1, short_value));
    assert(!hpclang_port_backup_create(2, c, 1, long_value));
    assert(hpclang_port_backup_remove(1, c, 1) == -1 && errno == ENOTSUP);
    hpclang_object_release(short_value);
    hpclang_object_release(long_value);
    port2_available = 0;
}

static void test_port1_existing_records(void)
{
    port1_edit_fixture();
    const uint8_t name[] = "A", tail[] = "Z";
    struct hpclang_object *initial, *replacement;
    assert(!hpclang_object_create_character('a', &initial));
    assert(!hpclang_object_create_string((const uint8_t *)"longer", 6, &replacement));
    assert(!hpclang_port_backup_create(1, name, 1, initial));
    int first_end = hpclang_port1_append_offset();
    assert(first_end > 0 && !hpclang_port_backup_create(1, tail, 1, initial));
    hpclang_rpl_stock_port1_tail = (struct hpclang_rpl_port1_tail){0};
    reject_next_write = 1;
    shift_status = HPCLANG_RPL_MUTATION_IO;
    assert(hpclang_port_backup_remove(1, name, 1) == -1 && errno == EIO);
    shift_status = 0;
    /* The purged slot no longer appears in ordinary enumeration. Its
     * physical payload can still pin the neighbour displaced by a resize. */
    const struct hpclang_rpl_reader reader = {mapped_read, NULL};
    put_word(0x97000, 0x2baa);
    put_word(0x97005, 0x40000u + (unsigned)first_end);
    put_word(0x9700a, 0x23c21);
    uint8_t *record;
    uint32_t bytes;
    assert(!hpclang_rpl_flash_encode_backup(&reader, 0x97000, 15, NULL, 0, &record, &bytes));
    for (uint32_t n = 0; n < bytes * 2u; ++n)
        flash[5][0x20au + n] = (record[n / 2u] >> (4u * (n & 1u))) & 15u;
    free(record);
    flash[5][0x20a] = flash[5][0x20b] = 0;
    assert(hpclang_port_backup_replace(1, name, 1, replacement) == -1 && errno == EBUSY);
    assert(hpclang_port_backup_remove(1, name, 1) == -1 && errno == EBUSY);
    flash[5][0x20c] ^= 8;
    assert(hpclang_port_backup_remove(1, name, 1) == -1 && errno == ENOTSUP);
    assert(reject_next_write && !irq_locked && !qualification.active);
    assert(hpclang_port1_append_offset() == first_end * 2);
    reject_next_write = 0;
    format_empty_flash();
    /* Notebook replaces its Flash copy between two Port 1 edits. Only a
     * retired, position-checked intent is metadata without native roots. */
    assert(!hpclang_port_backup_create(2, name, 1, initial));
    struct hpclang_rpl_reader source;
    struct hpclang_rpl_flash_space space;
    assert(hpclang_rpl_stock_port2_reader(0, &source));
    assert(!hpclang_rpl_flash_tail(&source, 0x20a, 0x40000u, &space));
    assert(!hpclang_port_backup_replace(2, name, 1, replacement));
    uint8_t *intent = flash[0] + space.address;
    assert(!intent[0] && !intent[1] && intent[7] == 2);
    intent[80] ^= 1;
    assert(hpclang_port_backup_remove(1, name, 1) == -1 && errno == ENOTSUP);
    intent[80] ^= 1;
    intent[0] = 14;
    intent[1] = 7;
    assert(hpclang_port_backup_remove(1, name, 1) == -1 && errno == ENOTSUP);
    intent[0] = intent[1] = 0;
    assert(!hpclang_port_backup_replace(1, name, 1, replacement));
    assert(hpclang_port1_append_offset() > first_end * 2 && !hpclang_rpl_stock_port1_tail.end);
    assert(!hpclang_port_backup_replace(1, name, 1, initial));
    assert(hpclang_port1_append_offset() == first_end * 2);
    assert(!hpclang_port_backup_remove(1, name, 1));
    struct hpclang_object *copy = hpclang_port_backup_get(1, tail, 1);
    uint8_t value;
    assert(copy && !hpclang_object_character_value(copy, &value) && value == 'a');
    hpclang_object_release(copy);
    assert(!hpclang_port_backup_remove(1, tail, 1));
    assert(!hpclang_port1_append_offset() && !irq_locked && !qualification.active);
    hpclang_object_release(initial);
    hpclang_object_release(replacement);
    shift_status = HPCLANG_RPL_MUTATION_UNSUPPORTED;
    port2_available = 0;
}

static void test_port1_live_pins(void)
{
    fixture();
    struct hpclang_object *value, *replacement;
    device.family = HPCLANG_FAMILY_HP4950;
    boot.saturn_state = writable = port1_available = 1;
    assert(!hpclang_object_create_string((const uint8_t *)"old", 3, &value));
    assert(!hpclang_object_create_string((const uint8_t *)"changed", 7, &replacement));
    assert(!hpclang_port_backup_create(1, (const uint8_t *)"ERAM", 4, value));
    reject_next_write = 1;
    /* Both a catalog payload pointer and its bank-switch code can pin ERAM. */
    put_word(0x26c39, 0x23c21);
    put_word(0x80711, 0x90000);
    put_word(0x90000, 0x2a96);
    put_word(0x90005, 0);
    put_word(0x8611d, 0);
    assert(hpclang_port_backup_remove(1, (const uint8_t *)"ERAM", 4) == -1 && errno != EBUSY);
    put_word(0x8611d, 1);
    put_word(0x86120, 123);
    for (int executable = 0; executable <= 1; ++executable) {
        put_word(0x86123, executable ? 0x90000 : 0x40005);
        put_word(0x86128, executable ? 0x40005 : 0x23c21);
        assert(hpclang_port_backup_replace(1, (const uint8_t *)"ERAM", 4, replacement) == -1 &&
               errno == EBUSY);
        assert(hpclang_port_backup_remove(1, (const uint8_t *)"ERAM", 4) == -1 && errno == EBUSY);
    }
    put_word(0x8611d, 0);
    put_word(0x806f8, 0x94000);
    put_word(0x806fd, 0x9400f);
    /* A stack ROMPTR has unresolved command semantics. A later slot still
     * pins the ERAM record directly, or via an ACPTR inside a list. */
    put_word(0x94000, 0x95000);
    put_word(0x95000, 0x2e92);
    put_word(0x95005, 123);
    put_word(0x96000, 0x2a74);
    put_word(0x96005, 0x2baa);
    put_word(0x9600a, 0x40005);
    put_word(0x9600f, 0x23c21);
    put_word(0x96014, 0x312b);
    const uint32_t stack_targets[] = {0x40005, 0x96000};
    for (unsigned i = 0; i < sizeof stack_targets / sizeof stack_targets[0]; ++i) {
        put_word(0x94005, stack_targets[i]);
        assert(hpclang_port_backup_replace(1, (const uint8_t *)"ERAM", 4, replacement) == -1 &&
               errno == EBUSY);
        assert(hpclang_port_backup_remove(1, (const uint8_t *)"ERAM", 4) == -1 && errno == EBUSY);
    }
    put_word(0x9600a, 0x60000);
    const struct hpclang_rpl_reader reader = {mapped_read, NULL};
    assert(hpclang_rpl_stack_reference_overlap(&reader, 0x40000, 0x40010,
                                               hpclang_rpl_reference_composite_overlap) ==
           HPCLANG_RPL_SPAN_UNSUPPORTED);
    assert(hpclang_port_backup_remove(1, (const uint8_t *)"ERAM", 4) == -1 && errno != EBUSY);
    uint32_t tagged_address = 0xabc40005;
    port1_test_root = &tagged_address;
    port1_test_root_mask = 0xfffff;
    assert(hpclang_port_backup_replace(1, (const uint8_t *)"ERAM", 4, replacement) == -1 &&
           errno == EBUSY);
    assert(hpclang_port_backup_remove(1, (const uint8_t *)"ERAM", 4) == -1 && errno == EBUSY);
    assert(tagged_address == 0xabc40005);
    port1_test_root = NULL;
    port1_cpu_address = 0x40005;
    assert(hpclang_port_backup_replace(1, (const uint8_t *)"ERAM", 4, replacement) == -1 &&
           errno == EBUSY);
    assert(hpclang_port_backup_remove(1, (const uint8_t *)"ERAM", 4) == -1 && errno == EBUSY);
    port1_cpu_address = 0;
    /* A live backup in the last Flash bank can also refer to this ERAM record. */
    unsigned before_flash_writes = flash_writes;
    port2_available = 1;
    memset(flash, 15, sizeof flash);
    put_word(0x97000, 0x2baa);
    put_word(0x97005, 0x40005);
    put_word(0x9700a, 0x23c21);
    /* A saved directory containing an ACPTR as its sole entry. */
    put_word(0x97100, 0x2a96);
    put_word(0x97105, 0x7ff);
    put_word(0x97108, 10);
    put_word(0x9710d, 0);
    put_word(0x97112, 0);
    put_word(0x97114, 0x2baa);
    put_word(0x9711e, 0x23c21);
    struct hpclang_rpl_reader bank_reader;
    assert(hpclang_rpl_stock_port2_reader(5, &bank_reader));
    const struct
    {
        uint32_t address, span, target;
        int pins;
    } cases[] = {{0x97000, 15, 0x40005, 1}, {0x97100, 35, 0x90000, 0}, {0x97100, 35, 0x40005, 1}};
    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        put_word(0x97119, cases[i].target);
        uint8_t *record;
        uint32_t bytes;
        assert(!hpclang_rpl_flash_encode_backup(&reader, cases[i].address, cases[i].span, NULL, 0,
                                                &record, &bytes));
        for (uint32_t n = 0; n < bytes * 2u; ++n)
            flash[5][0x20au + n] = (record[n / 2u] >> (4u * (n & 1u))) & 15u;
        free(record);
        assert(hpclang_rpl_flash_record_overlap(&bank_reader, 0x40000, 0x40010) == cases[i].pins);
        if (cases[i].pins) {
            assert(hpclang_port_backup_remove(1, (const uint8_t *)"ERAM", 4) == -1 &&
                   errno == EBUSY);
            assert(hpclang_port_backup_replace(1, (const uint8_t *)"ERAM", 4, replacement) == -1 &&
                   errno == EBUSY);
        }
    }
    /* Put an unsupported compact directory array before the live alias in the
     * same bank. The public edit must still report the specific busy result. */
    put_word(0x97200, 0x29e8);
    put_word(0x97205, 20);
    put_word(0x9720a, 0x2a96);
    put_word(0x9720f, 1);
    put_word(0x97214, 0);
    uint8_t *prefix;
    uint32_t bytes;
    assert(!hpclang_rpl_flash_encode_backup(&reader, 0x97200, 25, NULL, 0, &prefix, &bytes));
    uint32_t next = 0x20au + bytes * 2u;
    memmove(flash[5] + next, flash[5] + 0x20au, sizeof flash[5] - next);
    for (uint32_t n = 0; n < bytes * 2u; ++n)
        flash[5][0x20au + n] = (prefix[n / 2u] >> (4u * (n & 1u))) & 15u;
    free(prefix);
    assert(hpclang_port_backup_replace(1, (const uint8_t *)"ERAM", 4, replacement) == -1 &&
           errno == EBUSY);
    assert(hpclang_port_backup_remove(1, (const uint8_t *)"ERAM", 4) == -1 && errno == EBUSY);
    flash[5][next] = flash[5][next + 1] = 0;
    assert(hpclang_rpl_flash_record_overlap(&bank_reader, 0x40000, 0x40010) ==
           HPCLANG_RPL_SPAN_UNSUPPORTED);
    flash[5][0x20au] = flash[5][0x20bu] = 0;
    assert(hpclang_port_backup_remove(1, (const uint8_t *)"ERAM", 4) == -1 && errno != EBUSY);
    /* X's config is a DOCOL containing one ACPTR. Only the second library
     * points inside ERAM. The two objects have independent native CRCs. */
    const char *configs[] = {
        "04b20f3000108510b7000000000000000050000d9d20aab200000912c32b21303f95",
        "04b20f3000108510b7000000000000000050000d9d20aab205000412c32b21309b22",
    };
    uint8_t header[4];
    hpclang_rpl_flash_record_header(header, hpclang_rpl_flash_record_bytes(68));
    memset(flash[5], 15, sizeof flash[5]);
    for (unsigned n = 0; n < 8; ++n)
        flash[5][0x20a + n] = (header[n / 2] >> (4 * (n % 2))) & 15;
    for (int i = 0; i < 2; ++i) {
        for (unsigned n = 0; n < 68; ++n) {
            char digit = configs[i][n];
            flash[5][0x212 + n] = digit <= '9' ? digit - '0' : digit - 'a' + 10;
        }
        assert(hpclang_rpl_flash_record_overlap(&bank_reader, 0x40000, 0x40010) == i);
    }
    assert(hpclang_port_backup_replace(1, (const uint8_t *)"ERAM", 4, replacement) == -1 &&
           errno == EBUSY);
    assert(hpclang_port_backup_remove(1, (const uint8_t *)"ERAM", 4) == -1 && errno == EBUSY);
    /* Move the same library into Port 0 and empty the Flash bank. Its
     * configuration still holds the only known reference to the ERAM record. */
    const uint32_t port0 = 0xffe00;
    put_word(0x80716, port0);
    memcpy(memory + port0, flash[5] + 0x212, 68);
    put_word(port0 + 68, 0);
    memset(flash[5], 15, sizeof flash[5]);
    assert(hpclang_rpl_port0_record_overlap(&reader, 0x40000, 0x40010) == 1);
    assert(!hpclang_rpl_port0_record_overlap(&reader, 0x40006, 0x40010));
    assert(hpclang_port_backup_replace(1, (const uint8_t *)"ERAM", 4, replacement) == -1 &&
           errno == EBUSY);
    assert(hpclang_port_backup_remove(1, (const uint8_t *)"ERAM", 4) == -1 && errno == EBUSY);
    /* Export the same DOCOL through a backwards link instead of configuring it
     * as a startup program. The link table replaces the original CRC. */
    put_word(port0 + 5, 88);
    put_word(port0 + 29, 64 - 29);
    put_word(port0 + 34, 0);
    put_word(port0 + 64, 0x2a4e);
    put_word(port0 + 69, 15);
    /* The first exported DOCOL has only its prologue before the CRC.
     * Its unreadable body must not hide the second, independent export. */
    put_word(port0 + 74, 84 - 74);
    /* The second export can name a program, a list, the ACPTR itself, or a tagged ACPTR. */
    const struct
    {
        uint32_t prologue, offset;
    } exports[] = {{0x2d9d, 39}, {0x2a74, 39}, {0x2d9d, 44}, {0x2afc, 39}};
    for (unsigned i = 0; i < sizeof exports / sizeof exports[0]; ++i) {
        put_word(port0 + 39, exports[i].prologue);
        if (exports[i].prologue == 0x2afc) {
            /* One-character tag X followed by the banked pointer. */
            put_word(port0 + 44, 0x5801);
            put_word(port0 + 48, 0x2baa);
            put_word(port0 + 53, 0x40005);
            put_word(port0 + 58, 0x23c21);
        }
        put_word(port0 + 79, (exports[i].offset - 79u) & 0xfffff);
        put_word(port0 + 84, 0x2d9d);
        uint32_t crc = 0;
        for (unsigned n = 5; n < 89; ++n)
            crc = (crc >> 4) ^ (((crc ^ memory[port0 + n]) & 15u) * 0x1081u);
        for (unsigned n = 0; n < 4; ++n)
            memory[port0 + 89 + n] = (crc >> (4 * n)) & 15u;
        put_word(port0 + 93, 0);
        assert(hpclang_rpl_port0_record_overlap(&reader, 0x40000, 0x40010) == 1);
        assert(hpclang_rpl_port0_record_overlap(&reader, 0x40006, 0x40010) ==
               HPCLANG_RPL_SPAN_UNSUPPORTED);
        assert(hpclang_port_backup_replace(1, (const uint8_t *)"ERAM", 4, replacement) == -1 &&
               errno == EBUSY);
        assert(hpclang_port_backup_remove(1, (const uint8_t *)"ERAM", 4) == -1 && errno == EBUSY);
    }
    /* Recall the tagged-export library onto the data stack and empty Port 0.
     * The live alias now exists only inside the copy on the stack. */
    memcpy(memory + 0x98000, memory + port0, 93);
    put_word(port0, 0);
    assert(hpclang_port_backup_remove(1, (const uint8_t *)"ERAM", 4) == -1 && errno != EBUSY);
    put_word(0x94005, 0x98000);
    assert(hpclang_rpl_stack_reference_overlap(&reader, 0x40005, 0x40006,
                                               hpclang_rpl_reference_composite_overlap) == 1);
    assert(hpclang_rpl_stack_reference_overlap(&reader, 0x40006, 0x40010,
                                               hpclang_rpl_reference_composite_overlap) ==
           HPCLANG_RPL_SPAN_UNSUPPORTED);
    assert(hpclang_port_backup_replace(1, (const uint8_t *)"ERAM", 4, replacement) == -1 &&
           errno == EBUSY);
    assert(hpclang_port_backup_remove(1, (const uint8_t *)"ERAM", 4) == -1 && errno == EBUSY);
    assert(flash_writes == before_flash_writes);
    port2_available = 0;
    assert(reject_next_write);
    reject_next_write = 0;
    hpclang_object_release(value);
    hpclang_object_release(replacement);
}

int main(void)
{
    test_discovery();
    test_library_query();
    test_ram_library_binding();
    test_flash();
    fixture();
    test_port_cpp(invalidate_cpp_fixture);
    unavailable = 0;
    fixture();
    struct hpclang_port_iterator *iterator = hpclang_port_iterator_open(0);
    assert(iterator);
    struct hpclang_object *object = hpclang_port_backup_get(0, (const uint8_t *)"PORTZERO", 8);
    assert(object);
    /* Existing snapshots must survive loss of the original mapping. */
    memset(memory, 0, sizeof(memory));
    unavailable = 1;
    struct hpclang_port_entry entry = {.size = sizeof(entry),
                                       .version = HPCLANG_PORT_ENTRY_VERSION};
    assert(hpclang_port_iterator_read(iterator, &entry) == 1);
    assert(entry.kind == HPCLANG_PORT_BACKUP && entry.name_length == 8);
    assert(memcmp(entry.name, "PORTZERO", 8) == 0);
    assert(hpclang_port_iterator_read(iterator, &entry) == 0);
    assert(hpclang_port_iterator_read(iterator, &entry) == 0);
    int64_t value;
    assert(hpclang_object_integer_i64(object, &value) == 0 && value == 123);
    hpclang_object_release(object);
    hpclang_port_iterator_close(iterator);
    hpclang_port_iterator_close(NULL);
    assert(!hpclang_port_iterator_open(0) && errno == EIO);
    unavailable = 0;
    fixture();
    port1_available = 1;
    assert(hpclang_port1_append_offset() == 0);
    memcpy(memory, memory + 0xfffc0, 54);
    assert(hpclang_port1_append_offset() == 54);
    unavailable = 1;
    assert(hpclang_port1_append_offset() == -1 && errno == EIO);
    unavailable = 0;
    iterator = hpclang_port_iterator_open(1);
    assert(iterator && hpclang_port_iterator_read(iterator, &entry) == 1);
    assert(entry.kind == HPCLANG_PORT_BACKUP && entry.name_length == 8);
    assert(hpclang_port_iterator_read(iterator, &entry) == 0);
    hpclang_port_iterator_close(iterator);
    object = hpclang_port_backup_get(1, (const uint8_t *)"PORTZERO", 8);
    assert(object && hpclang_object_integer_i64(object, &value) == 0 && value == 123);
    memory[53] ^= 1;
    assert(hpclang_port1_append_offset() == -1 && errno == EILSEQ);
    assert(!hpclang_port_iterator_open(1) && errno == EILSEQ);
    /* A Port 1 snapshot is independent of both native mapping and bank state. */
    port1_available = 0;
    memset(memory, 0, 54);
    assert(hpclang_object_integer_i64(object, &value) == 0 && value == 123);
    hpclang_object_release(object);
    assert(!hpclang_port_backup_get(0, (const uint8_t *)"portzero", 8) && errno == ENOENT);
    assert(!hpclang_port_backup_get(0, NULL, 1) && errno == EINVAL);
    assert(!hpclang_port_iterator_open(3) && errno == EINVAL);
    assert(!hpclang_port_iterator_open(1) && errno == ENOSYS);
    assert(hpclang_port1_append_offset() == -1 && errno == ENOSYS);
    assert(!hpclang_port_iterator_open(2) && errno == ENOSYS);
    boot.saturn_state = 0;
    assert(!hpclang_port_iterator_open(0) && errno == ENOSYS);
    boot.saturn_state = 1;
    device.family = HPCLANG_FAMILY_HP39;
    assert(!hpclang_port_iterator_open(0) && errno == ENOSYS);
    device.family = HPCLANG_FAMILY_HP48;
    iterator = hpclang_port_iterator_open(0);
    assert(iterator);
    entry.version = 0;
    assert(hpclang_port_iterator_read(iterator, &entry) == -1 && errno == EINVAL);
    entry.version = HPCLANG_PORT_ENTRY_VERSION;
    assert(hpclang_port_iterator_read(iterator, &entry) == 1);
    hpclang_port_iterator_close(iterator);
    memory[0xfffc0 + 15] ^= 1;
    assert(!hpclang_port_iterator_open(0) && errno == EILSEQ);
    assert(!hpclang_port_backup_get(0, (const uint8_t *)"PORTZERO", 8) && errno == EILSEQ);
    memset(memory, 0, sizeof(memory));
    assert(!hpclang_port_iterator_open(0) && errno == EILSEQ);
    fixture();
    memory[0xfffc0] = 0;
    memory[0xfffc1] = 0;
    memory[0xfffc2] = 0;
    memory[0xfffc3] = 0;
    memory[0xfffc4] = 0;
    iterator = hpclang_port_iterator_open(0);
    assert(iterator && hpclang_port_iterator_read(iterator, &entry) == 0);
    hpclang_port_iterator_close(iterator);
    assert(!hpclang_port_library_get(0, 123) && errno == ENOENT);
    assert(!hpclang_port_library_get(0, 0x1000) && errno == EINVAL);
    const char *library = "04b2062000108510b7000000000000000000000d5c2";
    for (uint32_t i = 0; library[i]; ++i)
        memory[0xfffc0 + i] =
            (uint8_t)(library[i] <= '9' ? library[i] - '0' : library[i] - 'a' + 10);
    memset(memory + 0xfffc0 + 43, 0, 5);
    object = hpclang_port_library_get(0, 123);
    assert(object);
    memcpy(memory, memory + 0xfffc0, 48);
    port1_available = 1;
    device.family = HPCLANG_FAMILY_HP4950;
    struct hpclang_object *port1_library = hpclang_port_library_get(1, 123);
    assert(port1_library && hpclang_object_kind(port1_library) == HPCLANG_OBJECT_LIBRARY);
    port1_available = 0;
    device.family = HPCLANG_FAMILY_HP48;
    memset(memory, 0, sizeof(memory));
    assert(hpclang_object_kind(object) == HPCLANG_OBJECT_LIBRARY);
    assert(hpclang_object_kind(port1_library) == HPCLANG_OBJECT_LIBRARY);
    assert(hpclang_port_library_number(port1_library) == 123);
    uint8_t title[] = {0xff, 0xff, 0xff};
    assert(hpclang_port_library_title(port1_library, title, 1) == 1 && title[0] == 'X');
    hpclang_object_release(port1_library);
    /* Imported library 123 with a two-byte calculator title, then an empty title. */
    static const uint8_t raw_title[] = {0x40, 0x2b, 0x80, 0x02, 0x00, 0x02, 0x00, 0xe9,
                                        0x02, 0x7b, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                        0x00, 0x00, 0x00, 0x00, 0x00, 0x42, 0x0b};
    struct hpclang_object *named = hpclang_port_library_import(raw_title, 45);
    uint8_t file[8 + sizeof raw_title + 1] = "HPHP49-C";
    memcpy(file + 8, raw_title, sizeof raw_title);
    size_t file_bytes = sizeof file - 1;
    struct hpclang_object *from_file = hpclang_port_library_import_file(file, file_bytes);
    assert(from_file && hpclang_port_library_number(from_file) == 123);
    uint8_t output[sizeof file];
    memset(output, 0xcc, sizeof output);
    assert(hpclang_port_library_export_file(from_file, NULL, 0) == (int)file_bytes);
    assert(hpclang_port_library_export_file(from_file, output, file_bytes - 1) == -1 &&
           errno == ENOBUFS);
    for (size_t i = 0; i < sizeof output; ++i)
        assert(output[i] == 0xcc);
    assert(hpclang_port_library_export_file(from_file, output, file_bytes) == (int)file_bytes);
    assert(!memcmp(output, file, file_bytes) && output[file_bytes] == 0xcc);
    hpclang_object_release(from_file);
    assert(!hpclang_port_library_import_file(NULL, file_bytes) && errno == EINVAL);
    for (size_t i = 0; i < file_bytes; ++i)
        assert(!hpclang_port_library_import_file(file, i) && errno == EILSEQ);
    assert(!hpclang_port_library_import_file(file, sizeof file) && errno == EILSEQ);
    const size_t bad_bytes[] = {0, 8, file_bytes - 2, file_bytes - 1};
    for (size_t i = 0; i < sizeof bad_bytes / sizeof bad_bytes[0]; ++i) {
        file[bad_bytes[i]] ^= 0x80;
        assert(!hpclang_port_library_import_file(file, file_bytes) && errno == EILSEQ);
        file[bad_bytes[i]] ^= 0x80;
    }
    assert(named && hpclang_port_library_title(named, NULL, 0) == 2);
    assert(hpclang_port_library_title(named, NULL, 1) == -1 && errno == EINVAL);
    assert(hpclang_port_library_title(named, title, 1) == -1 && errno == ENOBUFS);
    assert(title[0] == 'X' && title[1] == 0xff);
    assert(hpclang_port_library_title(named, title, 2) == 2);
    assert(title[0] == 0 && title[1] == 0xe9 && title[2] == 0xff);
    hpclang_object_release(named);
    static const uint8_t empty_title[] = {0x40, 0x2b, 0x40, 0x02, 0x00, 0x00, 0x00,
                                          0x7b, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                          0x00, 0x00, 0x00, 0x00, 0xd0, 0x32, 0x05};
    named = hpclang_port_library_import(empty_title, 41);
    assert(named && hpclang_port_library_title(named, &title[2], 0) == 0 && title[2] == 0xff);
    hpclang_object_release(named);
    uint8_t exported[23];
    memset(exported, 0xff, sizeof exported);
    assert(hpclang_port_library_export(object, NULL, 0) == 43);
    assert(hpclang_port_library_export(object, NULL, 1) == -1 && errno == EINVAL);
    assert(hpclang_port_library_export(object, exported, 21) == -1 && errno == ENOBUFS);
    for (size_t i = 0; i < sizeof exported; ++i)
        assert(exported[i] == 0xff);
    assert(hpclang_port_library_export(object, exported, 22) == 43);
    assert(!memcmp(exported, object->data, 22) && !(exported[21] & 0xf0) && exported[22] == 0xff);
    struct hpclang_object *library_snapshot = hpclang_port_library_import(exported, 43);
    assert(library_snapshot && library_snapshot->nibble_count == object->nibble_count);
    assert(hpclang_port_library_number(library_snapshot) == 123);
    assert(hpclang_port_library_number(NULL) == -1 && errno == EINVAL);
    assert(!memcmp(library_snapshot->data, object->data, (object->nibble_count + 1) / 2));
    assert(!hpclang_port_library_import(NULL, object->nibble_count) && errno == EINVAL);
    assert(!hpclang_port_library_import(object->data, object->nibble_count - 1) && errno == EILSEQ);
    object->data[0] ^= 1;
    assert(!hpclang_port_library_import(object->data, object->nibble_count) && errno == EILSEQ);
    object->data[0] ^= 1;
    object->data[(object->nibble_count - 1) / 2] ^= 1;
    assert(hpclang_port_library_export(object, exported, sizeof exported) == -1 && errno == EILSEQ);
    assert(!memcmp(exported, library_snapshot->data, 22));
    assert(hpclang_port_library_number(object) == -1 && errno == EILSEQ);
    assert(hpclang_port_library_title(object, title, sizeof title) == -1 && errno == EILSEQ);
    assert(title[0] == 0 && title[1] == 0xe9 && title[2] == 0xff);
    assert(!hpclang_port_library_import(object->data, object->nibble_count) && errno == EILSEQ);
    hpclang_object_release(object);
    fixture();
    object = hpclang_port_backup_get(0, (const uint8_t *)"PORTZERO", 8);
    assert(object);
    assert(hpclang_port_library_export(object, NULL, 0) == -1 && errno == EINVAL);
    assert(hpclang_port_library_number(object) == -1 && errno == EINVAL);
    assert(hpclang_port_library_title(object, NULL, 0) == -1 && errno == EINVAL);
    memset(memory, 0, sizeof(memory));
    put_word(0x806ee, 0x84000);
    put_word(0x806f3, 0x85000);
    put_word(0x806f8, 0x90000);
    put_word(0x806fd, 0x90005);
    put_word(0x80e9b, (0x90000 - 0x85000) / 5);
    put_word(0x80711, 0x92000);
    put_word(0x8071b, 0x92000);
    put_word(0x92000, 0x02a96);
    put_word(0x80716, 0x9200d);
    check_port0_terminal(object, library_snapshot);
    assert(hpclang_port_backup_create(0, (const uint8_t *)"NEW", 3, object) == 0);
    assert(hpclang_port_backup_create(0, (const uint8_t *)"NEW", 3, object) == -1 &&
           errno == EEXIST);
    struct hpclang_object *copy = hpclang_port_backup_get(0, (const uint8_t *)"NEW", 3);
    assert(copy && hpclang_object_integer_i64(copy, &value) == 0 && value == 123);
    hpclang_object_release(copy);
    struct hpclang_object *replacement = NULL;
    assert(hpclang_object_create_string((const uint8_t *)"replacement", 11, &replacement) == 0);
    assert(hpclang_port_backup_replace(0, (const uint8_t *)"NEW", 3, replacement) == 0);
    copy = hpclang_port_backup_get(0, (const uint8_t *)"NEW", 3);
    assert(copy && hpclang_object_kind(copy) == HPCLANG_OBJECT_STRING);
    hpclang_object_release(copy);
    assert(hpclang_port_backup_replace(0, (const uint8_t *)"NEW", 3, object) == 0);
    copy = hpclang_port_backup_get(0, (const uint8_t *)"NEW", 3);
    assert(copy && hpclang_object_integer_i64(copy, &value) == 0 && value == 123);
    hpclang_object_release(copy);
    hpclang_object_release(replacement);
    assert(hpclang_port_backup_remove(0, (const uint8_t *)"NEW", 3) == 0);
    assert(!hpclang_port_backup_get(0, (const uint8_t *)"NEW", 3) && errno == ENOENT);
    assert(hpclang_port_backup_remove(0, (const uint8_t *)"NEW", 3) == -1 && errno == ENOENT);
    assert(hpclang_port_backup_replace(0, (const uint8_t *)"NEW", 3, object) == -1 &&
           errno == ENOENT);
    assert(hpclang_port_backup_remove(0, NULL, 1) == -1 && errno == EINVAL);
    assert(hpclang_port_backup_remove(3, NULL, 0) == -1 && errno == EINVAL);
    assert(hpclang_port_backup_remove(1, NULL, 0) == -1 && errno == ENOSYS);
    assert(hpclang_port_backup_replace(2, NULL, 0, object) == -1 && errno == ENOSYS);
    boot.saturn_state = 0;
    assert(hpclang_port_backup_remove(0, NULL, 0) == -1 && errno == ENOSYS);
    boot.saturn_state = 1;
    assert(hpclang_port_backup_create(0, NULL, 1, object) == -1 && errno == EINVAL);
    assert(hpclang_port_backup_create(3, NULL, 0, object) == -1 && errno == EINVAL);
    assert(hpclang_port_backup_create(1, NULL, 0, object) == -1 && errno == ENOSYS);
    assert(hpclang_port_backup_create(0, NULL, 0, NULL) == -1 && errno == EINVAL);
    device.family = HPCLANG_FAMILY_HP4950;
    port1_available = 1;
    check_port1_terminal(object, library_snapshot);
    memory[port1_limit] = 11;
    assert(hpclang_port_backup_create(1, (const uint8_t *)"ERAM", 4, object) == 0);
    copy = hpclang_port_backup_get(1, (const uint8_t *)"ERAM", 4);
    assert(copy && hpclang_object_integer_i64(copy, &value) == 0 && value == 123);
    hpclang_object_release(copy);
    assert(memory[port1_limit] == 11);
    assert(hpclang_port_backup_create(1, (const uint8_t *)"ERAM", 4, object) == -1 &&
           errno == EEXIST);
    reject_next_write = 1;
    assert(!hpclang_port_backup_replace(1, (const uint8_t *)"ERAM", 4, object));
    assert(hpclang_port_backup_replace(1, (const uint8_t *)"MISS", 4, object) == -1 &&
           errno == ENOENT);
    assert(hpclang_port_backup_remove(1, (const uint8_t *)"MISS", 4) == -1 && errno == ENOENT);
    /* A Port 0 backup containing an ACPTR to this Port 1 record pins it
     * even when neither TEMP nor HOME holds the reference. */
    const struct hpclang_rpl_reader stock = {mapped_read, NULL};
    const uint32_t pointer = 0xa0000u, backup = 0xa1000u;
    put_word(pointer, 0x2baau);
    put_word(pointer + 5, 0x40005u);
    put_word(pointer + 10, 0x23c21u);
    uint8_t *packed_pin;
    uint32_t pin_span;
    assert(!hpclang_rpl_backup_encode(&stock, pointer, 15, NULL, 0, &packed_pin, &pin_span));
    for (uint32_t n = 0; n < pin_span; ++n)
        memory[backup + n] = (packed_pin[n / 2] >> (4u * (n & 1u))) & 15u;
    free(packed_pin);
    uint8_t original_start[5];
    memcpy(original_start, memory + 0x80716, sizeof original_start);
    put_word(0x80716, backup);
    assert(!hpclang_object_create_string((const uint8_t *)"changed", 7, &replacement));
    assert(hpclang_port_backup_replace(1, (const uint8_t *)"ERAM", 4, replacement) == -1 &&
           errno == EBUSY);
    assert(hpclang_port_backup_remove(1, (const uint8_t *)"ERAM", 4) == -1 && errno == EBUSY);
    hpclang_object_release(replacement);
    memcpy(memory + 0x80716, original_start, sizeof original_start);
    assert(reject_next_write);
    reject_next_write = 0;
    port1_limit = 0;
    assert(!hpclang_port_backup_replace(1, (const uint8_t *)"ERAM", 4, object));
    assert(hpclang_port_backup_create(1, (const uint8_t *)"OTHER", 5, object) == -1 &&
           errno == ENOSPC);
    writable = 0;
    assert(hpclang_port_backup_create(0, NULL, 0, object) == -1 && errno == ENOSYS);
    assert(hpclang_port_library_create(0, library_snapshot) == -1 && errno == ENOSYS);
    writable = 1;
    assert(hpclang_port_library_create(0, NULL) == -1 && errno == EINVAL);
    assert(hpclang_port_library_create(0, object) == -1 && errno == EINVAL);
    assert(hpclang_port_library_create(3, library_snapshot) == -1 && errno == EINVAL);
    assert(hpclang_port_library_create(1, library_snapshot) == -1 && errno == ENOSPC);
    port1_available = 0;
    assert(hpclang_port_library_create(1, library_snapshot) == -1 && errno == ENOSYS);
    port1_available = 1;
    port1_limit = 0x2000;
    assert(hpclang_port_library_create(2, library_snapshot) == -1 && errno == ENOSYS);
    boot.saturn_state = 0;
    assert(hpclang_port_library_create(0, library_snapshot) == -1 && errno == ENOSYS);
    boot.saturn_state = 1;
    library_snapshot->data[21] ^= 1;
    assert(hpclang_port_library_create(0, library_snapshot) == -1 && errno == EILSEQ);
    library_snapshot->data[21] ^= 1;
    assert(hpclang_port_library_create(0, library_snapshot) == 0);
    assert(hpclang_port_library_create(0, library_snapshot) == -1 && errno == EEXIST);
    assert(hpclang_port_library_create(1, library_snapshot) == 0);
    assert(hpclang_port_library_create(1, library_snapshot) == -1 && errno == EEXIST);
    copy = hpclang_port_backup_get(1, (const uint8_t *)"ERAM", 4);
    assert(copy && hpclang_object_integer_i64(copy, &value) == 0 && value == 123);
    hpclang_object_release(copy);
    copy = hpclang_port_library_get(1, 123);
    assert(copy && copy->nibble_count == library_snapshot->nibble_count);
    assert(!memcmp(copy->data, library_snapshot->data, (copy->nibble_count + 1) / 2));
    hpclang_object_release(copy);
    copy = hpclang_port_library_get(0, 123);
    assert(copy && copy->nibble_count == library_snapshot->nibble_count);
    assert(!memcmp(copy->data, library_snapshot->data, (copy->nibble_count + 1) / 2));
    hpclang_object_release(copy);
    port2_available = 1;
    format_empty_flash();
    assert(hpclang_port_library_create(2, library_snapshot) == 0);
    assert(hpclang_port_library_create(2, library_snapshot) == -1 && errno == EEXIST);
    copy = hpclang_port_library_get(2, 123);
    assert(copy && copy->nibble_count == library_snapshot->nibble_count);
    assert(!memcmp(copy->data, library_snapshot->data, (copy->nibble_count + 1) / 2));
    boot.model = device.model = HPCLANG_MODEL_HP50G;
    struct hpclang_rpl_memory_bounds edit_bounds = {
        .magic = HPCLANG_RPL_BOUNDS_MAGIC, .temp_limit = 0xa0000u, .user_limit = 0xb0000u};
    boot.platform_cookie = (uintptr_t)&edit_bounds | HPCLANG_PLATFORM_COOKIE_RPL_BOUNDS_TAG;
    unsigned before_remove = flash_writes;
    assert(hpclang_port_library_remove(2, 4096) == -1 && errno == EINVAL);

    const uint32_t catalog = 0x8611du, home = 0x92000u;
    put_word(0x80711, home);
    put_word(home, 0x2a96);
    put_word(home + 5, 1);
    put_word(home + 8, 123);
    assert(hpclang_port_library_replace(0, library_snapshot) == -1 && errno == EBUSY);
    assert(hpclang_port_library_remove(0, 123) == -1 && errno == EBUSY);
    assert(hpclang_port_library_remove(1, 123) == -1 && errno == EBUSY);
    assert(hpclang_port_library_replace(1, library_snapshot) == -1 && errno == EBUSY);
    assert(hpclang_port_library_remove(2, 123) == -1 && errno == EBUSY);
    assert(hpclang_port_library_replace(2, library_snapshot) == -1 && errno == EBUSY);
    put_word(home + 5, 0);
    put_word(catalog, 1);
    put_word(catalog + 3, 123);
    assert(hpclang_port_library_replace(0, library_snapshot) == -1 && errno == EBUSY);
    assert(hpclang_port_library_remove(0, 123) == -1 && errno == EBUSY);
    assert(hpclang_port_library_remove(1, 123) == -1 && errno == EBUSY);
    assert(hpclang_port_library_replace(1, library_snapshot) == -1 && errno == EBUSY);
    assert(hpclang_port_library_remove(2, 123) == -1 && errno == EBUSY);
    assert(hpclang_port_library_replace(2, library_snapshot) == -1 && errno == EBUSY);
    put_word(catalog, 0);
    reject_next_write = 1;
    assert(!hpclang_port_library_replace(1, library_snapshot));
    assert(hpclang_port_library_remove(1, 124) == -1 && errno == ENOENT);
    assert(reject_next_write);
    reject_next_write = 0;
    assert(flash_writes == before_remove);
    uint8_t *original_flash = malloc(sizeof flash);
    assert(original_flash);
    memcpy(original_flash, flash, sizeof flash);
    /* An ambiguous ID across banks must leave both copies untouched. */
    memcpy(flash[1] + 0x20a, flash[0] + 0x20a, 64);
    assert(hpclang_port_library_remove(2, 123) == -1 && errno == EILSEQ);
    assert(flash_writes == before_remove);
    memcpy(flash, original_flash, sizeof flash);
    assert(!hpclang_port_library_remove(2, 123));
    /* Status is two nibbles; all of the payload and the other banks stay put. */
    assert(original_flash[0x20a] == 3 && original_flash[0x20b] == 5);
    original_flash[0x20a] = original_flash[0x20b] = 0;
    assert(!memcmp(original_flash, flash, sizeof flash));
    free(original_flash);
    assert(!hpclang_port_library_get(2, 123) && errno == ENOENT);
    assert(hpclang_port_library_remove(2, 123) == -1 && errno == ENOENT);
    hpclang_object_release(library_snapshot);
    assert(hpclang_object_kind(copy) == HPCLANG_OBJECT_LIBRARY);
    hpclang_object_release(copy);
    hpclang_object_release(object);
    /* Store and retrieve a saved directory using only the ERAM bank reader. */
    const uint8_t empty_directory[] = {0x96, 0x2a, 0xf0, 0x7f, 0, 0, 0};
    struct hpclang_object *dir = malloc(sizeof(*dir) + sizeof(empty_directory));
    assert(dir);
    dir->kind = HPCLANG_OBJECT_DIRECTORY;
    dir->native_prologue = 0x2a96;
    dir->nibble_count = 13;
    memcpy(dir->data, empty_directory, sizeof(empty_directory));
    assert(!hpclang_port_backup_create(1, (const uint8_t *)"DIR", 3, dir));
    copy = hpclang_port_backup_get(1, (const uint8_t *)"DIR", 3);
    assert(copy && copy->kind == HPCLANG_OBJECT_DIRECTORY && copy->nibble_count == 13);
    assert(!memcmp(copy->data, dir->data, sizeof(empty_directory)));
    hpclang_object_release(copy);
    hpclang_object_release(dir);
    test_maximum_flash_backup();
    test_startup_order();
    test_port1_new_records();
    test_port1_existing_records();
    test_port1_live_pins();
    test_library_registration();
    test_port0_backup_below_library();
    return 0;
}
