#include "gt2_config.h"
#include "gt2_timing.h"
#include "race_prize_state.h"
#include "arcade_race_loop.h"

struct QuickMenuState {
    unsigned char pad[20];
    short countdown;
};

extern QuickMenu *g_race_tail_menu;

extern "C" void call_cd_stream_stop(void);

extern "C" void race_license_action_transition_init(void)
{
    g_race_tail_menu->m_state->countdown = GT2_REFRESH_HZ / 3;
    call_cd_stream_stop();
}

extern RaceContext g_race_context;
extern const char *g_license_test_key_formats[];
extern "C" int crt_sprintf_gtos_alias(char *, const char *, ...);
extern "C" struct RaceSessionConfig *race_configure_license_test_session(const char *);

extern "C" int race_license_action_transition_update(void)
{
    char text[64];
    QuickMenu *menu = g_race_tail_menu;
    int action = 0;
    if (--menu->m_state->countdown < 0) {
        if (quick_menu_choice(menu) == 1) {
            RaceGameState *game = &g_game_state;
            RaceSessionConfig *config = game->get_config();
            RaceContext *context = &g_race_context;
            RacePrizeState *result = g_race_result_state;
            int number = config->car_number;
            int maker = config->car_maker;
            if (number != result->value) {
                context->course_assets_loaded = 0;
                context->retry_reset_flag = 0;
                char *buf = text;
                crt_sprintf_gtos_alias(buf, g_license_test_key_formats[maker], result->value);
                race_configure_license_test_session(buf);
                config->car.field_8f = ((unsigned char *)game)[0x7c8e];
            }
        }
        action = 4;
    }
    return action;
}
