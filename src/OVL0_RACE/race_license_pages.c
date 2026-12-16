/*
 * License-test pre-run briefing, demo/replay controls, and retry menu pages.
 */
#include "race_late_internal.h"
#include "race_result_state.h"

static void race_late_menu_noop(void)
{
}

/* Returns the volume directory index for the selected license group and test. */
static unsigned int race_get_license_test_archive_entry(unsigned int licenseGroup, int testIndex, unsigned int volumeLookupArg3, unsigned int volumeLookupArg4)
{
    unsigned int archiveEntryIndex;

    archiveEntryIndex = get_license_test_volume_index(licenseGroup, testIndex, volumeLookupArg3, volumeLookupArg4);
    return archiveEntryIndex;
}

/* Stops CD streaming and starts the delay before loading the selected test. */
static void race_license_test_load_init(void)
{
    late_menu()->state->countdown = RACE_FADE_FRAMES * 5 / 3;
    call_cd_stream_stop();
}

/* After the countdown, configure a changed test and load its archive entry while preserving the shared work buffer. Return 4 when loading completes. */
static int race_license_test_load_update(void)
{
    extern const char *g_license_test_key_formats[];
    extern int g_license_prize_texture_buffer;
    extern struct RaceSessionConfig *race_configure_license_test_session(const char *);
#if !GT2_COMPRESSED_LICENSE_FILES
    extern void volume_read_entry(int, void *);
#else
    extern void volume_read_entry_alt(int, void *);
#endif
    extern void copy_second_replay_slot_to_first_player_record(void *);
    extern int crt_memcpy(void *, const void *, unsigned int);

    char text[16];
    int result = 0;
    int value = g_race_result_state->value;
    unsigned char *base = &g_race_block_base;
    unsigned char *setup = base + 0xbf7c;

    LateMenu *menu = (LateMenu *)quick_menu();
    if (--menu->state->countdown < 0) {
        void *work = (void *)(((unsigned long)base + 0x10bd8) & ~3);

        menu->flag_240 = 0;
        crt_memcpy(g_license_prize_texture_buffer, work, 4080);
        if (setup[12] != value) {
            unsigned char *ctx = (unsigned char *)&g_race_context;
            char *buf = text;

            ctx[0x11d700] = 0;
            ctx[0x11d701] = 0;
            crt_sprintf_gtos_alias(buf, g_license_test_key_formats[setup[11]], g_race_result_state->value);
            race_configure_license_test_session(buf);
        }
#if !GT2_COMPRESSED_LICENSE_FILES
        volume_read_entry(((unsigned int (*)())race_get_license_test_archive_entry)(setup[11], value), setup);
#else
        volume_read_entry_alt(((unsigned int (*)())race_get_license_test_archive_entry)(setup[11], value), setup);
#endif
        copy_second_replay_slot_to_first_player_record(setup);
        crt_memcpy(work, g_license_prize_texture_buffer, 4080);
        menu->choice = 0;
        result = 4;
    }
    return result;
}

static void race_license_menu_noop(void)
{
}

/* Binds the name editor to the race name buffer with an eleven-character limit. */
static void race_init_license_name_entry_page(void)
{
    LateNameField *field;
    char *base;

    late_menu()->state->countdown = RACE_FADE_FRAMES * 2;
    initMenuChoiceList((unsigned int)g_race_result_state + 384, g_race_name_input_layout);
    field = (LateNameField *)((char *)g_race_result_state + 384);
    base = (char *)&g_race_block_base;
    field->text = base + 0x7c8f;
    field->length = 11;
    field->scale = 256;
}

extern void insert_named_rank_entry(void *, void *, void *);
extern RacePage g_license_result_menu_page[], g_license_prize_notice_page[];

struct RaceRecordSelectionSetup {
    unsigned char pad_00[11];
    unsigned char field_0b;
    unsigned char field_0c;
};

/* Open the keyboard after the entrance delay and insert the confirmed name into the selected test's ranking table before advancing. */
static int race_update_license_name_entry_page(void)
{
    LateMenu *menu = late_menu();
    LatePageState *state = menu->state;
    TailPadInput *input = &menu->input;
    int changed = 0;

    if (state->countdown > 0 && --state->countdown == 0) {
        LateNameField *field;
        openTextEntryKeyboard((char *)g_race_result_state + 384);
        field = (LateNameField *)(384 + (char *)g_race_result_state);
        field->textLength = strlen(field->text);
    }
    switch (handleMenuChoiceListInput((char *)g_race_result_state + 384, input)) {
    case -2:
        break;
    case -1:
        play_menu_sfx(0);
        break;
    case 0:
        {
            char *base = (char *)&g_race_block_base;
            struct RaceRecordSelectionSetup *setup = (struct RaceRecordSelectionSetup *)((unsigned char *)(base + 0xbf7c));
            unsigned char *st;
            void *page;

            insert_named_rank_entry(base + 5144 + setup->field_0b * 1640 + setup->field_0c * 164,
                          base + 0xc5b0, base + 0x7c8f);
            closeTextEntryKeyboard((char *)g_race_result_state + 384);
            st = (unsigned char *)g_race_result_state;
            page = g_license_result_menu_page;
            if (st[44] | st[0])
                page = g_license_prize_notice_page;
            push_page__9QuickMenuP12BaseMenuPage(late_menu(), page);
            changed = 1;
            play_menu_sfx(3);
        }
        break;
    }
    return changed;
}

