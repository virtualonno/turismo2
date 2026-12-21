#ifndef ARCADE_RING_H
#define ARCADE_RING_H

typedef struct {
    int x, y, z;
} ArcadeRingPoint;

typedef struct {
    ArcadeRingPoint rim[25];
    ArcadeRingPoint center;
} ArcadeRing;

struct ProjectedPoint {
    short x, y, z;
    unsigned char _unk_0x06[2];
};

struct RingPacket {
    unsigned long center_color;
    short x0, y0;
    unsigned long rim_start_color;
    short x1, y1;
    unsigned long rim_end_color;
    short x2, y2;
};

struct RingModel {
    int header[2];
    ArcadeRing ring;
};

void initArcadeRingGeometry(ArcadeRing *ring);
void drawArcadeRing(void *view, unsigned long *ot, struct RingModel *model, int blend, unsigned long color);

#endif
