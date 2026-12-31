#ifndef VECTOR_COPY_H
#define VECTOR_COPY_H

typedef struct { long vx, vy, vz; } Vec3;

struct GlyphText;

unsigned int fontVPrintf(struct GlyphText *font, char *fmt, char *args);
int drawKernedString(struct GlyphText *font, const char *s);
#endif
