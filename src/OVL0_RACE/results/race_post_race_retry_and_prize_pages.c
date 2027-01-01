/*
 * GT Mode post-race standings, championship retry flow, prize-money award,
 * and 3D prize-car presentation page.
#include "cd/volume_directory.h"
 */
#include "../race_late_internal.h"
#include "routine_api.h"
#include "menu/menu_assets.h"

enum {
    RACE_RESULT_CODE_NONE_OR_MESSAGE = -2,
    RACE_RESULT_CODE_CANCEL = -1,
    RACE_RESULT_CODE_BACK_OR_SETTINGS = -3,
    RACE_RESULT_CODE_EXIT_OR_LATE_MENU = -4,
    RACE_RESULT_ACTION_ROTATE = -5,
    RACE_RESULT_ACTION_NONE = 0,
    RACE_RESULT_ACTION_REPLAY = 1,
    RACE_RESULT_ACTION_EXIT = 2,
    RACE_RESULT_ACTION_SAVE = 4,
    RACE_RESULT_EVENT_INIT = 0,
    RACE_RESULT_EVENT_REVEAL = 1,
    RACE_RESULT_EVENT_FADE = 2,
    RACE_RESULT_EVENT_UPDATE = 3,
    RACE_RESULT_EVENT_DRAW = 4,
    RACE_RESULT_EVENT_DIM = 5,
    RACE_RESULT_EVENT_SHOW = 6,
    RACE_RESULT_EVENT_HIGHLIGHT = 7,
    RACE_RESULT_EVENT_VALUE = 8,
    RACE_RESULT_PAGE_DEFAULT = 0,
    RACE_RESULT_PAGE_EXIT_CONFIRM = 1,
    RACE_RESULT_PAGE_REPLAY_CONFIRM = 2,
    RACE_RETRY_SUBMODE_MAIN = 0,
    RACE_RETRY_SUBMODE_SLOT_CONFIRM = 1,
    RACE_LATE_MODE_FADE_IN = 0,
    RACE_LATE_MODE_FADE_OUT = 1,
    RACE_PRIZE_CHOICE_SHARED_RECORD = 0,
    RACE_PRIZE_CHOICE_CONTINUE = 1,
    RACE_PRIZE_CHOICE_CANCEL = RACE_RESULT_CODE_CANCEL
};

char g_race_result_settings_visited RACE_BSS = 0;

/* Manage the text and transition gauge for one result or retry row. The result query returns the selected entry's signed result byte. */
static int race_result_menu_item_callback(int action, void *arg, int index)
{
    RacePostRaceMenuState *state;
    int result = 0;
    RaceResultMenuEntry *entries = (RaceResultMenuEntry *)g_race_result_menu_links;
    KeyText text;
    int y = ((RaceMenuListEvent *)arg)->y + g_race_result_menu_item_offsets[index];
    unsigned char *base = g_race_block_base;
    RaceResultEventSetup *setup = (RaceResultEventSetup *)(base + 0xbf7c);
    ArcadeTimeTrialChoiceLabel *label;
    RaceTransitionGauge *panel;

    switch (setup->type) {
    case RACE_TYPE_MACHINE_TEST_400M:
    case RACE_TYPE_MACHINE_TEST_1000M:
    case RACE_TYPE_MACHINE_TEST_MAX_SPEED:
        entries = (RaceResultMenuEntry *)g_race_retry_menu_links;
        y = ((RaceMenuListEvent *)arg)->y + g_race_retry_menu_item_offsets[index];
    }
    state = (RacePostRaceMenuState *)g_race_result_state;
    label = &state->labels[index];
    panel = &state->panels[index];
    initKeyText(&text, 6);
    text.mode = 1;
    switch (action) {
    case RACE_RESULT_EVENT_INIT:
        initTextSlot(label, &g_race_result_body_text_box, entries[index].text);
        *panel = *(RaceTransitionGauge *)g_race_result_text_layout;
        panel->frame = -1;
        break;
    case RACE_RESULT_EVENT_REVEAL:
        startTextSlotReveal(label, -1);
        panel->frame = 0;
        break;
    case RACE_RESULT_EVENT_FADE:
        startTextSlotFadeOut(label);
        panel->frame = ~panel->duration;
        break;
    case RACE_RESULT_EVENT_UPDATE:
        updateTextSlotTimer(label);
        menu_advance_gauge_transition(panel);
        break;
    case RACE_RESULT_EVENT_DRAW: {
        int value = ((RaceMenuListEvent *)arg)->bright;
        label->value = value;
        drawTextSlot(label, ((RaceMenuListEvent *)arg)->ot, ((RaceMenuListEvent *)arg)->x, y + 24, &text);
        menu_draw_transition_gauge(panel, ((RaceMenuListEvent *)arg)->ot + 1, ((RaceMenuListEvent *)arg)->x - 8, y - 2);
        gpu_alloc_draw_mode(((RaceMenuListEvent *)arg)->ot + 1, 544);
        break;
    }
    case RACE_RESULT_EVENT_DIM:
        label->color = 0x707070;
        label->flags &= ~8;
        break;
    case RACE_RESULT_EVENT_SHOW:
        label->color = 0x907040;
        label->flags |= 8;
        showTextSlotImmediately((struct SlotItem *)label);
        break;
    case RACE_RESULT_EVENT_HIGHLIGHT:
        label->color = 0x907040;
        label->flags |= 8;
        break;
    case RACE_RESULT_EVENT_VALUE:
        result = entries[index].result;
        break;
    }
    return result;
}

/* Save the dispatch mode, start the transition countdown and initialize the message workspace and result music. */
void race_init_result_menu_dispatch(int mode)
{
    LatePageState *state = tail_page_state(late_menu());

    state->mode = mode;
    state->countdown = RACE_FADE_FRAMES * 5 / 3;
    race_init_message_buffer(race_bind_settings_menu_workspace((unsigned int)((RacePostRaceMenuState *)g_race_result_state)->work));
    call_cd_stream_play_track(8);
}
/* When the countdown expires, push the retry page for modes 79 or the result page with the mode-10, single-round or numbered-round title. */
int race_update_result_menu_dispatch(void)
{
    LatePageState *page = tail_page_state(late_menu());
    int result = 0;

    if (page->countdown > 0 && --page->countdown == 0) {
        RacePage *next = &g_race_result_menu_page;
        switch (get_race_mode()) {
        case RACE_TYPE_MACHINE_TEST_400M:
        case RACE_TYPE_MACHINE_TEST_1000M:
        case RACE_TYPE_MACHINE_TEST_MAX_SPEED:
            next = &g_race_retry_menu_page;
            break;
        case RACE_TYPE_PRACTICE:
            next->title = g_race_mode_10_result_title;
            break;
        case RACE_TYPE_SPLIT_SCREEN:
        default: {
            unsigned char *data = g_race_block_base;
            short *round = (short *)(data + 0xc514);
            if (round[1] < 2)
                g_race_result_menu_page.title = g_race_single_round_result_title;
            else {
                crt_sprintf_gtos_alias(((RacePostRaceMenuState *)g_race_result_state)->round_title, g_race_result_round_title_format, round[0] + 1);
                g_race_result_menu_page.title = ((RacePostRaceMenuState *)g_race_result_state)->round_title;
            }
        }
        }
        push_page__9QuickMenuP12BaseMenuPage(g_race_tail_menu, next);
        result = 1;
    }
    return result;
}

