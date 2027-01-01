/*
 * Arcade race result page: podium standings, next-action menu choices,
 * and post-race transition dispatch.
 */
#include "../race_mid_internal.h"
#include "compiler.h"

struct RaceChoice *g_arcade_result_active_choices RACE_BSS = 0;

static RacePageLabel g_arcade_result_rank_panel_config;
static RacePageLabel g_arcade_result_first_time_panel_config;
static RacePageLabel g_arcade_result_second_time_panel_config;
static RacePageLabel g_arcade_result_mode0_first_value_panel_config;
static RacePageLabel g_arcade_result_mode0_second_value_panel_config;
static struct RaceChoice g_arcade_result_default_choices[4];
static struct RaceChoice g_arcade_result_series_choices[4];
static struct RaceChoice g_arcade_result_series_final_choices[3];
static struct RaceChoice g_arcade_result_mode11_choices[2];
static char *g_arcade_result_rank_labels[6];

enum {
    ARCADE_RESULT_TRANSITION_INITIAL = 0,
    ARCADE_RESULT_TRANSITION_READY = 1,
    ARCADE_RESULT_PAGE_CLOSED = -1,
    ARCADE_RESULT_PAGE_INACTIVE = 0,
    ARCADE_RESULT_PAGE_ACTIVE = 1,
    ARCADE_RESULT_RACE_TYPE_SINGLE = 0,
    ARCADE_RESULT_INPUT_PREVIOUS = -3,
    ARCADE_RESULT_INPUT_NEXT = -2,
    ARCADE_RESULT_INPUT_SELECT = 0,
    ARCADE_RESULT_INPUT_CANCEL = -1,
    ARCADE_RESULT_RACE_TYPE_EVENT = 2,
    ARCADE_RESULT_ACTION_MODE_EVENT = 2
};

enum ArcadeResultChoiceAction {
    ARCADE_RESULT_CHOICE_INIT = 0,
    ARCADE_RESULT_CHOICE_REVEAL,
    ARCADE_RESULT_CHOICE_FADE_OUT,
    ARCADE_RESULT_CHOICE_ADVANCE,
    ARCADE_RESULT_CHOICE_DRAW,
    ARCADE_RESULT_CHOICE_CLEAR_HIGHLIGHT,
    ARCADE_RESULT_CHOICE_HIGHLIGHT_IMMEDIATE,
    ARCADE_RESULT_CHOICE_HIGHLIGHT,
    ARCADE_RESULT_CHOICE_QUERY
};

static int arcade_result_choice_handler(int action, void *context, int index)
{
    struct ArcadeResultPageState *state = (struct ArcadeResultPageState *)g_race_result_state;
    struct RaceChoice *entries;
    KeyText text;
    ArcadeTimeTrialChoiceLabel *label = &state->labels[index];
    RaceTransitionGauge *panel = &state->panels[index];
    int result = 0;

    initKeyText(&text, 6);
    text.mode = 1;
    switch (action) {
    case ARCADE_RESULT_CHOICE_INIT:
        entries = g_arcade_result_active_choices;
        initTextSlot(label, &g_arcade_result_choice_label_style, entries[index].text);
        *panel = *(RaceTransitionGauge *)&g_arcade_result_choice_panel_template[0];
        panel->frame = -1;
        break;
    case ARCADE_RESULT_CHOICE_REVEAL:
        startTextSlotReveal(label, -1);
        panel->frame = 0;
        break;
    case ARCADE_RESULT_CHOICE_FADE_OUT:
        startTextSlotFadeOut(label);
        panel->frame = ~panel->duration;
        break;
    case ARCADE_RESULT_CHOICE_ADVANCE:
        updateTextSlotTimer(label);
        menu_advance_gauge_transition(panel);
        break;
    case ARCADE_RESULT_CHOICE_DRAW: {
        ArcadeTimeTrialChoiceDrawArgs *itemArgs = (ArcadeTimeTrialChoiceDrawArgs *)context;
        ArcadeTimeTrialChoiceDrawArgs *item = itemArgs;
        int value = item->value;
        label->value = value;
        drawTextSlot(label, item->ot, item->x, item->y + 24, &text);
        menu_draw_transition_gauge(panel, item->ot + 1, item->x - 8, item->y - 2);
        gpu_alloc_draw_mode(item->ot + 1, 544);
        break;
    }
    case ARCADE_RESULT_CHOICE_CLEAR_HIGHLIGHT:
        label->color = 0x707070;
        label->flags &= ~8;
        break;
    case ARCADE_RESULT_CHOICE_HIGHLIGHT_IMMEDIATE:
        label->color = 0x907040;
        label->flags |= 8;
        showTextSlotImmediately((struct SlotItem *)label);
        break;
    case ARCADE_RESULT_CHOICE_HIGHLIGHT:
        label->color = 0x907040;
        label->flags |= 8;
        break;
    case ARCADE_RESULT_CHOICE_QUERY:
        entries = g_arcade_result_active_choices;
        result = entries[index].result;
        break;
    }
    return result;
}

