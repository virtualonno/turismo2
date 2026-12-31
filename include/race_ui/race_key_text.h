#ifndef RACE_KEY_TEXT_H
#define RACE_KEY_TEXT_H
#include "gt2_config.h"
#include "gt2_timing.h"
#include "render/vector_copy.h"

#define RACE_FADE_FRAMES GT2_FADE_FRAMES

typedef struct MenuDataPair {
    unsigned char *first, *second;
    unsigned char count, index;
} MenuDataPair;

typedef struct {
    Vec3 font;
    unsigned int flags;
    unsigned long *orderingTable;
    union {
        unsigned int color;
        unsigned char rgb[4];
    } ink;
    unsigned char text_context[4];
    unsigned char mode;
} RaceRgbKeyText;

typedef struct {
    Vec3 font;
    unsigned int low:21, mode:2, high:9;
    unsigned long *orderingTable;
    unsigned int color;
    unsigned char text_context[4];
    unsigned char enabled;
} RaceBitfieldKeyText;

typedef struct KeyText {
    Vec3 font;
    unsigned int flags;
    unsigned long *orderingTable;
    unsigned int color;
    unsigned char text_context[4];
    unsigned char mode;
} KeyText;

#ifdef __cplusplus
extern "C" {
#endif

extern MenuDataPair g_race_font_large;
extern void initKeyText(KeyText *, int);
extern void applyFontStyle(Vec3 *, Vec3 *);
extern unsigned int menu_interpolate_color(const unsigned char *, const unsigned char *, int, int);

#ifdef __cplusplus
}
#endif

#endif
