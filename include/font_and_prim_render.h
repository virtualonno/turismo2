#ifndef FONT_AND_PRIM_RENDER_H
#define FONT_AND_PRIM_RENDER_H

extern unsigned long *gpu_alloc_six_word_packet(unsigned long *ot);
extern void projectModelVertices(void *model, void *points, void *vertices, int count);

#endif
