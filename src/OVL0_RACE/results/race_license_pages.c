/*
 * License-test pre-run briefing, demo/replay controls, and retry menu pages.
 */
#include "cd/volume_directory.h"
#include "gt2_crt.h"
#include "../race_late_internal.h"
#include "render/draw_spaced_api.h"
#include "race_ui/race_result_state.h"

enum {
    LICENSE_MENU_CHOICE_DEFAULT = 0,
    LICENSE_LOAD_RESULT_COMPLETE = 4,
    LICENSE_NAME_ENTRY_CANCEL = -2,
    LICENSE_NAME_ENTRY_BACK = -1,
    LICENSE_NAME_ENTRY_ACCEPT = 0,
    LICENSE_PRIZE_PHASE_INITIAL = 0,
    LICENSE_PRIZE_PHASE_OPEN = 1,
    LICENSE_PRIZE_SLOT_CANCEL = -1,
    LICENSE_PRIZE_SLOT_ACCEPT = 0,
    LICENSE_PRIZE_SLOT_NEXT = 1,
    LICENSE_TEST_PAGE_MODE_CONFIRM = 1,
    LICENSE_TEST_INPUT_PREVIOUS = -3,
    LICENSE_TEST_INPUT_NEXT = -2,
    LICENSE_TEST_INPUT_CANCEL = -1,
    LICENSE_TEST_INPUT_IDLE = -4,
    LICENSE_TEST_PAGE_MODE_BROWSE = 0,
    LICENSE_TEST_CHOICE_LAUNCH = 0,
    LICENSE_TEST_CHOICE_NOTICE = 2,
    LICENSE_ACTION_RECORDS = -4,
    LICENSE_ACTION_MESSAGE = -2,
    LICENSE_ACTION_LOAD = -5,
    LICENSE_PAGE_RESULT_NONE = 0
};

static void race_late_menu_noop(void)
{
}

/* Returns the volume directory index for the selected license group and test. */
static unsigned int race_get_license_test_archive_entry(unsigned int licenseGroup, int testIndex)
{
    unsigned int archiveEntryIndex;

    archiveEntryIndex = get_license_test_volume_index(licenseGroup, testIndex);
    return archiveEntryIndex;
}

/* Stops CD streaming and starts the delay before loading the selected test. */
static void race_license_test_load_init(void)
{
    tail_page_state(late_menu())->countdown = RACE_FADE_FRAMES * 5 / 3;
    call_cd_stream_stop();
}

