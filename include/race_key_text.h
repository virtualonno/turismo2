#ifndef RACE_KEY_TEXT_H
#define RACE_KEY_TEXT_H
#include "gt2_config.h"
#include "gt2_timing.h"
#include "vector_copy.h"

#define RACE_FADE_FRAMES GT2_FADE_FRAMES

typedef struct {
    Vec3 font;
    unsigned int flags;
    void *orderingTable;
    union {
        unsigned int color;
        unsigned char rgb[4];
    } ink;
    unsigned char _unk_0x18[4];
    unsigned char mode;
} RaceRgbKeyText;

typedef struct {
    Vec3 font;
    unsigned int low:21, mode:2, high:9;
    void *orderingTable;
    unsigned int color;
    unsigned char _unk_0x18[4];
    unsigned char enabled;
} RaceBitfieldKeyText;

typedef struct {
    Vec3 font;
    unsigned int flags;
    void *orderingTable;
    unsigned int color;
    unsigned char _unk_0x18[4];
    unsigned char mode;
} KeyText;

extern Vec3 g_race_font_large;
extern void initKeyText(void *, int);
extern void applyFontStyle(void *, void *);
extern unsigned int menu_interpolate_color(const unsigned char *, const unsigned char *, int, int);

#endif
