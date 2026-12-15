#ifndef ARCADE_TT_OPTION_TYPES_H
#define ARCADE_TT_OPTION_TYPES_H

typedef struct {
    unsigned int field_0x0;
    unsigned int field_0x4;
    unsigned char pad_0x8[4];
    short field_0xc;
    short field_0xe;
} ArcadeTimeTrialOptionArgs;

typedef struct {
    unsigned short x;
    unsigned short y;
    unsigned short w;
    unsigned short h;
} ArcadeTimeTrialOptionRect;

typedef struct {
    unsigned char pad_0x0[4];
    unsigned short point1X;
    unsigned short point1Y;
    unsigned short point2X;
    unsigned short point2Y;
    unsigned short point3X;
    unsigned short point3Y;
    unsigned short point4X;
    unsigned short point4Y;
    unsigned short point5X;
    unsigned short point5Y;
} ArcadeTimeTrialOptionOutline;

#endif
