typedef struct {
    unsigned int reserved0;
    unsigned int *ot_buf;
    unsigned int reserved8;
    unsigned int *ot_head;
    unsigned int *ot_tail;
    unsigned short ot_total;
    unsigned short ot_offset;
} OtPool;

extern void ot_clear_dma(unsigned int *ot, int count);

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
    pool->reserved8 = (unsigned int)(ot + old);
}

void ot_pool_clear_half(OtPool *pool)
{
    unsigned int *ot = pool->ot_buf + pool->ot_offset;
    unsigned int count = pool->ot_total >> 1;

    pool->ot_head = ot;
    pool->ot_tail = ot + count - 1;
    ot_clear_dma(ot, count);
}
