/*
 * Arcade race result page: podium standings, next-action menu choices,
 * and post-race transition dispatch.
 */
#include "race_mid_internal.h"

void *g_arcade_result_active_choices RACE_BSS = 0;

extern void *g_arcade_result_active_choices;
extern RaceTextBox g_arcade_result_choice_label_style;
extern int g_arcade_result_choice_panel_template[7];
extern void initKeyText(void *, int);
extern void startTextSlotReveal(void *, int);
extern void startTextSlotFadeOut(void *arg);
extern void showTextSlotImmediately(void *);

static int arcade_result_choice_handler(int action, void *itemArgs, int index)
{
    struct Item {
        int listState;
        unsigned long *ot;
        int unused;
        short x, y, value;
    };
    struct Label {
        int pad[3];
        unsigned short flags, unused;
        int field, color, rest[2];
        char value, tail[7];
    };
    struct Panel {
        int pad;
        short height, unused;
        int data[4];
        short timer, rest;
    };
    struct State {
        struct Label labels[8];
        struct Panel panels[8];
    } *state = (struct State *)g_race_result_state;
    struct Entry { int text; signed char result; } *entries;
    struct MenuSliderTextContext { int data[7]; char mode; } text;
    struct Label *label = &state->labels[index];
    struct Panel *panel = &state->panels[index];
    int result = 0;

    initKeyText(&text, 6);
    text.mode = 1;
    switch (action) {
    case 0:
        entries = g_arcade_result_active_choices;
        initTextSlot(label, &g_arcade_result_choice_label_style, entries[index].text);
        *panel = *(struct Panel *)&g_arcade_result_choice_panel_template[0];
        panel->timer = -1;
        break;
    case 1:
        startTextSlotReveal(label, -1);
        panel->timer = 0;
        break;
    case 2:
        startTextSlotFadeOut(label);
        panel->timer = ~panel->height;
        break;
    case 3:
        updateTextSlotTimer(label);
        menu_advance_gauge_transition(panel);
        break;
    case 4: {
        struct Item *item = itemArgs;
        int value = item->value;
        label->value = value;
        drawTextSlot(label, item->ot, item->x, item->y + 24, &text);
        menu_draw_transition_gauge(panel, item->ot + 1, item->x - 8, item->y - 2);
        gpu_alloc_draw_mode(item->ot + 1, 544);
        break;
    }
    case 5:
        label->color = 0x707070;
        label->flags &= ~8;
        break;
    case 6:
        label->color = 0x907040;
        label->flags |= 8;
        showTextSlotImmediately(label);
        break;
    case 7:
        label->color = 0x907040;
        label->flags |= 8;
        break;
    case 8:
        entries = g_arcade_result_active_choices;
        result = entries[index].result;
        break;
    }
    return result;
}

extern void call_cd_stream_play_track(int);

const char g_race_result_empty_text[] = "";

static void arcade_result_begin_transition(int transitionMode)
{
    short *page = *(short **)((char *)g_race_tail_menu + 0x1c8);

    page[11] = transitionMode;
    page[10] = RACE_FPS / 3;
    race_init_message_buffer((unsigned int)g_race_result_state + 1768);
    call_cd_stream_play_track(8);
}

extern RacePage g_arcade_result_choice_page;
extern void push_page__9QuickMenuP12BaseMenuPage(struct TailMenu *, struct BaseMenuPage *);

static unsigned int arcade_result_step_transition(void)
{
    struct TailMenu *menu = g_race_tail_menu;
    short *page = menu->currentPage;
    unsigned int action = 0;

    if (page[10] > 0 && --page[10] == 0) {
        if (page[11] == 1)
            action = 4;
        else {
            push_page__9QuickMenuP12BaseMenuPage(menu, &g_arcade_result_choice_page);
            action = 1;
        }
    }
    return action;
}

static void arcade_result_draw_transition(void)
{
}

extern void call_cd_stream_stop(void);

static void arcade_result_begin_stream_stop(void)
{
    short *page = *(short **)((char *)g_race_tail_menu + 0x1c8);

    page[10] = RACE_FPS / 3;
    call_cd_stream_stop();
}

typedef struct TailMenu TailMenu;
extern TailMenu *g_race_tail_menu;

static unsigned int arcade_result_step_exit_delay(void)
{
    short *page = g_race_tail_menu->currentPage;

    return --page[10] < 0 ? 4 : 0;
}

static void arcade_result_draw_exit_delay(void)
{
}

extern int g_arcade_tt_show_results;

