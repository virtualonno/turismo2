#include "title_context.h"
#include "race_game_state.h"
#include "texture_state.h"
#include "title_glyph_quad.h"
#include "title_texture.h"

void resetTextureGlyphCache(struct TextureState *state);

static void TitleResetTextureGlyphCache(void)
{
    struct TextureState *state = g_title_overlay_head.work.textures;
    if (!g_game_state.pad_00)
        resetTextureGlyphCache(state);
}

void texture_loader_rasterize_glyph_codes(struct TextureState *state, const unsigned char *entries);

static void TitleRasterizeGlyphCodes(const unsigned char *entries)
{
    struct TextureState *state = g_title_overlay_head.work.textures;
    if (!g_game_state.pad_00)
        texture_loader_rasterize_glyph_codes(state, entries);
}

extern const unsigned char *g_title_choice_prompt;

struct TextureGlyph;
struct TextureGlyph *findOrAllocateTextureGlyph(struct TextureState *state, int code);
struct TitleGlyphQuad *enqueueTextureGlyphQuad(struct TextureGlyph *glyph, unsigned int *ot, unsigned int color);

void TitleDrawTextureGlyphText(unsigned int *ot, const unsigned char *text, int x, int y,
                   int centered, unsigned int color)
{
    struct TextureState *state = g_title_overlay_head.work.textures;
    const unsigned char *p;
    int width = 0;

    if (g_game_state.pad_00)
        return;
    if (centered) {
        const unsigned char *scan;
        for (scan = text; *scan; scan += 2)
            width += 12;
        x -= width >> 1;
    }
    for (p = text; ; p += 2) {
        struct TextureGlyph *glyph;
        if (!p[0])
            break;
        glyph = findOrAllocateTextureGlyph(state, (p[0] << 8) | p[1]);
        if (glyph) {
            struct TitleGlyphQuad *quad = enqueueTextureGlyphQuad(glyph, ot, color | 0x02000000);
            quad->x0 = x;
            quad->y0 = y;
            quad->x1 = x + 15;
            quad->y1 = y;
            quad->x2 = x;
            quad->y2 = y + 31;
            quad->x3 = x + 15;
            quad->y3 = y + 31;
            quad->tpage = (quad->tpage & ~0x60) | 0x20;
        }
        x += 12;
    }
}

void TitlePrepareChoicePromptGlyphs(void)
{
    if (!g_game_state.pad_00) {
        TitleResetTextureGlyphCache();
        TitleRasterizeGlyphCodes(g_title_choice_prompt);
    }
}