/* The result-menu dispatch page performs no drawing. */
void race_draw_result_menu_dispatch(void)
{
}

/* Initialize the result options, confirmation menus and optional preview, retaining the selected row when returning from another page. */
void race_init_result_menu_page(int keep)
{
    TailMenu *menu = g_race_tail_menu;
    short *item = menu->currentPage;
    int enabled, available;
    char *options;
    unsigned char *settings, *config;
    RacePostRaceMenuState *state;

    item[10] = GT2_FADE_OUT_FRAMES;
    item[11] = -1;
    item[12] = 0;
    slot_menu_init(&((RacePostRaceMenuState *)g_race_result_state)->exit_slot_menu, g_race_result_slot_notice, 0);
    state = (RacePostRaceMenuState *)g_race_result_state;
    state->exit_slot_menu.x = 176;
    state->exit_slot_menu.y = 410;
    slot_menu_init(&((RacePostRaceMenuState *)g_race_result_state)->replay_slot_menu, &g_race_notice, 0);
    state = (RacePostRaceMenuState *)g_race_result_state;
    state->replay_slot_menu.x = 176;
    state->replay_slot_menu.y = 410;
    if (!keep)
        g_race_result_settings_visited = 0;
    enabled = 0;
    options = (char *)g_race_result_menu_links;
    options[4] = 0;
    options[28] = 0;
    available = menu->has_replay_flag > 0;
    if (!g_race_result_settings_visited)
        enabled = available & 1;
    if (enabled) {
        options[4] = 1;
        options[28] = 1;
    }
    config = g_race_block_base;
    config += 0xbf7c;
    if (config[10] != 10) {
        short *list = (short *)g_race_result_menu_layout;
        struct RacePrizeState *type = (struct RacePrizeState *)(g_race_result_menu_item_offsets);
        list[0] = 6;
        list[2] = 6;
        ((RaceResultMenuOptionCopy *)options)[5] = ((RaceResultMenuOptionCopy *)options)[6];
        type->rank_index_bytes[1] = type->rank_index_bytes[2];
    }
    if (keep) {
        short *list = (short *)g_race_result_menu_layout;
        int saved = list[3];
        initMenuList(list, race_result_menu_item_callback, 0);
        list[3] = saved;
    } else {
        initMenuList(g_race_result_menu_layout, race_result_menu_item_callback, 0);
        g_race_result_settings_visited = 0;
    }
    if (menu->has_preview_model) {
        RacePostRaceMenuState *panel = (RacePostRaceMenuState *)g_race_result_state;
        RacePostRaceIcon *icon = &panel->icon;
        icon->mode = 64;
        icon->flag = 1;
        icon->kind = 32727;
        icon->count = 9;
        icon->value = g_race_preview_icon_data[0];
        initArcadeRingGeometry((struct ArcadeRing *)panel->ring_geometry, 0xa0000);
        race_init_preview_view(&((RacePostRaceMenuState *)g_race_result_state)->preview_view, 200, 200);
    }
    settings = g_race_block_base;
    settings += 0xbf9c;
    race_init_centered_label_panel(&((RacePostRaceMenuState *)g_race_result_state)->header, settings, &menu->text);
    ((RacePostRaceMenuState *)g_race_result_state)->header.gauge.frame = 0;
    startTextSlotReveal(((RacePostRaceMenuState *)g_race_result_state)->header.label, -1);
}

/* Advance the race-type label selection, wrapping the fourth choice back to the first. */
static void race_cycle_four_way_index(void)
{
    unsigned char *base = g_race_block_base;
    int index = base[0xb5];

    if (++index >= 4)
        index = 0;
    base[0xb5] = index;
}

/* Advances the post-race options list, 3D preview turntable rotation, and
 * replay/retry/exit page transitions once the entry countdown expires. */