static void arcade_result_init_page(unsigned int resumePage)
{
    struct Icon { short kind, count; void *value; char flag, mode; };
    extern RacePageLabel g_arcade_result_rank_panel_config, g_arcade_result_first_time_panel_config, g_arcade_result_second_time_panel_config, g_arcade_result_mode0_first_value_panel_config, g_arcade_result_mode0_second_value_panel_config;
    extern struct RaceNotice g_race_result_slot_notice[];
    extern struct RaceChoice g_arcade_result_default_choices[], g_arcade_result_series_choices[], g_arcade_result_series_final_choices[], g_arcade_result_mode11_choices[];
    extern short g_arcade_result_choice_list[];
    extern char *g_arcade_result_rank_labels[];
    extern char g_arcade_series_result_title[], g_race_single_round_result_title[], g_arcade_single_race_value_format[], g_arcade_result_unranked_text[];
    extern void *g_race_preview_icon_data;
    extern int initMenuList(void *, void *, int), initArcadeRingGeometry(void *, ...);
    extern void slot_menu_init(void *, void *, int);
    struct TailMenu *menu = g_race_tail_menu;
    short *page = menu->currentPage;
    char *text = g_arcade_series_result_title;
    int choiceCount;

    page[10] = RACE_FPS * 4 / 15;
    page[11] = -1;
    page[12] = 0;
    {
        unsigned char *base = &g_race_block_base;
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
#endif
        default:
            choiceCount = 4;
            g_arcade_result_active_choices = g_arcade_result_default_choices;
#if !GT2_HAS_SINGLE_ROUND_TITLE
            g_arcade_result_choice_page.title = text - 2727;
#else
            g_arcade_result_choice_page.title = g_race_single_round_result_title;
#endif
            break;
        }
    }
    if (!resumePage) {
        g_arcade_result_choice_list[0] = choiceCount;
        g_arcade_result_choice_list[2] = choiceCount;
        initMenuList(g_arcade_result_choice_list, arcade_result_choice_handler, 0);
    }
    slot_menu_init((char *)g_race_result_state + 1620, g_race_result_slot_notice, 0);
    {
        char *state = (char *)g_race_result_state;
        struct Icon *icon = (struct Icon *)(state + 544);
        icon->mode = 64;
        icon->flag = 1;
        icon->kind = 0x7fd7;
        *(short *)((char *)icon + 2) = 9;
        icon->value = g_race_preview_icon_data;
        initArcadeRingGeometry(state + 556, 0xa0000);
    }
    race_init_preview_view((void *)((char *)g_race_result_state + 868), 200, 200);
    {
        unsigned char *base = &g_race_block_base;
        unsigned char *event = base + 0xbf7c;
        ((void (*)())race_init_centered_label_panel)((char *)g_race_result_state + 1088, event + 32, (char *)menu + 532);
        {
            char *state = (char *)g_race_result_state;
            *(short *)(state + 1112) = 0;
            startTextSlotReveal(state + 1116, -1);
        }
        if (!event[10]) {
            unsigned short *values = (unsigned short *)(base + 184);
            crt_sprintf_gtos_alias((char *)g_race_result_state + 1556, g_arcade_single_race_value_format, values[34]);
            g_arcade_result_mode0_first_value_panel_config.suffix = (char *)g_race_result_state + 1556;
            race_init_value_panel((char *)g_race_result_state + 1396, &g_arcade_result_mode0_first_value_panel_config);
            crt_sprintf_gtos_alias((char *)g_race_result_state + 1588, g_arcade_single_race_value_format, values[35]);
            g_arcade_result_mode0_second_value_panel_config.suffix = (char *)g_race_result_state + 1588;
            race_init_value_panel((char *)g_race_result_state + 1476, &g_arcade_result_mode0_second_value_panel_config);
        } else {
            unsigned char *result = base + 0xc5a8;
            int index;
            g_arcade_result_rank_panel_config.suffix = g_arcade_result_unranked_text;
            g_arcade_result_first_time_panel_config.suffix = *(char **)(result + 248);
            g_arcade_result_second_time_panel_config.suffix = *(char **)(result + 208);
            index = *(short *)result;
            if (index > 0) g_arcade_result_rank_panel_config.suffix = g_arcade_result_rank_labels[index - 1];
            race_init_value_panel((char *)g_race_result_state + 1156, &g_arcade_result_rank_panel_config);
            race_init_value_panel((char *)g_race_result_state + 1236, &g_arcade_result_first_time_panel_config);
            race_init_value_panel((char *)g_race_result_state + 1316, &g_arcade_result_second_time_panel_config);
        }
    }
}

