#ifndef TEXTURE_STATE_H
#define TEXTURE_STATE_H

#include <sys/types.h>
#include <libgte.h>
#include <libgpu.h>

struct TextureGlyph;

struct TextureState {
    unsigned short *pixelBuffer;
    RECT rect;
    short page, clut;
    struct TextureGlyph *glyphPool;
    int glyphRoot;
    struct TextureGlyph *cursor;
    short nextGlyphColumn, nextGlyphRow;
    short glyphsPerRow;
    char atlas_flags;
    unsigned char mode;
};

void setTextureGlyphBuffers(struct TextureState *state, unsigned short *first, struct TextureGlyph *second, int mode);
void setTextureGlyphAtlasRect(struct TextureState *state, int x, int y, int width, int height);
void resetTextureGlyphCache(struct TextureState *state);


void uploadTextureGlyphClut(struct TextureState *state);
void uploadTextureGlyphAtlas(struct TextureState *state);
void texture_loader_rasterize_glyph_codes(struct TextureState *state, const unsigned char *glyph_codes);
#endif
