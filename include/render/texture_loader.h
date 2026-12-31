#ifndef TEXTURE_LOADER_H
#define TEXTURE_LOADER_H

#include "render/texture_state.h"

typedef void (*TextureGlyphRasterizer)(struct TextureState *, struct TextureGlyph *);

struct TextureLoader {
    struct TextureState state;
    struct TextureGlyph glyphs[256];
    unsigned short pixels[0x4000];
    TextureGlyphRasterizer rasterize_glyph;
};

extern void texture_loader_upload_glyph_atlas(struct TextureState *state);

#endif
