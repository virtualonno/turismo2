#include "heap_free.h"
#include "heap_merge_next.h"


void heap_free(void *ptr)
{
    struct Block {
        struct Block *next, *prev;
        unsigned int size;
        int used;
    };
    struct Block *block = (struct Block *)ptr - 1;
    struct Block *neighbor = block->next;

    block->used = 0;
    while (neighbor && !neighbor->used) {
        block = neighbor;
        neighbor = neighbor->next;
    }
    while ((neighbor = block->prev) && !neighbor->used)
        heap_merge_next(block);
}
