#include "gt2_config.h"
#include "gt2_race_config.h"
#include "race_development.h"

#define RACE_DEFAULT_RETURN GT2_RACE_DEFAULT_RETURN

RaceDevelopment::RaceDevelopment()
{
}

RaceDevelopment::~RaceDevelopment()
{
}

void race_run_development(int mode)
{
    RaceDevelopment loop;

    loop.run_race(mode);
}

#include "arcade_race_loop.h"

extern RaceContext g_race_context;
void race_ctx_clear_reset_flags(RaceContext *ctx);
extern "C" int run_gran_turismo_race_loop(int mode);

#include <string.h>
extern "C" void race_load_selected_record(void);
extern "C" void loadFontTexturePage(int);
extern "C" void race_start_sound_bank_once(RaceContext *, int);
extern "C" void restore_sequence_buffer_state(void *);
extern "C" void overlay_switch_to_default_entry(int);
static inline unsigned int *race_aligned(void *base, unsigned long offset)
{
    return (unsigned int *)(((unsigned long)base + offset + 3) & ~3UL);
}

extern "C" void race_overlay_run_session(int mode)
{
    race_load_selected_record();
    RaceGameState *state = &g_game_state;
    RaceSessionConfig *cfg = state->get_config();
    int next_overlay = RACE_DEFAULT_RETURN;
    int dispatch;
    int page = cfg->garage_slot_a;
    int slot = cfg->garage_slot_b;

    cfg->flags &= ~8u;
    if ((page >= 0) & (slot >= 0)) {
        RaceGarageEntry *entries = state->pages[page].entries;
        unsigned mask = entries[slot].flags & 0x4000;
        int bit = mask != 0;
        cfg->flags = (cfg->flags & ~8u) | (bit << 3);
    }

    switch (cfg->race_type) {
    case 6:
        memcpy((unsigned char *)race_aligned(&g_race_context, 0xc5394), (unsigned char *)race_aligned(state, 0xc6bd), 6120);
        break;
    case 1:
        memcpy((unsigned char *)race_aligned(&g_race_context, 0xc5394), (unsigned char *)race_aligned(state, 0x10bd5), 6120);
        break;
    case 10:
        memcpy((unsigned char *)race_aligned(&g_race_context, 0xc5394), (unsigned char *)race_aligned(state, 0xc6bd), 6120);
        break;
    }
    loadFontTexturePage(6);
    race_ctx_clear_reset_flags(&g_race_context);
    g_race_context.exit_flag = mode;
#if GT2_US_ARCADE
    race_start_sound_bank_once(&g_race_context, 222);
#elif GT2_EARLY_JP_ARCADE_LAYOUT
    race_start_sound_bank_once(&g_race_context, 126);
#else
    race_start_sound_bank_once(&g_race_context, 237);
#endif
    switch (dispatch = cfg->mode_dispatch) {
    case 0:
        next_overlay = race_run_arcade(mode);
        break;
    case 1:
        next_overlay = run_gran_turismo_race_loop(mode);
        break;
    case 2:
        race_run_development(mode);
        break;
    }
    {
        char *base = (char *)&g_race_context;
        restore_sequence_buffer_state(base + 0xd4394);
    }
    overlay_switch_to_default_entry(next_overlay);
}

void race_overlay_exit_default(void)
{
    overlay_return(RACE_DEFAULT_RETURN);
}
