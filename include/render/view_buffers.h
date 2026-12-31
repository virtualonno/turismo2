#ifndef VIEW_BUFFERS_H
#define VIEW_BUFFERS_H

typedef struct ViewRect {
    short x;
    short y;
    short w;
    short h;
} ViewRect;

typedef struct ViewOtLayer {
    short min_ot;
    short max_ot;
    struct ViewOtLayer *next;
    void *ot;
    unsigned int *clip_packet;
} ViewOtLayer;

typedef struct ViewOtPool {
    ViewOtLayer *layers;
    unsigned int *ot_buf;
    unsigned int active_count;
    unsigned int *ot_head;
    unsigned int *ot_tail;
    unsigned short ot_total;
    unsigned short ot_offset;
    unsigned int extra[2];
} ViewOtPool;

typedef struct ViewPrimBuf {
    unsigned int *base;
    unsigned int size_words;
    unsigned int offset;
} ViewPrimBuf;

#ifdef __cplusplus
extern "C" {
#endif

extern unsigned long *g_prim_buf_ptr;
extern ViewRect g_draw_bounds;
void ot_pool_init(ViewOtPool *pool, void *buf, unsigned int size);
void ot_pool_add_layer(ViewOtPool *pool, void *layer);
void ot_pool_reset(ViewOtPool *pool);
void ot_pool_bind_layers(ViewOtPool *pool);
void ot_pool_begin(ViewOtPool *pool, ViewRect *rect);
void ot_pool_finalize(ViewOtPool *pool);
void ot_pool_end(ViewOtPool *pool);
struct OtPool;
void ot_pool_swap(struct OtPool *pool);
void ot_pool_clear_half(struct OtPool *pool);
void prim_buf_init(ViewPrimBuf *buf, void *mem, int size);
void prim_buf_reset(ViewPrimBuf *buf);

extern unsigned int *g_prim_buf_end;
unsigned int *menu_alloc_textured_sprite(unsigned int *ot, unsigned int color);
void call_Krom2RawAdd(void);

#ifdef __cplusplus
}
#endif

#endif
