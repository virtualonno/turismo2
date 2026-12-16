/*
 * GT Mode post-race standings, championship retry flow, prize-money award,
 * and 3D prize-car presentation page.
 */
#include "race_late_internal.h"

char g_race_result_settings_visited RACE_BSS = 0;

extern int g_race_result_text_layout[];
extern RaceTextBox g_race_result_body_text_box;
extern RaceMenuLink g_race_result_menu_links[], g_race_retry_menu_links[];
extern char g_race_result_menu_item_offsets[], g_race_retry_menu_item_offsets[];
extern unsigned int g_race_result_menu_layout[], g_race_retry_menu_layout[];
extern void showTextSlotImmediately(void *);
extern void drawTextSlot(void *, void *, int, int, void *);
extern void menu_draw_transition_gauge(void *, void *, int, int);

/* Manage the text and transition gauge for one result or retry row. The result query returns the selected entry's signed result byte. */
static int race_result_menu_item_callback(int action, void *arg, int index)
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
    } *state;
    int result = 0;
    struct Entry { char *text; signed char result; } *entries = (struct Entry *)g_race_result_menu_links;
    struct MenuSliderTextContext { int data[7]; char mode; } text;
    int y = ((struct Item *)arg)->y + g_race_result_menu_item_offsets[index];
    unsigned char *base = &g_race_block_base;
    struct RaceResultEventSetup { char pad[10]; unsigned char type; } *setup = (struct RaceResultEventSetup *)(base + 0xbf7c);
    struct Label *label;
    struct Panel *panel;

    switch (setup->type) {
    case 7:
    case 8:
    case 9:
        entries = (struct Entry *)g_race_retry_menu_links;
        y = ((struct Item *)arg)->y + g_race_retry_menu_item_offsets[index];
    }
    state = (struct State *)g_race_result_state;
    label = &state->labels[index];
    panel = &state->panels[index];
    initKeyText(&text, 6);
    text.mode = 1;
    switch (action) {
    case 0:
        initTextSlot(label, &g_race_result_body_text_box, entries[index].text);
        *panel = *(struct Panel *)g_race_result_text_layout;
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
        int value = ((struct Item *)arg)->value;
        label->value = value;
        drawTextSlot(label, ((struct Item *)arg)->ot, ((struct Item *)arg)->x, y + 24, &text);
        menu_draw_transition_gauge(panel, ((struct Item *)arg)->ot + 1, ((struct Item *)arg)->x - 8, y - 2);
        gpu_alloc_draw_mode(((struct Item *)arg)->ot + 1, 544);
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
        result = entries[index].result;
        break;
    }
    return result;
}

/* Save the dispatch mode, start the transition countdown and initialize the message workspace and result music. */
void race_init_result_menu_dispatch(int mode)
{
    LatePageState *state = late_menu()->state;

    state->mode = mode;
    state->countdown = RACE_FADE_FRAMES * 5 / 3;
    race_init_message_buffer(race_bind_settings_menu_workspace((unsigned int)g_race_result_state + 1516));
    call_cd_stream_play_track(8);
}

