#include "arcade_ring.h"
#include "psx_scratchpad.h"
#include "sound_driver.h"

typedef struct {
    int x, y, z;
} ArcadeRingPoint;

typedef struct {
    ArcadeRingPoint rim[25];
    ArcadeRingPoint center;
} ArcadeRing;

void initArcadeRingGeometry(ArcadeRing *ring)
{
    int radius = 1024;
    int i;
    for (i = 0; i <= 24; i++) {
        int angle = ((i * 4096) / 24) & 4095;
        int x = (radius * gt_sin_tbl[angle + 1024]) >> 12;
        int z = (radius * gt_sin_tbl[angle]) >> 12;
        ring->rim[i].x = x * 256;
        ring->rim[i].y = 0;
        ring->rim[i].z = z * 256;
    }
    ring->center.x = ring->center.y = ring->center.z = 0;
}

struct ProjectedPoint { short x, y, z, pad; };
struct RingPacket { unsigned long color; short x0, y0; unsigned long color1; short x1, y1; unsigned long color2; short x2, y2; };
struct RingModel { int header[2]; ArcadeRing ring; };
extern void projectModelVertices(void *model, void *points, void *vertices, int count);
extern unsigned long *gpu_alloc_six_word_packet(unsigned long *ot);
extern unsigned long *gpu_alloc_draw_mode(unsigned long *ot, int mode);
void drawArcadeRing(void *view, unsigned long *ot, struct RingModel *model, int blend, unsigned long color)
{
    struct ProjectedPoint *points = PSX_SCRATCH(struct ProjectedPoint);
    struct ProjectedPoint *center = &points[25];
    int code = 0x30;
    int i;
    if (blend) code = 0x32;
    projectModelVertices(&model->ring, points, view, 26);
    for (i = 0; i < 24; i++) {
        struct RingPacket *p;
        int depth = center->z;
        if (depth < points->z) depth = points->z;
        if (depth < points[1].z) depth = points[1].z;
        p = (struct RingPacket *)gpu_alloc_six_word_packet(&ot[depth]);
        p->color = ((unsigned long)code << 24) | color;
        p->x0 = center->x;
        p->y0 = center->y;
        p->color1 = 0;
        p->x1 = points->x;
        p->y1 = points->y;
        points++;
        p->color2 = 0;
        p->x2 = points->x;
        p->y2 = points->y;
        gpu_alloc_draw_mode(&ot[depth], 512);
    }
}