extern short g_arcade_result_choice_list[26];
extern RacePage g_race_champion_next_page[1];
extern RacePage g_race_shared_message_page;
extern void startMenuListOpen(void *), startMenuListClose(void *), play_menu_sfx(int), slot_menu_open(void *);
extern int handleMenuListInput(void *, void *), slot_menu_update(void *, void *);

/* Drives the post-race menu state machine: opens the choice list after the
 * fade-in countdown, animates the 3D prize preview, and handles modal prompts. */
static unsigned int arcade_result_update_page(unsigned int active)
{
    int result = 0, close = 0;
    TailMenu *menu = g_race_tail_menu;
    short *page = menu->currentPage;
    void *input = (char *)menu + 424;
    struct Event { char pad[10]; unsigned char mode; } *event;
    unsigned char *base;
    int reset;
    int singleRace, choice, mode;
    char *headerPanel;
    struct Panel {
        short pad[2], value, gap[9], timer, reserved;
        char label[48];
        short offset;
    } *panel1, *panel2, *panel3, *panel4, *panel5, *panel6, *panel7, *panel8, *panel9, *panel10;

    base = &g_race_block_base;
    event = (struct Event *)(base + 0xbf7c);
    singleRace = event->mode == 0;
    if (page[10] > 0 && --page[10] == 0) {
        startMenuListOpen(g_arcade_result_choice_list);
        reset = -1;
        g_arcade_result_choice_list[14] = reset;
        page[11] = 0;
        if (singleRace) {
            panel1 = (struct Panel *)((char *)g_race_result_state + 1396);
            panel1->timer = 0;
            startTextSlotReveal(panel1->label, reset);
            panel1->offset = 0;
            panel2 = (struct Panel *)((char *)g_race_result_state + 1476);
            panel2->timer = 0;
            startTextSlotReveal(panel2->label, -1);
            panel2->offset = 0;
        } else {
            panel3 = (struct Panel *)((char *)g_race_result_state + 1156);
            panel3->timer = 0;
            startTextSlotReveal(panel3->label, -1);
            panel3->offset = 0;
            panel4 = (struct Panel *)((char *)g_race_result_state + 1236);
            panel4->timer = 0;
            startTextSlotReveal(panel4->label, -1);
            panel4->offset = 0;
            panel5 = (struct Panel *)((char *)g_race_result_state + 1316);
            panel5->timer = 0;
            startTextSlotReveal(panel5->label, -1);
            panel5->offset = 0;
        }
    }
    headerPanel = (char *)g_race_result_state + 1088;
    menu_advance_gauge_transition(headerPanel);
    updateTextSlotTimer(headerPanel + 28);
    if (singleRace) {
        race_update_value_panel((char *)g_race_result_state + 1396);
        race_update_value_panel((char *)g_race_result_state + 1476);
    } else {
        race_update_value_panel((char *)g_race_result_state + 1156);
        race_update_value_panel((char *)g_race_result_state + 1236);
        race_update_value_panel((char *)g_race_result_state + 1316);
    }
    race_animate_preview_view((unsigned)g_race_result_state + 868, *(int *)((char *)menu + 564));
    if (!active)
        input = 0;
    if (page[12] == 1) {
        handleMenuListInput(g_arcade_result_choice_list, 0);
        choice = slot_menu_update((char *)g_race_result_state + 1620, input);
        switch (choice) {
        case -3:
        case -2:
            break;
        case 0:
            play_menu_sfx(3);
            close = 1;
            ((char *)menu)[124] = 2;
            push_page__9QuickMenuP12BaseMenuPage(menu, (struct BaseMenuPage *)g_race_champion_next_page);
            result = 1;
            break;
        case -1:
            play_menu_sfx(2);
            page[12] = 0;
            break;
        default:
            play_menu_sfx(1);
            page[12] = 0;
            break;
        }
    } else {
        slot_menu_update((char *)g_race_result_state + 1620, 0);
        choice = handleMenuListInput(g_arcade_result_choice_list, input);
        switch (choice) {
        case -2:
            break;
        case -3:
            play_menu_sfx(6);
            break;
        case -4:
        case -1:
            play_menu_sfx(0);
            break;
        default:
            mode = ((signed char *)g_arcade_result_active_choices)[choice * 8 + 5];
            {
                unsigned char *settings = &g_race_block_base;
                    struct Event *current = (struct Event *)(settings + 0xbf7c);
                if (current->mode == 2 && mode == 2) {
                    play_menu_sfx(1);
                    slot_menu_open((char *)g_race_result_state + 1620);
                    {
                        int open = 1;
                        ((char *)g_race_result_state)[1745] = open;
                        page[12] = open;
                    }
                } else {
                    close = 1;
                    play_menu_sfx(3);
                    if (mode == -2) {
                        push_page__9QuickMenuP12BaseMenuPage(menu, &g_race_shared_message_page);
                        result = 1;
                    } else {
                        int selected = ((signed char *)g_arcade_result_active_choices)[choice * 8 + 5];
                        ((char *)menu)[124] = selected;
                        push_page__9QuickMenuP12BaseMenuPage(menu, (struct BaseMenuPage *)g_race_champion_next_page);
                        result = 1;
                    }
                }
            }
        }
    }
    if (close) {
        startMenuListClose(g_arcade_result_choice_list);
        headerPanel = (char *)g_race_result_state + 1088;
        *(short *)(headerPanel + 24) = ~*(short *)(headerPanel + 4);
        startTextSlotFadeOut(headerPanel + 28);
        if (singleRace) {
            panel6 = (struct Panel *)((char *)g_race_result_state + 1396);
            panel6->timer = ~panel6->value;
            startTextSlotFadeOut(panel6->label);
            panel6->offset = ~(RACE_FPS * 16 / 60);
            panel7 = (struct Panel *)((char *)g_race_result_state + 1476);
            panel7->timer = ~panel7->value;
            startTextSlotFadeOut(panel7->label);
            panel7->offset = ~(RACE_FPS * 16 / 60);
        } else {
            panel8 = (struct Panel *)((char *)g_race_result_state + 1156);
            panel8->timer = ~panel8->value;
            startTextSlotFadeOut(panel8->label);
            panel8->offset = ~(RACE_FPS * 16 / 60);
            panel9 = (struct Panel *)((char *)g_race_result_state + 1236);
            panel9->timer = ~panel9->value;
            startTextSlotFadeOut(panel9->label);
            panel9->offset = ~(RACE_FPS * 16 / 60);
            panel10 = (struct Panel *)((char *)g_race_result_state + 1316);
            panel10->timer = ~panel10->value;
            startTextSlotFadeOut(panel10->label);
            panel10->offset = ~(RACE_FPS * 16 / 60);
        }
        page[11] = -1;
    }
    return result;
}

