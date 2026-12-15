#ifndef VECTOR_COPY_H
#define VECTOR_COPY_H

typedef struct { long vx, vy, vz; } Vec3;


unsigned int fontVPrintf(void *font, char *fmt, void *args);
int drawKernedString(void *font, const char *s);
#endif
