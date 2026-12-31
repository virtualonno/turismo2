#ifndef TITLE_GLYPH_QUAD_H
#define TITLE_GLYPH_QUAD_H

/* The packet allocator returns the GPU command following the ordering tag. */
struct TitleGlyphQuad {
    unsigned int color;
    short x0, y0;
    unsigned char u0, v0;
    unsigned short clut;
    short x1, y1;
    unsigned char u1, v1;
    unsigned short tpage;
    short x2, y2;
    unsigned char u2, v2;
    unsigned short unusedUv2High;
    short x3, y3;
    unsigned char u3, v3;
    unsigned short unusedUv3High;
};

struct TextureState;
struct TextureGlyph;
struct SpriteTile;
struct TextureGlyph *findOrAllocateTextureGlyph(struct TextureState *state, int code);
unsigned long *enqueueTextureGlyphQuad(struct SpriteTile *glyph, unsigned long *ot, unsigned long color);

void texture_loader_rasterize_glyph_codes(struct TextureState *state, const unsigned char *entries);

#endif