const char g_race_result_empty_text[] = "";

static void arcade_result_begin_transition(int transitionMode)
{
    short *page = g_race_tail_menu->currentPage;

    page[11] = transitionMode;
    page[10] = RACE_FPS / 3;
    race_init_message_buffer((unsigned int)g_race_result_state + 1768);
    call_cd_stream_play_track(8);
}

static unsigned int arcade_result_step_transition(void)
{
    struct TailMenu *menu = g_race_tail_menu;
    short *page = menu->currentPage;
    unsigned int action = ARCADE_RESULT_TRANSITION_INITIAL;

    if (page[10] > 0 && --page[10] == 0) {
        if (page[11] == ARCADE_RESULT_TRANSITION_READY)
            action = ARCADE_RESULT_CHOICE_DRAW;
        else {
            push_page__9QuickMenuP12BaseMenuPage(menu, &g_arcade_result_choice_page);
            action = ARCADE_RESULT_CHOICE_REVEAL;
        }
    }
    return action;
}

static void arcade_result_draw_transition(void)
{
}

static void arcade_result_begin_stream_stop(void)
{
    short *page = g_race_tail_menu->currentPage;

    page[10] = RACE_FPS / 3;
    call_cd_stream_stop();
}

static unsigned int arcade_result_step_exit_delay(void)
{
    short *page = g_race_tail_menu->currentPage;

    return --page[10] < 0 ? 4 : 0;
}

static void arcade_result_draw_exit_delay(void)
{
}

