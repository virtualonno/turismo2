#include "resident_boot_common.h"
#include "global_text.h"
#include "gt2_config.h"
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
#if GT2_US_ARCADE
    transition_cache_glyph_codes((unsigned int)(base + 687));
    transition_cache_glyph_codes((unsigned int)(base + 670));
    transition_cache_glyph_codes((unsigned int)(base + 774));
    transition_cache_glyph_codes((unsigned int)(base + 787));
#elif GT2_EARLY_JP_ARCADE_LAYOUT
    transition_cache_glyph_codes((unsigned int)(base + 683));
    transition_cache_glyph_codes((unsigned int)(base + 660));
    transition_cache_glyph_codes((unsigned int)(base + 764));
    transition_cache_glyph_codes((unsigned int)(base + 777));
#else
    transition_cache_glyph_codes((unsigned int)(base + 679));
    transition_cache_glyph_codes((unsigned int)(base + 662));
    transition_cache_glyph_codes((unsigned int)(base + 765));
    transition_cache_glyph_codes((unsigned int)(base + 778));
#endif
}