int race_update_result_menu_page(int active)
{
    int result = 0, close = 0;
    TailMenu *menu = g_race_tail_menu;
    short *page = menu->currentPage;
    TailPadInput *input = &menu->input;
    int choice, mode;
    RaceCenteredLabelPanel *row;
    unsigned char *base;
    RaceResultEventSetup *event, *current;
    if (page[10] > 0 && --page[10] == 0) {
        startMenuListOpen(g_race_result_menu_layout);
        ((short *)g_race_result_menu_layout)[14] = -1;
        page[11] = 0;
    }
    row = &((RacePostRaceMenuState *)g_race_result_state)->header;
    menu_advance_gauge_transition(row);
    updateTextSlotTimer(row->label);
    if (menu->has_preview_model)
        race_animate_preview_view((unsigned)&((RacePostRaceMenuState *)g_race_result_state)->preview_view, menu->menu_animation_value);
    if (!active)
        input = 0;
    switch (page[12]) {
    case RACE_RESULT_PAGE_REPLAY_CONFIRM:
        handleMenuListInput(g_race_result_menu_layout, 0);
        slot_menu_update(&((RacePostRaceMenuState *)g_race_result_state)->exit_slot_menu, 0);
        choice = slot_menu_update(&((RacePostRaceMenuState *)g_race_result_state)->replay_slot_menu, input);
        switch (choice) {
        case RACE_RESULT_CODE_BACK_OR_SETTINGS:
        case RACE_RESULT_CODE_NONE_OR_MESSAGE:
            break;
        default:
            {
                unsigned char *settings = g_race_block_base;
                unsigned char *event = settings + 0xbfd8;
                event[143] = choice;
                settings[31886] = choice;
            }
            play_menu_sfx(3);
            close = 1;
            {
                int value = page[13];
                menu->choice = value;
            }
            push_page__9QuickMenuP12BaseMenuPage(menu, g_race_champion_next_page);
            result = 1;
            break;
        case RACE_RESULT_CODE_CANCEL:
            play_menu_sfx(2);
            page[12] = 0;
            break;
        }
        break;
    case RACE_RESULT_PAGE_EXIT_CONFIRM:
        handleMenuListInput(g_race_result_menu_layout, 0);
        slot_menu_update(&((RacePostRaceMenuState *)g_race_result_state)->replay_slot_menu, 0);
        choice = slot_menu_update(&((RacePostRaceMenuState *)g_race_result_state)->exit_slot_menu, input);
        switch (choice) {
        case RACE_RESULT_CODE_BACK_OR_SETTINGS:
        case RACE_RESULT_CODE_NONE_OR_MESSAGE:
            break;
        case RACE_PRIZE_CHOICE_SHARED_RECORD:
            play_menu_sfx(3);
            close = 1;
            menu->choice = RACE_RESULT_ACTION_EXIT;
            push_page__9QuickMenuP12BaseMenuPage(menu, g_race_champion_next_page);
            result = 1;
            break;
        case RACE_RESULT_CODE_CANCEL:
            play_menu_sfx(2);
            page[12] = 0;
            break;
        default:
            play_menu_sfx(1);
            page[12] = 0;
        }
        break;
    default:
        slot_menu_update(&((RacePostRaceMenuState *)g_race_result_state)->replay_slot_menu, 0);
        slot_menu_update(&((RacePostRaceMenuState *)g_race_result_state)->exit_slot_menu, 0);
        choice = handleMenuListInput(g_race_result_menu_layout, input);
        switch (choice) {
        case RACE_RESULT_CODE_NONE_OR_MESSAGE: break;
        case RACE_RESULT_CODE_BACK_OR_SETTINGS: play_menu_sfx(6); break;
        case RACE_RESULT_CODE_EXIT_OR_LATE_MENU:
        case RACE_RESULT_CODE_CANCEL: play_menu_sfx(0); break;
        default:
            mode = ((RaceResultMenuEntry *)g_race_result_menu_links)[choice].action;
            event = (RaceResultEventSetup *)get_race_setup_block();
            if (event->type == RACE_TYPE_FREE_RUN || event->type == RACE_TYPE_PRACTICE) {
                switch (mode) {
                case RACE_RESULT_ACTION_ROTATE:
                    play_menu_sfx(1);
                    race_cycle_four_way_index();
                    break;
                case RACE_RESULT_ACTION_REPLAY:
                case RACE_RESULT_ACTION_SAVE:
                    base = g_race_block_base;
                    current = (RaceResultEventSetup *)(base + 0xbf7c);
                    if ((current->flags >> 3) & 1) {
                        play_menu_sfx(3);
                        close = 1;
                        menu->choice = mode;
                        push_page__9QuickMenuP12BaseMenuPage(menu, g_race_champion_next_page);
                        result = 1;
                    } else {
                        play_menu_sfx(1);
                        ((RacePostRaceMenuState *)g_race_result_state)->replay_slot_menu.selection = base[31886] != 0;
                        slot_menu_open(&((RacePostRaceMenuState *)g_race_result_state)->replay_slot_menu);
                        page[12] = RACE_RESULT_PAGE_REPLAY_CONFIRM;
                        page[13] = mode;
                    }
                    break;
                case RACE_RESULT_ACTION_EXIT:
                    play_menu_sfx(1);
                    slot_menu_open(&((RacePostRaceMenuState *)g_race_result_state)->exit_slot_menu);
                    ((RacePostRaceMenuState *)g_race_result_state)->exit_slot_menu.selection = 1;
                    page[12] = RACE_RESULT_PAGE_EXIT_CONFIRM;
                    break;
                default: goto select;
                }
            } else {
select:
                play_menu_sfx(3);
                close = 1;
                switch (mode) {
                case RACE_RESULT_CODE_BACK_OR_SETTINGS:
                    g_race_result_settings_visited = 1;
                    push_page__9QuickMenuP12BaseMenuPage(g_race_tail_menu, &g_race_settings_menu_page);
                    result = 1;
                    break;
                case RACE_RESULT_CODE_NONE_OR_MESSAGE:
                    push_page__9QuickMenuP12BaseMenuPage(menu, &g_race_shared_message_page);
                    result = 1;
                    break;
                default: {
                    int selected = ((RaceResultMenuEntry *)g_race_result_menu_links)[choice].action;
                    menu->choice = selected;
                    push_page__9QuickMenuP12BaseMenuPage(menu, g_race_champion_next_page);
                    result = 1;
                }
                }
            }
        }
    }
    if (close) {
        startMenuListClose((struct UiAnimState *)g_race_result_menu_layout);
        row = &((RacePostRaceMenuState *)g_race_result_state)->header;
        row->gauge.frame = ~row->gauge.duration;
        startTextSlotFadeOut(row->label);
        page[11] = -1;
    }
    return result;
}

/* Draw the result options, confirmation menus and optional model preview, then set the preview layers' clipping rectangles. */
void race_draw_result_menu_page(TailPage *page)
{
    unsigned long *draw = page->draw;
    TailMenu *menu = g_race_tail_menu;
    unsigned int *text = (unsigned int *)&menu->text;
    short *sub = menu->currentPage;
    short *list;
    int show, has_panel;
    short rect[4];

    slot_menu_draw(&((RacePostRaceMenuState *)g_race_result_state)->replay_slot_menu, draw, (KeyText *)text);
    slot_menu_draw(&((RacePostRaceMenuState *)g_race_result_state)->exit_slot_menu, draw, (KeyText *)text);
    list = (short *)g_race_result_menu_layout;
    if (list[19] >= 0) {
        unsigned char *base = g_race_block_base;
        unsigned char *setup = base;
        int fade = (list[18] << 7) / list[10];
        setup += 0xbf7c;
        if (setup[10] == 10) {
            initKeyText((KeyText *)text, 6);
            text[4] = (unsigned int)draw;
            applyFontStyle((Vec3 *)text, (Vec3 *)&g_race_font_medium);
            text[3] = (text[3] & ~0x600000) | 0x200000;
            text[5] = menu_interpolate_color((unsigned char *)&g_race_result_color_black, (unsigned char *)&g_race_result_color_brown, fade, 128);
            drawSpacedText(text, g_race_type_labels[base[181]], 160, 388, 1);
        }
    }
    race_draw_centered_label_panel(&((RacePostRaceMenuState *)g_race_result_state)->header, draw, 176, 104, (int)text);
    draw_ui_list(g_race_result_menu_layout, draw);
    show = 0;
    has_panel = menu->has_preview_model > 0;
    if (sub[11] >= 0)
        show = has_panel & 1;
    if (show) {
        race_draw_model_preview((struct RacePreviewModel *)&((RacePostRaceMenuState *)g_race_result_state)->icon, (struct RacePreviewCtx *)menu->preview_ctx_a, menu->preview_ctx_b, (struct RacePreviewView *)&((RacePostRaceMenuState *)g_race_result_state)->preview_view, 0);
    }
    rect[0] = 124;
    rect[1] = 160;
    rect[2] = 200;
    rect[3] = 200;
    ot_layer_set_clip(menu->preview_ctx_a, rect);
    ot_layer_set_clip(menu->preview_ctx_b, rect);
}

