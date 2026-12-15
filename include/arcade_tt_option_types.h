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
    unsigned short field_0x0;
    unsigned short field_0x2;
    unsigned short field_0x4;
    unsigned short field_0x6;
} ArcadeTimeTrialOptionRect;

typedef struct {
    unsigned char pad_0x0[4];
    unsigned short field_0x4;
    unsigned short field_0x6;
    unsigned short field_0x8;
    unsigned short field_0xa;
    unsigned short field_0xc;
    unsigned short field_0xe;
    unsigned short field_0x10;
    unsigned short field_0x12;
    unsigned short field_0x14;
    unsigned short field_0x16;
} ArcadeTimeTrialOptionOutline;

#endif
