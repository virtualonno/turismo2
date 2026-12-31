#include "gt2_config.h"
#include "gt2_text_layout.h"
#include "race/race_game_state.h"
#include "title_ui/title_common_glyphs.h"
#include "title/title_state.h"
#include "title_ui/title_text_draw.h"
#include "render/texture_state.h"

void title_prepare_common_glyphs(void)
{
    struct TextureState *texture = g_title_state->texture;
    if (!g_game_state.language_id) {
        resetTextureGlyphCache(texture);
        texture_loader_rasterize_glyph_codes(texture, (const unsigned char *)g_titleSaveSelectionActionLabels);
        texture_loader_rasterize_glyph_codes(texture, (const unsigned char *)g_titleSaveSelectionStatusLabels + GT2_TITLE_SAVE_STATUS_OFFSET);
        texture_loader_rasterize_glyph_codes(texture, (const unsigned char *)g_titleSaveSelectionStatusLabels);
        texture_loader_rasterize_glyph_codes(texture, (const unsigned char *)g_titleSaveSelectionActionLabels + 15);
        texture_loader_rasterize_glyph_codes(texture, (const unsigned char *)g_titleSaveSelectionActionLabels + 36);
    }
}