/* Build the retry list and mode label, restoring the cursor on return and restricting options after a settings visit. */
void race_init_retry_menu_page(int keep)
{
    TailMenu *menu = g_race_tail_menu;
    short *item = menu->currentPage;
    char *name;
    int enabled, available;
    char *options;
    unsigned char *settings;
    RacePostRaceMenuState *state;

    item[10] = RACE_FADE_FRAMES * 4 / 3;
    item[11] = -1;
    item[12] = 0;
    slot_menu_init(&((RacePostRaceMenuState *)g_race_result_state)->replay_slot_menu, &g_race_notice, 0);
    state = (RacePostRaceMenuState *)g_race_result_state;
    state->replay_slot_menu.x = 176;
    state->replay_slot_menu.y = 410;
    if (!keep)
        g_race_result_settings_visited = 0;
    enabled = 0;
    options = (char *)g_race_retry_menu_links;
    options[4] = 0;
    options[36] = 0;
    available = menu->has_replay_flag > 0;
    if (!g_race_result_settings_visited)
        enabled = available & 1;
    if (enabled) {
        options[4] = 1;
        options[36] = 1;
    }
    {
        char *label = RACE_RETRY_DEFAULT_OPTION_TEXT;
        ((RaceResultMenuEntry *)options)[1].text = label;
        if (menu->has_replay_flag)
            ((RaceResultMenuEntry *)options)[1].text = label - GT2_RETRY_OPTION_DELTA;
    }
    if (keep) {
        short *list = (short *)g_race_retry_menu_layout;
        int saved = list[3];
        initMenuList(list, race_result_menu_item_callback, 0);
        list[3] = saved;
    } else {
        initMenuList(g_race_retry_menu_layout, race_result_menu_item_callback, 0);
    }
    if (menu->has_preview_model) {
        RacePostRaceMenuState *panel = (RacePostRaceMenuState *)g_race_result_state;
        RacePostRaceIcon *icon = &panel->icon;
        icon->mode = 64;
        icon->flag = 1;
        icon->kind = 32727;
        icon->count = 9;
        icon->value = g_race_preview_icon_data[0];
        initArcadeRingGeometry((struct ArcadeRing *)panel->ring_geometry, 0xa0000);
        race_init_preview_view(&((RacePostRaceMenuState *)g_race_result_state)->preview_view, 200, 200);
    }
    settings = g_race_block_base;
    settings += 0xbf7c;
    switch (settings[10]) {
    case RACE_TYPE_MACHINE_TEST_400M: name = RACE_RETRY_MODE_7_LABEL; break;
    case RACE_TYPE_MACHINE_TEST_1000M: name = RACE_RETRY_MODE_8_LABEL; break;
    default: name = RACE_RETRY_DEFAULT_MODE_LABEL; break;
    }
    race_init_centered_label_panel(&((RacePostRaceMenuState *)g_race_result_state)->header, name, &menu->text);
    ((RacePostRaceMenuState *)g_race_result_state)->header.gauge.frame = 0;
    startTextSlotReveal(((RacePostRaceMenuState *)g_race_result_state)->header.label, -1);
}

/* Route retry actions to settings, messages, ranked records or the continuation page. Action 1 requests a slot choice unless event flag bit 3 bypasses it. */
int race_update_retry_menu_page(int active)
{
    TailMenu *menu = g_race_tail_menu;
    int result = 0, close = 0;
    LatePageState *page = tail_page_state(menu);
    TailPadInput *input = &menu->input;
    RaceCenteredLabelPanel *row;
    int choice, mode;

    if (page->countdown > 0 && --page->countdown == 0) {
        startMenuListOpen(g_race_retry_menu_layout);
        ((short *)g_race_retry_menu_layout)[14] = -1;
        page->mode = RACE_LATE_MODE_FADE_IN;
    }
    row = &((RacePostRaceMenuState *)g_race_result_state)->header;
    menu_advance_gauge_transition(row);
    updateTextSlotTimer(row->label);
    if (menu->has_preview_model)
        race_animate_preview_view((unsigned)&((RacePostRaceMenuState *)g_race_result_state)->preview_view, menu->menu_animation_value);
    if (!active)
        input = 0;
    switch (page->sub_mode) {
    case RACE_RETRY_SUBMODE_SLOT_CONFIRM:
        handleMenuListInput(g_race_retry_menu_layout, 0);
        choice = slot_menu_update(&((RacePostRaceMenuState *)g_race_result_state)->replay_slot_menu, input);
        switch (choice) {
        case RACE_RESULT_CODE_BACK_OR_SETTINGS:
        case RACE_RESULT_CODE_NONE_OR_MESSAGE:
            break;
        case RACE_RESULT_CODE_CANCEL:
            play_menu_sfx(2);
            page->sub_mode = RACE_RETRY_SUBMODE_MAIN;
            break;
        default: {
            unsigned char *settings = g_race_block_base;
            unsigned char *event = settings + 0xbfd8;
            event[143] = choice;
            settings[31886] = choice;
            play_menu_sfx(3);
            close = 1;
            push_page__9QuickMenuP12BaseMenuPage(menu, g_race_champion_next_page);
            result = 1;
            break;
        }
        }
        break;
    case RACE_RETRY_SUBMODE_MAIN:
        slot_menu_update(&((RacePostRaceMenuState *)g_race_result_state)->replay_slot_menu, 0);
        choice = handleMenuListInput(g_race_retry_menu_layout, input);
        switch (choice) {
        case RACE_RESULT_CODE_NONE_OR_MESSAGE:
            break;
        case RACE_RESULT_CODE_BACK_OR_SETTINGS:
            play_menu_sfx(6);
            break;
        case RACE_RESULT_CODE_EXIT_OR_LATE_MENU:
        case RACE_RESULT_CODE_CANCEL:
            play_menu_sfx(0);
            break;
        default:
            mode = ((RaceResultMenuEntry *)g_race_retry_menu_links)[choice].action;
            switch (mode) {
            case RACE_RESULT_ACTION_REPLAY: {
                unsigned char *settings = g_race_block_base;
                RaceResultEventSetup *event = (RaceResultEventSetup *)(settings + 0xbf7c);
                if (!((event->flags >> 3) & 1)) {
                    play_menu_sfx(1);
                    ((RacePostRaceMenuState *)g_race_result_state)->replay_slot_menu.selection = settings[31886] != 0;
                    slot_menu_open(&((RacePostRaceMenuState *)g_race_result_state)->replay_slot_menu);
                    page->sub_mode = RACE_RETRY_SUBMODE_SLOT_CONFIRM;
                    menu->choice = mode;
                    goto done;
                } else {
                    menu->choice = mode;
                    push_page__9QuickMenuP12BaseMenuPage(menu, g_race_champion_next_page);
                    result = 1;
                }
                break;
            }
            case RACE_RESULT_CODE_BACK_OR_SETTINGS:
                g_race_result_settings_visited = 1;
                push_page__9QuickMenuP12BaseMenuPage(g_race_tail_menu, &g_race_settings_menu_page);
                result = 1;
                break;
            case RACE_RESULT_CODE_NONE_OR_MESSAGE:
                push_page__9QuickMenuP12BaseMenuPage(menu, &g_race_shared_message_page);
                result = 1;
                break;
            case RACE_RESULT_CODE_EXIT_OR_LATE_MENU:
                push_page__9QuickMenuP12BaseMenuPage(menu, &g_race_late_menu_page);
                result = 1;
                break;
            default:
                menu->choice = mode;
                push_page__9QuickMenuP12BaseMenuPage(menu, g_race_champion_next_page);
                result = 1;
                break;
            }
            play_menu_sfx(3);
            close = 1;
            break;
        }
        break;
    }
done:
    if (close) {
        startMenuListClose((struct UiAnimState *)g_race_retry_menu_layout);
        row = &((RacePostRaceMenuState *)g_race_result_state)->header;
        row->gauge.frame = ~row->gauge.duration;
        startTextSlotFadeOut(row->label);
        page->mode = RACE_RESULT_CODE_CANCEL;
    }
    return result;
}

