#include "gt2_config.h"
#include "gran_turismo_race_loop.h"

extern RaceGameState g_game_state;
extern signed char g_race_next_overlay;
extern unsigned char g_race_quit_flag;
extern signed char g_race_exit_reason;
extern RaceContext g_race_context;
extern struct RacePage g_gt_post_race_prize_entry_page;
extern struct RaceResultPage g_race_result_page;
extern "C" {
void set_session_course_by_key(RaceSessionConfig *cfg, int course);
void copy_string_to_second_16byte_field(RaceSessionConfig *cfg, signed char *name);
void loadFontTexturePage(int mode);
void rank_record_values_descending(RaceSeriesGrid *grid, signed char *ranks);
void update_best_record_nibble(void *career, int value, int rank);
}

void GranTurismoRaceLoop::save_config()
{
    RaceSessionConfig *cfg = g_game_state.get_config();
    int i;

    m_saved_0f = cfg->field_0f;
    m_saved_car_count = cfg->field_5a;
    m_saved_countdown = cfg->has_countdown;
    cfg->field_0f = 100;
    cfg->has_countdown = 0;
    cfg->field_5a = 1;
    for (i = 1; i < m_saved_car_count; i++) {
        cfg->get_car(i)->active = 0;
    }
}

void GranTurismoRaceLoop::restore_config(int type, int race_type)
{
    RaceSessionConfig *cfg = g_game_state.get_config();
    int i;

    m_saved_type = type;
    cfg->race_type = race_type;
    cfg->set_countdown(m_saved_countdown);
    cfg->set_car_count(m_saved_car_count);
    cfg->set_field_0f(m_saved_0f);
    for (i = 0; i < m_saved_car_count; i++) {
        cfg->get_car(i)->active = 1;
    }
}

void GranTurismoRaceLoop::hide_pre_quick()
{
    int r;

    m_pre_quick.m_flag_87 = 0;
    for (;;) {
        r = m_pre_quick.exec();
        if (r < 2) {
            if (r >= 0) {
                break;
            }
        }
    }
}

void GranTurismoRaceLoop::show_pre_quick()
{
    int r;

    m_pre_quick.m_flag_87 = 1;
    for (;;) {
        r = m_pre_quick.exec();
        if (r < 2) {
            if (r >= 0) {
                break;
            }
        }
    }
}

static inline RaceSeriesGrid *get_series_grid(RaceGameState *state)
{
    return &state->grid;
}

extern struct RacePage g_race_result_menu_dispatch_page;
extern struct RacePage g_race_results_menu_page;
extern struct RacePage g_gt_alternate_result_prize_entry_page;
extern struct RacePage g_gt_result_prize_entry_page;
extern struct RacePage g_menu_arc_result;
extern struct RacePage g_menu_arc_rally;

void GranTurismoRaceLoop::show_result_menu(int has_record)
{
    int r;
    switch (g_game_state.get_config()->race_type) {
    case 1:
    case 10:
        m_quick_menu.set_menu(&g_race_result_menu_dispatch_page);
        for (;;) {
            r = m_quick_menu.exec();
            if (r < 2) {
                if (r >= 0) {
                    break;
                }
            }
        }
        break;
    case 2:
    case 11:
        if (m_flag_5d1) {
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
                RaceSeriesGrid *grid = get_series_grid(&g_game_state);
                if (grid->count < 2)
                    m_quick_menu.set_menu(&g_gt_alternate_result_prize_entry_page);
                else
                    m_quick_menu.set_menu(&g_gt_result_prize_entry_page);
                for (;;) {
                    r = m_quick_menu.exec();
                    if (r < 2) {
                        if (r >= 0) {
                            break;
                        }
                    }
                }
            }
            m_flag_5d1 = 0;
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
    case 3:
        arcade_rally_prepare(m_flag_5d1 != 0);
        m_quick_menu.set_menu(&g_menu_arc_rally);
        for (;;) {
            r = m_quick_menu.exec();
            if (r < 2) {
                if (r >= 0) {
                    break;
                }
            }
        }
        m_flag_5d1 = 0;
        break;
    case 7:
    case 8:
    case 9:
        if (m_flag_5d1) {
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
            m_flag_5d1 = 0;
        }
        m_quick_menu.set_menu(&g_race_result_menu_dispatch_page);
        for (;;) {
            r = m_quick_menu.exec();
            if (r < 2) {
                if (r >= 0) {
                    break;
                }
            }
        }
        break;
    }
}