static void arcade_result_init_page(unsigned int resumePage)
{
    struct TailMenu *menu = g_race_tail_menu;
    short *page = menu->currentPage;
    char *text = g_arcade_series_result_title;
    int choiceCount;

    page[10] = RACE_FPS * 4 / 15;
    page[11] = ARCADE_RESULT_PAGE_CLOSED;
    page[12] = ARCADE_RESULT_PAGE_INACTIVE;
    {
        unsigned char *base = g_race_block_base;
        short *race = (short *)(base + 0xc514);
        unsigned char *event = base + 0xbf7c;
        int mode;
        switch (mode = event[10]) {
        case 11:
            text += GT2_RESULT_CHOICE_TEXT_OFFSET;
            choiceCount = 2;
            g_arcade_result_active_choices = g_arcade_result_mode11_choices;
            g_arcade_result_choice_page.title = text;
            break;
        case 2: {
            int last = race[0] + 1 >= race[1];
            if (last) {
                choiceCount = 3;
                g_arcade_result_active_choices = g_arcade_result_series_final_choices;
                g_arcade_result_choice_page.title = text;
            } else {
                choiceCount = 4;
                g_arcade_result_active_choices = g_arcade_result_series_choices;
                g_arcade_result_choice_page.title = text;
            }
            break;
        }
#if GT2_HAS_SINGLE_ROUND_TITLE
        case 0:
            choiceCount = 4;
            g_arcade_result_active_choices = g_arcade_result_default_choices;
            g_arcade_result_choice_page.title = text - GT2_RESULT_DEFAULT_TITLE_DELTA;
            break;
        default:
            choiceCount = 4;
            g_arcade_result_active_choices = g_arcade_result_default_choices;
            g_arcade_result_choice_page.title = g_race_single_round_result_title;
            break;
#else
        default:
            choiceCount = 4;
            g_arcade_result_active_choices = g_arcade_result_default_choices;
            g_arcade_result_choice_page.title = text - 2727;
            break;
#endif
        }
    }
    if (!resumePage) {
        g_arcade_result_choice_list[0] = choiceCount;
        g_arcade_result_choice_list[2] = choiceCount;
        initMenuList(g_arcade_result_choice_list, arcade_result_choice_handler, 0);
    }
    slot_menu_init(((struct ArcadeResultPageState *)g_race_result_state)->slot_menu, g_race_result_slot_notice, 0);
    {
        struct ArcadeResultPageState *state = (struct ArcadeResultPageState *)g_race_result_state;
        struct RacePreviewIcon *icon = &state->icon;
        icon->mode = 64;
        icon->flag = 1;
        icon->kind = 0x7fd7;
        icon->count = 9;
        icon->value = g_race_preview_icon_data[0];
        initArcadeRingGeometry((struct ArcadeRing *)state->ring_geometry, 0xa0000);
    }
    race_init_preview_view(&((struct ArcadeResultPageState *)g_race_result_state)->preview_view, 200, 200);
    {
        unsigned char *base = g_race_block_base;
        unsigned char *event = base + 0xbf7c;
        race_init_centered_label_panel(&((struct ArcadeResultPageState *)g_race_result_state)->header, event + 32, &menu->text);
        {
            struct ArcadeResultPageState *state = (struct ArcadeResultPageState *)g_race_result_state;
            state->header.gauge.frame = 0;
            startTextSlotReveal(state->header.label, -1);
        }
        if (!event[10]) {
            unsigned short *values = (unsigned short *)(base + 184);
            crt_sprintf_gtos_alias(((struct ArcadeResultPageState *)g_race_result_state)->mode0_first_text, g_arcade_single_race_value_format, values[34]);
            g_arcade_result_mode0_first_value_panel_config.suffix = ((struct ArcadeResultPageState *)g_race_result_state)->mode0_first_text;
            race_init_value_panel(&((struct ArcadeResultPageState *)g_race_result_state)->mode0_first_panel, &g_arcade_result_mode0_first_value_panel_config);
            crt_sprintf_gtos_alias(((struct ArcadeResultPageState *)g_race_result_state)->mode0_second_text, g_arcade_single_race_value_format, values[35]);
            g_arcade_result_mode0_second_value_panel_config.suffix = ((struct ArcadeResultPageState *)g_race_result_state)->mode0_second_text;
            race_init_value_panel(&((struct ArcadeResultPageState *)g_race_result_state)->mode0_second_panel, &g_arcade_result_mode0_second_value_panel_config);
        } else {
            struct ArcadeTTLapResults *result = (struct ArcadeTTLapResults *)(base + 0xc5a8);
            int index;
            g_arcade_result_rank_panel_config.suffix = g_arcade_result_unranked_text;
            g_arcade_result_first_time_panel_config.suffix = (const char *)result->total_time;
            g_arcade_result_second_time_panel_config.suffix = (const char *)result->current.info.best_time;
            index = result->rank;
            if (index > 0) g_arcade_result_rank_panel_config.suffix = g_arcade_result_rank_labels[index - 1];
            race_init_value_panel(&((struct ArcadeResultPageState *)g_race_result_state)->rank_panel, &g_arcade_result_rank_panel_config);
            race_init_value_panel(&((struct ArcadeResultPageState *)g_race_result_state)->first_time_panel, &g_arcade_result_first_time_panel_config);
            race_init_value_panel(&((struct ArcadeResultPageState *)g_race_result_state)->second_time_panel, &g_arcade_result_second_time_panel_config);
        }
    }
}

/* Drives the post-race menu state machine: opens the choice list after the
 * fade-in countdown, animates the 3D prize preview, and handles modal prompts. */
