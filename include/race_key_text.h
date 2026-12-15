#ifndef RACE_KEY_TEXT_H
#define RACE_KEY_TEXT_H
#include "gt2_config.h"

#if GT2_LOCALE_EU
#define RACE_FADE_FRAMES 10
#else
#define RACE_FADE_FRAMES 12
#endif

typedef struct { long vx, vy, vz; } Vec3;
typedef struct {
    Vec3 font;
    unsigned int flags;
    void *orderingTable;
    unsigned int color;
    int rest[2];
} KeyText;

extern Vec3 g_race_font_large;
extern void initKeyText(KeyText *, int);
extern void applyFontStyle(Vec3 *, Vec3 *);
extern unsigned int menu_interpolate_color(unsigned char *, unsigned char *, int, int);

#endif
