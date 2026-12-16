#ifndef ARCADE_TT_OPTION_TYPES_H
#define ARCADE_TT_OPTION_TYPES_H

typedef struct {
    unsigned int listState;
    unsigned int ot;
    unsigned char pad_0x8[4];
    short x;
    short y;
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

typedef struct ArcadeTimeTrialChoiceDrawArgs { int listState; unsigned long *ot; int unused; short x, y, value; } ArcadeTimeTrialChoiceDrawArgs;

typedef struct ArcadeTimeTrialChoiceLabel { int font[3]; unsigned short flags, unused; int field, color, rest[2]; char value, tail[7]; } ArcadeTimeTrialChoiceLabel;

typedef struct ArcadeTimeTrialCourseRecord { unsigned int time; char pad4[12]; unsigned short speed; char pad12[2]; int value; char name[12]; } ArcadeTimeTrialCourseRecord;

#endif