/* After the countdown, configure a changed test and load its archive entry while preserving the shared work buffer. Return 4 when loading completes. */
static int race_license_test_load_update(void)
{
    char text[16];
    int result = LICENSE_PAGE_RESULT_NONE;
    int value = g_race_result_state->value;
    unsigned char *base = g_race_block_base;
    unsigned char *setup = base + 0xbf7c;

    TailMenu *menu = quick_menu();
    if (--tail_page_state(menu)->countdown < 0) {
        unsigned char *work = (unsigned char *)(((unsigned long)base + 0x10bd8) & ~3);

        menu->has_replay_flag = 0;
        crt_memcpy((unsigned char *)g_license_prize_texture_buffer, work, 4080);
        if (setup[12] != value) {
            unsigned char *ctx = (unsigned char *)&g_race_context;
            char *buf = text;

            ctx[0x11d700] = 0;
            ctx[0x11d701] = 0;
            crt_sprintf_gtos_alias(buf, g_license_test_key_formats[setup[11]], g_race_result_state->value);
            race_configure_license_test_session(buf);
        }
#if !GT2_COMPRESSED_LICENSE_FILES
        volume_read_entry(race_get_license_test_archive_entry(setup[11], value), setup);
#else
        volume_inflate_entry(race_get_license_test_archive_entry(setup[11], value), setup);
#endif
        copy_second_replay_slot_to_first_player_record(setup);
        crt_memcpy(work, (unsigned char *)g_license_prize_texture_buffer, 4080);
        menu->choice = LICENSE_MENU_CHOICE_DEFAULT;
        result = LICENSE_LOAD_RESULT_COMPLETE;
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

    tail_page_state(late_menu())->countdown = RACE_FADE_FRAMES * 2;
    initMenuChoiceList((unsigned int)g_race_result_state + 384, g_race_name_input_layout);
    field = (LateNameField *)((char *)g_race_result_state + 384);
    base = (char *)g_race_block_base;
    field->text = base + 0x7c8f;
    field->length = 11;
    field->scale = 256;
}

/* Open the keyboard after the entrance delay and insert the confirmed name into the selected test's ranking table before advancing. */
static int race_update_license_name_entry_page(void)
{
    TailMenu *menu = late_menu();
    LatePageState *state = (LatePageState *)menu->currentPage;
    TailPadInput *input = &menu->input;
    int changed = 0;

    if (state->countdown > 0 && --state->countdown == 0) {
        LateNameField *field;
        openTextEntryKeyboard((char *)g_race_result_state + 384);
        field = (LateNameField *)(384 + (char *)g_race_result_state);
        field->textLength = strlen(field->text);
    }
    switch (handleMenuChoiceListInput((char *)g_race_result_state + 384, input)) {
    case LICENSE_NAME_ENTRY_CANCEL:
        break;
    case LICENSE_NAME_ENTRY_BACK:
        play_menu_sfx(0);
        break;
    case LICENSE_NAME_ENTRY_ACCEPT:
        {
            char *base = (char *)g_race_block_base;
            RaceResultEventSetup *setup = (RaceResultEventSetup *)((unsigned char *)(base + 0xbf7c));
            unsigned char *st;
            RacePage *page;

            insert_named_rank_entry((struct RankTable *)(base + 5144 + setup->license_group * 1640 + setup->license_test * 164),
                          (struct SlotSet *)(base + 0xc5b0), base + 0x7c8f);
            closeTextEntryKeyboard((KeyEntry *)((char *)g_race_result_state + 384));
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

/* Draws the record name editor using the page hook's transition context. */
static unsigned int race_draw_license_name_entry_page(struct RaceLateHookContext *hookContext, unsigned int unusedHookValue, unsigned int transitionDetailArg3, unsigned int transitionDetailArg4)
{
    unsigned int value = hookContext->draw;

    return drawTransitionScreenDetail((char *)g_race_result_state + 384, value);
}

/* Updates the prize preview zoom and offset during its entrance and advances the wrapped rotation. */
static void race_animate_license_prize_model(RacePreviewViewState *view, int animationFrame)
{
    view->positionZ = 0xc0000;
    if (animationFrame < GT2_RESULT_ZOOM_FRAMES)
        view->positionZ = (animationFrame << 19) / GT2_RESULT_ZOOM_FRAMES + 0x40000;
    view->rotationZ = 0;
    if (animationFrame < GT2_RESULT_ZOOM_FRAMES)
        view->rotationZ = (GT2_RESULT_ZOOM_FRAMES - animationFrame) * -6;
    view->positionY = 0;
    view->rotationX = -32;
    view->rotationY = (view->rotationY + GT2_RESULT_ROTATION_START - animationFrame) & 0x3fff;
}

/* Prepares the prize captions, choice notice and model preview for the result sequence. */
static void race_init_license_prize_page(void)
{
    struct RaceResultState *page;
    TailMenu *menu = late_menu();
    char *base = (char *)g_race_block_base;
    RaceResultEventSetup *setup =
        (RaceResultEventSetup *)(base + 0xbf7c);
    LatePageState *state = (LatePageState *)menu->currentPage;
    LatePageState *page_state = state;
    int index = setup->license_group;

    state->countdown = 0;
    if (!*(signed char *)g_race_result_state)
        state->countdown = RACE_FADE_FRAMES * 5;
    page_state->mode = LICENSE_PRIZE_PHASE_INITIAL;
    race_init_message_buffer_with_next_page((unsigned int)g_license_result_menu_page, g_license_prize_texture_buffer);
    initTextSlot((char *)g_race_result_state + 4, g_license_prize_group_text_box, g_license_prize_group_texts[index]);
    initTextSlot((char *)g_race_result_state + 48, g_license_prize_gauge_caption_box, g_race_prize_gauge_caption);
    slot_menu_init((char *)g_race_result_state + 88, g_license_prize_slot_notice, 0);
    page = (struct RaceResultState *)g_race_result_state;
    page->active = 1;
    page->timer = 0;
}

/* Sequence the prize captions and model preview, then accept the notice choice and close the presentation before changing pages. */
static int race_update_license_prize_page(int active)
{
    TailMenu *menu = late_menu();
    LatePageState *state = (LatePageState *)menu->currentPage;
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
            race_animate_license_prize_model((RacePreviewViewState *)((char *)g_race_result_state + 2004), ((struct RaceResultState *)g_race_result_state)->timer - RACE_FADE_FRAMES * 2);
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
        state->mode = LICENSE_TEST_PAGE_MODE_CONFIRM;
        slot_menu_open((char *)g_race_result_state + 88);
        ((char *)g_race_result_state)[213] = 1;
        phase++;
        break;
    }
    state->countdown = phase;
    page = (char *)g_license_result_menu_page;
    locked = phase < RACE_FADE_FRAMES * 15;
    locked |= active ^ 1;
    if (locked)
        in = 0;
    switch (slot_menu_update((char *)g_race_result_state + 88, in)) {
    case LICENSE_PRIZE_SLOT_CANCEL:
        play_menu_sfx(0);
        break;
    case LICENSE_PRIZE_SLOT_ACCEPT:
        page = (char *)&g_race_shared_record_page;
    case LICENSE_PRIZE_SLOT_NEXT:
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

/* Draws the prize notice and captions, adding the model preview once its opening delay expires. */
static void race_draw_license_prize_page(TailPage *page)
{
    struct RaceResultState *p;
    unsigned long *draw = page->draw;
    TailMenu *menu = g_race_tail_menu;
    KeyText *text = &menu->text;
    slot_menu_draw((char *)g_race_result_state + 88, draw, text);
    drawTextSlot((char *)g_race_result_state + 4, draw, 176, 200, text);
    drawTextSlot((char *)g_race_result_state + 48, draw, 176, 300, text);
    p = (struct RaceResultState *)g_race_result_state;
    if (p->active && p->timer >= RACE_FADE_FRAMES * 2)
        race_draw_model_preview((struct RacePreviewModel *)((char *)p + 1680), (struct RacePreviewCtx *)menu->preview_ctx_a, menu->preview_ctx_b, (struct RacePreviewView *)((char *)p + 2004), 1);
}

/* Prepares the selected test briefing and panels, initializing the choice list only on fresh entry. */
static void race_init_license_test_menu_page(int mode)
{
    TailMenu *menu = g_race_tail_menu;
    short *timer = menu->currentPage;
    unsigned char *settings;
    int item;

    timer[10] = RACE_FADE_FRAMES;
    timer[13] = 0;
    g_license_menu_choices[1].result = 0;
    g_license_menu_choices[4].result = 0;
    if (menu->has_replay_flag) {
        g_license_menu_choices[1].result = 1;
        g_license_menu_choices[4].result = 1;
    }
    if (!mode) {
        initMenuList(g_license_choice_list, race_license_choice_handler, 0);
        g_license_choice_list[3] = 2;
    }
    race_init_value_panel(&((LicenseTestBriefingState *)g_race_result_state)->row[0], g_license_upper_value_panel_label);
    race_init_value_panel(&((LicenseTestBriefingState *)g_race_result_state)->row[1], g_license_lower_value_panel_label);
    settings = g_race_block_base;
    settings += 0xbf7c;
    item = ((LicenseTestBriefingState *)g_race_result_state)->item = settings[12];
    race_prepare_license_test_text(settings[11], item);
    ((LicenseTestBriefingState *)g_race_result_state)->timer = RACE_FADE_FRAMES * 2 / 3;
    slot_menu_init(&((LicenseTestBriefingState *)g_race_result_state)->notice_x, &g_race_notice, 0);
    ((LicenseTestBriefingState *)g_race_result_state)->notice_x = 176;
    ((LicenseTestBriefingState *)g_race_result_state)->notice_y = 410;
    ((LicenseTestBriefingState *)g_race_result_state)->panel = *(RaceTransitionGauge *)g_license_main_panel_template;
    ((LicenseTestBriefingState *)g_race_result_state)->panel.frame = 0;
    ((LicenseTestBriefingState *)g_race_result_state)->instruction_panel = *(RaceTransitionGauge *)g_license_instruction_panel_template;
    ((LicenseTestBriefingState *)g_race_result_state)->instruction_panel.frame = 0;
}

/* Steps license-test briefing animations, cursor navigation across test slots,
 * and modal confirmation prompts for launching, demos, or leaving the test. */
static int race_update_license_test_menu_page(int active)
{
    enum { LICENSE_PAGE_RESULT_READY = 1 };
    int close = 0;
    int result = LICENSE_PAGE_RESULT_NONE;
    TailMenu *menu = g_race_tail_menu;
    short *page = menu->currentPage;
    TailPadInput *input = &menu->input;
    int group = get_race_setup_block()[11];
    struct RaceChoice *entries;
    short *panel;
    int choice, buttons;

    if (++page[11] > GT2_TITLE_BLINK_PERIOD)
        page[11] = 0;
    page[12] = active;
    if (page[10] > 0 && --page[10] == 0) {
        startMenuListOpen(g_license_choice_list);
        g_license_choice_list[14] = -1;
        {
            RaceValuePanel *row = &((LicenseTestBriefingState *)g_race_result_state)->row[0];
            row->gauge.frame = 0;
            startTextSlotReveal(row->label, -1);
            row->frame = 0;
        }
        {
            RaceValuePanel *row = &((LicenseTestBriefingState *)g_race_result_state)->row[1];
            row->gauge.frame = 0;
            startTextSlotReveal(row->label, -1);
            row->frame = 0;
        }
    }
    if (((LicenseTestBriefingState *)g_race_result_state)->timer > 0)
        ((LicenseTestBriefingState *)g_race_result_state)->timer--;
    menu_advance_gauge_transition(&((LicenseTestBriefingState *)g_race_result_state)->panel);
    menu_advance_gauge_transition(&((LicenseTestBriefingState *)g_race_result_state)->instruction_panel);
    race_update_value_panel(&((LicenseTestBriefingState *)g_race_result_state)->row[0]);
    race_update_value_panel(&((LicenseTestBriefingState *)g_race_result_state)->row[1]);
    if (!active)
        input = 0;
    switch (page[13]) {
    case LICENSE_TEST_PAGE_MODE_CONFIRM:
        handleMenuListInput(g_license_choice_list, 0);
        choice = slot_menu_update((char *)g_race_result_state + 236, input);
        switch (choice) {
        case LICENSE_TEST_INPUT_PREVIOUS:
        case LICENSE_TEST_INPUT_NEXT:
            break;
        case LICENSE_TEST_INPUT_CANCEL:
            play_menu_sfx(2);
            page[13] = LICENSE_TEST_PAGE_MODE_BROWSE;
            break;
        default:
            {
                unsigned char *base = g_race_block_base;
                unsigned char *config = base + 0xbfd8;
                config[143] = choice;
                base[31886] = choice;
            }
            play_menu_sfx(3);
            close = 1;
            page[12] = 0;
            menu->choice = LICENSE_PRIZE_SLOT_NEXT;
            push_page__9QuickMenuP12BaseMenuPage(menu, g_license_action_transition_page);
            result = LICENSE_PAGE_RESULT_READY;
        }
        break;
    default:
        slot_menu_update((char *)g_race_result_state + 236, 0);
        choice = handleMenuListInput(g_license_choice_list, input);
        switch (choice) {
        case LICENSE_TEST_INPUT_PREVIOUS:
            play_menu_sfx(6);
            break;
        case LICENSE_TEST_INPUT_NEXT:
            if ((g_license_choice_list[3] == 0) & (input != 0)) {
                buttons = input[0].buttons | input[1].buttons;
                if (buttons & 4) {
                    play_menu_sfx(5);
                    if (--((LicenseTestBriefingState *)g_race_result_state)->item < 0)
                        ((LicenseTestBriefingState *)g_race_result_state)->item = 9;
                    ((LicenseTestBriefingState *)g_race_result_state)->timer = RACE_FADE_FRAMES * 2 / 3;
                    race_prepare_license_test_text(group, ((LicenseTestBriefingState *)g_race_result_state)->item);
                }
                if (buttons & 8) {
                    play_menu_sfx(5);
                    if (++((LicenseTestBriefingState *)g_race_result_state)->item >= 10)
                        ((LicenseTestBriefingState *)g_race_result_state)->item = 0;
                    ((LicenseTestBriefingState *)g_race_result_state)->timer = RACE_FADE_FRAMES * 2 / 3;
                    race_prepare_license_test_text(group, ((LicenseTestBriefingState *)g_race_result_state)->item);
                }
            }
            break;
        case LICENSE_TEST_INPUT_IDLE:
        case LICENSE_TEST_INPUT_CANCEL:
            play_menu_sfx(0);
            break;
        default:
            if (choice == LICENSE_TEST_CHOICE_LAUNCH) {
                play_menu_sfx(1);
                setMenuListCursor(g_license_choice_list, 2);
            } else if (choice == LICENSE_TEST_CHOICE_NOTICE) {
                play_menu_sfx(1);
                ((char *)g_race_result_state)[361] = g_license_notice_default_choice != 0;
                slot_menu_open((char *)g_race_result_state + 236);
                page[13] = 1;
            } else {
                play_menu_sfx(3);
                close = 1;
                entries = g_license_menu_choices;
                switch (entries[choice].action) {
                case LICENSE_ACTION_RECORDS:
                    page[12] = 0;
                    push_page__9QuickMenuP12BaseMenuPage(menu, g_license_records_page);
                    result = LICENSE_PAGE_RESULT_READY;
                    break;
                case LICENSE_ACTION_MESSAGE:
                    page[12] = 0;
                    push_page__9QuickMenuP12BaseMenuPage(menu, &g_race_shared_message_page);
                    result = LICENSE_PAGE_RESULT_READY;
                    race_init_message_buffer(g_license_prize_texture_buffer);
                    break;
                case LICENSE_ACTION_LOAD:
                    page[12] = 0;
                    push_page__9QuickMenuP12BaseMenuPage(menu, g_license_test_load_page);
                    result = LICENSE_PAGE_RESULT_READY;
                    break;
                default:
                    page[12] = 0;
                    {
                        int action = g_license_menu_choices[choice].action;
                        menu->choice = action;
                    }
                    push_page__9QuickMenuP12BaseMenuPage(menu, g_license_action_transition_page);
                    result = LICENSE_PAGE_RESULT_READY;
                }
            }
        }
    }
    if (close) {
        startMenuListClose((struct UiAnimState *)g_license_choice_list);
        panel = (short *)&((LicenseTestBriefingState *)g_race_result_state)->panel;
        panel[12] = ~panel[2];
        panel = (short *)&((LicenseTestBriefingState *)g_race_result_state)->instruction_panel;
        panel[12] = ~panel[2];
        {
            RaceValuePanel *row = &((LicenseTestBriefingState *)g_race_result_state)->row[0];
            row->gauge.frame = ~row->gauge.duration;
            startTextSlotFadeOut(row->label);
            row->frame = GT2_EXIT_DELAY_FRAMES;
        }
        {
            RaceValuePanel *row = &((LicenseTestBriefingState *)g_race_result_state)->row[1];
            row->gauge.frame = ~row->gauge.duration;
            startTextSlotFadeOut(row->label);
            row->frame = GT2_EXIT_DELAY_FRAMES;
        }
    }
    return result;
}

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

#if GT2_HAS_LICENSE_INSTRUCTION_TEXT
#define RACE_DRAW_LICENSE_TITLE_TEXT(draw, x, y, fade) race_draw_license_title_text(draw, x, y, fade)
#define RACE_DRAW_LICENSE_INSTRUCTION_TEXT(draw, x, y, fade) race_draw_license_instruction_text(draw, x, y, fade)
#else
#define RACE_DRAW_LICENSE_TITLE_TEXT(draw, x, y, fade)
#define RACE_DRAW_LICENSE_INSTRUCTION_TEXT(draw, x, y, fade)
#endif

/* Draws the license-test briefing header, target medal times, car preview
 * specs, instruction text, and rank strip into the page ordering table. */
static void race_draw_license_test_menu_page(TailPage *page)
{
    unsigned char *base = g_race_block_base;
    unsigned char *setup = base + 0xbf7c;
    unsigned long *draw = page->draw;
    int group = setup[11];
    TailMenu *menu_base = g_race_tail_menu;
    short *menu = menu_base->currentPage;
    KeyText *context = &menu_base->text;
    KeyText *rowText;
    int dimmed = (menu[13] == 1);
    int fade;
    int selected;
    struct MapRect *rect;
    char buf[112];
    short *item;
    LicenseTestBriefingState *state;

    slot_menu_draw((char *)g_race_result_state + 236, draw, context);
    fade = menu_get_gauge_transition_level(&((LicenseTestBriefingState *)g_race_result_state)->panel);
    {
        int one = 1;
        initKeyText(context, 6);
        ((RaceBitfieldKeyText *)context)->enabled = one;
        ((RaceBitfieldKeyText *)context)->orderingTable = draw;
        ((RaceBitfieldKeyText *)context)->mode = 1;
        applyFontStyle(context, (Vec3 *)&g_race_font_medium);
        ((RaceBitfieldKeyText *)context)->color = menu_interpolate_color((unsigned char *)&g_license_fade_base_color, (unsigned char *)&g_license_instruction_color, fade, 128);
        drawSpacedTextRightAligned(context, g_license_selection_header_text, 340, 56, one);
    }
    rect = menu_alloc_clip(draw, menu_interpolate_color((unsigned char *)&g_license_header_rule_base_color, (unsigned char *)&g_license_header_rule_color, fade, 128));
    rect->y = 56;
    rect->w = 352;
    rect->x = 0;
    rect->h = 2;
    rowText = context;
    if (menu[12]) {
        context = draw;
        race_draw_license_title_glyphs((unsigned)context, 108, 82, fade);
        RACE_DRAW_LICENSE_TITLE_TEXT(context, 94, 104, 128);
    }
    menu_draw_transition_gauge(&((LicenseTestBriefingState *)g_race_result_state)->panel, draw + 2, 0, 80);
    gpu_alloc_draw_mode(draw + 2, 544);
    item = g_license_choice_list;
    draw_ui_list(item, draw);
    race_draw_value_panel(&((LicenseTestBriefingState *)g_race_result_state)->row[0], (unsigned int *)draw, 120, 158, rowText);
    race_draw_value_panel(&((LicenseTestBriefingState *)g_race_result_state)->row[1], (unsigned int *)draw, 120, 236, rowText);
    fade = 128 - ((((LicenseTestBriefingState *)g_race_result_state)->timer << 7) / (RACE_FADE_FRAMES * 2 / 3));
    if (fade < 0)
        fade = 0;
    fade = (fade * menu_get_gauge_transition_level(&((LicenseTestBriefingState *)g_race_result_state)->panel)) >> 7;
    race_load_license_test_info(buf, group, ((LicenseTestBriefingState *)g_race_result_state)->item);
    selected = ((LicenseTestBriefingState *)g_race_result_state)->item;
    race_draw_license_car_and_targets((unsigned int)draw, buf, 120, fade, group, selected);
    fade = menu_get_gauge_transition_level(&((LicenseTestBriefingState *)g_race_result_state)->panel);
    race_draw_license_instruction_rule(draw, 192, fade);
    race_draw_license_instruction_rule(draw, 214, fade);
    race_draw_license_instruction_rule(draw, 270, fade);
    race_draw_license_instruction_rule(draw, 292, fade);
    selected = ((LicenseTestBriefingState *)g_race_result_state)->item;
    race_draw_license_rank_strip((unsigned int)draw, 120, 114, fade, group, selected);
    {
        int open = item[19] >= 0;
        int closing = item[19] < -1;
        if (open | closing) {
            int anim = -1;
            if (!item[3])
                anim = menu[11];
            race_draw_license_test_number(draw, 20, 108, setup[11], ((LicenseTestBriefingState *)g_race_result_state)->item,
                          (item[18] << 7) / item[10], anim);
        }
    }
    state = (LicenseTestBriefingState *)g_race_result_state;
    state->instruction_panel.left_color = 0x5a4a3e;
    state->instruction_panel.right_color = 0x3e362a;
    if (dimmed) {
        fade /= 3;
        state->instruction_panel.left_color = 0x26201a;
        state->instruction_panel.right_color = 0x1a150f;
    }
    draw++;
    if (menu[12]) {
        race_draw_license_instruction_glyphs(draw, 15, 310, fade);
        RACE_DRAW_LICENSE_INSTRUCTION_TEXT(draw, 15, 326, fade);
    }
    menu_draw_transition_gauge(&((LicenseTestBriefingState *)g_race_result_state)->instruction_panel, draw, 0, 300);
    gpu_alloc_draw_mode(draw, 544);
}

/* Draws one ranked time and name, or the empty-record label when rows is null. */
static void race_draw_license_record_row(unsigned long *draw, char *rows, char *label, int index, int originX, int originY, int fade)
{
    RaceBitfieldKeyText storage, *text;
    int x = originX, y = originY;
    char buf[64];
    RaceRankedRecordBox box;
    initKeyText((KeyText *)&storage, 6);
    text = &storage;
    text->enabled = 1;
    text->orderingTable = draw;
    applyFontStyle(&text->font, &g_race_font_body);
    text->mode = 1;
    text->color = menu_interpolate_color((unsigned char *)&g_license_fade_base_color, (unsigned char *)&g_license_split_row_number_color, fade, 128);
    crt_sprintf_gtos_alias(buf, g_race_number_dot_format, index + 1);
    drawTextWithFixedWidthDigits(text, buf, x, y + 12, 1, -2, 0);
    if (!rows) {
        text->color = menu_interpolate_color((unsigned char *)&g_license_fade_base_color, (unsigned char *)&g_license_split_row_label_color, fade, 128);
        applyFontStyle(&text->font, (Vec3 *)&g_race_font_medium);
        drawSpacedTextCentered(text, g_race_empty_record_text, x + 151, y + 16, 2);
    } else {
        unsigned color;
        int width;
        int right;
        struct MapRect *rect;
        race_draw_split_time_row((unsigned)(rows + index * 32), (unsigned)draw, text, x, y, fade);
        color = menu_interpolate_color((unsigned char *)&g_license_fade_base_color, (unsigned char *)&g_license_split_row_label_color, fade, 128);
        text->color = color;
        applyFontStyle(&text->font, (Vec3 *)&g_race_font_medium);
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
    box.color = menu_interpolate_color((unsigned char *)&g_license_fade_base_color, (unsigned char *)&g_license_split_row_box_color, fade, 128);
    DrawRoundedEndBox(draw, &box, 24);
    gpu_alloc_draw_mode(draw, 0);
}

/* Slides and fades in five record slots, staggering each entrance by half a row fade. */
static void race_draw_license_record_list(unsigned long *draw, int x, int y, int time)
{
    struct RaceResultState *state = (struct RaceResultState *)g_race_result_state;
    unsigned char *base = g_race_block_base;
    unsigned char *event = base + 0xbf7c;
    LicenseTestRankRecord *record = (LicenseTestRankRecord *)(base + (event[11] * 1640 + 5144)) + state->index;
    char *rows = state->rows[0];
    int count = state->license_row_count;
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

/* Prepare the selected test's text and split-time rows, excluding entries whose first word is -1 from the displayed count. */
static void race_prepare_license_record_rows(int group, int index)
{
    unsigned colors[6];
    int i, j, count = 0;
    unsigned char *base = g_race_block_base;
    LicenseTestRankRecord *record = (LicenseTestRankRecord *)(base + (group * 1640 + 5144)) + index;

    race_prepare_license_test_text(group, index);
    colors[0] = 0x02004650;
    for (j = 1; j < 5; j++)
        colors[j] = 0x02505050;
    colors[j] = 0x02003060;
    for (i = 0; ; i++) {
        LicenseRankTimeEntry *entry;
        if (i >= 5)
            break;
        entry = &record->entries[i];
        if (~entry->value) {
            race_init_split_time_row((RaceSplitTimeRow *)((struct RaceResultState *)g_race_result_state)->rows[i], -1, (unsigned int)entry, (RaceSplitRowColors *)colors);
            count++;
        }
    }
    ((struct RaceResultState *)g_race_result_state)->license_row_count = count;
}

/* Starts the records panel transition for the test currently selected in the briefing. */
static void race_init_license_records_page(void)
{
    TailMenu *menu = late_menu();
    LicenseRecordsPageState *state = (LicenseRecordsPageState *)g_race_result_state;
    LicenseRecordsPageState *dest;

    tail_page_state(menu)->countdown = GT2_FADE_FRAMES;
    state->fade = -1;
    state->index = state->value;
    state->panel = *(RaceTransitionGauge *)g_license_main_panel_template;
    dest = (LicenseRecordsPageState *)g_race_result_state;
    dest->panel.frame = 0;
}

/* Enable navigation after the opening delay, wrap between ten tests, and return 2 when the records panel starts closing. */
static int race_update_license_records_page(int active)
{
    enum { LICENSE_RECORDS_SUBMODE_INITIAL = 0 };
    TailMenu *menu = late_menu();
    LatePageState *page = tail_page_state(menu);
    LicenseRecordsInput *input = (LicenseRecordsInput *)&menu->input;
    unsigned char *base = g_race_block_base;
    unsigned char *setup = base + 0xbf7c;
    int group = setup[11];
    int result = 0;
    int enabled = 1;
    enum { frameLimit = GT2_TITLE_BLINK_PERIOD, fadeLimit = GT2_LICENSE_FADE_LIMIT };

    if (++page->mode > frameLimit)
        page->mode = 0;
    page->sub_mode = active;
    if (page->countdown > 0) {
        if (--page->countdown == 0) {
            ((LicenseRecordsPageState *)g_race_result_state)->fade = 0;
            race_prepare_license_record_rows(group, ((LicenseRecordsPageState *)g_race_result_state)->index);
        }
        enabled = 0;
    }
    if (((LicenseRecordsPageState *)g_race_result_state)->fade >= 0 && ++((LicenseRecordsPageState *)g_race_result_state)->fade > fadeLimit)
        ((LicenseRecordsPageState *)g_race_result_state)->fade = fadeLimit;
    menu_advance_gauge_transition(&((LicenseRecordsPageState *)g_race_result_state)->panel);
    if (active & enabled) {
        int buttons = input->buttons | input->repeat;
        if (buttons & 4) {
            play_menu_sfx(7);
            ((LicenseRecordsPageState *)g_race_result_state)->fade = 0;
            if (--((LicenseRecordsPageState *)g_race_result_state)->index < 0)
                ((LicenseRecordsPageState *)g_race_result_state)->index = 9;
            race_prepare_license_record_rows(group, ((LicenseRecordsPageState *)g_race_result_state)->index);
        }
        if (buttons & 8) {
            play_menu_sfx(7);
            ((LicenseRecordsPageState *)g_race_result_state)->fade = 0;
            if (++((LicenseRecordsPageState *)g_race_result_state)->index >= 10)
                ((LicenseRecordsPageState *)g_race_result_state)->index = 0;
            race_prepare_license_record_rows(group, ((LicenseRecordsPageState *)g_race_result_state)->index);
        }
        buttons = input->buttons;
        if (buttons & 0xf00) {
            RaceTransitionGauge *panel;
            page->sub_mode = LICENSE_RECORDS_SUBMODE_INITIAL;
            ((LicenseRecordsPageState *)g_race_result_state)->fade = -1;
            play_menu_sfx(3);
            panel = &((LicenseRecordsPageState *)g_race_result_state)->panel;
            panel->frame = ~panel->duration;
            result = 2;
        }
    }
    return result;
}

/* Draws the records panel and test number, revealing the ranked list once its fade timer starts. */
static void race_draw_license_records_page(TailPage *page)
{
    short *menu = g_race_tail_menu->currentPage;
    unsigned long *draw = page->draw;
    int fade;
    unsigned char *base;
    unsigned char *config;
    if (((LicenseRecordsPageState *)g_race_result_state)->fade >= 0) {
        menu_get_gauge_transition_level(&((LicenseRecordsPageState *)g_race_result_state)->panel);
        race_draw_license_record_list(draw, 16, 176, ((LicenseRecordsPageState *)g_race_result_state)->fade);
        if (menu[12]) {
            race_draw_license_title_glyphs((unsigned)draw, 108, 104, 128);
#if GT2_HAS_LICENSE_INSTRUCTION_TEXT
            race_draw_license_title_text(draw, 94, 128, 128);
#endif
        }
    }
    fade = menu_get_gauge_transition_level(&((LicenseRecordsPageState *)g_race_result_state)->panel);
    base = g_race_block_base;
    config = base + 0xbf7c;
    race_draw_license_test_number(draw, 20, 130, config[11],
                  ((LicenseRecordsPageState *)g_race_result_state)->index,
                  fade, menu[11]);
    menu_draw_transition_gauge(&((LicenseRecordsPageState *)g_race_result_state)->panel, draw + 2, 0, 102);
    gpu_alloc_draw_mode(draw + 2, 544);
}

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
