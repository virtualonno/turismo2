#include "runtime/heap_block.h"


struct HeapFreeBlock {
    struct HeapFreeBlock *next, *prev;
    unsigned int size;
    int used;
};

void heap_free(void *ptr)
{
    struct HeapFreeBlock *block = (struct HeapFreeBlock *)ptr - 1;
    struct HeapFreeBlock *neighbor = block->next;

    block->used = 0;
    while (neighbor && !neighbor->used) {
        block = neighbor;
        neighbor = neighbor->next;
    }
    while ((neighbor = block->prev) && !neighbor->used)
        heap_merge_next(block);
}