static unsigned int arcade_result_update_page(unsigned int active)
{
    enum { ARCADE_RESULT_CHOICE_CHAMPION = 2, ARCADE_RESULT_INPUT_NEGATIVE = -4, ARCADE_RESULT_ACTION_MESSAGE = -2 };
    int result = 0, close = 0;
    TailMenu *menu = g_race_tail_menu;
    short *page = menu->currentPage;
    TailPadInput *input = &menu->input;
    struct RaceBlock *event;
    unsigned char *base;
    int reset;
    int singleRace, choice, mode;
    RaceCenteredLabelPanel *headerPanel;
    RaceValuePanel *firstValuePanel, *secondValuePanel, *rankPanel, *firstTimePanel, *secondTimePanel, *firstValuePanelClose, *secondValuePanelClose, *rankPanelClose, *firstTimePanelClose, *secondTimePanelClose;

    base = g_race_block_base;
    event = (struct RaceBlock *)(base + 0xbf7c);
    singleRace = event->race_type == ARCADE_RESULT_RACE_TYPE_SINGLE;
    if (page[10] > 0 && --page[10] == 0) {
        startMenuListOpen(g_arcade_result_choice_list);
        reset = -1;
        g_arcade_result_choice_list[14] = reset;
        page[11] = 0;
        if (singleRace) {
            firstValuePanel = &((struct ArcadeResultPageState *)g_race_result_state)->mode0_first_panel;
            firstValuePanel->gauge.frame = 0;
            startTextSlotReveal(firstValuePanel->label, reset);
            firstValuePanel->frame = 0;
            secondValuePanel = &((struct ArcadeResultPageState *)g_race_result_state)->mode0_second_panel;
            secondValuePanel->gauge.frame = 0;
            startTextSlotReveal(secondValuePanel->label, -1);
            secondValuePanel->frame = 0;
        } else {
            rankPanel = &((struct ArcadeResultPageState *)g_race_result_state)->rank_panel;
            rankPanel->gauge.frame = 0;
            startTextSlotReveal(rankPanel->label, -1);
            rankPanel->frame = 0;
            firstTimePanel = &((struct ArcadeResultPageState *)g_race_result_state)->first_time_panel;
            firstTimePanel->gauge.frame = 0;
            startTextSlotReveal(firstTimePanel->label, -1);
            firstTimePanel->frame = 0;
            secondTimePanel = &((struct ArcadeResultPageState *)g_race_result_state)->second_time_panel;
            secondTimePanel->gauge.frame = 0;
            startTextSlotReveal(secondTimePanel->label, -1);
            secondTimePanel->frame = 0;
        }
    }
    headerPanel = &((struct ArcadeResultPageState *)g_race_result_state)->header;
    menu_advance_gauge_transition(headerPanel);
    updateTextSlotTimer(headerPanel->label);
    if (singleRace) {
        race_update_value_panel(&((struct ArcadeResultPageState *)g_race_result_state)->mode0_first_panel);
        race_update_value_panel(&((struct ArcadeResultPageState *)g_race_result_state)->mode0_second_panel);
    } else {
        race_update_value_panel(&((struct ArcadeResultPageState *)g_race_result_state)->rank_panel);
        race_update_value_panel(&((struct ArcadeResultPageState *)g_race_result_state)->first_time_panel);
        race_update_value_panel(&((struct ArcadeResultPageState *)g_race_result_state)->second_time_panel);
    }
    race_animate_preview_view((unsigned)&((struct ArcadeResultPageState *)g_race_result_state)->preview_view, menu->menu_animation_value);
    if (!active)
        input = 0;
    if (page[12] == ARCADE_RESULT_PAGE_ACTIVE) {
        handleMenuListInput(g_arcade_result_choice_list, 0);
        choice = slot_menu_update(((struct ArcadeResultPageState *)g_race_result_state)->slot_menu, input);
        switch (choice) {
        case ARCADE_RESULT_INPUT_PREVIOUS:
        case ARCADE_RESULT_INPUT_NEXT:
            break;
        case ARCADE_RESULT_INPUT_SELECT:
            play_menu_sfx(3);
            close = 1;
            menu->choice = ARCADE_RESULT_CHOICE_CHAMPION;
            push_page__9QuickMenuP12BaseMenuPage(menu, g_race_champion_next_page);
            result = 1;
            break;
        case ARCADE_RESULT_INPUT_CANCEL:
            play_menu_sfx(2);
            page[12] = ARCADE_RESULT_PAGE_INACTIVE;
            break;
        default:
            play_menu_sfx(1);
            page[12] = ARCADE_RESULT_PAGE_INACTIVE;
            break;
        }
    } else {
        slot_menu_update(((struct ArcadeResultPageState *)g_race_result_state)->slot_menu, 0);
        choice = handleMenuListInput(g_arcade_result_choice_list, input);
        switch (choice) {
        case ARCADE_RESULT_INPUT_NEXT:
            break;
        case ARCADE_RESULT_INPUT_PREVIOUS:
            play_menu_sfx(6);
            break;
        case ARCADE_RESULT_INPUT_NEGATIVE:
        case ARCADE_RESULT_INPUT_CANCEL:
            play_menu_sfx(0);
            break;
        default:
            mode = g_arcade_result_active_choices[choice].action;
            {
                unsigned char *settings = g_race_block_base;
                struct RaceBlock *current = (struct RaceBlock *)(settings + 0xbf7c);
                if (current->race_type == ARCADE_RESULT_RACE_TYPE_EVENT && mode == ARCADE_RESULT_ACTION_MODE_EVENT) {
                    play_menu_sfx(1);
                    slot_menu_open(((struct ArcadeResultPageState *)g_race_result_state)->slot_menu);
                    {
                        int open = 1;
                        ((struct ArcadeResultPageState *)g_race_result_state)->slot_menu[125] = open;
                        page[12] = open;
                    }
                } else {
                    close = 1;
                    play_menu_sfx(3);
                    if (mode == ARCADE_RESULT_ACTION_MESSAGE) {
                        push_page__9QuickMenuP12BaseMenuPage(menu, &g_race_shared_message_page);
                        result = 1;
                    } else {
                        int selected = g_arcade_result_active_choices[choice].action;
                        menu->choice = selected;
                        push_page__9QuickMenuP12BaseMenuPage(menu, g_race_champion_next_page);
                        result = 1;
                    }
                }
            }
        }
    }
    if (close) {
        startMenuListClose((struct UiAnimState *)g_arcade_result_choice_list);
        headerPanel = &((struct ArcadeResultPageState *)g_race_result_state)->header;
        headerPanel->gauge.frame = ~headerPanel->gauge.duration;
        startTextSlotFadeOut(headerPanel->label);
        if (singleRace) {
            firstValuePanelClose = &((struct ArcadeResultPageState *)g_race_result_state)->mode0_first_panel;
            firstValuePanelClose->gauge.frame = ~firstValuePanelClose->gauge.duration;
            startTextSlotFadeOut(firstValuePanelClose->label);
            firstValuePanelClose->frame = ~(RACE_FPS * 16 / 60);
            secondValuePanelClose = &((struct ArcadeResultPageState *)g_race_result_state)->mode0_second_panel;
            secondValuePanelClose->gauge.frame = ~secondValuePanelClose->gauge.duration;
            startTextSlotFadeOut(secondValuePanelClose->label);
            secondValuePanelClose->frame = ~(RACE_FPS * 16 / 60);
        } else {
            rankPanelClose = &((struct ArcadeResultPageState *)g_race_result_state)->rank_panel;
            rankPanelClose->gauge.frame = ~rankPanelClose->gauge.duration;
            startTextSlotFadeOut(rankPanelClose->label);
            rankPanelClose->frame = ~(RACE_FPS * 16 / 60);
            firstTimePanelClose = &((struct ArcadeResultPageState *)g_race_result_state)->first_time_panel;
            firstTimePanelClose->gauge.frame = ~firstTimePanelClose->gauge.duration;
            startTextSlotFadeOut(firstTimePanelClose->label);
            firstTimePanelClose->frame = ~(RACE_FPS * 16 / 60);
            secondTimePanelClose = &((struct ArcadeResultPageState *)g_race_result_state)->second_time_panel;
            secondTimePanelClose->gauge.frame = ~secondTimePanelClose->gauge.duration;
            startTextSlotFadeOut(secondTimePanelClose->label);
            secondTimePanelClose->frame = ~(RACE_FPS * 16 / 60);
        }
        page[11] = -1;
    }
    return result;
}

