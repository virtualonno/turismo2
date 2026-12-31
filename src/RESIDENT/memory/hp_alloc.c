#include "runtime/heap_block.h"

void *heap_alloc_best_fit(unsigned int size)
{
    HeapBlock *block, *best = 0;

    size = (size + 15) & ~15;
    for (block = heapFirstBlock; block; block = block->next) {
        if (!block->flag && block->size >= size &&
            (!best || block->size < best->size))
            best = block;
    }
    if (!best)
        return 0;
    else {
        heap_split_block(best, size);
        best->flag = 1;
        return best + 1;
    }
}