extern int g_license_prize_texture_buffer;
extern RaceTextBox g_license_prize_group_text_box[], g_license_prize_gauge_caption_box[];
extern struct RaceNotice g_license_prize_slot_notice[1];
extern char g_race_prize_gauge_caption[];
extern char * g_license_prize_group_texts[6];
extern int initTextSlot(void *, void *, char *);
extern void slot_menu_init(void *, void *, int);

/* Draws the record name editor using the page hook's transition context. */
static unsigned int race_draw_license_name_entry_page(struct RaceLateHookContext *hookContext, unsigned int unusedHookValue, unsigned int transitionDetailArg3, unsigned int transitionDetailArg4)
{
    unsigned int value = hookContext->field_08;

    return drawTransitionScreenDetail((char *)g_race_result_state + 384, value, transitionDetailArg3, transitionDetailArg4);
}

/* Updates the prize preview zoom and offset during its entrance and advances the wrapped rotation. */
static void race_animate_license_prize_model(unsigned int previewStateAddress, int animationFrame)
{
    *(int *)(void *)(previewStateAddress + 168) = 0xc0000;
    if (animationFrame < GT2_RESULT_ZOOM_FRAMES)
        *(int *)(void *)(previewStateAddress + 168) = (animationFrame << 19) / GT2_RESULT_ZOOM_FRAMES + 0x40000;
    *(short *)(void *)(previewStateAddress + 176) = 0;
    if (animationFrame < GT2_RESULT_ZOOM_FRAMES)
        *(short *)(void *)(previewStateAddress + 176) = (GT2_RESULT_ZOOM_FRAMES - animationFrame) * -6;
    *(int *)(void *)(previewStateAddress + 164) = 0;
    *(short *)(void *)(previewStateAddress + 172) = -32;
    *(unsigned short *)(void *)(previewStateAddress + 174) = (*(unsigned short *)(void *)(previewStateAddress + 174) + GT2_RESULT_ROTATION_START - animationFrame) & 0x3fff;
}

/* Prepares the prize captions, choice notice and model preview for the result sequence. */
static void race_init_license_prize_page(void)
{
    struct Page {
        signed char flag;
        char pad[1671];
        int active;
        short timer;
    } *page;
    LateMenu *menu = late_menu();
    char *base = (char *)&g_race_block_base;
    struct RaceRecordSelectionSetup *setup =
        (struct RaceRecordSelectionSetup *)(base + 0xbf7c);
    LatePageState *state = menu->state;
    LatePageState *page_state = state;
    int index = setup->field_0b;

    state->countdown = 0;
    if (!*(signed char *)g_race_result_state)
        state->countdown = RACE_FADE_FRAMES * 5;
    page_state->mode = 0;
    race_init_message_buffer_with_next_page((unsigned int)g_license_result_menu_page, g_license_prize_texture_buffer);
    initTextSlot((char *)g_race_result_state + 4, g_license_prize_group_text_box, g_license_prize_group_texts[index]);
    initTextSlot((char *)g_race_result_state + 48, g_license_prize_gauge_caption_box, g_race_prize_gauge_caption);
    slot_menu_init((char *)g_race_result_state + 88, g_license_prize_slot_notice, 0);
    page = (struct Page *)g_race_result_state;
    page->active = 1;
    page->timer = 0;
}

extern void updateTextSlotTimer(void *);
extern void startTextSlotReveal(void *, int);
extern void startTextSlotFadeOut(void *arg);
extern void slot_menu_open(void *arg);
extern void slot_menu_begin_close(void *);
extern int slot_menu_update(void *, TailPadInput *);

