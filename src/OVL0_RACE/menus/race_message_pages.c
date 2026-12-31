/*
 * Race modal message dialogs, confirmation prompts, and save-flow handoff pages.
 */
#include "../race_late_internal.h"
#include "race/race_session.h"
#include "menu/screen_transition_modes.h"

int g_race_record_next_page RACE_BSS = 0;


static unsigned int race_message_page_a_init(void)
{
    return startScreenTransitionMode0();
}

static int race_message_page_a_update(int active)
{
    TailPadInput *input = &quick_menu()->input;
    int action = 0;

    if (!active)
        input = 0;
    switch (card_menu_update(input)) {
    case 1:
        play_menu_sfx(4);
        action = 2;
        break;
    case 0:
        break;
    }
    return action;
}

static void race_message_page_a_draw(struct RaceLateHookContext *ctx)
{
    drawScreenTransitionLabelsAndItems((unsigned long *)((char *)ctx->draw + 16));
}

static unsigned int race_message_page_b_init(void)
{
    return startScreenTransitionMode0Alternate();
}

static int race_message_page_b_update(int active)
{
    TailPadInput *input = &quick_menu()->input;
    int action = 0;

    if (!active)
        input = 0;
    switch (card_menu_update(input)) {
    case 1:
        play_menu_sfx(4);
        action = 2;
        break;
    case 0:
        break;
    }
    return action;
}

static void race_message_page_b_draw(struct RaceLateHookContext *ctx)
{
    drawScreenTransitionLabelsAndItems((unsigned long *)((char *)ctx->draw + 16));
}

static unsigned int race_message_page_c_init(void)
{
    return startScreenTransitionMode3();
}

static int race_transition_message_page_update(int active)
{
    TailPadInput *input = &quick_menu()->input;
    int action = 0;
    int result;

    if (!active)
        input = 0;
    result = card_menu_update(input);
    switch (result) {
    case 1:
        if (isScreenTransitionMode3FlagSet()) {
            unsigned char *base = g_race_block_base;
            unsigned char *flags = base + 0xbcc4;
            flags[6] = 1;
            g_arcade_tt_choice_4_enabled = 1;
        }
        play_menu_sfx(4);
        action = 2;
        break;
    case 0:
        break;
    }
    return action;
}

static void race_transition_message_page_draw(struct RaceLateHookContext *ctx)
{
    drawScreenTransitionLabelsAndItems((unsigned long *)((char *)ctx->draw + 16));
}

void race_shared_record_page_init(void)
{
    startScreenTransitionMode4WithBuffer(0);
}

int race_shared_record_page_update(int active)
{
    TailMenu *menu = quick_menu();
    TailPadInput *input = &menu->input;
    int action = 0;

    if (!active)
        input = 0;
    switch (card_menu_update(input)) {
    case 1:
        if (!g_race_record_next_page) {
            play_menu_sfx(4);
            action = 2;
        } else {
            push_page__9QuickMenuP12BaseMenuPage(menu, (RacePage *)g_race_record_next_page);
            play_menu_sfx(3);
            action = 1;
        }
        break;
    case 0:
        break;
    }
    return action;
}

void race_shared_record_page_draw(struct RaceLateHookContext *ctx)
{
    drawScreenTransitionLabelsAndItems((unsigned long *)((char *)ctx->draw + 16));
}

unsigned int race_init_message_buffer(unsigned int message_buffer)
{
    unsigned int *msg = g_race_message_context.state;

    msg[0] = message_buffer;
    msg[2] = (unsigned int)&g_race_message_auxiliary_state;
    msg[1] = g_race_double_byte_font;
    return (unsigned int)card_menu_bind_transition_state((struct TransitionSetup *)msg);
}

unsigned int race_init_secondary_message_buffer(unsigned int message_buffer)
{
    unsigned int *msg = g_race_message_context.state;

    msg[0] = message_buffer;
    msg[2] = (unsigned int)&g_race_message_auxiliary_state;
    msg[1] = g_race_double_byte_font;
    return (unsigned int)card_menu_bind_transition_state((struct TransitionSetup *)msg);
}

unsigned int race_init_message_buffer_with_extra_args(unsigned int message_buffer, unsigned int unused_a, unsigned int unused_b)
{
    unsigned int *msg = g_race_message_context.state;

    msg[0] = message_buffer;
    msg[2] = (unsigned int)&g_race_message_auxiliary_state;
    msg[1] = g_race_double_byte_font;
    return (unsigned int)card_menu_bind_transition_state((struct TransitionSetup *)msg);
}

unsigned int race_init_message_buffer_with_next_page(unsigned int next_page, unsigned int message_buffer)
{
    unsigned int *msg = g_race_message_context.state;

    msg[0] = message_buffer;
    msg[2] = (unsigned int)&g_race_message_auxiliary_state;
    msg[1] = g_race_double_byte_font;
    g_race_record_next_page = next_page;
    return (unsigned int)card_menu_bind_transition_state((struct TransitionSetup *)msg);
}

struct RaceMessage g_race_message_context = { { 0 }, { &g_race_font_small, &g_race_font_medium, &g_race_font_body }, 6 };

RacePage g_race_shared_message_page = {
    (void (*)())race_message_page_a_init, (int (*)())race_message_page_a_update, (void (*)())race_message_page_a_draw,
    0x6f, RACE_TEXT(0x253, 0x256, 0x242)
};
RacePage g_race_time_trial_message_page = {
    (void (*)())race_message_page_b_init, (int (*)())race_message_page_b_update, (void (*)())race_message_page_b_draw,
    0xc0, RACE_TEXT(0xc19, 0xc2f, 0xbf0)
};

RacePage g_race_transition_message_page = {
    (void (*)())race_message_page_c_init, (int (*)())race_transition_message_page_update, (void (*)())race_transition_message_page_draw,
    0x6f0000, RACE_TEXT(0x26a, 0x26d, 0x259)
};
