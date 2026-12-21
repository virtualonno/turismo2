#ifndef TEXTURE_STATE_H
#define TEXTURE_STATE_H

#include <sys/types.h>
#include <libgte.h>
#include <libgpu.h>

struct TextureState {
    void *pixelBuffer;
    RECT rect;
    short page, clut;
    void *glyphPool;
    int glyphRoot;
    void *cursor;
    short nextGlyphColumn, nextGlyphRow;
    short glyphsPerRow;
    char field34;
    unsigned char mode;
};

void setTextureGlyphBuffers(struct TextureState *state, void *first, void *second, int mode);
void setTextureGlyphAtlasRect(struct TextureState *state, int x, int y, int width, int height);
void resetTextureGlyphCache(struct TextureState *state);


void uploadTextureGlyphClut(struct TextureState *state);
void uploadTextureGlyphAtlas(struct TextureState *state);
void texture_loader_rasterize_glyph_codes(struct TextureState *state, const unsigned char *glyph_codes);
#endif