/* Sequence the prize captions and model preview, then accept the notice choice and close the presentation before changing pages. */
static int race_update_license_prize_page(int active)
{
    LateMenu *menu = late_menu();
    LatePageState *state = menu->state;
    TailPadInput *in = &menu->input;
    int pushed = 0;
    int phase, locked;
    char *page;
    struct RaceResultState *p;

    updateTextSlotTimer((char *)g_race_result_state + 4);
    updateTextSlotTimer((char *)g_race_result_state + 48);
    p = (struct RaceResultState *)g_race_result_state;
    if (p->active && p->timer >= 0) {
        if (++p->timer > RACE_FADE_FRAMES * 2) {
            if (p->timer > RACE_FADE_FRAMES * 12)
                p->timer = RACE_FADE_FRAMES * 12;
            race_animate_license_prize_model((unsigned int)g_race_result_state + 2004, ((struct RaceResultState *)g_race_result_state)->timer - RACE_FADE_FRAMES * 2);
        }
    }
    phase = state->countdown;
    if (!state->mode)
        phase++;
    switch (phase) {
    case RACE_FADE_FRAMES * 5:
        if (*(char *)g_race_result_state) {
            play_menu_sfx(3);
            startTextSlotReveal((char *)g_race_result_state + 4, -1);
        }
        break;
    case RACE_FADE_FRAMES * 10:
        if (((char *)g_race_result_state)[44]) {
            play_menu_sfx(3);
            startTextSlotReveal((char *)g_race_result_state + 48, -1);
        }
        break;
    case RACE_FADE_FRAMES * 15:
        state->mode = 1;
        slot_menu_open((char *)g_race_result_state + 88);
        ((char *)g_race_result_state)[213] = 1;
        phase++;
        break;
    }
    state->countdown = phase;
    page = g_license_result_menu_page;
    locked = phase < RACE_FADE_FRAMES * 15;
    locked |= active ^ 1;
    if (locked)
        in = 0;
    switch (slot_menu_update((char *)g_race_result_state + 88, in)) {
    case -1:
        play_menu_sfx(0);
        break;
    case 0:
        page = (char *)&g_race_shared_record_page;
    case 1:
        play_menu_sfx(3);
        if (*(char *)g_race_result_state)
            startTextSlotFadeOut((char *)g_race_result_state + 4);
        if (((char *)g_race_result_state)[44])
            startTextSlotFadeOut((char *)g_race_result_state + 48);
        slot_menu_begin_close((char *)g_race_result_state + 88);
        ((struct RaceResultState *)g_race_result_state)->timer = -1;
        push_page__9QuickMenuP12BaseMenuPage((TailMenu *)menu, page);
        pushed = 1;
        break;
    }
    return pushed;
}

extern void slot_menu_draw(void *, void *, KeyText *);
extern void drawTextSlot(void *, void *, int, int, void *);
/* Draws the prize notice and captions, adding the model preview once its opening delay expires. */
static void race_draw_license_prize_page(TailPage *page)
{
    struct RaceResultState *p;
    unsigned long *draw = page->draw;
    char *menu = (char *)g_race_tail_menu;
    KeyText *text = (KeyText *)(menu + 532);
    slot_menu_draw((char *)g_race_result_state + 88, draw, text);
    drawTextSlot((char *)g_race_result_state + 4, draw, 176, 200, text);
    drawTextSlot((char *)g_race_result_state + 48, draw, 176, 300, text);
    p = (struct RaceResultState *)g_race_result_state;
    if (p->active && p->timer >= RACE_FADE_FRAMES * 2)
        race_draw_model_preview((char *)p + 1680, menu + 192, menu + 208, (char *)p + 2004, 1);
}

struct RaceChoice { char *text; signed char result, action; };
extern struct RaceChoice g_license_menu_choices[];
extern RacePageLabel g_license_upper_value_panel_label[], g_license_lower_value_panel_label[];
extern short g_license_choice_list[26];
extern int g_license_instruction_panel_template[7];
extern void race_prepare_license_test_text(unsigned int group, int item);

/* Prepares the selected test briefing and panels, initializing the choice list only on fresh entry. */
static void race_init_license_test_menu_page(int mode)
{
    struct Panel { int data[6]; short inverse, pad; };
    unsigned char *menu = (unsigned char *)g_race_tail_menu;
    short *timer = *(short **)(menu + 456);
    unsigned char *settings;
    struct State {
        char pad[236];
        short x, y;
        char gap[968];
        short item, spare;
        struct Panel panel;
        char gap2[40];
        struct Panel panel2;
        short timer;
    };
    int item;

    timer[10] = RACE_FADE_FRAMES;
    timer[13] = 0;
    g_license_menu_choices[1].result = 0;
    g_license_menu_choices[4].result = 0;
    if (menu[576]) {
        g_license_menu_choices[1].result = 1;
        g_license_menu_choices[4].result = 1;
    }
    if (!mode) {
        initMenuList(g_license_choice_list, race_license_choice_handler, 0);
        g_license_choice_list[3] = 2;
    }
    race_init_value_panel((char *)g_race_result_state + 1048, g_license_upper_value_panel_label);
    race_init_value_panel((char *)g_race_result_state + 1128, g_license_lower_value_panel_label);
    settings = &g_race_block_base;
    settings += 0xbf7c;
    item = ((struct State *)g_race_result_state)->item = settings[12];
    race_prepare_license_test_text(settings[11], item);
    ((struct State *)g_race_result_state)->timer = RACE_FADE_FRAMES * 2 / 3;
    slot_menu_init((char *)g_race_result_state + 236, &g_race_notice, 0);
    ((struct State *)g_race_result_state)->x = 176;
    ((struct State *)g_race_result_state)->y = 410;
    ((struct State *)g_race_result_state)->panel = *(struct Panel *)g_license_main_panel_template;
    ((struct State *)g_race_result_state)->panel.inverse = 0;
    ((struct State *)g_race_result_state)->panel2 = *(struct Panel *)g_license_instruction_panel_template;
    ((struct State *)g_race_result_state)->panel2.inverse = 0;
}

