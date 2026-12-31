#ifndef RACE_PRIM_H
#define RACE_PRIM_H

#include "psx_intrinsics.h"
#include "render/view_buffers.h"

#define ADD_PRIM24(ot_p, pr) PSX_OT_LINK(ot_p, pr)

struct RaceSkyViewTransform {
    int words[26];
};

typedef struct RaceSkyView {
    ViewRect rect;
    union {
        struct RaceSkyViewTransform block;
        struct {
            short rotation[3][3];
            long translation[3];
            long eye[3];
            short horizontal[3][3];
            short vertical[3][3] __attribute__((aligned(4)));
            int center_x;
            int center_y;
            unsigned short projection_distance;
            unsigned short width;
            unsigned short height;
            short half_focal;
            unsigned int *base_ot;
        } fields;
    } view;
} RaceSkyView;

typedef struct RaceSkyMeshHeader {
    unsigned int magic;
    unsigned int sky_color;
    unsigned int ground_color;
    unsigned int vertex_count;
    unsigned short f3_count;
    unsigned short f4_count;
    unsigned short g3_count;
    unsigned short g4_count;
    unsigned short ft3_count;
    unsigned short ft4_count;
    unsigned short gt3_count;
    unsigned short gt4_count;
} RaceSkyMeshHeader;

typedef struct SkyFlatTriangleRecord { int w0; int w1; unsigned char poly[2][20]; } SkyFlatTriangleRecord;

typedef struct SkyFlatQuadRecord { int w0; int w1; unsigned char poly[2][24]; } SkyFlatQuadRecord;

typedef struct SkyG3Record { int w0; int w1; unsigned char poly[2][28]; } SkyG3Record;

typedef struct SkyG4Record { int w0; int w1; unsigned char poly[2][36]; } SkyG4Record;

typedef struct SkyFT3Record { int w0; int w1; unsigned char poly[2][32]; } SkyFT3Record;

typedef struct SkyFT4Record { int w0; int w1; unsigned char poly[2][40]; } SkyFT4Record;

typedef SkyFT4Record SkyGT3Record;

typedef struct SkyGT4Record { int w0; int w1; unsigned char poly[2][52]; } SkyGT4Record;

#endif
