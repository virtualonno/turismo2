#ifndef RACE_PRIM_H
#define RACE_PRIM_H

#define ADD_PRIM24(ot_p, pr) { \
    unsigned int _prev; \
    unsigned int _addr = (unsigned int)(pr) << 8; \
    __asm__("lwl %0, 2(%1)" : "=r"(_prev) : "r"(ot_p), "m"(*(unsigned int *)(ot_p))); \
    __asm__("swl %1, 2(%2)" : "=m"(*(unsigned int *)(ot_p)) : "r"(_addr), "r"(ot_p)); \
    __asm__("swl %1, 2(%2)" : "=m"(*(unsigned int *)(pr)) : "r"(_prev), "r"(pr)); \
}

typedef struct RaceSkyView { unsigned char pad_00[8]; short rotation[3][3]; unsigned char pad_1a[74]; unsigned short projection_distance; unsigned short width; unsigned short height; unsigned char pad_6a[6]; } RaceSkyView;

typedef struct RaceSkyMeshHeader { unsigned char pad_00[4]; unsigned int sky_color; unsigned int ground_color; unsigned int vertex_count; unsigned short f3_count; unsigned short f4_count; unsigned short g3_count; unsigned short g4_count; unsigned short ft3_count; unsigned short ft4_count; unsigned short gt3_count; unsigned short gt4_count; } RaceSkyMeshHeader;

typedef struct SkyFlatTriangleRecord { int w0; int w1; unsigned char poly[2][20]; } SkyFlatTriangleRecord;

typedef struct SkyFlatQuadRecord { int w0; int w1; unsigned char poly[2][24]; } SkyFlatQuadRecord;

typedef struct SkyG3Record { int w0; int w1; unsigned char poly[2][28]; } SkyG3Record;

typedef struct SkyG4Record { int w0; int w1; unsigned char poly[2][36]; } SkyG4Record;

typedef struct SkyFT3Record { int w0; int w1; unsigned char poly[2][32]; } SkyFT3Record;

typedef struct SkyFT4Record { int w0; int w1; unsigned char poly[2][40]; } SkyFT4Record;

typedef struct SkyGT3Record { int w0; int w1; unsigned char poly[2][40]; } SkyGT3Record;

typedef struct SkyGT4Record { int w0; int w1; unsigned char poly[2][52]; } SkyGT4Record;

typedef struct RaceSkyHorizonView { unsigned char pad_00[8]; short rotation[3][3]; unsigned char pad_1a[74]; unsigned short projection_distance; unsigned short width; unsigned short height; } RaceSkyHorizonView;

#endif
