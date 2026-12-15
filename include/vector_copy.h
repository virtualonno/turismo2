#ifndef VECTOR_COPY_H
#define VECTOR_COPY_H

typedef struct { long vx, vy, vz; } Vec3;


unsigned int fontVPrintf(unsigned int font, unsigned int fmt, unsigned int args, unsigned int arg4, unsigned int arg5, unsigned int arg6);
int drawKernedString(void *font, const char *s);
#endif