GranTurismoRaceLoop::GranTurismoRaceLoop(int mode)
    : RaceMenuLoop(&m_race_view, mode)
{
}

GranTurismoRaceLoop::~GranTurismoRaceLoop()
{
}

extern short g_rally_intro_archive_indices[];
extern unsigned int g_license_test_table_directory;
extern "C" void volume_read_file(int, void *);
extern "C" unsigned int load_mode3_combined_table_directory(void *, int);
int GranTurismoRaceLoop::step_intro()
{
    struct Records { int words[1530]; };
#if GT2_EARLY_JP_ARCADE_LAYOUT
    struct Header { int words[145]; };
#else
    struct Header { int words[217]; };
#endif
    RaceSessionConfig *cfg = g_game_state.get_config();
    unsigned char *career = g_game_state.career;
    QuickMenu *view = &m_quick_menu;
    ((unsigned char *)view)[0x240] = 0;
    ((unsigned char *)view)[0x241] = 0;
    m_started = 1;
    m_flag_5d1 = 0;
    switch (cfg->race_type) {
    case 3:
#if GT2_EARLY_JP_ARCADE_LAYOUT
        volume_read_file(30, (void *)((unsigned)(g_race_context.raw_bytes()+0xca397) & ~3));
#else
        volume_read_file(g_rally_intro_archive_indices[g_game_state.pad_00], (void *)((unsigned)(g_race_context.raw_bytes()+0xca397) & ~3));
#endif
        g_license_test_table_directory = load_mode3_combined_table_directory((void *)((unsigned)(g_race_context.raw_bytes()+0xc0397) & ~3), 0x9ff0);
        break;
    case 10:
        ++*(int *)(career+72);
        save_config();
        break;
    case 1: {
        ++*(int *)(career+72);
        save_config();
        Records *dst = (Records *)((unsigned)(g_race_context.raw_bytes()+0xc5397) & ~3);
        Records *src = (Records *)((unsigned)((unsigned char *)g_game_state.get_config() + 0x4c5c) & ~3);
        *dst = *src;
        break;
    }
    case 2: case 11:
        loadFontTexturePage(6);
        g_race_context.raw_bytes()[0x11d701] = 0;
        break;
    case 7: case 8: case 9: {
        *(Header *)((unsigned)(g_race_context.raw_bytes()+0xc0397) & ~3) = *(Header *)((unsigned)((unsigned char *)g_game_state.get_config() + 0x744) & ~3);
        Records *dst = (Records *)((unsigned)(g_race_context.raw_bytes()+0xc5397) & ~3);
        Records *src = (Records *)((unsigned)((unsigned char *)g_game_state.get_config() + 0x4c5c) & ~3);
        *dst = *src;
        break;
    }
    }
    return 5;
}

int GranTurismoRaceLoop::step_setup_normal()
{
    int type = g_game_state.get_config()->get_race_type();
    int next = 2;
    if (m_started) {
        switch (type) {
        case 3:
            hide_pre_quick();
            show_result_menu(0);
            show_pre_quick();
            switch (quick_menu_choice(&m_quick_menu)) {
            case 0: return 11;
            case 2: return 7;
            }
            break;
        case 7:
        case 8:
        case 9:
            hide_pre_quick();
            show_result_menu(0);
            switch (quick_menu_choice(&m_quick_menu)) {
            case 0:
            case 2: return 7;
            }
            show_pre_quick();
            break;
        case 10:
            next = 11;
        case 1:
            hide_pre_quick();
            show_result_menu(0);
            switch (quick_menu_choice(&m_quick_menu)) {
            case 0:
            case 4:
                restore_config(type, next);
                return 4;
            case 2: return 7;
            }
            show_pre_quick();
            break;
        }
    }
    RaceGameState *gs = &g_game_state;
    RaceSessionConfig *cfg = &gs->config;
    int a = cfg->garage_slot_a;
    int b = cfg->garage_slot_b;
    if ((a >= 0) & (b >= 0)) {
        RaceGarageEntry *e = gs->pages[a].entries;
        *(unsigned short *)&cfg->car_name[20] = e[b + 1].field_02;
    }
    m_flag_5d1 = 1;
    return 9;
}

