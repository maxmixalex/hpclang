#include <stddef.h>
#include <stdint.h>

/* Freestanding CODE support; all overlapping copies stay in owned RAM. */
void *memmove(void *destination, const void *source, size_t count)
{
    volatile uint8_t *out = destination;
    const volatile uint8_t *in = source;
    if ((uintptr_t)out < (uintptr_t)in) {
        for (size_t i = 0; i < count; ++i)
            out[i] = in[i];
    } else {
        while (count) {
            --count;
            out[count] = in[count];
        }
    }
    return destination;
}

void *memset(void *destination, int value, size_t count)
{
    uint8_t *out = destination;
    while (count--)
        *out++ = (uint8_t)value;
    return destination;
}
void *memcpy(void *destination, const void *source, size_t count)
{
    uint8_t *out = destination;
    const uint8_t *in = source;
    while (count--)
        *out++ = *in++;
    return destination;
}
int memcmp(const void *left, const void *right, size_t count)
{
    const uint8_t *a = left, *b = right;
    while (count--) {
        if (*a != *b)
            return *a < *b ? -1 : 1;
        ++a;
        ++b;
    }
    return 0;
}
void __aeabi_memcpy(void *destination, const void *source, size_t count)
{
    memcpy(destination, source, count);
}
void __aeabi_memcpy4(void *destination, const void *source, size_t count)
{
    memcpy(destination, source, count);
}
void __aeabi_memclr4(void *destination, size_t count)
{
    memset(destination, 0, count);
}
