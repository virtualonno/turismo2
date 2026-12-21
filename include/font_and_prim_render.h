#ifndef FONT_AND_PRIM_RENDER_H
#define FONT_AND_PRIM_RENDER_H

typedef struct {
    unsigned int rotation11_12;
    unsigned int rotation13_21;
    unsigned int rotation22_23;
    unsigned int rotation31_32;
    unsigned int rotation33;
    unsigned char _unk_0x14[24];
    unsigned int light11_12;
    unsigned int light13_21;
    unsigned int light22_23;
    unsigned int light31_32;
    unsigned int light33;
    unsigned int color11_12;
    unsigned int color13_21;
    unsigned int color22_23;
    unsigned int color31_32;
    unsigned int color33;
} GteModelMatrices;

typedef struct {
    unsigned char _unk_0x00[32];
    unsigned int translationX;
    unsigned int translationY;
    unsigned int translationZ;
    unsigned char _unk_0x2c[54];
    unsigned short near_clip_z;
    unsigned int orderingTable;
} ModelLineRenderContext;

extern unsigned long *g_prim_buf_ptr;
extern unsigned long *gpu_alloc_draw_mode(unsigned long *ot, int mode);
extern unsigned long *gpu_alloc_six_word_packet(unsigned long *ot);
extern void projectModelVertices(void *model, void *points, void *vertices, int count);

#endif
