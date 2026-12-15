#include "gt2_config.h"
#include "arcade_race_loop.h"

extern RaceContext g_race_context;
extern RaceGameState g_game_state;
extern void *g_arcade_dispatch_ctx;
extern signed char g_race_exit_reason;
extern signed char g_race_next_overlay;
extern struct RacePage g_race_results_menu_page;
extern struct RacePage g_menu_arc_result;
extern struct RacePage g_menu_arc_tt;
extern struct RacePage g_menu_arc_rally;

ArcadeRaceLoop::ArcadeRaceLoop(int mode)
    : RaceMenuLoop(&m_race_view, mode)
{
}

ArcadeRaceLoop::~ArcadeRaceLoop()
{
}

int ArcadeRaceLoop::step_intro()
{
    m_retry_flag = 0;
    if (g_game_state.get_config()->race_type == 3) {
        unsigned char *ctx_raw = g_race_context.raw_bytes();
#if GT2_US_ARCADE
        const int file = 39;
#elif GT2_EARLY_JP_ARCADE_LAYOUT
        const int file = 30;
#else
        const int file = 52;
#endif
        race_load_arc_data(file, (void *)(((unsigned int)(ctx_raw + 0xca397)) & ~3u));
        g_arcade_dispatch_ctx = race_init_arc_heap(
            (void *)(((unsigned int)(ctx_raw + 0xc0397)) & ~3u), 0x9ff0);
    }
    return 5;
}

int ArcadeRaceLoop::step_setup_normal()
{
    m_first_race = 1;
    if (m_retry_flag != 0) {
        RaceEventState *ev = g_game_state.get_event_state();
        RaceContext *ctx = &g_race_context;
        ev->set(1, 0, 2);
        ctx->retry_reset_flag = 0;
        m_retry_flag = 0;
    }
    return 9;
}

int ArcadeRaceLoop::step_finish_normal()
{
    return 11;
}

int ArcadeRaceLoop::step_post_race()
{
    int r;

    m_race_view.m_flag_2e7 = 0;
    m_pre_quick.m_flag_87 = 0;
    for (;;) {
        r = m_pre_quick.exec();
        if (r < 2) {
            if (r >= 0) {
                break;
            }
        }
    }
    if (g_race_exit_reason == 0 || g_race_exit_reason == 2) {
        return 7;
    }
    {
        bool has_record = (*g_game_state.get_record_flag_1p() > 0);
        int race_type = g_game_state.get_config()->race_type;
        switch (race_type) {
        case 0:
        case 4:
            if (race_type == 0) {
                int r2 = (*g_game_state.get_record_flag_2p() > 0);
                has_record = (has_record | r2) != 0;
            }
            if (m_first_race != 0) {
                if (has_record) {
                    m_quick_menu.set_menu(&g_race_results_menu_page);
                    for (;;) {
                        r = m_quick_menu.exec();
                        if (r < 2) {
                            if (r >= 0) {
                                break;
                            }
                        }
                    }
                }
                m_first_race = 0;
            }
            m_quick_menu.set_menu(&g_menu_arc_result);
            for (;;) {
                r = m_quick_menu.exec();
                if (r < 2) {
                    if (r >= 0) {
                        break;
                    }
                }
            }
            break;
        case 6:
            arcade_tt_prepare(m_first_race != 0);
            m_quick_menu.set_menu(&g_menu_arc_tt);
            for (;;) {
                r = m_quick_menu.exec();
                if (r < 2) {
                    if (r >= 0) {
                        break;
                    }
                }
            }
            m_first_race = 0;
            m_retry_flag = arcade_tt_should_retry();
            break;
        case 3:
            arcade_rally_prepare(m_first_race != 0);
            m_quick_menu.set_menu(&g_menu_arc_rally);
            for (;;) {
                r = m_quick_menu.exec();
                if (r < 2) {
                    if (r >= 0) {
                        break;
                    }
                }
            }
            m_first_race = 0;
            break;
        default:
            break;
        }
    }
    m_pre_quick.m_flag_87 = 1;
    for (;;) {
        r = m_pre_quick.exec();
        if (r < 2) {
            if (r >= 0) {
                break;
            }
        }
    }
    switch (quick_menu_choice(&m_quick_menu)) {
    case 0:
        return 11;
    case 1:
        return 5;
    case 2:
        return 7;
    }
    return 7;
}

int ArcadeRaceLoop::step_finish_alt()
{
    return 6;
}

int race_run_arcade(int mode)
{
    int ret;
    int rt = g_game_state.get_config()->get_race_type();

    switch (rt) {
    case 0:
    case 3:
    case 4:
    case 6: {
        ArcadeRaceLoop loop(mode);
        loop.exec();
        break;
    }
    default:
        break;
    }
    ret = 1;
    switch (g_race_next_overlay) {
    case 0:
        ret = 1;
        break;
    case 1:
        ret = 2;
        break;
    case 2:
        ret = 1;
        break;
    case 3:
        ret = 4;
        break;
    default:
        break;
    }
    return ret;
}