/* Draw the retry options and notice with the mode label and optional model preview. */
void race_draw_retry_menu_page(TailPage *page)
{
    unsigned long *draw = page->draw;
    TailMenu *menu = quick_menu();
    KeyText *text = &menu->text;
    short *sub = menu->currentPage;
    int show, has_panel;
    short rect[4];

    slot_menu_draw(&((RacePostRaceMenuState *)g_race_result_state)->replay_slot_menu, draw, text);
    race_draw_centered_label_panel(&((RacePostRaceMenuState *)g_race_result_state)->header, draw, 176, 104, (int)text);
    draw_ui_list(g_race_retry_menu_layout, draw);
    show = 0;
    has_panel = menu->has_preview_model > 0;
    if (sub[11] >= 0)
        show = has_panel & 1;
    if (show) {
        race_draw_model_preview((struct RacePreviewModel *)&((RacePostRaceMenuState *)g_race_result_state)->icon, (struct RacePreviewCtx *)menu->preview_ctx_a, menu->preview_ctx_b, (struct RacePreviewView *)&((RacePostRaceMenuState *)g_race_result_state)->preview_view, 0);
    }
    rect[0] = 124;
    rect[1] = 160;
    rect[2] = 200;
    rect[3] = 200;
    ot_layer_set_clip(menu->preview_ctx_a, rect);
    ot_layer_set_clip(menu->preview_ctx_b, rect);
}

static const char g_race_result_row_number_format[] = "%d.";

/* Draw a ranked lap time or hundredths value with its labels, substituting the empty-record message for a value of -1. */
static void race_draw_ranked_record_row(unsigned long *draw, int index, struct RaceResultsRecordCandidate *row, int label, int x, int y, int fade, int alternate)
{
    RaceBitfieldKeyText storage, *text;
    char buf[64];
    RaceRankedRecordBox box;
    int value = row->amount;
    int time = value;

    x += (128 - fade) * 2;
    initKeyText((KeyText *)&storage, 6);
    text = &storage;
    text->enabled = 1;
    text->orderingTable = draw;
    applyFontStyle(&text->font, &g_race_font_body);
    text->mode = 1;
    text->color = menu_interpolate_color((unsigned char *)&g_race_result_color_black, (unsigned char *)&g_race_result_color_olive, fade, 128);
    crt_sprintf_gtos_alias(buf, g_race_result_row_number_format, index + 1);
    drawTextWithFixedWidthDigits(text, buf, x - 2, y + 12, 1, -2, 0);
    if (~row->amount == 0) {
        applyFontStyle(&text->font, (Vec3 *)&g_race_font_medium);
        text->color = menu_interpolate_color((unsigned char *)&g_race_result_color_black, (unsigned char *)&g_race_result_color_navy, fade, 128);
        drawSpacedTextCentered(text, g_race_empty_record_text, x + 112, y + 8, 1);
    } else {
        text->color = menu_interpolate_color((unsigned char *)&g_race_result_color_black, (unsigned char *)&g_race_result_color_dark_gray, fade, 128);
        if (alternate) {
            format_clamped_hundredths(buf, value);
            crt_strcat(buf, (char *)&g_race_hundredths_unit_text);
            drawTextWithFixedWidthDigitsRightAligned(text, buf, x + 96, y + 12, 1, -3, 0);
        } else {
            format_lap_record_time(buf, time);
            drawNumericTextRightAligned(text, buf, x + 96, y + 12, 8, 7, 0, 0);
        }
        applyFontStyle(&storage.font, (Vec3 *)&g_race_font_medium);
        {
            RaceBitfieldKeyText *label_text = &storage;
            label_text->color = menu_interpolate_color((unsigned char *)&g_race_result_color_black, (unsigned char *)&g_race_result_color_navy, fade, 128);
            drawSpacedText(label_text, row->name, x + 112, y, 1);
            label_text->color = menu_interpolate_color((unsigned char *)&g_race_result_color_black, (unsigned char *)&g_race_result_color_navy, fade, 128);
            drawSpacedText(label_text, (char *)label, x + 112, y + 18, 1);
        }
    }
    box.w = 400;
    box.h = 40;
    box.x = x + 200;
    box.y = y;
    box.color = menu_interpolate_color((unsigned char *)&g_race_result_color_black, (unsigned char *)&g_race_result_color_blue, fade, 128);
    DrawRoundedEndBox(draw, &box, 24);
    gpu_alloc_draw_mode(draw, 0);
}

