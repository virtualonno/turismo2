#ifndef CLIP_BUFFER_H
#define CLIP_BUFFER_H

#include "clip_input.h"
#include "clip_point.h"

struct ClipBuffer {
    unsigned char _unk_0x00[98];
    unsigned short near_z;
    char pad2[4];
    unsigned int *cursor;
    char pad3[48];
    unsigned int *ot;
    unsigned int color;
    char pad4[4];
    struct ClipInput input[4];
    struct ClipPoint points[14], *head, *free;
};

#endif
