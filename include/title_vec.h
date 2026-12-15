#ifndef TITLE_VEC_H
#define TITLE_VEC_H

typedef struct { long vx, vy, vz; } TitleVec3;

typedef struct {
    TitleVec3 font;
    unsigned int flags;
    void *draw;
    unsigned int color;
    int pad;
    unsigned char shadow;
} TitleLabelText;

#endif