void call_late_menu(void)
{
    LatePageState *state = tail_page_state(late_menu());

    state->countdown = 0;
    state->mode = RACE_LATE_MODE_FADE_IN;
}

/* Advance the ranked-records fade and accept dismissal only after the input threshold, returning 2 to begin the exit transition. */
int race_update_late_menu_page(int active)
{
    TailMenu *menu = late_menu();
    LatePageState *state = tail_page_state(menu);
    TailPadInput *input = &menu->input;
    int action = RACE_RESULT_ACTION_NONE;
    int frame = state->countdown;

    if (state->mode) {
        if (--frame < 0)
            frame = 0;
    } else {
        if (++frame > GT2_RETRY_FRAME_LIMIT)
            frame = GT2_RETRY_FRAME_LIMIT;
    }
    state->countdown = frame;
    if (frame >= GT2_RETRY_INPUT_FRAME && (active & 1) && (input->buttons & 0xf00)) {
        play_menu_sfx(3);
        state->countdown = RACE_FADE_FRAMES;
        state->mode = RACE_LATE_MODE_FADE_OUT;
        action = RACE_RESULT_ACTION_EXIT;
    }
    return action;
}

/* Draw the eight ranked records for the current event type with staggered entry fades and a shared exit fade. */
void race_draw_late_menu_page(TailPage *page)
{
    short *state = g_race_tail_menu->currentPage;
    int alternate = 0;
    int frame = state[10];
    unsigned char *base = g_race_block_base;
    unsigned char *setup = base + 0xbf7c;
    unsigned long *draw = page->draw;
    RaceRankedRecordTable *table;
    int x, y, i;

    switch (setup[10]) {
    case RACE_TYPE_MACHINE_TEST_400M:
        table = (RaceRankedRecordTable *)(base + 14984);
        break;
    case RACE_TYPE_MACHINE_TEST_1000M:
        table = (RaceRankedRecordTable *)(base + 15148);
        break;
    case RACE_TYPE_MACHINE_TEST_MAX_SPEED:
    default: {
        unsigned char *data = g_race_block_base;
        alternate = 1;
        table = (RaceRankedRecordTable *)(data + 15312);
        break;
    }
    }
    x = 32;
    y = 120;
    for (i = 0; ; i++) {
        int fade;

        if (i >= 8)
            break;
        if (state[11]) {
            fade = (frame << 7) / RACE_FADE_FRAMES;
        } else {
            fade = frame - (RACE_FADE_FRAMES * 4 / 3);
            if (fade > 0) {
                if (fade > (RACE_FADE_FRAMES * 2 / 3))
                    fade = RACE_FADE_FRAMES * 2 / 3;
                fade = (fade << 7) / (RACE_FADE_FRAMES * 2 / 3);
            }
            frame -= RACE_FADE_FRAMES / 3;
        }
        if (fade > 0) {
            RaceRankedRecordRow *row = &table->rows[i];
            unsigned char *race = (unsigned char *)&g_race_context;
            int label = (int)LookupKeyedRowValues((unsigned char *)(((unsigned long)race + 0xc0397) & ~3), row->id);
            race_draw_ranked_record_row(draw, i, (int)row, label, x, y, fade, alternate);
        }
        x += 4;
        y += 44;
    }
}

/* Interpolate the prize-car preview into its final view while advancing the turntable angle by eight units per frame. */
static void race_animate_rotating_view_intro(RacePreviewViewState *view, int elapsedFrames)
{
    view->positionZ = 0xc0000;
    if (elapsedFrames < RACE_FADE_FRAMES * 15 / 2)
        view->positionZ = (elapsedFrames << 19) / (RACE_FADE_FRAMES * 15 / 2) + 0x40000;
    view->rotationZ = -64;
    if (elapsedFrames < RACE_FADE_FRAMES * 15 / 2)
        view->rotationZ = -((RACE_FADE_FRAMES * 15 / 2 - elapsedFrames) * 6 + 64);
    view->positionY = 0x4ccc;
    view->rotationY = (view->rotationY + 8) & 0x3fff;
}

/* Start the prize-entry countdown, disable the preview and bind the message transition to the championship continuation page. */
void race_init_prize_entry_page(void)
{
    tail_page_state(late_menu())->countdown = RACE_FADE_FRAMES * 4 / 3;
    g_race_result_state->active = 0;
    race_init_message_buffer_with_next_page((unsigned int)g_race_champion_next_page, (unsigned int)g_race_result_state + 1072);
}

int gt_update_result_prize_entry_page(void)
{
    TailMenu *menu = late_menu();
    LatePageState *state = tail_page_state(menu);
    int changed = 0;

    if (state->countdown > 0 && --state->countdown == 0) {
        push_page__9QuickMenuP12BaseMenuPage(menu, &g_gt_result_prize_page);
        changed = 1;
    }
    return changed;
}

int gt_update_post_race_prize_entry_page(void)
{
    TailMenu *menu = late_menu();
    LatePageState *state = tail_page_state(menu);
    int changed = 0;

    if (state->countdown > 0 && --state->countdown == 0) {
        push_page__9QuickMenuP12BaseMenuPage(menu, &g_gt_post_race_prize_page);
        changed = 1;
    }
    return changed;
}

int gt_update_alternate_result_prize_entry_page(void)
{
    TailMenu *menu = late_menu();
    LatePageState *state = tail_page_state(menu);
    int changed = 0;

    if (state->countdown > 0 && --state->countdown == 0) {
        push_page__9QuickMenuP12BaseMenuPage(menu, &g_gt_alternate_result_prize_page);
        changed = 1;
    }
    return changed;
}

/* The prize-entry transition has no drawing of its own. */
void race_draw_prize_entry_page(void)
{
}

/* Prepare the starting balance and pending prize tally, reset the reveal sequence and initialize the rank label and confirmation controls. */
void race_init_prize_result_state(int index, int id, int prize)
{
    *(short *)g_race_result_state->rank_index_bytes = index;
    g_race_result_state->number[0] = g_race_prize_tally_total - id;
    g_race_result_state->number[1] = id;
    g_race_result_state->extra = prize;
    g_race_result_state->phase = 0;
    g_race_result_state->hold = 0;
    g_race_result_state->done = 0;
    g_race_result_state->tally = 3;
    g_race_result_state->fade[0] = 0;
    g_race_result_state->fade[1] = 0;
    g_race_result_state->active = 0;
    g_race_result_state->timer = 0;
    race_init_value_panel(g_race_result_state->auxiliary_panel, &g_race_prize_auxiliary_label);
    initTextSlot(g_race_result_state->label, &g_race_prize_text_box, g_race_results_rank_labels[index]);
    {
        struct RacePrizeLabelColorView {
            unsigned char pad_00[20];
            int color;
        };
        ((struct RacePrizeLabelColorView *)g_race_result_state->label)->color = g_race_results_rank_colors[index];
    }
    race_init_value_panel(g_race_result_state->heading_panel, &g_race_prize_heading_label);
    race_init_value_panel(g_race_result_state->text_panel, &g_race_prize_text_label);
    g_race_prize_bar_layout[12] = -1;
    slot_menu_init(g_race_result_state->notice_menu, &g_race_prize_notice, 0);
    initMenuDialog(g_race_result_state->prompt_dialog, &g_race_prize_prompt);
}

