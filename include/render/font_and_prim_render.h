#ifndef FONT_AND_PRIM_RENDER_H
#define FONT_AND_PRIM_RENDER_H

#include <sys/types.h>
#include <libgte.h>
#include "render/vector_copy.h"

typedef struct {
    unsigned int rotation11_12;
    unsigned int rotation13_21;
    unsigned int rotation22_23;
    unsigned int rotation31_32;
    unsigned int rotation33;
    int translation[3];
    int model_origin[3];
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
    MATRIX transform;
    unsigned int translationX;
    unsigned int translationY;
    unsigned int translationZ;
    short horizontal[3][3], pad_horizontal, vertical[3][3];
    int center_x, center_y;
    short focal, width, height;
    unsigned short near_clip_z;
    unsigned int orderingTable;
} ModelLineRenderContext;

extern unsigned long *g_prim_buf_ptr;
extern unsigned long *gpu_alloc_draw_mode(unsigned long *ot, int mode);
extern unsigned long *gpu_alloc_six_word_packet(unsigned long *ot);
extern void projectModelVertices(GteModelMatrices *model, int *points, Vec3 *vertices, int count);

struct GlyphText;
extern void applyTextStyle(struct GlyphText *font, int texturePageIndex);

#endif
