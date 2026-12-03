#include "loader.h"
void exercise(u32 *out, volatile u32 *control, const u32 *map, u32 *frame)
{
    u32 code = notebook_code();
    if (!code)
        return;
    hpclang_irq_restore(control[0]);
    unsigned count = 0, total = 0;
#ifdef NOTEBOOK_USER_RETURN
    unsigned n = POOL_PAGES;
#else
    unsigned n = 8;
#endif
    for (; n; n = n > 8 ? 8 : n / 2) {
        while (count < 12 && total + n <= REQUEST_PAGES) {
            unsigned ptr = stock_call(201, 0x100, n * 4096 + 4095);
            if (!ptr)
                break;
            /* Keep this allocation disjoint from the full ERAM record and main RPL RAM. */
            if (!owner(ptr, n * 4096 + 4095) || ptr + n * 4096 + 4095 > 0x08020000)
                for (;;) {
                }
            u32 first = (ptr + 4095) & ~4095u;
#ifdef NOTEBOOK_USER_RETURN
            /* The lease record must fit before the first mapped page. */
            if (n == POOL_PAGES && first - ptr < 168) {
                if (stock_call(101, ptr, 0))
                    for (;;) {
                    }
                break;
            }
#endif
            out[8 + 2 * count] = ptr;
            out[9 + 2 * count] = n;
            for (unsigned i = 0; i < n; i++) {
                u32 p = first + i * 4096;
                if ((desc(p) & 0xfff00003u) != 0x08000002u)
                    for (;;) {
                    }
                for (unsigned j = 0; j < 1024; j++)
                    ((volatile u32 *)p)[j] = mark(p, j);
            }
            total += n;
            count++;
        }
    }
#ifdef NOTEBOOK_USER_RETURN
    /* Any block can supply the first mapped pages. Keep the lease in one
     * with enough leading slack, even when the first split block lacks it. */
    if (count && total == REQUEST_PAGES && ((0u - out[8]) & 4095u) < 168) {
        for (unsigned i = 1; i < count; i++) {
            u32 *block = out + 8 + 2 * i;
            if (((0u - block[0]) & 4095u) >= 168) {
                u32 ptr = out[8], pages = out[9];
                out[8] = block[0];
                out[9] = block[1];
                block[0] = ptr;
                block[1] = pages;
                break;
            }
        }
    }
#endif
    if (total != REQUEST_PAGES || (((out[8] + 4095) & ~4095u) - out[8]) < 168) {
        for (unsigned i = count; i; i--)
            if (stock_call(101, out[8 + 2 * (i - 1)], 0))
                for (;;) {
                }
        if (REQUEST_PAGES != POOL_PAGES) {
            /* Verify partial admission against the real KOS allocator. */
            if (!count || total >= REQUEST_PAGES)
                for (;;) {
                }
            for (unsigned i = 0; i < count; i++) {
                out[32 + i] = stock_call(201, 0x100, out[9 + 2 * i] * 4096 + 4095);
                if (!out[32 + i])
                    for (;;) {
                    }
            }
            for (unsigned i = count; i; i--)
                if (stock_call(101, out[32 + i - 1], 0))
                    for (;;) {
                    }
        }
        control[1] = hpclang_irq_save_disable() | 0xc0;
        return;
    }
    volatile u32 *record = (volatile u32 *)out[8]; // leading alignment slack
    record[0] = 0x4b4c4541;
    record[1] = count;
    record[2] = total;
    record[3] = desc(out[8]);
    for (unsigned i = 0; i < count * 2; i++)
        record[4 + i] = out[8 + i];
    split(record, 0, map, frame, code);
#ifdef NOTEBOOK_USER_RETURN
    /* Return the first block last: it holds the allocation list in its alignment slack. */
    record[0] = 0;
    for (unsigned i = count; i; i--)
        if (stock_call(101, record[4 + (i - 1) * 2], 0))
            for (;;) {
            }
#endif
    control[1] = hpclang_irq_save_disable() | 0xc0;
}