void gt_init_result_prize_page(void)
{
    unsigned char *base = g_race_block_base;
    RacePrizeSchedule *list = (RacePrizeSchedule *)(0xbccc + base);
    signed char *position = (signed char *)base + 0xc508;
    int rank = *position;
    int index = rank - 1;
    int id = list->ids[index];
    unsigned char *record = base + 0xb8;
    unsigned char *garage = base + 0x3c74;
    record_race_finish_position(record, rank);
    add_split_credits(record, id);
    adjust_clamped_eight_digit_total(garage, id);
    race_init_prize_result_state(index, id, 0);
    g_race_result_state->ready = 0;
    if (index == 0)
        call_cd_stream_play_track(17);
    else
        call_cd_stream_play_track(18);
}

/* Seeded from the live VSync frame counter to pick from multi-car prize lists. */
static unsigned race_vsync_random_below(unsigned n)
{
    unsigned seed = disp_wait_vsync(0);
    return next_seeded_random(&seed) % n;
}

/* Apply the overall prize and optional random garage entry, load the prize presentation assets and start the rotating preview. */
void gt_init_post_race_prize_page(void)
{
    RacePrizeTimBlock *block, *first;
    RacePostRaceIcon *icon;
    struct MapRect rect;
    unsigned short palette[256];
    unsigned char *base = g_race_block_base;
    RacePrizeSchedule *list = (RacePrizeSchedule *)(0xbccc + base);
    unsigned char *garage = base + 0x3c74;
    int id, value;
    int prize = 0;
    unsigned int offset, iconOffset;
    unsigned int *tim;
    unsigned short *entry;
    struct CarModelResource *work;
    char *bank, *state;
    RaceResultEventSetup *result;
    int y;
    unsigned long context, mask, timAddr;

    value = list->overallPrizeCredits;
    id = value;
    adjust_clamped_eight_digit_total(garage, value);
    if (list->count)
        prize = append_ranking_table(garage, &list->entries[race_vsync_random_below(list->count)]);
    result = (RaceResultEventSetup *)(base + 0xbf7c);
    if (result->record_eligible)
        base[533] = 1;

    offset = 0xbb394 + 3;
    context = (unsigned long)&g_race_context;
    timAddr = context + offset;
    mask = ~3;
    tim = (unsigned int *)(timAddr & mask);
    volume_read_file(GT2_VOL_RESULT_TIM, tim);
    first = (RacePrizeTimBlock *)(tim + 2);
    if ((tim[1] >> 3) & 1)
        block = (RacePrizeTimBlock *)((char *)first + tim[2]);
    else
        block = first;
    rect.x = 640;
    y = 256;
    rect.y = y;
    rect.w = block->w;
    rect.h = block->h;
    gpu_upload_tim_block_to_rect(block, &rect);
    gpu_dma_sync();

    entry = (unsigned short *)volume_find_pair_by_key(encode_five_character_code(g_race_gt_prize_key));
    iconOffset = 0xb6394 + 3;
    work = (struct CarModelResource *)((context + iconOffset) & mask);
    volume_inflate_entry(entry[2], work);
    volume_inflate_entry(entry[2] + 1, tim);
    relocate_car_model_and_set_texture_page((struct CarModelResource *)work, 25);
    bank = (char *)tim;
    rect.x = 576;
    rect.y = 256;
    rect.w = 64;
    rect.h = 224;
    processTextureRect(&rect, bank + 0x43a0, 0);
    gpu_dma_sync();
    blend_masked_clut_256(palette, bank + 32, 0, 0);
    transfer_texture_page_clut_bank(palette, 25, 0);

    state = (char *)g_race_result_state;
    icon = (RacePostRaceIcon *)(state + 528);
    icon->mode = 32;
    icon->flag = 0;
    icon->kind = 0x6028;
    icon->count = 26;
    icon->value = work;
    initArcadeRingGeometry((struct ArcadeRing *)(state + 540), 0xa0000);
    race_init_preview_view((RacePreviewViewState *)g_race_result_state->detail, 352, 480);
    g_race_result_state->detail[212] = 0;
    race_init_prize_result_state(0, id, prize);
    g_race_result_state->ready = 1;
    g_race_result_state->active = 1;
    g_race_result_state->phase = -GT2_TITLE_BLINK_PERIOD;
    value = 9;
    call_cd_stream_play_track(value);
}

/* Record the finish and award rank-based credits, selecting a bonus garage entry only for first place. */
void gt_init_alternate_result_prize_page(void)
{
    unsigned char *base = g_race_block_base;
    RacePrizeSchedule *list = (RacePrizeSchedule *)(0xbccc + base);
    signed char *position = (signed char *)base + 0xc508;
    int rank = *position;
    int index = rank - 1;
    int id = list->ids[index];
    unsigned char *record = base + 0xb8;
    unsigned char *garage;
    RaceResultEventSetup *result;
    int prize = 0;
    record_race_finish_position(record, rank);
    add_split_credits(record, id);
    result = (RaceResultEventSetup *)(base + 0xbf7c);
    update_best_record_nibble(record, result->record_selector, rank);
    garage = base + 0x3c74;
    adjust_clamped_eight_digit_total(garage, id);
    if (list->count && index == 0)
        prize = append_ranking_table(garage, &list->entries[race_vsync_random_below(list->count)]);
    race_init_prize_result_state(index, id, prize);
    g_race_result_state->ready = 1;
    if (index == 0)
        call_cd_stream_play_track(17);
    else
        call_cd_stream_play_track(18);
}

/* Reset the prize row's gauge and fade, start its text reveal and play the menu cue. */
static inline void race_start_prize_row_reveal(RaceValuePanel *row)
{
    row->gauge.frame = 0;
    startTextSlotReveal(row->label, -1);
    row->frame = 0;
    play_menu_sfx(1);
}

