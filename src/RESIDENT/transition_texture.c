#include "resident_boot_common.h"
#include "global_text.h"
#include "screen_transition.h"
#include "texture_state.h"
#include "sprite_prim.h"
#include "transition_texture.h"
struct TextureState;
void texture_loader_rasterize_glyph_codes(struct TextureState *state, const unsigned char *entries);
void transition_reset_glyph_cache(void)
{
    struct TextureState *texture = (struct TextureState *)g_screen_transition_state->textureState;
    if (!g_race_block_base[0]) {
        resetTextureGlyphCache(texture);
        texture_loader_rasterize_glyph_codes(texture, g_global_text_table.memory_card_1);
        texture_loader_rasterize_glyph_codes(texture, g_global_text_table.memory_card_1 + 17);
    }
}

void transition_cache_glyph_codes(unsigned int glyphCodesAddress)
{
    struct TextureState *texture = (struct TextureState *)g_screen_transition_state->textureState;
    if (!g_race_block_base[0])
        texture_loader_rasterize_glyph_codes(texture, (const unsigned char *)glyphCodesAddress);
}

struct TextureGlyph;
struct SpriteTile;
struct TextureGlyph *findOrAllocateTextureGlyph(struct TextureState *state, int code);
unsigned long *enqueueTextureGlyphQuad(struct SpriteTile *tile, unsigned long *ot, unsigned long rgb);
unsigned long *gpu_alloc_draw_mode(unsigned long *ot, int mode);
void drawTransitionText(unsigned long *ot, const unsigned char *text, int x, int y, int center, unsigned long rgb)
{
    struct TextureState *texture = (struct TextureState *)g_screen_transition_state->textureState;
    const unsigned char *p;
    int width = 0;
    if (g_race_block_base[0]) return;
    if (center) {
        const unsigned char *scan;
        for (scan = text; *scan; scan += 2) width += 12;
        x -= width >> 1;
    }
    for (p = text; ; p += 2) {
        struct TextureGlyph *glyph;
        if (!*p) break;
        glyph = findOrAllocateTextureGlyph(texture, (p[0] << 8) | p[1]);
        if (glyph) {
            struct SpritePrim *quad = (struct SpritePrim *)enqueueTextureGlyphQuad((struct SpriteTile *)glyph, ot, rgb | 0x02000000);
            quad->x0 = x; quad->y0 = y;
            quad->x1 = x + 15; quad->y1 = y;
            quad->x2 = x; quad->y2 = y + 31;
            quad->x3 = x + 15; quad->y3 = y + 31;
            quad->tpage = (quad->tpage & ~0x60) | 0x20;
        }
        x += 12;
    }
    gpu_alloc_draw_mode(ot, 544);
}
