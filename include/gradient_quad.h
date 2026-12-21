#ifndef GRADIENT_QUAD_H
#define GRADIENT_QUAD_H

struct GradientQuad {
    unsigned long top_left_color;
    short x0, y0;
    unsigned long top_right_color;
    short x1, y1;
    unsigned long bottom_left_color;
    short x2, y2;
    unsigned long bottom_right_color;
    short x3, y3;
};

#endif
