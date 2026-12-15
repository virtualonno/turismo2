#include "psx_view_loop.h"
extern "C" unsigned long *g_prim_buf_ptr;
extern "C" void ot_layer_set_clip(ViewOtLayer *, ViewRect *);
void ot_pool_begin(ViewOtPool *pool, ViewRect *rect)
{
    unsigned int *p = (unsigned int *)g_prim_buf_ptr;
    pool->extra[1] = (unsigned int)p;
    p += 4;
    unsigned long tag = (unsigned long)p << 8;
    ((unsigned char *)p)[3] = 1;
    p[1] = 0;
    unsigned int *slot = pool->ot_buf;
    unsigned int link;
    __asm__ ("lwl %0, 2+%1" : "=r"(link) : "o"(*slot));
    __asm__ ("swl %1, 2+%0" : "=o"(*(unsigned char (*)[3])slot) : "r"(tag));
    __asm__ ("swl %1, 2+%0" : "=o"(*(unsigned char (*)[3])p) : "r"(link));
    unsigned int *cursor = p + 2;
    unsigned int *ot = pool->ot_head;
    ViewOtLayer *next = (ViewOtLayer *)pool->reserved0;
    ViewOtLayer *layer;
    while ((layer = next) != 0) {
        layer->clip_packet = cursor;
        cursor += 4;
        layer->ot = ot;
        ot_layer_set_clip(layer, rect);
        ot += (unsigned short)layer->max_ot;
        next = layer->next;
    }
    g_prim_buf_ptr = (unsigned long *)cursor;
}

/* GPU ordering-table tags link through their low three address bytes. */
extern "C" void ot_pool_finalize(ViewOtPool *pool)
{
    ViewOtLayer *cur = (ViewOtLayer *)pool->reserved0;
    ViewOtLayer *layer = cur;
    unsigned int *ot;
    unsigned int mode;
    while (layer != 0) {
        cur = layer;
        layer = cur->next;
        ot = (unsigned int *)cur->ot;
        unsigned int *slot = ot + (unsigned short)cur->max_ot - 1;
        unsigned int *p = cur->clip_packet;
        unsigned int link;
        __asm__ ("lwl %0, 2+%1" : "=r"(link) : "o"(*slot));
        ((unsigned char *)p)[3] = 3;
        __asm__ ("swl %1, 2+%0" : "=o"(*(unsigned char (*)[3])p) : "r"(link));
        __asm__ ("swl %1, 2+%0" : "=o"(*(unsigned char (*)[3])slot) : "r"((unsigned long)p << 8));
    }
    ot = pool->ot_tail;
    mode = pool->extra[0];
    unsigned int *p = (unsigned int *)pool->extra[1];
    p[1] = 0x01000000;
    {
        unsigned int link;
        __asm__ volatile ("lwl %0, 2+%1" : "=r"(link) : "o"(*ot));
        ((unsigned char *)p)[3] = 1;
        __asm__ volatile ("swl %1, 2+%0" : "=o"(*(unsigned char (*)[3])p) : "r"(link));
        __asm__ volatile ("swl %1, 2+%0" : "=o"(*(unsigned char (*)[3])ot) : "r"((unsigned long)p << 8));
    }

    p[3] = mode ^ 0xe1000200;
    {
        unsigned int link;
        __asm__ volatile ("lwl %0, 2+%1" : "=r"(link) : "o"(*ot));
        ((unsigned char *)p)[11] = 1;
        __asm__ volatile ("swl %1, 2+%0" : "=o"(*(unsigned char (*)[3])(p + 2)) : "r"(link));
        __asm__ volatile ("swl %1, 2+%0" : "=o"(*(unsigned char (*)[3])ot) : "r"((unsigned long)(p + 2) << 8));
    }
}

extern "C" void gpu_start_linked_list_dma(unsigned int address);

void ot_pool_end(ViewOtPool *pool)
{
    if (pool->active_count)
        gpu_start_linked_list_dma(pool->active_count);
}
