#ifndef TEXTURE_LOADER_H
#define TEXTURE_LOADER_H

#include "render/texture_state.h"

struct TextureLoader {
    struct TextureState state;
    unsigned char second[0x1800];
    unsigned char first[0x8000];
    void (*rasterize_glyph)();
};

extern void texture_loader_upload_glyph_atlas(struct TextureState *state);

#endif
