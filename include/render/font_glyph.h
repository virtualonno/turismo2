#ifndef FONT_GLYPH_H
#define FONT_GLYPH_H

extern unsigned char *g_fontGlyphBase __attribute__((section(".bss")));

unsigned char *getJisGlyphBitmap(unsigned int code);

#endif
