#include "gt2_config.h"
#include "gt2_timing.h"
#include "race_prize_state.h"
#include "arcade_race_loop.h"

struct QuickMenuState {
    unsigned char pad[20];
    short countdown;
};

extern QuickMenu *g_race_tail_menu;
extern BaseMenuPage g_race_champion_page;

extern "C" void call_cd_stream_play_track(int);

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