static void arcade_result_draw_page(unsigned long **ctx)
{
    unsigned long *ot = ctx[2];
    TailMenu *state = g_race_tail_menu;
    short *page = state->currentPage;
    unsigned char *base;
    struct RaceBlock *event;
    KeyText *text = &state->text;
    short rect[4];
    KeyText *alternate = text;

    slot_menu_draw(((struct ArcadeResultPageState *)g_race_result_state)->slot_menu, ot, text);
    race_draw_centered_label_panel(&((struct ArcadeResultPageState *)g_race_result_state)->header, ot, 176, 104, (int)text);
    base = g_race_block_base;
    event = (struct RaceBlock *)(base + 0xbf7c);
    if (!event->race_type) {
        race_draw_value_panel(&((struct ArcadeResultPageState *)g_race_result_state)->mode0_first_panel, (unsigned int *)(ot + 1), 32, 390, text);
        race_draw_value_panel(&((struct ArcadeResultPageState *)g_race_result_state)->mode0_second_panel, (unsigned int *)(ot + 1), 208, 390, text);
    } else {
        race_draw_value_panel(&((struct ArcadeResultPageState *)g_race_result_state)->rank_panel, (unsigned int *)(ot + 1), 48, 390, alternate);
        race_draw_value_panel(&((struct ArcadeResultPageState *)g_race_result_state)->first_time_panel, (unsigned int *)(ot + 1), 168, 390, alternate);
        race_draw_value_panel(&((struct ArcadeResultPageState *)g_race_result_state)->second_time_panel, (unsigned int *)(ot + 1), 168, 418, alternate);
    }
    draw_ui_list(g_arcade_result_choice_list, ot);
    if (page[11] >= 0)
        race_draw_model_preview((struct RacePreviewModel *)&((struct ArcadeResultPageState *)g_race_result_state)->icon, (struct RacePreviewCtx *)((char *)state + 192), (char *)state + 208, (struct RacePreviewView *)&((struct ArcadeResultPageState *)g_race_result_state)->preview_view, 0);
    rect[0] = 124;
    rect[1] = 160;
    rect[2] = 200;
    rect[3] = 200;
    ot_layer_set_clip((char *)state + 192, rect);
    ot_layer_set_clip((char *)state + 208, rect);
}

