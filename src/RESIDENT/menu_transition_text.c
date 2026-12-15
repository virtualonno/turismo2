#include "resident_boot_common.h"
#include "global_text.h"
#include "gt2_config.h"
#include "gt2_text_layout.h"
#include "menu_transition_text.h"
#include "screen_transition.h"

void transition_reset_glyph_cache(void);
void transition_cache_glyph_codes(unsigned int arg);

void transition_cache_replay_menu_text(void)
{
    unsigned char *base;
    if (g_race_block_base[0]) return;
    transition_reset_glyph_cache();
    base = g_global_text_table.rename_title;
    transition_cache_glyph_codes((unsigned int)(base));
    transition_cache_glyph_codes((unsigned int)(base + 23));
    transition_cache_glyph_codes((unsigned int)(base + 48));
    transition_cache_glyph_codes((unsigned int)(base + 70));
    transition_cache_glyph_codes((unsigned int)(base + 91));
    transition_cache_glyph_codes((unsigned int)(base + GT2_TRANSITION_GLYPH_OFFSET_0));
    transition_cache_glyph_codes((unsigned int)(base + GT2_TRANSITION_GLYPH_OFFSET_1));
    transition_cache_glyph_codes((unsigned int)(base + GT2_TRANSITION_GLYPH_OFFSET_2));
    transition_cache_glyph_codes((unsigned int)(base + GT2_TRANSITION_GLYPH_OFFSET_3));
}
