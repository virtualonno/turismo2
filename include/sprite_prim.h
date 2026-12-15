#ifndef SPRITE_PRIM_H
#define SPRITE_PRIM_H

struct SpritePrim {
    unsigned long color;
    short x0, y0; unsigned char u0, v0; unsigned short clut;
    short x1, y1; unsigned char u1, v1; unsigned short tpage;
    short x2, y2; unsigned char u2, v2; unsigned short uv2_reserved;
    short x3, y3; unsigned char u3, v3;
};

#endif