static RacePageLabel g_arcade_result_rank_panel_config = {
    0x1018b6, 0x10115, RACE_TEXT(0x297, 0x29a, 0x283), 0x7d7d7d,
    RACE_TEXT(0x2e0, 0x2e6, 0x2cf), 0x636363, 0, GT2_RACE_TIMING(0x180070, 0x140070)
};

static RacePageLabel g_arcade_result_first_time_panel_config = {
    0x927c66, 0x29150b, RACE_TEXT(0x2b3, 0x2b9, 0x2a2), 0x737373,
    (char *)0x3e245, 0x2165266, 1, GT2_RACE_TIMING(0x1800a0, 0x1400a0)
};

static RacePageLabel g_arcade_result_second_time_panel_config = {
    0x927c66, 0x29150b, RACE_TEXT(0x2a1, 0x2a5, 0x28e), 0x737373,
    GT2_ARCADE_RESULT_SUFFIX, 0x2165266, 1, GT2_RACE_TIMING(0x1800a0, 0x1400a0)
};

static RacePageLabel g_arcade_result_mode0_first_value_panel_config = {
    0x1018b6, 0x10115, RACE_TEXT(0xc01, 0xc17, 0xbd8), 0x7d7d7d,
    RACE_TEXT(0x2e0, 0x2e6, 0x2cf), 0x636363, 2, GT2_RACE_TIMING(0x180080, 0x140080)
};

