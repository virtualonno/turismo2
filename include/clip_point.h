#ifndef CLIP_POINT_H
#define CLIP_POINT_H

#include <sys/types.h>
#include <libgte.h>
#include <libgpu.h>

struct ClipPoint {
    SVECTOR pos;
    int xy;
    union { unsigned int word; unsigned char rgb[4]; } color;
    struct ClipPoint *prev, *next;
    unsigned short flags;
    short dist[5];
};

#endif
