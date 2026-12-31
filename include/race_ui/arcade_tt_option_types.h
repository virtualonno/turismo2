#ifndef ARCADE_TT_OPTION_TYPES_H
#define ARCADE_TT_OPTION_TYPES_H

typedef struct {
    unsigned int listState;
    unsigned int ot;
    unsigned int *input;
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
    unsigned int color;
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

typedef struct ArcadeTimeTrialChoiceDrawArgs {
    int listState;
    unsigned long *ot;
    unsigned int *input;
    short x, y, value;
} ArcadeTimeTrialChoiceDrawArgs;

typedef struct ArcadeTimeTrialChoiceLabel {
    int font[3];
    unsigned short flags;
    int field, color;
    int colors[2];
    char value;
    short timer __attribute__((aligned(2)));
    short duration;
    short length;
} ArcadeTimeTrialChoiceLabel;

typedef struct ArcadeTimeTrialCourseRecord {
    unsigned int time;
    int splits[3];
    unsigned short speed;
    int value;
    char name[12];
} ArcadeTimeTrialCourseRecord;

#endif
