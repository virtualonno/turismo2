#include "gt2_config.h"
#include "race_game_state.h"
#include "title_common_glyphs.h"
#include "title_state.h"
extern unsigned char g_titleSaveSelectionActionLabels[];
extern unsigned char g_titleSaveSelectionStatusLabels[];
extern void texture_loader_rasterize_glyph_codes(struct TextureState *state, const unsigned char *entries);
extern void resetTextureGlyphCache(struct TextureState *state);

void title_prepare_common_glyphs(void)
{
    struct TextureState *texture = g_title_state->texture;
    if (!g_game_state.pad_00) {
        resetTextureGlyphCache(texture);
        texture_loader_rasterize_glyph_codes(texture, g_titleSaveSelectionActionLabels);
#if GT2_EARLY_JP_ARCADE_LAYOUT
        texture_loader_rasterize_glyph_codes(texture, g_titleSaveSelectionStatusLabels + 23);
#else
        texture_loader_rasterize_glyph_codes(texture, g_titleSaveSelectionStatusLabels + 17);
#endif
        texture_loader_rasterize_glyph_codes(texture, g_titleSaveSelectionStatusLabels);
        texture_loader_rasterize_glyph_codes(texture, g_titleSaveSelectionActionLabels + 15);
        texture_loader_rasterize_glyph_codes(texture, g_titleSaveSelectionActionLabels + 36);
    }
}
