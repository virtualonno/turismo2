#include "render/debug_text_and_gpu_utils.h"
typedef struct OtPool {
    void *layers;
    unsigned int *ot_buf;
    unsigned int dma_tail;
    unsigned int *ot_head;
    unsigned int *ot_tail;
    unsigned short ot_total;
    unsigned short ot_offset;
} OtPool;


void ot_pool_swap(OtPool *pool)
{
    unsigned short offset = 0;
    unsigned short half = pool->ot_total;
    int old = pool->ot_offset;
    unsigned int *ot = pool->ot_buf;
    half >>= 1;
    if (old == 0)
        offset = half;
    pool->ot_offset = offset;
    half = offset + half;
    old = half - 1;
    pool->dma_tail = (unsigned int)(ot + old);
}

void ot_pool_clear_half(OtPool *pool)
{
    unsigned int *ot = pool->ot_buf + pool->ot_offset;
    unsigned int count = pool->ot_total >> 1;

    pool->ot_head = ot;
    pool->ot_tail = ot + count - 1;
    ot_clear_dma(ot, count);
}
