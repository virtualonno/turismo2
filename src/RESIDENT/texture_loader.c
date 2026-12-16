#include "texture_state.h"
#include "texture_loader.h"

struct TextureState;


struct TextureGlyph;
void glyph_rasterize_4bpp(struct TextureState *state, struct TextureGlyph *entry);

struct TextureLoader {
    struct TextureState state;
    unsigned char second[0x1800];
    unsigned char first[0x8000];
    void (*rasterize_glyph)();
};

void texture_loader_init_4bpp(struct TextureLoader *loader, int x, int y, int width, int height, int clut_x, int clut_y)
{
    setTextureGlyphBuffers(&loader->state, loader->first, loader->second, 0);
    setTextureGlyphAtlasRect(&loader->state, x, y, width, height);
    loader->state.clut = (clut_x >> 4) + (clut_y << 6);
    resetTextureGlyphCache(&loader->state);
    loader->rasterize_glyph = glyph_rasterize_4bpp;
}

void texture_loader_upload_glyph_atlas(struct TextureState *state)
{
    uploadTextureGlyphClut(state);
    uploadTextureGlyphAtlas(state);
}

struct TextureGlyph *findOrAllocateTextureGlyph(struct TextureState *state, int code);

void texture_loader_rasterize_glyph_codes(struct TextureState *state, const unsigned char *glyph_codes)
{
    struct TextureLoader *loader = (struct TextureLoader *)state;
    const unsigned char (*pair)[2] = (const unsigned char (*)[2])glyph_codes;

    while ((*pair)[0]) {
        struct TextureGlyph *glyph = findOrAllocateTextureGlyph(state, ((*pair)[0] << 8) | (*pair)[1]);
        ++pair;
        loader->rasterize_glyph(state, glyph);
    }
}
