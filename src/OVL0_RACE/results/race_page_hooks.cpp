#include "gt2_config.h"
#include "gt2_timing.h"
#include "race_ui/race_prize_state.h"
#include "race_ui/arcade_race_loop.h"
#include "menu/quick_menu_state.h"

extern "C" void race_result_page_enter(void)
{
    g_race_tail_menu->m_state->countdown = GT2_FADE_OUT_FRAMES;
    call_cd_stream_play_track(0);
}

extern "C" int race_result_page_tick(void)
{
    QuickMenu *menu = g_race_tail_menu;
    QuickMenuState *state = menu->m_state;
    int changed = 0;
    if (state->countdown > 0 && --state->countdown == 0) {
        menu->push_page(&g_race_champion_page);
        changed = 1;
    }
    return changed;
}
