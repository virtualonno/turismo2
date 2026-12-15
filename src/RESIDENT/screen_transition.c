#include "resident_boot_common.h"
#include "screen_transition.h"

void transition_reset_glyph_cache(void);
void transition_cache_glyph_codes(unsigned int arg);

void apply_paired_screen_transition(void)
{
    ScreenTransitionState *state = g_screen_transition_state;

    if (g_race_block_base[0] != 0) {
        return;
    }
    transition_reset_glyph_cache();
    transition_cache_glyph_codes(state->messageLine1);
    transition_cache_glyph_codes(state->messageLine2);
}

void apply_single_screen_transition(void)
{
    ScreenTransitionState *state = g_screen_transition_state;

    if (!g_race_block_base[0]) {
        transition_reset_glyph_cache();
        transition_cache_glyph_codes(state->singleMessage);
    }
}
