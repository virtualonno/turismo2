#ifndef TEXTURED_QUAD_H
#define TEXTURED_QUAD_H

struct PairQuad {
    unsigned int color;
    short x0, y0;
    unsigned char u0, v0;
    unsigned short clut;
    short x1, y1;
    unsigned char u1, v1;
    unsigned short tpage;
    short x2, y2;
    unsigned char u2, v2;
    short x3 __attribute__((aligned(4)));
    short y3;
    unsigned char u3, v3;
};

#endif