extern void startMenuListOpen(void *);
extern void startMenuListClose(void *);
extern void menu_advance_gauge_transition(void *);
extern int handleMenuListInput(void *, void *);
extern void setMenuListCursor(void *, int);
extern unsigned char g_license_notice_default_choice;
extern RacePage g_license_action_transition_page[], g_license_test_load_page[], g_license_records_page[];

/* Steps license-test briefing animations, cursor navigation across test slots,
 * and modal confirmation prompts for launching, demos, or leaving the test. */
static int race_update_license_test_menu_page(int active)
{
    extern RacePage g_race_shared_message_page;
    struct Row { short recordData[2], height, rest[9], offset, gap[1], text[24], end, extra; };
    struct State { char pad[1048]; struct Row row[2]; short item, gap; short panel[34], panel2[14], timer; };
    int close = 0;
    int result = 0;
    TailMenu *menu = g_race_tail_menu;
    short *page = *(short **)((char *)menu + 456);
    TailPadInput *input = &menu->input;
    int group = get_race_setup_block()[11];
    struct Entry { int text; signed char enabled, action; };
    struct Entry *entries;
    short *panel;
    int choice, buttons;

    if (++page[11] > GT2_TITLE_BLINK_PERIOD)
        page[11] = 0;
    page[12] = active;
    if (page[10] > 0 && --page[10] == 0) {
        startMenuListOpen(g_license_choice_list);
        g_license_choice_list[14] = -1;
        {
            struct Row *row = &((struct State *)g_race_result_state)->row[0];
            row->offset = 0;
            startTextSlotReveal(row->text, -1);
            row->end = 0;
        }
        {
            struct Row *row = &((struct State *)g_race_result_state)->row[1];
            row->offset = 0;
            startTextSlotReveal(row->text, -1);
            row->end = 0;
        }
    }
    if (((struct State *)g_race_result_state)->timer > 0)
        ((struct State *)g_race_result_state)->timer--;
    menu_advance_gauge_transition(((struct State *)g_race_result_state)->panel);
    menu_advance_gauge_transition(((struct State *)g_race_result_state)->panel2);
    race_update_value_panel(&((struct State *)g_race_result_state)->row[0]);
    race_update_value_panel(&((struct State *)g_race_result_state)->row[1]);
    if (!active)
        input = 0;
    switch (page[13]) {
    case 1:
        handleMenuListInput(g_license_choice_list, 0);
        choice = slot_menu_update((char *)g_race_result_state + 236, input);
        switch (choice) {
        case -3:
        case -2:
            break;
        case -1:
            play_menu_sfx(2);
            page[13] = 0;
            break;
        default:
            {
                unsigned char *base = &g_race_block_base;
                unsigned char *config = base + 0xbfd8;
                config[143] = choice;
                base[31886] = choice;
            }
            play_menu_sfx(3);
            close = 1;
            page[12] = 0;
            menu->pad[124] = 1;
            push_page__9QuickMenuP12BaseMenuPage(menu, g_license_action_transition_page);
            result = 1;
        }
        break;
    default:
        slot_menu_update((char *)g_race_result_state + 236, 0);
        choice = handleMenuListInput(g_license_choice_list, input);
        switch (choice) {
        case -3:
            play_menu_sfx(6);
            break;
        case -2:
            if ((g_license_choice_list[3] == 0) & (input != 0)) {
                buttons = input[0].buttons | input[1].buttons;
                if (buttons & 4) {
                    play_menu_sfx(5);
                    if (--((struct State *)g_race_result_state)->item < 0)
                        ((struct State *)g_race_result_state)->item = 9;
                    ((struct State *)g_race_result_state)->timer = RACE_FADE_FRAMES * 2 / 3;
                    race_prepare_license_test_text(group, ((struct State *)g_race_result_state)->item);
                }
                if (buttons & 8) {
                    play_menu_sfx(5);
                    if (++((struct State *)g_race_result_state)->item >= 10)
                        ((struct State *)g_race_result_state)->item = 0;
                    ((struct State *)g_race_result_state)->timer = RACE_FADE_FRAMES * 2 / 3;
                    race_prepare_license_test_text(group, ((struct State *)g_race_result_state)->item);
                }
            }
            break;
        case -4:
        case -1:
            play_menu_sfx(0);
            break;
        default:
            if (choice == 0) {
                play_menu_sfx(1);
                setMenuListCursor(g_license_choice_list, 2);
            } else if (choice == 2) {
                play_menu_sfx(1);
                ((char *)g_race_result_state)[361] = g_license_notice_default_choice != 0;
                slot_menu_open((char *)g_race_result_state + 236);
                page[13] = 1;
            } else {
                play_menu_sfx(3);
                close = 1;
                entries = (struct Entry *)g_license_menu_choices;
                switch (entries[choice].action) {
                case -4:
                    page[12] = 0;
                    push_page__9QuickMenuP12BaseMenuPage(menu, g_license_records_page);
                    result = 1;
                    break;
                case -2:
                    page[12] = 0;
                    push_page__9QuickMenuP12BaseMenuPage(menu, &g_race_shared_message_page);
                    result = 1;
                    race_init_message_buffer(g_license_prize_texture_buffer);
                    break;
                case -5:
                    page[12] = 0;
                    push_page__9QuickMenuP12BaseMenuPage(menu, g_license_test_load_page);
                    result = 1;
                    break;
                default:
                    page[12] = 0;
                    {
                        int action = ((struct Entry *)g_license_menu_choices)[choice].action;
                        menu->pad[124] = action;
                    }
                    push_page__9QuickMenuP12BaseMenuPage(menu, g_license_action_transition_page);
                    result = 1;
                }
            }
        }
    }
    if (close) {
        startMenuListClose(g_license_choice_list);
        panel = ((struct State *)g_race_result_state)->panel;
        panel[12] = ~panel[2];
        panel = ((struct State *)g_race_result_state)->panel2;
        panel[12] = ~panel[2];
        {
            struct Row *row = &((struct State *)g_race_result_state)->row[0];
            row->offset = ~row->height;
            startTextSlotFadeOut(row->text);
            row->end = GT2_EXIT_DELAY_FRAMES;
        }
        {
            struct Row *row = &((struct State *)g_race_result_state)->row[1];
            row->offset = ~row->height;
            startTextSlotFadeOut(row->text);
            row->end = GT2_EXIT_DELAY_FRAMES;
        }
    }
    return result;
}

