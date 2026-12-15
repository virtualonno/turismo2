#include "menu_draw.h"
#include "key_rect.h"

struct StreamDriver;
extern struct StreamDriver g_cd_stream_state;
extern unsigned int cd_stream_buffer_sector_callback(unsigned int arg1);
void cd_stream_prepare_buffer_read(int file, int sector, int size, int flags)
{
    struct StreamRequest {
        unsigned char pad[32], flag, mode;
        int start, end;
        unsigned int (*callback)(unsigned int);
        int file, size;
        short status;
    } *req;

    flags = flags != 0;
    req = (struct StreamRequest *)&g_cd_stream_state;

    req->flag = flags;
    req->mode = 128;
    req->start = sector;
    req->end = sector + (((unsigned int)size + 2047) >> 11);
    req->callback = cd_stream_buffer_sector_callback;
    req->file = file;
    req->status = 0;
    req->size = size;
}

extern unsigned long *g_prim_buf_ptr;

void *menu_alloc_clip(void *orderingTable, unsigned int rgb)
{
    unsigned long *ot = orderingTable;
    unsigned long *p;
    unsigned long t;

    /* 24-bit ordering-table link through unaligned lwl/swl */
    __asm__ ("lwl %0, 2(%1)" : "=r"(t) : "r"(ot), "m"(*ot));
    p = g_prim_buf_ptr;
    ((unsigned char *)p)[3] = 3;
    __asm__ ("swl %1, 2(%2)" : "=m"(*p) : "r"(t), "r"(p));
    __asm__ ("swl %1, 2(%2)" : "=m"(*ot) : "r"((unsigned long)p << 8), "r"(ot));
    p[1] = rgb ^ 0x60000000;
    g_prim_buf_ptr = p + 4;
    return (KeyRect *)(p + 2);
}

unsigned long *gpu_alloc_flat_quad(unsigned long *ot, unsigned long rgb)
{
    unsigned long *p;
    unsigned long t;

    /* 24-bit ordering-table link through unaligned lwl/swl */
    __asm__ ("lwl %0, 2(%1)" : "=r"(t) : "r"(ot), "m"(*ot));
    p = g_prim_buf_ptr;
    ((unsigned char *)p)[3] = 5;
    __asm__ ("swl %1, 2(%2)" : "=m"(*p) : "r"(t), "r"(p));
    __asm__ ("swl %1, 2(%2)" : "=m"(*ot) : "r"((unsigned long)p << 8), "r"(ot));
    p[1] = rgb ^ 0x28000000;
    g_prim_buf_ptr = p + 6;
    return p + 1;
}
