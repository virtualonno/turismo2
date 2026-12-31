#ifndef TITLE_TEXT_H
#define TITLE_TEXT_H

#include "render/vector_copy.h"

typedef struct {
    Vec3 font;
    unsigned int flags;
    unsigned long *draw;
    unsigned int color;
    int rest[2];
} TitleText;


void title_draw_bar_alternate_text(int *context, unsigned long *draw, int x, int y, int alpha, char *label, int selection);
void title_draw_pair_bar(int *values, unsigned long *draw, char *label, int x, int y, int alpha, int cursor, int selection);
#endif