extern int g_license_fade_base_color, g_license_instruction_rule_color;

/* Adds a one-pixel horizontal divider at the requested height using the briefing fade level. */
static void race_draw_license_instruction_rule(unsigned long *draw, int y, int fade)
{
    unsigned int color = menu_interpolate_color((unsigned char *)&g_license_fade_base_color, (unsigned char *)&g_license_instruction_rule_color, fade, 128);
    struct MapRect *line = menu_alloc_clip(draw, color);

    line->x = 126;
    line->y = y;
    line->w = 352;
    line->h = 1;
}

/* Draws the license-test briefing header, target medal times, car preview
 * specs, instruction text, and rank strip into the page ordering table. */
static void race_draw_license_test_menu_page(TailPage *page)
{
    extern int g_license_header_rule_base_color, g_license_header_rule_color, g_license_instruction_color;
    extern char g_license_selection_header_text[];
    extern int menu_get_gauge_transition_level(void *);
    extern int drawSpacedTextRightAligned(void *, const char *, int, int, int);
    extern void menu_draw_transition_gauge(void *, void *, int, int);
    extern void race_draw_license_title_glyphs(unsigned, unsigned, unsigned, unsigned);
    extern void race_draw_license_title_text(void *, int, int, int);
    extern void draw_ui_list(void *, unsigned long *);
    extern void race_draw_value_panel(void *, unsigned int *, int, int, void *);
    extern void race_load_license_test_info(void *, unsigned int, int);
    extern unsigned int race_draw_license_car_and_targets(unsigned int, void *, int, int, int, int);
    extern void race_draw_license_rank_strip(unsigned int, int, int, unsigned int, int, int);
    extern void race_draw_license_test_number(unsigned long *, int, int, int, int, int, int);
    extern void race_draw_license_instruction_glyphs(void *, int, int, int);
    extern void race_draw_license_instruction_text(void *, int, int, int);
    struct MenuSliderTextContext {
        int font[3];
        unsigned :21;
        unsigned flags:2;
        unsigned :9;
        void *draw;
        unsigned color;
        int pad;
        char mode;
    };
    struct State {
        char pad[1048];
        char row[2][80];
        short selected, gap;
        short panel[34];
        struct {
            short pad[4];
            unsigned color1;
            unsigned color2;
            short rest[6];
        } panel2;
        short timer;
    };
    unsigned char *base = &g_race_block_base;
    unsigned char *setup = base + 0xbf7c;
    unsigned long *draw = page->draw;
    int group = setup[11];
    char *menu_base = (char *)g_race_tail_menu;
    short *menu = *(short **)(menu_base + 456);
    void *context = (struct MenuSliderTextContext *)(menu_base + 532);
    KeyText *rowText;
    int dimmed = (menu[13] == 1);
    int fade;
    int selected;
    struct MapRect *rect;
    char buf[112];
    short *item;
    struct State *state;

    slot_menu_draw((char *)g_race_result_state + 236, draw, context);
    fade = menu_get_gauge_transition_level(((struct State *)g_race_result_state)->panel);
    {
        int one = 1;
        initKeyText(context, 6);
        ((struct MenuSliderTextContext *)context)->mode = one;
        ((struct MenuSliderTextContext *)context)->draw = draw;
        ((struct MenuSliderTextContext *)context)->flags = 1;
        applyFontStyle(context, &g_race_font_medium);
        ((struct MenuSliderTextContext *)context)->color = menu_interpolate_color(&g_license_fade_base_color, &g_license_instruction_color, fade, 128);
        drawSpacedTextRightAligned(context, g_license_selection_header_text, 340, 56, one);
    }
    rect = menu_alloc_clip(draw, menu_interpolate_color(&g_license_header_rule_base_color, &g_license_header_rule_color, fade, 128));
    rect->y = 56;
    rect->w = 352;
    rect->x = 0;
    rect->h = 2;
    rowText = context;
    if (menu[12]) {
        context = draw;
        race_draw_license_title_glyphs((unsigned)context, 108, 82, fade);
#if GT2_HAS_LICENSE_INSTRUCTION_TEXT
        race_draw_license_title_text(context, 94, 104, 128);
#endif
    }
    menu_draw_transition_gauge(((struct State *)g_race_result_state)->panel, draw + 2, 0, 80);
    gpu_alloc_draw_mode(draw + 2, 544);
    item = g_license_choice_list;
    draw_ui_list(item, draw);
    race_draw_value_panel(((struct State *)g_race_result_state)->row[0], (unsigned int *)draw, 120, 158, rowText);
    race_draw_value_panel(((struct State *)g_race_result_state)->row[1], (unsigned int *)draw, 120, 236, rowText);
    fade = 128 - ((((struct State *)g_race_result_state)->timer << 7) / (RACE_FADE_FRAMES * 2 / 3));
    if (fade < 0)
        fade = 0;
    fade = (fade * menu_get_gauge_transition_level(((struct State *)g_race_result_state)->panel)) >> 7;
    race_load_license_test_info(buf, group, ((struct State *)g_race_result_state)->selected);
    selected = ((struct State *)g_race_result_state)->selected;
    race_draw_license_car_and_targets((unsigned int)draw, buf, 120, fade, group, selected);
    fade = menu_get_gauge_transition_level(((struct State *)g_race_result_state)->panel);
    race_draw_license_instruction_rule(draw, 192, fade);
    race_draw_license_instruction_rule(draw, 214, fade);
    race_draw_license_instruction_rule(draw, 270, fade);
    race_draw_license_instruction_rule(draw, 292, fade);
    selected = ((struct State *)g_race_result_state)->selected;
    race_draw_license_rank_strip((unsigned int)draw, 120, 114, fade, group, selected);
    {
        int open = item[19] >= 0;
        int closing = item[19] < -1;
        if (open | closing) {
            int anim = -1;
            if (!item[3])
                anim = menu[11];
            race_draw_license_test_number(draw, 20, 108, setup[11], ((struct State *)g_race_result_state)->selected,
                          (item[18] << 7) / item[10], anim);
        }
    }
    state = (struct State *)g_race_result_state;
    state->panel2.color1 = 0x5a4a3e;
    state->panel2.color2 = 0x3e362a;
    if (dimmed) {
        fade /= 3;
        state->panel2.color1 = 0x26201a;
        state->panel2.color2 = 0x1a150f;
    }
    draw++;
    if (menu[12]) {
        race_draw_license_instruction_glyphs(draw, 15, 310, fade);
#if GT2_HAS_LICENSE_INSTRUCTION_TEXT
        race_draw_license_instruction_text(draw, 15, 326, fade);
#endif
    }
    menu_draw_transition_gauge(&((struct State *)g_race_result_state)->panel2, draw, 0, 300);
    gpu_alloc_draw_mode(draw, 544);
}