extern RacePage g_race_result_menu_page, g_race_retry_menu_page;
extern char g_race_mode_10_result_title[], g_race_single_round_result_title[], g_race_result_round_title_format[];
/* When the countdown expires, push the retry page for modes 79 or the result page with the mode-10, single-round or numbered-round title. */
int race_update_result_menu_dispatch(void)
{
    struct Page { int pad[5]; short timer; };
    struct Page *page = (struct Page *)late_menu()->state;
    int result = 0;

    if (page->timer > 0 && --page->timer == 0) {
        RacePage *next = &g_race_result_menu_page;
        switch (get_race_mode()) {
        case 7:
        case 8:
        case 9:
            next = &g_race_retry_menu_page;
            break;
        case 10:
            next->title = g_race_mode_10_result_title;
            break;
        case 0:
        default: {
            unsigned char *data = &g_race_block_base;
            short *round = (short *)(data + 0xc514);
            if (round[1] < 2)
                g_race_result_menu_page.title = g_race_single_round_result_title;
            else {
                crt_sprintf_gtos_alias((char *)g_race_result_state + 1452, g_race_result_round_title_format, round[0] + 1);
                g_race_result_menu_page.title = (char *)g_race_result_state + 1452;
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

extern struct RaceNotice g_race_result_slot_notice[];
extern char g_race_result_settings_visited;
extern void *g_race_preview_icon_data;
extern void startTextSlotReveal(void *, int);

/* Initialize the result options, confirmation menus and optional preview, retaining the selected row when returning from another page. */
void race_init_result_menu_page(int keep)
{
    unsigned char *menu = (unsigned char *)g_race_tail_menu;
    short *item = *(short **)(menu + 456);
    int enabled, available;
    char *options;
    unsigned char *settings, *config;
    char *state;

    item[10] = GT2_FADE_OUT_FRAMES;
    item[11] = -1;
    item[12] = 0;
    slot_menu_init((char *)g_race_result_state + 1304, g_race_result_slot_notice, 0);
    state = (char *)g_race_result_state;
    *(short *)(state + 1304) = 176;
    *(short *)(state + 1306) = 410;
    slot_menu_init((char *)g_race_result_state + 1156, &g_race_notice, 0);
    state = (char *)g_race_result_state;
    *(short *)(state + 1156) = 176;
    *(short *)(state + 1158) = 410;
    if (!keep)
        g_race_result_settings_visited = 0;
    enabled = 0;
    options = g_race_result_menu_links;
    options[4] = 0;
    options[28] = 0;
    available = menu[576] > 0;
    if (!g_race_result_settings_visited)
        enabled = available & 1;
    if (enabled) {
        options[4] = 1;
        options[28] = 1;
    }
    config = &g_race_block_base;
    config += 0xbf7c;
    if (config[10] != 10) {
        struct RaceResultMenuOption { int a, b; };
        short *list = (short *)g_race_result_menu_layout;
        char *type = g_race_result_menu_item_offsets;
        list[0] = 6;
        list[2] = 6;
        *(struct RaceResultMenuOption *)(options + 40) = *(struct RaceResultMenuOption *)(options + 48);
        type[5] = type[6];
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
    if (menu[577]) {
        char *panel = (char *)g_race_result_state + 544;
        panel[9] = 64;
        panel[8] = 1;
        *(short *)panel = 32727;
        *(short *)(panel + 2) = 9;
        *(void **)(panel + 4) = g_race_preview_icon_data;
        initArcadeRingGeometry(panel + 12, 0xa0000);
        race_init_preview_view((char *)g_race_result_state + 868, 200, 200);
    }
    settings = &g_race_block_base;
    settings += 0xbf9c;
    ((void (*)())race_init_centered_label_panel)((char *)g_race_result_state + 1088, settings, menu + 532);
    *(short *)((char *)g_race_result_state + 1112) = 0;
    startTextSlotReveal((char *)g_race_result_state + 1116, -1);
}

/* Advance the race-type label selection, wrapping the fourth choice back to the first. */
static void race_cycle_four_way_index(void)
{
    unsigned char *base = &g_race_block_base;
    int index = base[0xb5];

    if (++index >= 4)
        index = 0;
    base[0xb5] = index;
}

/* Advances the post-race options list, 3D preview turntable rotation, and
 * replay/retry/exit page transitions once the entry countdown expires. */
int race_update_result_menu_page(int active)
{
    extern void startMenuListOpen(void *);
    extern void startMenuListClose(void *);
    extern int handleMenuListInput(void *, void *);
    extern void race_animate_preview_view(unsigned int, int);
    extern RacePage g_race_shared_message_page;
    int result = 0, close = 0;
    TailMenu *menu = g_race_tail_menu;
    short *page = (short *)((LateMenu *)menu)->state;
    TailPadInput *input = &menu->input;
    int choice, mode;
    struct RaceResultMenuOption { char pad[5]; signed char action; char gap[2]; };
    char *row;
    unsigned char *base;
    struct Event { char pad[10]; unsigned char type; char gap[1405]; unsigned flags; } *event, *current;
    if (page[10] > 0 && --page[10] == 0) {
        startMenuListOpen(g_race_result_menu_layout);
        ((short *)g_race_result_menu_layout)[14] = -1;
        page[11] = 0;
    }
    row = (char *)g_race_result_state + 1088;
    menu_advance_gauge_transition(row);
    updateTextSlotTimer(row + 28);
    if (((unsigned char *)menu)[577])
        race_animate_preview_view((unsigned)g_race_result_state + 868, *(int *)((char *)menu + 564));
    if (!active)
        input = 0;
    switch (page[12]) {
    case 2:
        handleMenuListInput(g_race_result_menu_layout, 0);
        slot_menu_update((char *)g_race_result_state + 1304, 0);
        choice = slot_menu_update((char *)g_race_result_state + 1156, input);
        switch (choice) {
        case -3:
        case -2:
            break;
        default:
            {
                unsigned char *settings = &g_race_block_base;
                unsigned char *event = settings + 0xbfd8;
                event[143] = choice;
                settings[31886] = choice;
            }
            play_menu_sfx(3);
            close = 1;
            {
                int value = page[13];
                ((char *)menu)[124] = value;
            }
            push_page__9QuickMenuP12BaseMenuPage(menu, g_race_champion_next_page);
            result = 1;
            break;
        case -1:
            play_menu_sfx(2);
            page[12] = 0;
            break;
        }
        break;
    case 1:
        handleMenuListInput(g_race_result_menu_layout, 0);
        slot_menu_update((char *)g_race_result_state + 1156, 0);
        choice = slot_menu_update((char *)g_race_result_state + 1304, input);
        switch (choice) {
        case -3:
        case -2:
            break;
        case 0:
            play_menu_sfx(3);
            close = 1;
            ((char *)menu)[124] = 2;
            push_page__9QuickMenuP12BaseMenuPage(menu, g_race_champion_next_page);
            result = 1;
            break;
        case -1:
            play_menu_sfx(2);
            page[12] = 0;
            break;
        default:
            play_menu_sfx(1);
            page[12] = 0;
        }
        break;
    default:
        slot_menu_update((char *)g_race_result_state + 1156, 0);
        slot_menu_update((char *)g_race_result_state + 1304, 0);
        choice = handleMenuListInput(g_race_result_menu_layout, input);
        switch (choice) {
        case -2: break;
        case -3: play_menu_sfx(6); break;
        case -4:
        case -1: play_menu_sfx(0); break;
        default:
            mode = ((struct RaceResultMenuOption *)g_race_result_menu_links)[choice].action;
            event = (struct Event *)get_race_setup_block();
            if (event->type == 1 || event->type == 10) {
                switch (mode) {
                case -5:
                    play_menu_sfx(1);
                    race_cycle_four_way_index();
                    break;
                case 1:
                case 4:
                    base = &g_race_block_base;
                    current = (struct Event *)(base + 0xbf7c);
                    if ((current->flags >> 3) & 1) {
                        play_menu_sfx(3);
                        close = 1;
                        ((char *)menu)[124] = mode;
                        push_page__9QuickMenuP12BaseMenuPage(menu, g_race_champion_next_page);
                        result = 1;
                    } else {
                        play_menu_sfx(1);
                        ((char *)g_race_result_state)[1281] = base[31886] != 0;
                        slot_menu_open((char *)g_race_result_state + 1156);
                        page[12] = 2;
                        page[13] = mode;
                    }
                    break;
                case 2:
                    play_menu_sfx(1);
                    slot_menu_open((char *)g_race_result_state + 1304);
                    ((char *)g_race_result_state)[1429] = 1;
                    page[12] = 1;
                    break;
                default: goto select;
                }
            } else {
select:
                play_menu_sfx(3);
                close = 1;
                switch (mode) {
                case -3:
                    g_race_result_settings_visited = 1;
                    push_page__9QuickMenuP12BaseMenuPage(g_race_tail_menu, &g_race_settings_menu_page);
                    result = 1;
                    break;
                case -2:
                    push_page__9QuickMenuP12BaseMenuPage(menu, &g_race_shared_message_page);
                    result = 1;
                    break;
                default: {
                    int selected = ((struct RaceResultMenuOption *)g_race_result_menu_links)[choice].action;
                    ((char *)menu)[124] = selected;
                    push_page__9QuickMenuP12BaseMenuPage(menu, g_race_champion_next_page);
                    result = 1;
                }
                }
            }
        }
    }
    if (close) {
        startMenuListClose(g_race_result_menu_layout);
        row = (char *)g_race_result_state + 1088;
        ((short *)row)[12] = ~((short *)row)[2];
        startTextSlotFadeOut(row + 28);
        page[11] = -1;
    }
    return result;
}

/* Draw the result options, confirmation menus and optional model preview, then set the preview layers' clipping rectangles. */
void race_draw_result_menu_page(TailPage *page)
{
    extern void race_draw_centered_label_panel(void *, unsigned long *, int, int, int);
    extern void draw_ui_list(void *, unsigned long *);
    extern void ot_layer_set_clip(void *, void *);
    extern int g_race_result_color_black, g_race_result_color_brown;
    extern char *g_race_type_labels[];
    unsigned long *draw = page->draw;
    unsigned char *menu = (unsigned char *)g_race_tail_menu;
    unsigned int *text = (unsigned int *)(menu + 532);
    short *sub = *(short **)(menu + 456);
    short *list;
    int show, has_panel;
    short rect[4];

    slot_menu_draw((char *)g_race_result_state + 1156, draw, (KeyText *)text);
    slot_menu_draw((char *)g_race_result_state + 1304, draw, (KeyText *)text);
    list = (short *)g_race_result_menu_layout;
    if (list[19] >= 0) {
        unsigned char *base = &g_race_block_base;
        unsigned char *setup = base;
        int fade = (list[18] << 7) / list[10];
        setup += 0xbf7c;
        if (setup[10] == 10) {
            initKeyText(text, 6);
            text[4] = (unsigned int)draw;
            applyFontStyle(text, &g_race_font_medium);
            text[3] = (text[3] & ~0x600000) | 0x200000;
            text[5] = menu_interpolate_color(&g_race_result_color_black, &g_race_result_color_brown, fade, 128);
            drawSpacedText(text, g_race_type_labels[base[181]], 160, 388, 1);
        }
    }
    race_draw_centered_label_panel((char *)g_race_result_state + 1088, draw, 176, 104, (int)text);
    draw_ui_list(g_race_result_menu_layout, draw);
    show = 0;
    has_panel = menu[577] > 0;
    if (sub[11] >= 0)
        show = has_panel & 1;
    if (show) {
        race_draw_model_preview((char *)g_race_result_state + 544, menu + 192, menu + 208, (char *)g_race_result_state + 868, 0);
    }
    rect[0] = 124;
    rect[1] = 160;
    rect[2] = 200;
    rect[3] = 200;
    ot_layer_set_clip(menu + 192, rect);
    ot_layer_set_clip(menu + 208, rect);
}

/* The wide text bank has distinct resident linker bindings. */
#if GT2_HAS_WIDE_MENU_TEXT
#define RACE_RETRY_DEFAULT_OPTION_TEXT g_race_us_arcade_retry_default_option_text
#define RACE_RETRY_MODE_7_LABEL g_race_us_arcade_retry_mode_7_label
#define RACE_RETRY_MODE_8_LABEL g_race_us_arcade_retry_mode_8_label
#define RACE_RETRY_DEFAULT_MODE_LABEL g_race_us_arcade_retry_default_mode_label
#else
#define RACE_RETRY_DEFAULT_OPTION_TEXT g_race_retry_default_option_text
#define RACE_RETRY_MODE_7_LABEL g_race_retry_mode_7_label
#define RACE_RETRY_MODE_8_LABEL g_race_retry_mode_8_label
#define RACE_RETRY_DEFAULT_MODE_LABEL g_race_retry_default_mode_label
#endif
extern char RACE_RETRY_DEFAULT_OPTION_TEXT[], RACE_RETRY_MODE_7_LABEL[], RACE_RETRY_MODE_8_LABEL[], RACE_RETRY_DEFAULT_MODE_LABEL[];

extern void startMenuListOpen(void *);
extern void startMenuListClose(void *);
extern int handleMenuListInput(void *, void *);
extern void race_animate_preview_view(unsigned int, int);
extern RacePage g_race_shared_message_page;
extern RacePage g_race_late_menu_page;

/* Build the retry list and mode label, restoring the cursor on return and restricting options after a settings visit. */
void race_init_retry_menu_page(int keep)
{
    unsigned char *menu = (unsigned char *)g_race_tail_menu;
    short *item = *(short **)(menu + 456);
    char *name;
    int enabled, available;
    char *options;
    unsigned char *settings;
    char *state;

    item[10] = RACE_FADE_FRAMES * 4 / 3;
    item[11] = -1;
    item[12] = 0;
    slot_menu_init((char *)g_race_result_state + 1156, &g_race_notice, 0);
    state = (char *)g_race_result_state;
    *(short *)(state + 1156) = 176;
    *(short *)(state + 1158) = 410;
    if (!keep)
        g_race_result_settings_visited = 0;
    enabled = 0;
    options = g_race_retry_menu_links;
    options[4] = 0;
    options[36] = 0;
    available = menu[576] > 0;
    if (!g_race_result_settings_visited)
        enabled = available & 1;
    if (enabled) {
        options[4] = 1;
        options[36] = 1;
    }
    {
        char *label = RACE_RETRY_DEFAULT_OPTION_TEXT;
        *(char **)(options + 8) = label;
        if (menu[576])
            *(char **)(options + 8) = label - GT2_RETRY_OPTION_DELTA;
    }
    if (keep) {
        short *list = (short *)g_race_retry_menu_layout;
        int saved = list[3];
        initMenuList(list, race_result_menu_item_callback, 0);
        list[3] = saved;
    } else {
        initMenuList(g_race_retry_menu_layout, race_result_menu_item_callback, 0);
    }
    if (menu[577]) {
        char *panel = (char *)g_race_result_state + 544;
        panel[9] = 64;
        panel[8] = 1;
        *(short *)panel = 32727;
        *(short *)(panel + 2) = 9;
        *(void **)(panel + 4) = g_race_preview_icon_data;
        initArcadeRingGeometry(panel + 12, 0xa0000);
        race_init_preview_view((char *)g_race_result_state + 868, 200, 200);
    }
    settings = &g_race_block_base;
    settings += 0xbf7c;
    switch (settings[10]) {
    case 7: name = RACE_RETRY_MODE_7_LABEL; break;
    case 8: name = RACE_RETRY_MODE_8_LABEL; break;
    default: name = RACE_RETRY_DEFAULT_MODE_LABEL; break;
    }
    ((void (*)())race_init_centered_label_panel)((char *)g_race_result_state + 1088, name, menu + 532);
    *(short *)((char *)g_race_result_state + 1112) = 0;
    startTextSlotReveal((char *)g_race_result_state + 1116, -1);
}

/* Route retry actions to settings, messages, ranked records or the continuation page. Action 1 requests a slot choice unless event flag bit 3 bypasses it. */
int race_update_retry_menu_page(int active)
{
    TailMenu *menu = g_race_tail_menu;
    int result = 0, close = 0;
    struct Page { short pad[10], timer, offset, mode; };
    struct Page *page = *(struct Page **)((char *)menu + 456);
    TailPadInput *input = &menu->input;
    char *row;
    int choice, mode;

    if (page->timer > 0 && --page->timer == 0) {
        startMenuListOpen(g_race_retry_menu_layout);
        ((short *)g_race_retry_menu_layout)[14] = -1;
        page->offset = 0;
    }
    row = (char *)g_race_result_state + 1088;
    menu_advance_gauge_transition(row);
    updateTextSlotTimer(row + 28);
    if (((unsigned char *)menu)[577])
        race_animate_preview_view((unsigned)g_race_result_state + 868, *(int *)((char *)menu + 564));
    if (!active)
        input = 0;
    switch (page->mode) {
    case 1:
        handleMenuListInput(g_race_retry_menu_layout, 0);
        choice = slot_menu_update((char *)g_race_result_state + 1156, input);
        switch (choice) {
        case -3:
        case -2:
            break;
        case -1:
            play_menu_sfx(2);
            page->mode = 0;
            break;
        default: {
            unsigned char *settings = &g_race_block_base;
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
    case 0:
        slot_menu_update((char *)g_race_result_state + 1156, 0);
        choice = handleMenuListInput(g_race_retry_menu_layout, input);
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
            {
                struct Entry { char rowMode[5]; signed char mode; char tail[2]; };
                mode = ((struct Entry *)g_race_retry_menu_links)[choice].mode;
            }
            switch (mode) {
            case 1: {
                unsigned char *settings = &g_race_block_base;
                unsigned char *event = settings + 0xbf7c;
                if (!((*(unsigned *)(event + 1416) >> 3) & 1)) {
                    play_menu_sfx(1);
                    ((char *)g_race_result_state)[1281] = settings[31886] != 0;
                    slot_menu_open((char *)g_race_result_state + 1156);
                    page->mode = 1;
                    ((char *)menu)[124] = mode;
                    goto done;
                } else {
                    ((char *)menu)[124] = mode;
                    push_page__9QuickMenuP12BaseMenuPage(menu, g_race_champion_next_page);
                    result = 1;
                }
                break;
            }
            case -3:
                g_race_result_settings_visited = 1;
                push_page__9QuickMenuP12BaseMenuPage(g_race_tail_menu, &g_race_settings_menu_page);
                result = 1;
                break;
            case -2:
                push_page__9QuickMenuP12BaseMenuPage(menu, &g_race_shared_message_page);
                result = 1;
                break;
            case -4:
                push_page__9QuickMenuP12BaseMenuPage(menu, &g_race_late_menu_page);
                result = 1;
                break;
            default:
                ((char *)menu)[124] = mode;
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
        startMenuListClose(g_race_retry_menu_layout);
        row = (char *)g_race_result_state + 1088;
        *(short *)(row + 24) = ~*(short *)(row + 4);
        startTextSlotFadeOut(row + 28);
        page->offset = -1;
    }
    return result;
}

/* Draw the retry options and notice with the mode label and optional model preview. */
void race_draw_retry_menu_page(TailPage *page)
{
    extern void race_draw_centered_label_panel(void *, unsigned long *, int, int, int);
    extern void draw_ui_list(void *, unsigned long *);
    extern void ot_layer_set_clip(void *, void *);
    unsigned long *draw = page->draw;
    TailMenu *menu = quick_menu();
    KeyText *text = &menu->text;
    short *sub = *(short **)((char *)menu + 456);
    int show, has_panel;
    short rect[4];
    char *panels;

    slot_menu_draw((char *)g_race_result_state + 1156, draw, text);
    race_draw_centered_label_panel((char *)g_race_result_state + 1088, draw, 176, 104, (int)text);
    draw_ui_list(g_race_retry_menu_layout, draw);
    panels = (char *)menu;
    show = 0;
    has_panel = ((unsigned char *)menu)[577] > 0;
    if (sub[11] >= 0)
        show = has_panel & 1;
    if (show) {
        race_draw_model_preview((char *)g_race_result_state + 544, (char *)menu + 192, (char *)menu + 208, (char *)g_race_result_state + 868, 0);
    }
    rect[0] = 124;
    rect[1] = 160;
    rect[2] = 200;
    rect[3] = 200;
    ot_layer_set_clip(panels + 192, rect);
    ot_layer_set_clip(panels + 208, rect);
}

extern int g_race_result_color_black, g_race_result_color_olive, g_race_result_color_dark_gray, g_race_result_color_navy, g_race_result_color_blue;
static const char g_race_result_row_number_format[] = "%d.";
extern const char g_race_page_empty_text[];
extern const char g_race_gt_prize_key[];
extern int g_race_hundredths_unit_text;
extern void format_clamped_hundredths(char *, unsigned int);
extern int crt_strcat(char *, const char *);
extern int format_lap_record_time(char *, unsigned int);
extern int drawNumericTextRightAligned(void *, const char *, int, int, int, int, int, int);

/* Draw a ranked lap time or hundredths value with its labels, substituting the empty-record message for a value of -1. */
static void race_draw_ranked_record_row(unsigned long *draw, int index, int row, int label, int x, int y, int fade, int alternate)
{
    extern Vec3 g_race_font_body;
    struct MenuSliderTextContext { int font[3]; unsigned :21; unsigned flags:2; unsigned :9; void *draw; unsigned color; int pad; char mode; } storage, *text;
    char buf[64];
    struct Box { unsigned color; short x,y,w,h; } box;
    int value = ((int *)row)[1];
    int time = value;

    x += (128 - fade) * 2;
    initKeyText(&storage, 6);
    text = &storage;
    text->mode = 1;
    text->draw = draw;
    applyFontStyle(text, &g_race_font_body);
    text->flags = 1;
    text->color = menu_interpolate_color(&g_race_result_color_black, &g_race_result_color_olive, fade, 128);
    crt_sprintf_gtos_alias(buf, g_race_result_row_number_format, index + 1);
    drawTextWithFixedWidthDigits(text, buf, x - 2, y + 12, 1, -2, 0);
    if (~((int *)row)[1] == 0) {
        applyFontStyle(text, &g_race_font_medium);
        text->color = menu_interpolate_color(&g_race_result_color_black, &g_race_result_color_navy, fade, 128);
        drawSpacedTextCentered(text, g_race_empty_record_text, x + 112, y + 8, 1);
    } else {
        text->color = menu_interpolate_color(&g_race_result_color_black, &g_race_result_color_dark_gray, fade, 128);
        if (alternate) {
            format_clamped_hundredths(buf, value);
            crt_strcat(buf, &g_race_hundredths_unit_text);
            drawTextWithFixedWidthDigitsRightAligned(text, buf, x + 96, y + 12, 1, -3, 0);
        } else {
            format_lap_record_time(buf, time);
            drawNumericTextRightAligned(text, buf, x + 96, y + 12, 8, 7, 0, 0);
        }
        applyFontStyle(&storage, &g_race_font_medium);
        {
            struct MenuSliderTextContext *text2 = &storage;
            text2->color = menu_interpolate_color(&g_race_result_color_black, &g_race_result_color_navy, fade, 128);
            drawSpacedText(text2, (char *)row + 8, x + 112, y, 1);
            text2->color = menu_interpolate_color(&g_race_result_color_black, &g_race_result_color_navy, fade, 128);
            drawSpacedText(text2, label, x + 112, y + 18, 1);
        }
    }
    box.w = 400;
    box.h = 40;
    box.x = x + 200;
    box.y = y;
    box.color = menu_interpolate_color(&g_race_result_color_black, &g_race_result_color_blue, fade, 128);
    DrawRoundedEndBox(draw, &box, 24);
    gpu_alloc_draw_mode(draw, 0);
}

void call_late_menu(void)
{
    LatePageState *state = late_menu()->state;

    state->countdown = 0;
    state->mode = 0;
}

/* Advance the ranked-records fade and accept dismissal only after the input threshold, returning 2 to begin the exit transition. */
int race_update_late_menu_page(int active)
{
    LateMenu *menu = late_menu();
    LatePageState *state = menu->state;
    TailPadInput *input = &menu->input;
    int action = 0;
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
        state->mode = 1;
        action = 2;
    }
    return action;
}

/* Draw the eight ranked records for the current event type with staggered entry fades and a shared exit fade. */
void race_draw_late_menu_page(TailPage *page)
{
    extern int *LookupKeyedRowValues(void *, int);
    struct Row { int id; int recordData[4]; };
    struct Table { int count; struct Row rows[8]; };
    short *state = *(short **)((char *)g_race_tail_menu + 456);
    int alternate = 0;
    int frame = state[10];
    unsigned char *base = &g_race_block_base;
    unsigned char *setup = base + 0xbf7c;
    unsigned long *draw = page->draw;
    struct Table *table;
    int x, y, i;

    switch (setup[10]) {
    case 7:
        table = (struct Table *)(base + 14984);
        break;
    case 8:
        table = (struct Table *)(base + 15148);
        break;
    case 9:
    default: {
        unsigned char *data = &g_race_block_base;
        alternate = 1;
        table = (struct Table *)(data + 15312);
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
            struct Row *row = &table->rows[i];
            unsigned char *race = (unsigned char *)&g_race_context;
            int label = (int)LookupKeyedRowValues((void *)(((unsigned long)race + 0xc0397) & ~3), row->id);
            race_draw_ranked_record_row(draw, i, (int)row, label, x, y, fade, alternate);
        }
        x += 4;
        y += 44;
    }
}

/* Interpolate the prize-car preview into its final view while advancing the turntable angle by eight units per frame. */
static void race_animate_rotating_view_intro(void *view, int elapsedFrames)
{
    *(int *)((char *)view + 168) = 0xc0000;
    if (elapsedFrames < RACE_FADE_FRAMES * 15 / 2)
        *(int *)((char *)view + 168) = (elapsedFrames << 19) / (RACE_FADE_FRAMES * 15 / 2) + 0x40000;
    *(short *)((char *)view + 176) = -64;
    if (elapsedFrames < RACE_FADE_FRAMES * 15 / 2)
        *(short *)((char *)view + 176) = -((RACE_FADE_FRAMES * 15 / 2 - elapsedFrames) * 6 + 64);
    *(int *)((char *)view + 164) = 0x4ccc;
    *(unsigned short *)((char *)view + 174) = (*(unsigned short *)((char *)view + 174) + 8) & 0x3fff;
}

/* Start the prize-entry countdown, disable the preview and bind the message transition to the championship continuation page. */
void race_init_prize_entry_page(void)
{
    late_menu()->state->countdown = RACE_FADE_FRAMES * 4 / 3;
    g_race_result_state->active = 0;
    race_init_message_buffer_with_next_page((unsigned int)g_race_champion_next_page, (unsigned int)g_race_result_state + 1072);
}

extern RacePage g_gt_result_prize_page, g_gt_post_race_prize_page, g_gt_alternate_result_prize_page;

int gt_update_result_prize_entry_page(void)
{
    LateMenu *menu = late_menu();
    LatePageState *state = menu->state;
    int changed = 0;

    if (state->countdown > 0 && --state->countdown == 0) {
        push_page__9QuickMenuP12BaseMenuPage(menu, &g_gt_result_prize_page);
        changed = 1;
    }
    return changed;
}

int gt_update_post_race_prize_entry_page(void)
{
    LateMenu *menu = late_menu();
    LatePageState *state = menu->state;
    int changed = 0;

    if (state->countdown > 0 && --state->countdown == 0) {
        push_page__9QuickMenuP12BaseMenuPage(menu, &g_gt_post_race_prize_page);
        changed = 1;
    }
    return changed;
}

int gt_update_alternate_result_prize_entry_page(void)
{
    LateMenu *menu = late_menu();
    LatePageState *state = menu->state;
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

int disp_wait_vsync(int count);
unsigned next_seeded_random(unsigned *state);

extern void initMenuDialog(void *out, void *in);
extern int g_race_prize_tally_total;
extern RacePageLabel g_race_prize_auxiliary_label, g_race_prize_heading_label, g_race_prize_text_label;
extern RaceTextBox g_race_prize_text_box;
extern struct RaceNotice g_race_prize_notice;
extern struct RacePrompt g_race_prize_prompt;
extern char *g_race_results_rank_labels[];
extern int g_race_results_rank_colors[];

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
    race_init_value_panel(g_race_result_state->row1, &g_race_prize_auxiliary_label);
    initTextSlot(g_race_result_state->label, &g_race_prize_text_box, g_race_results_rank_labels[index]);
    *(int *)(20 + g_race_result_state->label) = g_race_results_rank_colors[index];
    race_init_value_panel(g_race_result_state->row2, &g_race_prize_heading_label);
    race_init_value_panel(g_race_result_state->row3, &g_race_prize_text_label);
    g_race_prize_bar_layout[12] = -1;
    slot_menu_init(g_race_result_state->item1, &g_race_prize_notice, 0);
    initMenuDialog(g_race_result_state->item2, &g_race_prize_prompt);
}

void gt_init_result_prize_page(void)
{
    extern void record_race_finish_position(void *, int), add_split_credits(void *, int);
    extern void adjust_clamped_eight_digit_total(void *, int), race_init_prize_result_state(int, int, int);
    unsigned char *base = &g_race_block_base;
    struct RacePrizeCreditSchedule { int overallPrizeCredits; int ids[6]; } *list = (struct RacePrizeCreditSchedule *)(0xbccc + base);
    signed char *position = (signed char *)base + 0xc508;
    int rank = *position;
    int index = rank - 1;
    int id = list->ids[index];
    void *record = base + 0xb8;
    void *garage = base + 0x3c74;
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
    extern void adjust_clamped_eight_digit_total(void *, int), race_init_prize_result_state(int, int, int);
    extern int append_ranking_table(void *, void *);
    extern void volume_read_file(int, void *), volume_read_entry_alt(int, void *);
    extern void *gpu_upload_tim_block_to_rect(void *, void *);
    extern void gpu_dma_sync(void);
    extern int processTextureRect(void *, void *, int);
    extern int encode_five_character_code(char *);
    extern int volume_find_pair_by_key(int);
    extern int relocate_car_model_and_set_texture_page(void *, int);
    extern int blend_masked_clut_256(void *, void *, int, int), transfer_texture_page_clut_bank(void *, int, int);
    struct RacePostRacePrizeList { int id, ids[6]; signed char count; char pad[3]; char entries[4][164]; };
    struct Result { char pad[0x580]; signed char flag; };
    struct Block { unsigned size; short x, y, w, h; } *block, *first;
    struct PrizeIcon { short kind, count; void *value; unsigned char flag, mode; } *icon;
    struct { short x, y, w, h; } rect;
    unsigned short palette[256];
    unsigned char *base = &g_race_block_base;
    struct RacePostRacePrizeList *list = (struct RacePostRacePrizeList *)(0xbccc + base);
    void *garage = base + 0x3c74;
    int id, value;
    int prize = 0;
    unsigned int offset, iconOffset;
    unsigned int *tim;
    unsigned short *entry;
    void *work;
    char *bank, *state;
    struct Result *result;
    int y;
    unsigned long context, mask, timAddr;

    value = list->id;
    id = value;
    adjust_clamped_eight_digit_total(garage, value);
    if (list->count)
        prize = append_ranking_table(garage, list->entries[race_vsync_random_below(list->count)]);
    result = (struct Result *)(base + 0xbf7c);
    if (result->flag)
        base[533] = 1;

    offset = 0xbb394 + 3;
    context = (unsigned long)&g_race_context;
    timAddr = context + offset;
    mask = ~3;
    tim = (void *)(timAddr & mask);
    volume_read_file(GT2_VOL_RESULT_TIM, tim);
    first = (struct Block *)(tim + 2);
    if ((tim[1] >> 3) & 1)
        block = (struct Block *)((char *)first + tim[2]);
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
    work = (void *)((context + iconOffset) & mask);
    volume_read_entry_alt(entry[2], work);
    volume_read_entry_alt(entry[2] + 1, tim);
    relocate_car_model_and_set_texture_page(work, 25);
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
    icon = (struct PrizeIcon *)(state + 528);
    icon->mode = 32;
    icon->flag = 0;
    icon->kind = 0x6028;
    icon->count = 26;
    icon->value = work;
    initArcadeRingGeometry(state + 540, 0xa0000);
    race_init_preview_view(g_race_result_state->detail, 352, 480);
    g_race_result_state->detail[212] = 0;
    race_init_prize_result_state(0, id, prize);
    g_race_result_state->ready = 1;
    g_race_result_state->active = 1;
    g_race_result_state->phase = -GT2_TITLE_BLINK_PERIOD;
    value = 9;
    call_cd_stream_play_track(value);
}

struct RacePrizeEntry { unsigned char data[164]; };
struct RacePrizeList {
    int overallPrizeCredits;
    int ids[6];
    signed char count;
    unsigned char pad[3];
    struct RacePrizeEntry entries[4];
};
struct RacePrizeRecordSelector { char pad[0x57c]; short value; };
extern void record_race_finish_position(void *, int), add_split_credits(void *, int), update_best_record_nibble(void *, int, int);
extern void adjust_clamped_eight_digit_total(void *, int);
extern int append_ranking_table(void *, struct RacePrizeEntry *);
extern void race_init_prize_result_state(int, int, int), call_cd_stream_play_track(int);

/* Record the finish and award rank-based credits, selecting a bonus garage entry only for first place. */
void gt_init_alternate_result_prize_page(void)
{
    unsigned char *base = &g_race_block_base;
    struct RacePrizeList *list = (struct RacePrizeList *)(0xbccc + base);
    signed char *position = (signed char *)base + 0xc508;
    int rank = *position;
    int index = rank - 1;
    int id = list->ids[index];
    void *record = base + 0xb8;
    void *garage;
    struct RacePrizeRecordSelector *result;
    int prize = 0;
    record_race_finish_position(record, rank);
    add_split_credits(record, id);
    result = (struct RacePrizeRecordSelector *)(base + 0xbf7c);
    update_best_record_nibble(record, result->value, rank);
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

typedef struct {
    char pad[4];
    unsigned short base;
    char pad_6[18];
    short shown;
    char pad_1a[2];
    char label[48];
    short fade;
    char pad_4e[2];
} RacePrizeValueRow;

extern RacePage g_race_champion_next_page[];
extern void startTextSlotFadeOut(void *arg);
extern void updateTextSlotTimer(void *);
extern void race_animate_rotating_view_intro(void *, int);
extern void slot_menu_open(void *arg);
extern void openMenuDialog(void *);
extern void slot_menu_begin_close(void *);
extern void startMenuDialogClose(void *);
extern int slot_menu_update(void *, TailPadInput *);
extern int updateMenuDialog(void *, TailPadInput *);

/* Reset the prize row's gauge and fade, start its text reveal and play the menu cue. */
static inline void race_start_prize_row_reveal(RacePrizeValueRow *row)
{
    row->shown = 0;
    startTextSlotReveal(row->label, -1);
    row->fade = 0;
    play_menu_sfx(1);
}

/* Open the prize confirmation slot menu and set its initial selection flag. */
static inline void race_open_prize_slot_menu(int flag)
{
    slot_menu_open(g_race_result_state->item1);
    g_race_result_state->item1[125] = flag;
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
        race_start_prize_row_reveal((RacePrizeValueRow *)st->row1);
        break;
    case RACE_FADE_FRAMES * 5:
        startTextSlotReveal(st->label, -1);
        play_menu_sfx(1);
        break;
    case RACE_FADE_FRAMES * 6:
        race_start_prize_row_reveal((RacePrizeValueRow *)st->row2);
        break;
    case RACE_FADE_FRAMES * 7:
    case RACE_FADE_FRAMES * 9:
        play_menu_sfx(1);
        break;
    case RACE_FADE_FRAMES * 8:
        race_start_prize_row_reveal((RacePrizeValueRow *)st->row3);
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
            openMenuDialog(g_race_result_state->item2);
        }
        phase++;
        break;
    }
    g_race_result_state->phase = phase;
    race_update_value_panel(g_race_result_state->row1);
    updateTextSlotTimer(g_race_result_state->label);
    race_update_value_panel(g_race_result_state->row2);
    race_update_value_panel(g_race_result_state->row3);
    menu_advance_gauge_transition(g_race_prize_bar_layout);
    g_race_result_state->fade[0] = phase - RACE_FADE_FRAMES * 7;
    g_race_result_state->fade[1] = phase - RACE_FADE_FRAMES * 9;
    if (g_race_result_state->done)
        g_race_result_state->fade[0] = g_race_result_state->fade[1] = -1;
    if (g_race_result_state->active && g_race_result_state->timer >= 0) {
        if (++g_race_result_state->timer > RACE_FADE_FRAMES * 2) {
            if (g_race_result_state->timer > RACE_FADE_FRAMES * 12)
                g_race_result_state->timer = RACE_FADE_FRAMES * 12;
            race_animate_rotating_view_intro(g_race_result_state->detail, g_race_result_state->timer - RACE_FADE_FRAMES * 2);
        }
    }
    page = g_race_champion_next_page;
    locked = phase < RACE_FADE_FRAMES * 17 + RACE_FADE_FRAMES / 6;
    locked |= active ^ 1;
    if (locked)
        in = 0;
    if (g_race_result_state->ready) {
        choice = slot_menu_update(g_race_result_state->item1, in);
    } else {
        choice = updateMenuDialog(g_race_result_state->item2, in);
        if (choice != -1) {
            if (choice > -1) {
                if (!choice)
                    choice = 1;
            }
        }
    }
    switch (choice) {
    case -1:
        play_menu_sfx(0);
        break;
    case 0:
        page = (char *)&g_race_shared_record_page;
    case 1:
        g_race_result_state->done = 1;
        play_menu_sfx(3);
        {
            RacePrizeValueRow *row = (RacePrizeValueRow *)g_race_result_state->row1;
            row->shown = ~row->base;
            startTextSlotFadeOut(g_race_result_state->row1 + 28);
            row->fade = 1 - RACE_FADE_FRAMES * 3 / 2;
        }
        startTextSlotFadeOut(g_race_result_state->label);
        {
            RacePrizeValueRow *row = (RacePrizeValueRow *)g_race_result_state->row2;
            row->shown = ~row->base;
            startTextSlotFadeOut(g_race_result_state->row2 + 28);
            row->fade = 1 - RACE_FADE_FRAMES * 3 / 2;
        }
        {
            RacePrizeValueRow *row = (RacePrizeValueRow *)g_race_result_state->row3;
            row->shown = ~row->base;
            startTextSlotFadeOut(g_race_result_state->row3 + 28);
            row->fade = 1 - RACE_FADE_FRAMES * 3 / 2;
        }
        if (g_race_result_state->extra) {
            RacePrizeValueRow *row = (RacePrizeValueRow *)g_race_prize_bar_layout;
            row->shown = ~row->base;
        }
        if (g_race_result_state->ready)
            slot_menu_begin_close(g_race_result_state->item1);
        else
            startMenuDialogClose(g_race_result_state->item2);
        g_race_result_state->timer = -1;
        ((char *)menu)[124] = 2;
        push_page__9QuickMenuP12BaseMenuPage(menu, page);
        pushed = 1;
        break;
    }
    return pushed;
}
