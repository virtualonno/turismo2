#ifndef BITMAP_FONT_H
#define BITMAP_FONT_H

#include "gt2_config.h"

#if GT2_HAS_TINY_FONT
extern unsigned int g_resident_font_tiny_metrics[685];
extern unsigned int g_resident_font_tiny_glyphs[999];
#endif
extern unsigned int g_resident_font_small_metrics[684];
extern unsigned int g_resident_font_small_glyphs[1849];
extern unsigned int g_resident_font_medium_metrics[685];
extern unsigned int g_resident_font_medium_glyphs[2857];
extern unsigned int g_resident_font_large_metrics[684];
extern unsigned int g_resident_font_large_glyphs[4481];

struct ResidentBitmapFont {
    unsigned int *metrics;
    unsigned int *glyphs;
    unsigned char width;
    unsigned char id;
    unsigned short height;
};

struct Glyph { int right, left; };

enum {
    GLYPH_WORDS = 256 * 2,
    FONT_MARKS = 7
};

union FontData {
    struct Glyph glyphs[256];
    unsigned long words[GLYPH_WORDS + FONT_MARKS + 255];
};

struct GlyphText {
    union FontData *data;
    int *kerning;
    unsigned char advance, spacing;
    unsigned short height;
    union {
        struct { unsigned short clut, page; } part;
        unsigned long word;
    } tex;
    unsigned long *ot;
    unsigned long color;
    short x, y;
};

void drawFontGlyph(struct GlyphText *font, int character, int x, int y);
int getGlyphAdvance(struct GlyphText *font, int character, int next);

#endif