extern int g_license_split_row_number_color, g_license_split_row_label_color;
extern int drawSpacedTextRightAligned(void *, const char *, int, int, int);
extern void DrawRoundedEndBox(void *, void *, int);
/* Draws one ranked time and name, or the empty-record label when rows is null. */
static void race_draw_license_record_row(unsigned long *draw, char *rows, char *label, int index, int originX, int originY, int fade)
{
    extern Vec3 g_race_font_body;
    typedef struct { unsigned char pad[16]; unsigned draw, color; } RaceSplitTimeTextContext;
    extern void race_draw_split_time_row(unsigned, unsigned, RaceSplitTimeTextContext *, int, int, int);
    struct MenuSliderTextContext { int font[3]; unsigned :21; unsigned flags:2; unsigned :9; void *draw; unsigned color; int pad; char mode; } storage, *text;
    int x = originX, y = originY;
    char buf[64];
    struct Box { unsigned color; short x,y,w,h; } box;
    initKeyText(&storage, 6);
    text = &storage;
    text->mode = 1;
    text->draw = draw;
    applyFontStyle(text, &g_race_font_body);
    text->flags = 1;
    text->color = menu_interpolate_color(&g_license_fade_base_color, &g_license_split_row_number_color, fade, 128);
    crt_sprintf_gtos_alias(buf, g_race_number_dot_format, index + 1);
    drawTextWithFixedWidthDigits(text, buf, x, y + 12, 1, -2, 0);
    if (!rows) {
        text->color = menu_interpolate_color(&g_license_fade_base_color, &g_license_split_row_label_color, fade, 128);
        applyFontStyle(text, &g_race_font_medium);
        drawSpacedTextCentered(text, g_race_empty_record_text, x + 151, y + 16, 2);
    } else {
        unsigned color;
        int width;
        int right;
        struct MapRect *rect;
        race_draw_split_time_row((unsigned)(rows + index * 32), (unsigned)draw, (RaceSplitTimeTextContext *)text, x, y, fade);
        color = menu_interpolate_color(&g_license_fade_base_color, &g_license_split_row_label_color, fade, 128);
        text->color = color;
        applyFontStyle(text, &g_race_font_medium);
        width = drawSpacedTextRightAligned(text, label, x + 302, y + 22, 2);
        right = x + 296;
        originY = right - width;
        rect = menu_alloc_clip(draw, color);
        rect->x = originY;
        rect->y = y + 10;
        rect->w = 4;
        rect->h = 6;
        gpu_alloc_draw_mode(draw, 544);
    }
    box.w = 352;
    box.h = 48;
    box.x = x + 184;
    box.y = y;
    box.color = menu_interpolate_color(&g_license_fade_base_color, &g_license_split_row_box_color, fade, 128);
    DrawRoundedEndBox(draw, &box, 24);
    gpu_alloc_draw_mode(draw, 0);
}