extern void slot_menu_draw(void *, unsigned long *, void *);
extern void draw_ui_list(void *, unsigned long *);
extern void ot_layer_set_clip(void *, void *);

static void arcade_result_draw_page(unsigned long **ctx)
{
    struct Event { unsigned char pad[10], mode; };
    unsigned long *ot = ctx[2];
    char *state = (char *)g_race_tail_menu;
    short *page = *(short **)(state + 456);
    unsigned char *base;
    struct Event *event;
    char *text = state + 532;
    short rect[4];
    char *alternate = text;

    slot_menu_draw((char *)g_race_result_state + 1620, ot, text);
    race_draw_centered_label_panel((char *)g_race_result_state + 1088, ot, 176, 104, (int)text);
    base = &g_race_block_base;
    event = (struct Event *)(base + 0xbf7c);
    if (!event->mode) {
        race_draw_value_panel((void *)((char *)g_race_result_state + 1396), (unsigned int *)(ot + 1), 32, 390, text);
        race_draw_value_panel((void *)((char *)g_race_result_state + 1476), (unsigned int *)(ot + 1), 208, 390, text);
    } else {
        race_draw_value_panel((void *)((char *)g_race_result_state + 1156), (unsigned int *)(ot + 1), 48, 390, alternate);
        race_draw_value_panel((void *)((char *)g_race_result_state + 1236), (unsigned int *)(ot + 1), 168, 390, alternate);
        race_draw_value_panel((void *)((char *)g_race_result_state + 1316), (unsigned int *)(ot + 1), 168, 418, alternate);
    }
    draw_ui_list(g_arcade_result_choice_list, ot);
    if (page[11] >= 0)
        race_draw_model_preview((char *)g_race_result_state + 544, state + 192, state + 208, (char *)g_race_result_state + 868, 0);
    rect[0] = 124;
    rect[1] = 160;
    rect[2] = 200;
    rect[3] = 200;
    ot_layer_set_clip(state + 192, rect);
    ot_layer_set_clip(state + 208, rect);
}

extern char g_race_result_slot_notice_first_choice[], g_race_result_slot_notice_second_choice[];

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
    (char *)0x132485, 0x2165266, 1, GT2_RACE_TIMING(0x1800a0, 0x1400a0)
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