int GranTurismoRaceLoop::step_finish_normal()
{
    RaceGameState *gs = &g_game_state;
    RaceSessionConfig *cfg = &gs->config;
    int a = cfg->garage_slot_a;
    int b = cfg->garage_slot_b;
    int v = gs->field_14fd8;

    if ((a >= 0) & (b >= 0)) {
        RaceGarageEntry *e = gs->pages[a].entries;
        e[b + 1].field_02 = v;
    }
    if (g_race_quit_flag >= 2) {
        if (cfg->race_type == 2 || cfg->race_type == 11) {
            return 7;
        }
    }
    quick_menu_set_flags(&m_quick_menu, 1);
    return 11;
}

int GranTurismoRaceLoop::step_post_race()
{
    int r, series, next = 2;
    m_started = 0;
    m_race_view.m_flag_2e7 = 0;
    hide_pre_quick();
    if (!g_race_exit_reason || g_race_exit_reason == 2)
        return 7;
    {
        RaceGameState *gs = &g_game_state;
        RaceSessionConfig *cfg = &gs->config;
        short *rec = &gs->records_1p.record_flag;
        int record = *rec > 0;
        if (cfg->race_type == 12)
            return 7;
        show_result_menu(record);
        switch (cfg->race_type) {
        case 10:
            next = 11;
        case 1:
            if (m_quick_menu.m_choice == 4) {
                restore_config(cfg->race_type, next);
                return 4;
            }
            break;
        case 2:
        case 11:
            if (m_quick_menu.m_choice == 4) {
                RaceGameState *state = &g_game_state;
                RaceSeriesGrid *grid = &state->grid;
                if (++grid->index < grid->count) {
                    int type = m_saved_type;
                    int field;
                    cfg->race_type = type;
                    set_session_course_by_key(cfg, grid->course[grid->index]);
                    field = grid->field_1c[grid->index];
                    cfg->field_0f = field;
                    copy_string_to_second_16byte_field(cfg, grid->names[grid->index]);
                    g_race_context.raw_bytes()[0x11d700] = 0;
                    loadFontTexturePage(6);
                    return 4;
                }
                series = grid->count >= 2;
                if (series) {
                    signed char ranks[6];
                    int rank = 6, i, flag, show;
                    rank_record_values_descending(grid, ranks);
                    for (i = 0; i < 6; i++)
                        if (!ranks[i])
                            rank = i;
                    RaceGameState *careerState = &g_game_state;
                    unsigned char *career = careerState->career;
                    RaceSessionConfig *careerCfg = &careerState->config;
                    update_best_record_nibble(career, careerCfg->field_57c, rank + 1);
                    if (!rank) {
                        m_quick_menu.set_menu(&g_gt_post_race_prize_entry_page);
                        for (;;) {
                            r = m_quick_menu.exec();
                            if (r < 2) if (r >= 0)
                                break;
                        }
                    }
                    RaceGameState *rewardState = &g_game_state;
                    RaceSessionConfig *rewardCfg = &rewardState->config;
                    flag = rewardCfg->field_580 != 0;
                    show = 0;
                    if (!rank)
                        show = flag & 1;
                    if (show) {
                        m_quick_menu.set_menu(&g_race_result_page);
                        for (;;) {
                            r = m_quick_menu.exec();
                            if (r < 2) if (r >= 0)
                                break;
                        }
                    }
                }
                return 7;
            }
        }
    }
    show_pre_quick();
    switch (quick_menu_choice(&m_quick_menu)) {
    case 0: return 11;
    case 1: return 5;
    case 2: return 7;
    }
    return 7;
}

int GranTurismoRaceLoop::step_finish_alt()
{
    return 6;
}

extern "C" int run_gran_turismo_race_loop(int mode)
{
    int ret;
    switch (g_game_state.get_config()->get_race_type()) {
    case 12:
        mode = 1;
    case 1: case 2: case 3: case 7: case 8: case 9: case 10: case 11: {
        GranTurismoRaceLoop loop(mode);
        loop.exec();
        break;
    }
    }
    ret = 1;
    switch (g_race_next_overlay) {
    case 0: case 1: case 2:
        ret = 1;
        break;
    case 3:
        ret = 4;
        break;
    }
    return ret;
}

#if GT2_US_ARCADE
short g_rally_intro_archive_indices[8] = { 39, 40, 39, 39, 39, 39, 39, 0 };
#elif GT2_STANDARD_LAYOUT
short g_rally_intro_archive_indices[8] = { 52, 55, 54, 49, 50, 51, 53, 0 };
#endif