/* Slides and fades in five record slots, staggering each entrance by half a row fade. */
static void race_draw_license_record_list(unsigned long *draw, int x, int y, int time)
{
    struct Record { char pad[104]; char labels[5][12]; };
    struct RaceResultState *state = (struct RaceResultState *)g_race_result_state;
    unsigned char *base = &g_race_block_base;
    unsigned char *event = base + 0xbf7c;
    struct Record *record = (struct Record *)(base + (event[11] * 1640 + 5144)) + state->index;
    char *rows = state->rows[0];
    int count = state->count_0x5dc;
    int i, fade, offset;
    enum { rowFadeFrames = GT2_REPLAY_TIMER_TICKS };
    for (i = 0; ; i++) {
        if (i >= 5) return;
        fade = time - i * (rowFadeFrames / 2);
        if (fade >= 0) {
            if (fade > rowFadeFrames) fade = rowFadeFrames;
            fade = (fade << 7) / rowFadeFrames;
            offset = x + (128 - fade);
            if (i >= count) rows = 0;
            race_draw_license_record_row(draw, rows, record->labels[i], i, offset, y, fade);
        }
        x += 4;
        y += 54;
    }
}

extern void race_prepare_license_test_text(unsigned int group, int item);
/* Prepare the selected test's text and split-time rows, excluding entries whose first word is -1 from the displayed count. */
static void race_prepare_license_record_rows(int group, int index)
{
    struct Entry { int value; int rest[4]; };
    struct Record { int header; struct Entry entries[5]; char pad[60]; };
    unsigned colors[6];
    int i, j, count = 0;
    unsigned char *base = &g_race_block_base;
    struct Record *record = (struct Record *)(base + (group * 1640 + 5144)) + index;

    race_prepare_license_test_text(group, index);
    colors[0] = 0x02004650;
    for (j = 1; j < 5; j++)
        colors[j] = 0x02505050;
    colors[j] = 0x02003060;
    for (i = 0; ; i++) {
        struct Entry *entry;
        if (i >= 5)
            break;
        entry = &record->entries[i];
        if (~entry->value) {
            race_init_split_time_row(((struct RaceResultState *)g_race_result_state)->rows[i], -1, (unsigned int)entry, colors);
            count++;
        }
    }
    ((struct RaceResultState *)g_race_result_state)->count_0x5dc = count;
}

extern void menu_advance_gauge_transition(void *);
/* Starts the records panel transition for the test currently selected in the briefing. */
static void race_init_license_records_page(void)
{
    struct Page { char pad[20]; short timer; };
    struct Panel { int data[6]; short inverse, pad; };
    struct State {
        char pad[1208];
        short value;
        char gap[102];
        struct Panel panel;
        char gap2[162];
        short index;
        char gap3[164];
        short fade;
    };
    LateMenu *menu = late_menu();
    struct State *state = (struct State *)g_race_result_state;
    struct State *dest;

    ((struct Page *)menu->state)->timer = GT2_FADE_FRAMES;
    state->fade = -1;
    state->index = state->value;
    state->panel = *(struct Panel *)g_license_main_panel_template;
    dest = (struct State *)g_race_result_state;
    dest->panel.inverse = 0;
}

