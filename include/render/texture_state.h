#ifndef TEXTURE_STATE_H
#define TEXTURE_STATE_H

#include <sys/types.h>
#include <libgte.h>
#include <libgpu.h>

/* The glyph pool is a binary tree keyed by successive bits of the JIS code. */
struct TextureGlyph {
    struct TextureGlyph *child[2];
    unsigned short x, y, code;
    unsigned char ready, mode;
    short clut, page;
    unsigned char u, v;
};

struct TextureState {
    unsigned short *pixelBuffer;
    RECT rect;
    short page, clut;
    struct TextureGlyph *glyphPool;
    struct TextureGlyph *glyphRoot;
    struct TextureGlyph *cursor;
    short nextGlyphColumn, nextGlyphRow;
    short glyphsPerRow;
    char atlas_flags;
    unsigned char mode;
};

void setTextureGlyphBuffers(struct TextureState *state, unsigned short *first, struct TextureGlyph *second, int mode);
void setTextureGlyphAtlasRect(struct TextureState *state, int x, int y, int width, int height);
void resetTextureGlyphCache(struct TextureState *state);
struct TextureGlyph *findOrAllocateTextureGlyph(struct TextureState *state, int code);
void cache_texture_glyph_4bpp(struct TextureState *surface, struct TextureGlyph *entry);
void glyph_rasterize_4bpp(struct TextureState *state, struct TextureGlyph *entry);

void uploadTextureGlyphClut(struct TextureState *state);
void uploadTextureGlyphAtlas(struct TextureState *state);
void texture_loader_rasterize_glyph_codes(struct TextureState *state, const unsigned char *glyph_codes);
#endif
