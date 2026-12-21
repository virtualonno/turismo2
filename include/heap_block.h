#ifndef HEAP_BLOCK_H
#define HEAP_BLOCK_H

typedef struct HeapBlock {
    struct HeapBlock *prev;
    struct HeapBlock *next;
    unsigned int size;
    unsigned int flag;
} HeapBlock;

extern HeapBlock *heapFirstBlock;

#endif