/* Open the prize confirmation slot menu and set its initial selection flag. */
static inline void race_open_prize_slot_menu(int flag)
{
    slot_menu_open(g_race_result_state->notice_menu);
    g_race_result_state->notice_menu[125] = flag;
}

/* Orchestrates staged reveal frames for championship prize-money and bonus-car
 * award panels, waiting on player confirmation before leaving the sequence. */
int race_update_prize_results_page(int active)
{
    TailMenu *menu = quick_menu();
    struct RacePrizeState *st = g_race_result_state;
    TailPadInput *in = &menu->input;
    int phase = st->phase;
    int pushed = 0;
    char *page;
    int choice;
    int locked;

    if (!st->hold)
        phase++;
    switch (phase) {
    case RACE_FADE_FRAMES * 4:
        race_start_prize_row_reveal((RaceValuePanel *)st->auxiliary_panel);
        break;
    case RACE_FADE_FRAMES * 5:
        startTextSlotReveal(st->label, -1);
        play_menu_sfx(1);
        break;
    case RACE_FADE_FRAMES * 6:
        race_start_prize_row_reveal((RaceValuePanel *)st->heading_panel);
        break;
    case RACE_FADE_FRAMES * 7:
    case RACE_FADE_FRAMES * 9:
        play_menu_sfx(1);
        break;
    case RACE_FADE_FRAMES * 8:
        race_start_prize_row_reveal((RaceValuePanel *)st->text_panel);
        break;
    case RACE_FADE_FRAMES * 12:
        if (st->number[1]) {
            unsigned int held = in->raw0;
            unsigned int step;
            if (++st->tally > 3000)
                st->tally = 3000;
            step = g_race_result_state->tally / 3;
            step = step * step / 50 + 1;
            if (held & 0xa00)
                step = step * 10 + 1;
            if (g_race_result_state->number[1] < step)
                step = g_race_result_state->number[1];
            g_race_result_state->number[1] -= step;
            g_race_result_state->number[0] += step;
            phase = RACE_FADE_FRAMES * 12 - 1;
            if (g_race_result_state->number[1])
                play_menu_sfx(8);
            else
                play_menu_sfx(3);
        }
        break;
    case RACE_FADE_FRAMES * 12 + RACE_FADE_FRAMES / 6:
        if (st->extra) {
            play_menu_sfx(3);
            g_race_prize_bar_layout[12] = 0;
        }
        break;
    case RACE_FADE_FRAMES * 17 + RACE_FADE_FRAMES / 6:
        st->hold = 1;
        if (g_race_result_state->ready) {
            race_open_prize_slot_menu(1);
        } else {
            openMenuDialog(g_race_result_state->prompt_dialog);
        }
        phase++;
        break;
    }
    g_race_result_state->phase = phase;
    race_update_value_panel(g_race_result_state->auxiliary_panel);
    updateTextSlotTimer(g_race_result_state->label);
    race_update_value_panel(g_race_result_state->heading_panel);
    race_update_value_panel(g_race_result_state->text_panel);
    menu_advance_gauge_transition(g_race_prize_bar_layout);
    g_race_result_state->fade[0] = phase - RACE_FADE_FRAMES * 7;
    g_race_result_state->fade[1] = phase - RACE_FADE_FRAMES * 9;
    if (g_race_result_state->done)
        g_race_result_state->fade[0] = g_race_result_state->fade[1] = -1;
    if (g_race_result_state->active && g_race_result_state->timer >= 0) {
        if (++g_race_result_state->timer > RACE_FADE_FRAMES * 2) {
            if (g_race_result_state->timer > RACE_FADE_FRAMES * 12)
                g_race_result_state->timer = RACE_FADE_FRAMES * 12;
            race_animate_rotating_view_intro((RacePreviewViewState *)g_race_result_state->detail, g_race_result_state->timer - RACE_FADE_FRAMES * 2);
        }
    }
    page = (char *)g_race_champion_next_page;
    locked = phase < RACE_FADE_FRAMES * 17 + RACE_FADE_FRAMES / 6;
    locked |= active ^ 1;
    if (locked)
        in = 0;
    if (g_race_result_state->ready) {
        choice = slot_menu_update(g_race_result_state->notice_menu, in);
    } else {
        choice = updateMenuDialog((struct MenuDialogState *)g_race_result_state->prompt_dialog, (const unsigned int *)in);
        if (choice != RACE_PRIZE_CHOICE_CANCEL) {
            if (choice > RACE_PRIZE_CHOICE_CANCEL) {
                if (!choice)
                    choice = RACE_PRIZE_CHOICE_CONTINUE;
            }
        }
    }
    switch (choice) {
    case RACE_RESULT_CODE_CANCEL:
        play_menu_sfx(0);
        break;
    case RACE_PRIZE_CHOICE_SHARED_RECORD:
        page = (char *)&g_race_shared_record_page;
    case RACE_PRIZE_CHOICE_CONTINUE:
        g_race_result_state->done = 1;
        play_menu_sfx(3);
        {
            RaceValuePanel *row = (RaceValuePanel *)g_race_result_state->auxiliary_panel;
            row->gauge.frame = ~row->gauge.duration;
            startTextSlotFadeOut(g_race_result_state->auxiliary_panel + 28);
            row->frame = 1 - RACE_FADE_FRAMES * 3 / 2;
        }
        startTextSlotFadeOut(g_race_result_state->label);
        {
            RaceValuePanel *row = (RaceValuePanel *)g_race_result_state->heading_panel;
            row->gauge.frame = ~row->gauge.duration;
            startTextSlotFadeOut(g_race_result_state->heading_panel + 28);
            row->frame = 1 - RACE_FADE_FRAMES * 3 / 2;
        }
        {
            RaceValuePanel *row = (RaceValuePanel *)g_race_result_state->text_panel;
            row->gauge.frame = ~row->gauge.duration;
            startTextSlotFadeOut(g_race_result_state->text_panel + 28);
            row->frame = 1 - RACE_FADE_FRAMES * 3 / 2;
        }
        if (g_race_result_state->extra) {
            RaceTransitionGauge *row = (RaceTransitionGauge *)g_race_prize_bar_layout;
            row->frame = ~row->duration;
        }
        if (g_race_result_state->ready)
            slot_menu_begin_close(g_race_result_state->notice_menu);
        else
            startMenuDialogClose(g_race_result_state->prompt_dialog);
        g_race_result_state->timer = -1;
        menu->choice = RACE_RESULT_ACTION_EXIT;
        push_page__9QuickMenuP12BaseMenuPage(menu, page);
        pushed = 1;
        break;
    }
    return pushed;
}
