#include "psx_view_loop.h"
#include <sys/types.h>
#include <libapi.h>

extern "C" unsigned long *g_prim_buf_ptr;
extern "C" ViewRect g_draw_bounds;

extern "C" void ot_layer_set_clip(ViewOtLayer *layer, ViewRect *rect)
{
    unsigned int *p = layer->clip_packet;
    int left = g_draw_bounds.x;
    int top = g_draw_bounds.y;
    int x0 = left + rect->x;
    int y0 = top + rect->y;
    int x1 = x0 + rect->w;
    int y1 = y0 + rect->h;
    int right = left + g_draw_bounds.w;
    int bottom = top + g_draw_bounds.h;
    unsigned int offset = ((y0 & 0x7ff) << 11) | (x0 & 0x7ff) | 0xe5000000;

    if (x0 < left) x0 = left;
    if (y0 < top) y0 = top;
    if (x1 < left) x1 = left;
    if (y1 < top) y1 = top;
    if (x0 >= right) x0 = right;
    if (y0 >= bottom) y0 = bottom;
    if (x1 >= right) x1 = right;
    --x1;
    if (y1 >= bottom) y1 = bottom;
    --y1;
    p[1] = ((y0 & 0x3ff) << 10) | (x0 & 0x3ff) | 0xe3000000;
    p[2] = ((y1 & 0x3ff) << 10) | (x1 & 0x3ff) | 0xe4000000;
    p[3] = offset;
}

extern "C" unsigned int *menu_alloc_textured_sprite(unsigned int *ot, unsigned int color)
{
    unsigned int *p;
    unsigned int link;

    /* The GPU tag links use only the low 24 address bits. */
    __asm__ ("lwl %0, 2(%1)" : "=r"(link) : "r"(ot), "m"(*ot));
    p = (unsigned int *)g_prim_buf_ptr;
    ((unsigned char *)p)[3] = 5;
    __asm__ ("swl %1, 2(%2)" : "=m"(*p) : "r"(link), "r"(p));
    __asm__ ("swl %1, 2(%2)" : "=m"(*ot) : "r"((unsigned long)p << 8), "r"(ot));
    p[1] = 0xe1000000;
    p[2] = color ^ 0x64000000;
    g_prim_buf_ptr = (unsigned long *)(p + 6);
    return p + 1;
}

void prim_buf_init(ViewPrimBuf *buf, void *mem, int size)
{
    buf->base = (unsigned int *)mem;
    buf->size_words = size / sizeof(*buf->base);
    buf->offset = 0;
    g_prim_buf_ptr = (unsigned long *)buf->base;
}

extern "C" {
u_long *g_fontGlyphBase __attribute__((section(".bss")));
}

extern "C" void prim_buf_reset(ViewPrimBuf *buf)
{
    extern unsigned int *g_prim_buf_end;
    unsigned int *base = buf->base;
    unsigned int size = buf->size_words;
    unsigned int offset = 0;
    if (buf->offset == 0)
        offset = size >> 1;
    buf->offset = offset;
    g_prim_buf_ptr = (unsigned long *)(base + offset);
    g_prim_buf_end = (unsigned int *)g_prim_buf_ptr + (size >> 1);
}

extern "C" void call_Krom2RawAdd(void)
{
    u_long *p;

    p = (u_long *)Krom2RawAdd('\x81\x40');
    g_fontGlyphBase = p;
}
