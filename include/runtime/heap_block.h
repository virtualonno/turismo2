#ifndef HEAP_BLOCK_H
#define HEAP_BLOCK_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct HeapBlock {
    struct HeapBlock *prev;
    struct HeapBlock *next;
    unsigned int size;
    unsigned int flag;
} HeapBlock;

extern HeapBlock *heapFirstBlock;
extern int g_heap_safety_margin_bytes;

void crt_init_heap(void);
extern void initBlockHeap(HeapBlock *base, unsigned size);
extern void *heap_alloc_best_fit(unsigned int size);
void heap_free(void *ptr);
void heap_merge_next(HeapBlock *blk);
void heap_split_block(HeapBlock *blk, unsigned int size);

#ifdef __cplusplus
}
#endif

#endif
