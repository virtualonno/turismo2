#ifndef DEBUG_TEXT_AND_GPU_UTILS_H
#define DEBUG_TEXT_AND_GPU_UTILS_H

#include <sys/types.h>
#include <libgte.h>

typedef struct {
    unsigned short x;
    unsigned short y;
    unsigned short z;
} Vector3U16;

typedef struct {
    int x;
    int y;
    int z;
} Vector3S32;

int scaleVectorTo13BitMagnitude(Vector3U16 *out, Vector3S32 *in);
int normalize_svector(SVECTOR *dst, const SVECTOR *src);
short rotation_asin(short x);
short rotation_atan2(short sy, short sx);
void ot_add_gpu_commands(unsigned long *ot, unsigned long w1, unsigned long w2, unsigned long w3);

extern void ot_clear_dma(unsigned int *ot, int n);

#endif
