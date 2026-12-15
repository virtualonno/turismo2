#include "heap_split_block.h"
#include "heap_block.h"

void heap_split_block(HeapBlock *blk, unsigned int size)
{
    HeapBlock *tail, *next;
    unsigned int remaining;

    if (blk->size >= size + 32) {
        tail = (HeapBlock *)((char *)blk + size + 16);
        *tail = *blk;
        next = blk->next;
        blk->size = size;
        remaining = tail->size;
        blk->next = tail;
        tail->prev = blk;
        tail->size = remaining - (size + sizeof(HeapBlock));
        tail->flag = 0;
        if (next)
            next->prev = tail;
    }
}