/* Enable navigation after the opening delay, wrap between ten tests, and return 2 when the records panel starts closing. */
static int race_update_license_records_page(int active)
{
    struct Page { char pad[20]; short timer, frame, active; };
    struct Panel { short pad[2], value, pad6[9], inverse; };
    struct State {
        char pad[1312];
        struct Panel panel;
        char pad2[164];
        short index;
        char pad3[164];
        short fade;
    };
    struct Input { int held, buttons, pad, repeat; };
    LateMenu *menu = late_menu();
    struct Page *page = (struct Page *)menu->state;
    struct Input *input = (struct Input *)&menu->input;
    unsigned char *base = &g_race_block_base;
    unsigned char *setup = base + 0xbf7c;
    int group = setup[11];
    int result = 0;
    int enabled = 1;
    enum { frameLimit = GT2_TITLE_BLINK_PERIOD, fadeLimit = GT2_LICENSE_FADE_LIMIT };

    if (++page->frame > frameLimit)
        page->frame = 0;
    page->active = active;
    if (page->timer > 0) {
        if (--page->timer == 0) {
            ((struct State *)g_race_result_state)->fade = 0;
            race_prepare_license_record_rows(group, ((struct State *)g_race_result_state)->index);
        }
        enabled = 0;
    }
    if (((struct State *)g_race_result_state)->fade >= 0 && ++((struct State *)g_race_result_state)->fade > fadeLimit)
        ((struct State *)g_race_result_state)->fade = fadeLimit;
    menu_advance_gauge_transition(&((struct State *)g_race_result_state)->panel);
    if (active & enabled) {
        int buttons = input->buttons | input->repeat;
        if (buttons & 4) {
            play_menu_sfx(7);
            ((struct State *)g_race_result_state)->fade = 0;
            if (--((struct State *)g_race_result_state)->index < 0)
                ((struct State *)g_race_result_state)->index = 9;
            race_prepare_license_record_rows(group, ((struct State *)g_race_result_state)->index);
        }
        if (buttons & 8) {
            play_menu_sfx(7);
            ((struct State *)g_race_result_state)->fade = 0;
            if (++((struct State *)g_race_result_state)->index >= 10)
                ((struct State *)g_race_result_state)->index = 0;
            race_prepare_license_record_rows(group, ((struct State *)g_race_result_state)->index);
        }
        buttons = input->buttons;
        if (buttons & 0xf00) {
            struct Panel *panel;
            page->active = 0;
            ((struct State *)g_race_result_state)->fade = -1;
            play_menu_sfx(3);
            panel = &((struct State *)g_race_result_state)->panel;
            panel->inverse = ~panel->value;
            result = 2;
        }
    }
    return result;
}

/* Draws the records panel and test number, revealing the ranked list once its fade timer starts. */
static void race_draw_license_records_page(TailPage *page)
{

extern int menu_get_gauge_transition_level(void *);
extern void menu_draw_transition_gauge(void *, void *, int, int);
extern void race_draw_license_title_glyphs(unsigned, unsigned, unsigned, unsigned);
extern void race_draw_license_title_text(void *, int, int, int);
extern void race_draw_license_test_number(unsigned long *, int, int, int, int, int, int);
    short *menu = *(short **)((char *)g_race_tail_menu + 456);
    unsigned long *draw = page->draw;
    int fade;
    unsigned char *base;
    unsigned char *config;
    if (*(short *)((char *)g_race_result_state + 1668) >= 0) {
        menu_get_gauge_transition_level((char *)g_race_result_state + 1312);
        race_draw_license_record_list(draw, 16, 176, *(short *)((char *)g_race_result_state + 1668));
        if (menu[12]) {
            race_draw_license_title_glyphs((unsigned)draw, 108, 104, 128);
#if GT2_HAS_LICENSE_INSTRUCTION_TEXT
            race_draw_license_title_text(draw, 94, 128, 128);
#endif
        }
    }
    fade = menu_get_gauge_transition_level((char *)g_race_result_state + 1312);
    base = &g_race_block_base;
    config = base + 0xbf7c;
    race_draw_license_test_number(draw, 20, 130, config[11],
                  *(short *)((char *)g_race_result_state + 1502),
                  fade, menu[11]);
    menu_draw_transition_gauge((char *)g_race_result_state + 1312, draw + 2, 0, 102);
    gpu_alloc_draw_mode(draw + 2, 544);
}

extern void race_license_action_transition_init(void);
extern int race_license_action_transition_update(void);

RacePage g_license_action_transition_page[1] = { {
    (void (*)())race_license_action_transition_init, (int (*)())race_license_action_transition_update, (void (*)())race_late_menu_noop,
    0, 0
} };

RacePage g_license_test_load_page[1] = { {
    (void (*)())race_license_test_load_init, (int (*)())race_license_test_load_update, (void (*)())race_license_menu_noop,
    0, 0
} };

RacePage g_license_result_menu_page[1] = { {
    (void (*)())race_init_license_test_menu_page, (int (*)())race_update_license_test_menu_page, (void (*)())race_draw_license_test_menu_page,
    0xf07800, 0
} };

RacePage g_license_record_name_entry_page = {
    (void (*)())race_init_license_name_entry_page, (int (*)())race_update_license_name_entry_page, (void (*)())race_draw_license_name_entry_page,
    0x4066dd, RACE_TEXT(0xd1a, 0xd32, 0xcf3)
};

RacePage g_license_prize_notice_page[1] = { {
    (void (*)())race_init_license_prize_page, (int (*)())race_update_license_prize_page, (void (*)())race_draw_license_prize_page,
    0xbdef4, RACE_TEXT(0xce6, 0xcfd, 0xcbe)
} };

RacePage g_license_records_page[1] = { {
    (void (*)())race_init_license_records_page, (int (*)())race_update_license_records_page, (void (*)())race_draw_license_records_page,
    0xf07800, RACE_TEXT(0x3be, 0x3c5, 0x3ad)
} };