static RacePageLabel g_arcade_result_mode0_second_value_panel_config = {
    0xc0180c, 0x15010b, RACE_TEXT(0xc0d, 0xc23, 0xbe4), 0x7d7d7d,
    RACE_TEXT(0x2e0, 0x2e6, 0x2cf), 0x636363, 2, GT2_RACE_TIMING(0x180080, 0x140080)
};

struct RaceNotice g_race_result_slot_notice[1] = { {
    0x15e00b0, { RACE_TEXT(0xcce, 0xce4, 0xca5), g_race_result_slot_notice_first_choice, g_race_result_slot_notice_second_choice },
    { 0x20000c0, 0x2c8c8c8, 0x20000c0, 0x2a08c78 }, 0x1000c, 0x10, &g_race_font_medium, 5
} };

RaceTextBox g_arcade_result_choice_label_style = {
    { GT2_RACE_TIMING(0x100640, 0xd0640), GT2_RACE_TIMING(0x2d0020, 0x250020), GT2_RACE_TIMING(0x18020028, 0x18020021), 0x61 },
    &g_race_font_body, 0x707070, 0xd7d7ff
};

int g_arcade_result_choice_panel_template[7] = {
    0x1c00b4, GT2_RACE_TIMING(0x10, 0xd), 0x2401610, 0x10101, 0x949494, 0, 0
};

static struct RaceChoice g_arcade_result_default_choices[4] = {
    { RACE_TEXT(0x201, 0x204, 0x1f0), 1, 0 },
    { RACE_TEXT(0x20e, 0x211, 0x1fd), 1, 1 },
    { RACE_TEXT(0x23d, 0x240, 0x22c), 1, -2 },
    { RACE_TEXT(0x1a2, 0x1a6, 0x1a5), 1, 2 }
};

static struct RaceChoice g_arcade_result_series_choices[4] = {
    { RACE_TEXT(0x201, 0x204, 0x1f0), 1, 0 },
    { RACE_TEXT(0xcba, 0xcd0, 0xc91), 1, 4 },
    { RACE_TEXT(0x23d, 0x240, 0x22c), 1, -2 },
    { RACE_TEXT(0x1a2, 0x1a6, 0x1a5), 1, 2 }
};

static struct RaceChoice g_arcade_result_series_final_choices[3] = {
    { RACE_TEXT(0x201, 0x204, 0x1f0), 1, 0 },
    { RACE_TEXT(0x23d, 0x240, 0x22c), 1, -2 },
    { RACE_TEXT(0x198, 0x19c, 0x19b), 1, 4 }
};

static struct RaceChoice g_arcade_result_mode11_choices[2] = {
    { RACE_TEXT(0x201, 0x204, 0x1f0), 1, 0 },
    { RACE_TEXT(0x198, 0x19c, 0x19b), 1, 4 }
};

short g_arcade_result_choice_list[26] = { 4, 4, 4, 0, 128, 32, 4, 2566, 48, 160, GT2_RACE_TIMING(100, 83), 0 };

static char * g_arcade_result_rank_labels[6] = {
    RACE_TEXT(0x2e0, 0x2e6, 0x2cf), RACE_TEXT(0x2e4, 0x2ea, 0x2d3),
    RACE_TEXT(0x2e8, 0x2ee, 0x2d7), RACE_TEXT(0x2ec, 0x2f2, 0x2db),
    RACE_TEXT(0x2f0, 0x2f6, 0x2df), RACE_TEXT(0x2f4, 0x2fa, 0x2e3)
};

RacePage g_menu_arc_result = {
    (void (*)())arcade_result_begin_transition, (int (*)())arcade_result_step_transition, (void (*)())arcade_result_draw_transition,
    0, 0
};

RacePage g_race_champion_next_page[1] = { {
    (void (*)())arcade_result_begin_stream_stop, (int (*)())arcade_result_step_exit_delay, (void (*)())arcade_result_draw_exit_delay,
    0, 0
} };

RacePage g_arcade_result_choice_page = {
    (void (*)())arcade_result_init_page, (int (*)())arcade_result_update_page, (void (*)())arcade_result_draw_page,
    0xf4be73, RACE_TEXT(0x1d9, 0x1dd, 0x1dc)
};
