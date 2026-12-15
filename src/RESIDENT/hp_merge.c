#include "heap_merge_next.h"
#include "heap_block.h"

void heap_merge_next(HeapBlock *blk)
{
    HeapBlock *next = blk->next;
    HeapBlock *successor;

    if (next != 0) {
        successor = next->next;
        if (successor != 0) {
            successor->prev = blk;
        }
        blk->next = successor;
        blk->size += next->size + 16;
    }
}
