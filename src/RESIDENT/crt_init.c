#include "crt_heap_init.h"

unsigned int g_crt_initial_sp = 0;

extern void boot_init_hardware(void);

void crt_init_heap_and_hardware(void)
{
    crt_init_heap();
    boot_init_hardware();
}

void *memset(void *dest, int value, unsigned int size)
{
    unsigned int half, fill, count, tail;
    unsigned int *words;
    unsigned int end = -1;

    if (!size)
        return dest;
    fill = value & 0xff;
    if (size < 4) {
        unsigned char *p = dest;
        if (--size != end) {
            do {
                *p++ = fill;
            } while (size--);
        }
    } else {
        count = (unsigned int)dest & 3;
        half = fill | (fill << 8);
        fill = half | (half << 16);
        if (count) {
            __asm__ volatile ("swr %1, %0" : "=m"(*(unsigned char *)dest)
                              : "r"(fill) : "memory");
            count = 4 - count;
            dest = (unsigned char *)dest + count;
            size -= count;
        }
        words = dest;
        count = size >> 2;
        tail = size & 3;
        if (--count != end) {
            do {
                *words++ = fill;
            } while (count--);
        }
        if (tail) {
            /* SWL writes from the aligned word start through the last byte. */
            __asm__ volatile ("swl %2, %0"
                              : "=m"(*((unsigned char *)words + tail - 1)),
                                "=m"(*(unsigned char *)words)
                              : "r"(fill) : "memory");
        }
    }
    /* The original returns the aligned destination after a leading SWR. */
    return dest;
}

char *strcpy(char *dest, const char *src)
{
    char *p = dest;
    do {
    } while ((*p++ = *src++) != 0);
    return dest;
}
