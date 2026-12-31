#ifndef CLIP_INPUT_H
#define CLIP_INPUT_H

#include <sys/types.h>
#include <libgte.h>
#include <libgpu.h>

struct ClipInput {
    SVECTOR pos;
    int xy;
    unsigned int color;
};

#endif
