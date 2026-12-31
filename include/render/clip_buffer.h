#ifndef CLIP_BUFFER_H
#define CLIP_BUFFER_H

#include "render/clip_input.h"
#include "render/clip_point.h"
#include "render/resident_render_api.h"

struct ClipBuffer {
    MATRIX transform;
    long eye[3];
    short horizontal[3][3], pad_horizontal, vertical[3][3];
    int center_x, center_y;
    short focal, width, height;
    unsigned short near_z;
    unsigned int *base;
    unsigned int *cursor;
    unsigned int *primary_ot;
    int scale;
    struct ViewSettings view;
    unsigned int clip_flags[2];
    unsigned int *ot;
    unsigned int color;
    unsigned int poly_flags;
    struct ClipInput input[4];
    struct ClipPoint points[14], *head, *free;
};

#endif
