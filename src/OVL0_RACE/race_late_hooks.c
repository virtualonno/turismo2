#include "gt2_config.h"
#include "race_menu_text.h"
#include "gt2_timing.h"
#include "gt2_units.h"
#include "race_prize_state.h"
#include "race_entries.h"
#include "race_tail_menu.h"
#include "sound_driver.h"
#include "input_stream.h"
#include <strings.h>
#include "race_late_hooks.h"
#include "race_mid_hooks.h"

unsigned int race_init_message_buffer(unsigned int arg1);
unsigned int race_init_message_buffer_with_next_page(unsigned int arg1, unsigned int arg2);

struct Icon {
    unsigned int uv;
    union { unsigned int size; struct { short w, h; } dim; } extent;
    unsigned short page;
};

int g_race_record_next_page RACE_BSS = 0;
short g_race_settings_category_index RACE_BSS = 0;
short g_race_settings_row_index RACE_BSS = 0;
signed char g_race_settings_power_preview_enabled RACE_BSS = 0;
int g_race_settings_menu_active RACE_BSS = 0;
int g_race_settings_category_description RACE_BSS = 0;
int g_race_settings_selection_description RACE_BSS = 0;
unsigned short g_race_setup_category_index RACE_BSS = 0;
unsigned short g_race_setup_row_index RACE_BSS = 0;
unsigned short g_race_setup_slider_count RACE_BSS = 0;
int g_race_setup_menu_active RACE_BSS = 0;
int g_race_setup_category_description RACE_BSS = 0;
int g_race_setup_item_description RACE_BSS = 0;
int g_race_settings_menu_work_base RACE_BSS = 0;
char g_race_result_settings_visited RACE_BSS = 0;

void race_late_menu_noop(void)
{
}

int get_license_test_volume_index();

static unsigned int race_get_license_test_archive_entry(unsigned int arg1, int arg2, unsigned int arg3, unsigned int arg4)
{
    unsigned int var1;

    var1 = get_license_test_volume_index(arg1, arg2, arg3, arg4);
    return var1;
}

int drawTransitionScreenDetail();

struct RaceLateHookContext {
    unsigned char pad_00[8];
    unsigned int field_08;
    unsigned char pad_0c[6];
    short field_12;
    unsigned char pad_14[148];
    unsigned int field_a8;
    unsigned char pad_ac[2];
    unsigned short field_ae;
};

int startScreenTransitionMode0();

int drawScreenTransitionLabelsAndItems();

extern struct TailMenu *g_race_tail_menu;

extern void PlayMenuSound(int);

int card_menu_update();

int startScreenTransitionMode0Alternate();

int startScreenTransitionMode3();

int startScreenTransitionMode4WithBuffer();

struct RaceMessage {
    unsigned int state[3];
    void *fonts[3];
    int count;
};
extern struct RaceMessage g_race_message_context;
extern int g_race_double_byte_font;
extern int g_race_message_auxiliary_state;
int card_menu_bind_transition_state();

extern int g_race_record_next_page;

int initArcadeRingGeometry();

int disp_wait_vsync();
unsigned next_seeded_random();

extern unsigned char g_race_block_base;
static __inline__ unsigned char *get_race_setup_50d00(void)
{
    unsigned char *base = &g_race_block_base;
    return base + 0xbf7c;
}

static __inline__ int get_race_mode_50d00(void)
{
    return get_race_setup_50d00()[10];
}

extern const char g_race_number_dot_format[];
extern const char g_license_empty_prefix[];
int insert_ranked_record_if_better();

extern void set_sound_mode(int index);
extern void push_page__9QuickMenuP12BaseMenuPage(void *menu, void *page);
extern void openTextEntryKeyboard(void *);
extern int handleMenuChoiceListInput(void *, void *);
extern void closeTextEntryKeyboard(void *);

extern int g_race_settings_menu_active;
extern int g_race_settings_category_description;
extern int g_race_settings_selection_description;
int texture_loader_rasterize_glyph_codes();
void resetTextureGlyphCache();

int apply_car_part_selection();

extern SettingsPage *g_race_all_settings_pages[];
extern SettingsPage *g_race_settings_pages_without_na_tuning[8];
extern SettingsPage *g_race_settings_pages_without_turbo[7];
int has_suspension_upgrade_entries();
int has_car_upgrade_entries_at_148c();

extern short g_race_settings_category_index, g_race_settings_row_index;

extern unsigned int g_race_settings_menu_layout[];
extern short g_race_settings_bar_layout[];
extern struct RaceWidget g_race_settings_text_widget;
extern struct RaceSettingsPanel g_race_settings_panel;
static int race_settings_choice_list_callback(void *, int, int);
extern int initMenuList();
static void race_init_settings_preview_loader(unsigned int, unsigned int);
extern void resetEngineGraphAnimation(void *);

typedef struct {
    unsigned char pad_0x0[10];
    unsigned short field_0xa;
    unsigned char pad_0xc[2];
    unsigned short field_0xe;
    unsigned char pad_0x10[28];
    unsigned short field_0x2c;
} RaceSettingsOpenState;

typedef struct {
    unsigned char pad_0x0[14];
    unsigned short field_0xe;
    unsigned char pad_10[4];
    unsigned short field_14;
    unsigned char pad_16[2];
    unsigned short field_0x18;
    unsigned char pad_0x1a[18];
    unsigned short field_0x2c;
} RaceSettingsCloseState;

extern int g_race_setup_menu_active;
extern int g_race_setup_category_description;
extern int g_race_setup_item_description;
int texture_loader_rasterize_glyph_codes();
void resetTextureGlyphCache();

extern int g_race_setup_color_gray_80;
extern int g_race_setup_color_charcoal;
extern int g_race_setup_color_blue;
extern int g_race_font_small;
extern int g_race_font_medium;
void initKeyText();
int drawSpacedTextCentered();
int drawTextWithFixedWidthDigits();
unsigned int menu_interpolate_color();
void drawOpaqueGradientRect();
unsigned long * gpu_alloc_draw_mode();
void applyFontStyle();
extern struct MapRect *menu_alloc_clip(void *, unsigned int);
int gpu_alloc_flat_polyline5();
int crt_sprintf_gtos_alias();

typedef struct {
    char pad[20];
    short countdown;
    short mode;
} LatePageState;

/* C view of QuickMenu for pages which use its per-page state. */
typedef struct {
    char pad[124];
    signed char choice;
    char pad_7d[299];
    TailPadInput input;
    char pad_1b0[24];
    LatePageState *state;
    char pad_1cc[116];
    unsigned char flag_240;
} LateMenu;

static inline LateMenu *late_menu(void)
{
    return (LateMenu *)quick_menu();
}

extern void call_cd_stream_stop(void);
extern void set_sound_mode(int index);

void race_license_test_load_init(void)
{
    late_menu()->state->countdown = RACE_FADE_FRAMES * 5 / 3;
    call_cd_stream_stop();
}

int race_license_test_load_update(void)
{
    extern const char *g_license_test_key_formats[];
    extern int g_license_prize_texture_buffer;
    extern struct RaceSessionConfig *race_configure_license_test_session(const char *);
#if GT2_EARLY_JP_ARCADE_LAYOUT
    extern void volume_read_entry(int, void *);
#else
    extern void volume_read_entry_alt(int, void *);
#endif
    extern void copy_second_replay_slot_to_first_player_record();
    extern int crt_memcpy();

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
#if GT2_EARLY_JP_ARCADE_LAYOUT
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

typedef struct {
    char pad_00[28];
    short field_1c;
    short length;
    short scale;
    char *text;
} LateNameField;

extern RaceNameInput g_race_name_input_layout[];
extern unsigned int initMenuChoiceList(unsigned int, void *);

void race_license_menu_noop(void)
{
}

void race_init_license_name_entry_page(void)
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

extern void openTextEntryKeyboard(void *);
extern int handleMenuChoiceListInput(void *, void *);
extern void insert_named_rank_entry(void *, void *, void *);
extern void closeTextEntryKeyboard(void *);
extern RacePage g_license_result_menu_page[], g_license_prize_notice_page[];

struct RaceRecordSelectionSetup {
    unsigned char pad_00[11];
    unsigned char field_0b;
    unsigned char field_0c;
};

int race_update_license_name_entry_page(void)
{
    LateMenu *menu = late_menu();
    LatePageState *state = menu->state;
    TailPadInput *input = &menu->input;
    int changed = 0;

    if (state->countdown > 0 && --state->countdown == 0) {
        LateNameField *field;
        openTextEntryKeyboard((char *)g_race_result_state + 384);
        field = (LateNameField *)(384 + (char *)g_race_result_state);
        field->field_1c = strlen(field->text);
    }
    switch (handleMenuChoiceListInput((char *)g_race_result_state + 384, input)) {
    case -2:
        break;
    case -1:
        set_sound_mode(0);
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
            set_sound_mode(3);
        }
        break;
    }
    return changed;
}

extern int g_license_prize_texture_buffer;
extern RaceTextBox g_license_prize_group_text_box[], g_license_prize_gauge_caption_box[];
extern struct RaceNotice g_license_prize_slot_notice[];
extern char g_race_prize_gauge_caption[];
extern char *g_license_prize_group_texts[];
extern int initTextSlot(void *, void *, char *);
extern void slot_menu_init(void *, void *, int);

unsigned int race_draw_license_name_entry_page(struct RaceLateHookContext *arg1, unsigned int arg2, unsigned int arg3, unsigned int arg4)
{
    unsigned int value = arg1->field_08;

    return drawTransitionScreenDetail((char *)g_race_result_state + 384, value, arg3, arg4);
}

static void race_animate_license_prize_model(unsigned int arg1, int arg2)
{
    *(int *)(void *)(arg1 + 168) = 0xc0000;
#if GT2_VIDEO_PAL
    if (arg2 < 75)
        *(int *)(void *)(arg1 + 168) = (arg2 << 19) / 75 + 0x40000;
    *(short *)(void *)(arg1 + 176) = 0;
    if (arg2 < 75)
        *(short *)(void *)(arg1 + 176) = (75 - arg2) * -6;
    *(int *)(void *)(arg1 + 164) = 0;
    *(short *)(void *)(arg1 + 172) = -32;
    *(unsigned short *)(void *)(arg1 + 174) = (*(unsigned short *)(void *)(arg1 + 174) + 112 - arg2) & 0x3fff;
#else
    if (arg2 < 90)
        *(int *)(void *)(arg1 + 168) = (arg2 << 19) / 90 + 0x40000;
    *(short *)(void *)(arg1 + 176) = 0;
    if (arg2 < 90)
        *(short *)(void *)(arg1 + 176) = (90 - arg2) * -6;
    *(int *)(void *)(arg1 + 164) = 0;
    *(short *)(void *)(arg1 + 172) = -32;
    *(unsigned short *)(void *)(arg1 + 174) = (*(unsigned short *)(void *)(arg1 + 174) + 132 - arg2) & 0x3fff;
#endif
}

void race_init_license_prize_page(void)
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

int race_update_license_prize_page(int active)
{
    struct Page {
        char pad[1672];
        int active;
        short timer;
    };
    LateMenu *menu = late_menu();
    LatePageState *state = menu->state;
    TailPadInput *in = &menu->input;
    int pushed = 0;
    int phase, locked;
    char *page;
    struct Page *p;

    updateTextSlotTimer((char *)g_race_result_state + 4);
    updateTextSlotTimer((char *)g_race_result_state + 48);
    p = (struct Page *)g_race_result_state;
    if (p->active && p->timer >= 0) {
        if (++p->timer > RACE_FADE_FRAMES * 2) {
            if (p->timer > RACE_FADE_FRAMES * 12)
                p->timer = RACE_FADE_FRAMES * 12;
            race_animate_license_prize_model((unsigned int)g_race_result_state + 2004, ((struct Page *)g_race_result_state)->timer - RACE_FADE_FRAMES * 2);
        }
    }
    phase = state->countdown;
    if (!state->mode)
        phase++;
    switch (phase) {
    case RACE_FADE_FRAMES * 5:
        if (*(char *)g_race_result_state) {
            set_sound_mode(3);
            startTextSlotReveal((char *)g_race_result_state + 4, -1);
        }
        break;
    case RACE_FADE_FRAMES * 10:
        if (((char *)g_race_result_state)[44]) {
            set_sound_mode(3);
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
        set_sound_mode(0);
        break;
    case 0:
        page = (char *)&g_race_shared_record_page;
    case 1:
        set_sound_mode(3);
        if (*(char *)g_race_result_state)
            startTextSlotFadeOut((char *)g_race_result_state + 4);
        if (((char *)g_race_result_state)[44])
            startTextSlotFadeOut((char *)g_race_result_state + 48);
        slot_menu_begin_close((char *)g_race_result_state + 88);
        ((struct Page *)g_race_result_state)->timer = -1;
        push_page__9QuickMenuP12BaseMenuPage((TailMenu *)menu, page);
        pushed = 1;
        break;
    }
    return pushed;
}

extern void slot_menu_draw(void *, void *, KeyText *);
extern void drawTextSlot();
void race_draw_license_prize_page(TailPage *page)
{
    struct Page { char pad[1672]; int active; short timer; } *p;
    unsigned long *draw = page->draw;
    char *menu = (char *)g_race_tail_menu;
    KeyText *text = (KeyText *)(menu + 532);
    slot_menu_draw((char *)g_race_result_state + 88, draw, text);
    drawTextSlot((char *)g_race_result_state + 4, draw, 176, 200, text);
    drawTextSlot((char *)g_race_result_state + 48, draw, 176, 300, text);
    p = (struct Page *)g_race_result_state;
    if (p->active && p->timer >= RACE_FADE_FRAMES * 2)
        race_draw_model_preview((char *)p + 1680, menu + 192, menu + 208, (char *)p + 2004, 1);
}

struct RaceChoice { char *text; signed char result, action; };
extern struct RaceChoice g_license_menu_choices[];
extern RacePageLabel g_license_upper_value_panel_label[], g_license_lower_value_panel_label[];
extern short g_license_choice_list[];
extern int g_license_instruction_panel_template[];
extern void race_prepare_license_test_text(unsigned int group, int item);

void race_init_license_test_menu_page(int mode)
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

int race_update_license_test_menu_page(int active)
{
    extern RacePage g_race_shared_message_page;
    struct Row { short pad[2], height, rest[9], offset, gap[1], text[24], end, extra; };
    struct State { char pad[1048]; struct Row row[2]; short item, gap; short panel[34], panel2[14], timer; };
    int close = 0;
    int result = 0;
    TailMenu *menu = g_race_tail_menu;
    short *page = *(short **)((char *)menu + 456);
    TailPadInput *input = &menu->input;
    int group = get_race_setup_50d00()[11];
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
            set_sound_mode(2);
            page[13] = 0;
            break;
        default:
            {
                unsigned char *base = &g_race_block_base;
                unsigned char *config = base + 0xbfd8;
                config[143] = choice;
                base[31886] = choice;
            }
            set_sound_mode(3);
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
            set_sound_mode(6);
            break;
        case -2:
            if ((g_license_choice_list[3] == 0) & (input != 0)) {
                buttons = input[0].buttons | input[1].buttons;
                if (buttons & 4) {
                    set_sound_mode(5);
                    if (--((struct State *)g_race_result_state)->item < 0)
                        ((struct State *)g_race_result_state)->item = 9;
                    ((struct State *)g_race_result_state)->timer = RACE_FADE_FRAMES * 2 / 3;
                    race_prepare_license_test_text(group, ((struct State *)g_race_result_state)->item);
                }
                if (buttons & 8) {
                    set_sound_mode(5);
                    if (++((struct State *)g_race_result_state)->item >= 10)
                        ((struct State *)g_race_result_state)->item = 0;
                    ((struct State *)g_race_result_state)->timer = RACE_FADE_FRAMES * 2 / 3;
                    race_prepare_license_test_text(group, ((struct State *)g_race_result_state)->item);
                }
            }
            break;
        case -4:
        case -1:
            set_sound_mode(0);
            break;
        default:
            if (choice == 0) {
                set_sound_mode(1);
                setMenuListCursor(g_license_choice_list, 2);
            } else if (choice == 2) {
                set_sound_mode(1);
                ((char *)g_race_result_state)[361] = g_license_notice_default_choice != 0;
                slot_menu_open((char *)g_race_result_state + 236);
                page[13] = 1;
            } else {
                set_sound_mode(3);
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

struct MapRect {
    short x, y, w, h;
};
extern int g_license_fade_base_color, g_license_instruction_rule_color;
extern struct MapRect *menu_alloc_clip(void *, unsigned int);

static void race_draw_license_instruction_rule(void *draw, int y, int fade)
{
    unsigned int color = menu_interpolate_color((unsigned char *)&g_license_fade_base_color, (unsigned char *)&g_license_instruction_rule_color, fade, 128);
    struct MapRect *line = menu_alloc_clip(draw, color);

    line->x = 126;
    line->y = y;
    line->w = 352;
    line->h = 1;
}

void race_draw_license_test_menu_page(TailPage *page)
{
    extern int g_license_header_rule_base_color, g_license_header_rule_color, g_license_instruction_color;
    extern char g_license_selection_header_text[];
    extern int menu_get_gauge_transition_level(void *);
    extern int drawSpacedTextRightAligned();
    extern void menu_draw_transition_gauge();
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
#if GT2_STANDARD_LAYOUT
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
#if GT2_STANDARD_LAYOUT
        race_draw_license_instruction_text(draw, 15, 326, fade);
#endif
    }
    menu_draw_transition_gauge(&((struct State *)g_race_result_state)->panel2, draw, 0, 300);
    gpu_alloc_draw_mode(draw, 544);
}

extern int g_license_split_row_number_color, g_license_split_row_label_color;
extern char g_race_empty_record_text[];
extern int drawSpacedTextRightAligned();
extern void DrawRoundedEndBox();
static void race_draw_license_record_row(void *draw, char *rows, char *label, int index, int originX, int originY, int fade)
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

static void race_draw_license_record_list(void *draw, int x, int y, int time)
{
    struct State { char pad[1340]; char rows[5][32]; short count, index; };
    struct Record { char pad[104]; char labels[5][12]; };
    struct State *state = (struct State *)g_race_result_state;
    unsigned char *base = &g_race_block_base;
    unsigned char *event = base + 0xbf7c;
    struct Record *record = (struct Record *)(base + (event[11] * 1640 + 5144)) + state->index;
    char *rows = state->rows[0];
    int count = state->count;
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
static void race_prepare_license_record_rows(int group, int index)
{
    struct Entry { int value; int rest[4]; };
    struct Record { int header; struct Entry entries[5]; char pad[60]; };
    struct State { char pad[1340]; char rows[5][32]; short count; };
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
            race_init_split_time_row(((struct State *)g_race_result_state)->rows[i], -1, (unsigned int)entry, colors);
            count++;
        }
    }
    ((struct State *)g_race_result_state)->count = count;
}

extern void menu_advance_gauge_transition(void *);
void race_init_license_records_page(void)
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

int race_update_license_records_page(int active)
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
#if GT2_VIDEO_PAL
    enum { frameLimit = 37, fadeLimit = 106 };
#else
    enum { frameLimit = 45, fadeLimit = 128 };
#endif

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
            set_sound_mode(7);
            ((struct State *)g_race_result_state)->fade = 0;
            if (--((struct State *)g_race_result_state)->index < 0)
                ((struct State *)g_race_result_state)->index = 9;
            race_prepare_license_record_rows(group, ((struct State *)g_race_result_state)->index);
        }
        if (buttons & 8) {
            set_sound_mode(7);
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
            set_sound_mode(3);
            panel = &((struct State *)g_race_result_state)->panel;
            panel->inverse = ~panel->value;
            result = 2;
        }
    }
    return result;
}

void race_draw_license_test_page(TailPage *page)
{

extern int menu_get_gauge_transition_level(void *);
extern void menu_draw_transition_gauge();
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
#if GT2_STANDARD_LAYOUT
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

extern unsigned char g_arcade_tt_choice_4_enabled;
extern int isScreenTransitionMode3FlagSet(void);

unsigned int race_message_page_a_init(unsigned int arg1, unsigned int arg2, unsigned int arg3, unsigned int arg4)
{
    unsigned int var1;

    var1 = startScreenTransitionMode0(arg1, arg2, arg3, arg4);
    return var1;
}

int race_message_page_a_update(int active)
{
    TailPadInput *input = &quick_menu()->input;
    int action = 0;

    if (!active)
        input = 0;
    switch (card_menu_update(input)) {
    case 1:
        set_sound_mode(4);
        action = 2;
        break;
    case 0:
        break;
    }
    return action;
}

unsigned int race_message_page_a_draw(struct RaceLateHookContext *arg1, unsigned int arg2, unsigned int arg3, unsigned int arg4)
{
    unsigned int var1;
    unsigned int var2;

    var1 = arg1->field_08 + 16;
    var2 = drawScreenTransitionLabelsAndItems(var1, arg2, arg3, arg4);
    return var2;
}

unsigned int race_message_page_b_init(unsigned int arg1, unsigned int arg2, unsigned int arg3, unsigned int arg4)
{
    unsigned int var1;

    var1 = startScreenTransitionMode0Alternate(arg1, arg2, arg3, arg4);
    return var1;
}

int race_message_page_b_update(int active)
{
    TailPadInput *input = &quick_menu()->input;
    int action = 0;

    if (!active)
        input = 0;
    switch (card_menu_update(input)) {
    case 1:
        set_sound_mode(4);
        action = 2;
        break;
    case 0:
        break;
    }
    return action;
}

unsigned int race_message_page_b_draw(struct RaceLateHookContext *arg1, unsigned int arg2, unsigned int arg3, unsigned int arg4)
{
    unsigned int var1;
    unsigned int var2;

    var1 = arg1->field_08 + 16;
    var2 = drawScreenTransitionLabelsAndItems(var1, arg2, arg3, arg4);
    return var2;
}

unsigned int race_message_page_c_init(unsigned int arg1, unsigned int arg2, unsigned int arg3, unsigned int arg4)
{
    unsigned int var1;

    var1 = startScreenTransitionMode3(arg1, arg2, arg3, arg4);
    return var1;
}

int race_transition_message_page_update(int active)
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
            unsigned char *base = &g_race_block_base;
            unsigned char *flags = base + 0xbcc4;
            flags[6] = 1;
            g_arcade_tt_choice_4_enabled = 1;
        }
        set_sound_mode(4);
        action = 2;
        break;
    case 0:
        break;
    }
    return action;
}

unsigned int race_transition_message_page_draw(struct RaceLateHookContext *arg1, unsigned int arg2, unsigned int arg3, unsigned int arg4)
{
    unsigned int var1;
    unsigned int var2;

    var1 = arg1->field_08 + 16;
    var2 = drawScreenTransitionLabelsAndItems(var1, arg2, arg3, arg4);
    return var2;
}

unsigned int race_shared_record_page_init(unsigned int arg1, unsigned int arg2, unsigned int arg3, unsigned int arg4)
{
    return startScreenTransitionMode4WithBuffer(0, arg2, arg3, arg4);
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
            set_sound_mode(4);
            action = 2;
        } else {
            push_page__9QuickMenuP12BaseMenuPage(menu, (void *)g_race_record_next_page);
            set_sound_mode(3);
            action = 1;
        }
        break;
    case 0:
        break;
    }
    return action;
}

extern short g_race_results_third_panel_timing[], g_race_results_third_panel_timing_steps[];
extern unsigned int menu_get_transition_level(short *p);
extern int getMenuListFadeLevel();
extern void menu_draw_transition_gauge();

unsigned int race_shared_record_page_draw(struct RaceLateHookContext *arg1, unsigned int arg2, unsigned int arg3, unsigned int arg4)
{
    unsigned int var1;
    unsigned int var2;

    var1 = arg1->field_08 + 16;
    var2 = drawScreenTransitionLabelsAndItems(var1, arg2, arg3, arg4);
    return var2;
}

unsigned int race_init_message_buffer(unsigned int arg1)
{
    unsigned int *msg = g_race_message_context.state;

    msg[0] = arg1;
    msg[2] = (unsigned int)&g_race_message_auxiliary_state;
    msg[1] = g_race_double_byte_font;
    return card_menu_bind_transition_state(msg);
}

unsigned int race_init_secondary_message_buffer(unsigned int arg1)
{
    unsigned int *msg = g_race_message_context.state;

    msg[0] = arg1;
    msg[2] = (unsigned int)&g_race_message_auxiliary_state;
    msg[1] = g_race_double_byte_font;
    return card_menu_bind_transition_state(msg);
}

unsigned int race_init_message_buffer_with_extra_args(unsigned int arg1, unsigned int arg2, unsigned int arg3)
{
    unsigned int *msg = g_race_message_context.state;

    msg[0] = arg1;
    msg[2] = (unsigned int)&g_race_message_auxiliary_state;
    msg[1] = g_race_double_byte_font;
    return card_menu_bind_transition_state(msg);
}

unsigned int race_init_message_buffer_with_next_page(unsigned int arg1, unsigned int arg2)
{
    unsigned int *msg = g_race_message_context.state;

    msg[0] = arg2;
    msg[2] = (unsigned int)&g_race_message_auxiliary_state;
    msg[1] = g_race_double_byte_font;
    g_race_record_next_page = arg1;
    return card_menu_bind_transition_state(msg);
}

static int race_results_lap_list_callback(void *draw, void *arg2, int arg3)
{
    struct State {
        short dual;
        char pad[22];
        int left[10], right[10];
        short labels[20], count, delay;
        char gap[1056];
        struct RaceSettingsPanel panel;
    };
    struct Anim { short pad[14], delay, gap[4], phase; };
    struct Item { struct Anim *anim; int *ot; int pad; short x, y, brightness; };
    int result = 0;
    int level;
    int *ot = ((struct Item *)arg2)->ot;
    struct Anim *anim = ((struct Item *)arg2)->anim;
    int brightness = ((struct Item *)arg2)->brightness;
    int x = 250, x2, y;
    int *colors = (int *)&g_race_results_panel_number_style;
    struct { int data[7]; char flag; } storage, *text;
    struct { int value; short label; } left, right;
#define STATE ((struct State *)g_race_result_state)
    initKeyText(&storage, 6);
    text = &storage;
    text->flag = 1;
    if (STATE->dual)
        x = 210;
    x2 = x + 90;
    switch ((int)draw) {
    case 1: {
        level = (short)(++STATE->count / 10);
        if (level > 4)
            level = 4;
        anim->delay = STATE->delay = g_race_results_third_panel_timing_steps[level];
        g_race_results_third_panel_timing[1] = 0;
        STATE->panel = g_race_results_third_panel;
        STATE->panel.index = 0;
        setMenuListCursor(anim, arg3 - 2);
        break;
    }
    case 4:
        y = ((struct Item *)arg2)->y + 8;
        if (anim->phase >= 0) {
            if (arg3 < STATE->count) {
                int label = STATE->labels[arg3];
                int value = STATE->left[arg3];
                left.label = label;
                left.value = value;
                if (STATE->dual) {
                    right.value = STATE->right[arg3];
                    right.label = -1;
                }
                brightness = brightness * 100 >> 7;
                if (arg3 == STATE->count - 1) {
                    brightness = brightness * (int)menu_get_transition_level(g_race_results_third_panel_timing) >> 7;
                    if (g_race_results_third_panel_timing[1] != g_race_results_third_panel_timing[0]) {
                        int offset;
                        level = 128 - brightness;
                        if (level < 0) level = 0;
                        if (level > 128) level = 128;
                        offset = level >> 2;
                        colors[0] = colors[1] = level | level << 8 | level << 16 | 0x2000000;
                        race_draw_time_with_optional_number(&left, (unsigned int)(ot + 1), text, x - offset, y, colors, 1);
                        race_draw_time_with_optional_number(&left, (unsigned int)(ot + 1), text, x + offset, y, colors, 1);
                        if (STATE->dual) {
                            race_draw_time_with_optional_number(&left, (unsigned int)(ot + 1), text, x2 - offset, y, colors, 1);
                            race_draw_time_with_optional_number(&left, (unsigned int)(ot + 1), text, x2 + offset, y, colors, 1);
                        }
                    }
                }
                colors[0] = brightness | brightness << 8 | brightness << 16;
                colors[1] = (brightness >> 1) | (brightness >> 1) << 8 | brightness << 16;
                race_draw_time_with_optional_number(&left, (unsigned int)(ot + 1), &storage, x, y, colors, 0);
                if (STATE->dual)
                    race_draw_time_with_optional_number(&right, (unsigned int)(ot + 1), &storage, x2, y, colors, 0);
            }
            if (arg3 == STATE->count - 1) {
                menu_draw_transition_gauge(&STATE->panel, ot, ((struct Item *)arg2)->x - 70, y - 16);
                gpu_alloc_draw_mode(ot, 544);
            }
        }
        if (anim->phase < -1) {
            int label, value;
            level = getMenuListFadeLevel(anim);
            label = STATE->labels[arg3];
            value = STATE->left[arg3];
            left.label = label;
            left.value = value;
            if (STATE->dual) {
                right.value = STATE->right[arg3];
                right.label = -1;
            }
            brightness = brightness * 100 >> 7;
            brightness = brightness * level >> 7;
            colors[0] = brightness | brightness << 8 | brightness << 16;
            colors[1] = (brightness >> 1) | (brightness >> 1) << 8 | brightness << 16;
            race_draw_time_with_optional_number(&left, (unsigned int)(ot + 1), &storage, x, y, colors, 0);
            if (STATE->dual)
                race_draw_time_with_optional_number(&right, (unsigned int)(ot + 1), &storage, x2, y, colors, 0);
            menu_draw_transition_gauge(&STATE->panel, ot, ((struct Item *)arg2)->x - 70, y - 16);
            gpu_alloc_draw_mode(ot, 544);
        }
        break;
    case 8:
        result = 1;
        break;
    }
#undef STATE
    return result;
}

extern RacePage g_race_champion_next_page[];

static unsigned int race_results_init_player_icon(unsigned int arg1)
{
    struct PrizeIcon { short kind; short count; unsigned int value; unsigned char flag, mode; } *icon;
    char *state = (char *)g_race_result_state;
    char *base = (char *)&g_race_context;

    icon = (struct PrizeIcon *)(state + 148);
    icon->mode = 64;
    icon->flag = 1;
    icon->kind = 0x7fd7;
    icon->count = 9;
    icon->value = *(unsigned int *)(base - (int)arg1 * -2880 + 2560);
    return initArcadeRingGeometry(state + 160, 0x60000, icon, state);
}

static void race_results_init_view(unsigned int arg1, unsigned int arg2, unsigned int arg3, unsigned int arg4)
{
    unsigned int var1;
    unsigned int var2;
    unsigned int var3;
    unsigned int var4;
    unsigned int var5;
    unsigned int local_18;

    *(unsigned char *)(void *)(212 + arg1) = 1;
    var1 = arg1 + 172;
    *(unsigned short *)(void *)var1 = 94;
    var2 = arg1 + 174;
    *(unsigned short *)(void *)var2 = 0x1500;
    *(unsigned int *)(void *)(arg1 + 168) = 0x80000;
    *(unsigned short *)(void *)(arg1 + 196) = 352;
    *(unsigned short *)(void *)(arg1 + 198) = 300;
    *(short *)(void *)(arg1 + 200) = -176;
    *(unsigned short *)(void *)(arg1 + 202) = 176;
    *(unsigned short *)(void *)(arg1 + 204) = 133;
    *(short *)(void *)(arg1 + 206) = -52;
    *(unsigned short *)(void *)(arg1 + 208) = 400;
    *(unsigned char *)(void *)(arg1 + 213) = 0;
    *(unsigned int *)(void *)(arg1 + 216) = 0x3e3e3e;
    *(unsigned short *)(void *)(arg1 + 176) = 0;
    *(unsigned int *)(void *)(arg1 + 180) = 0;
    *(unsigned int *)(void *)(arg1 + 184) = 0;
    *(unsigned int *)(void *)(arg1 + 188) = 0;
    *(unsigned int *)(void *)(arg1 + 164) = 0;
    *(unsigned int *)(void *)(arg1 + 160) = 0;
    *(unsigned short *)(void *)(arg1 + 192) = 0;
    *(unsigned short *)(void *)(arg1 + 194) = 0;
    *(unsigned short *)(void *)(arg1 + 210) = 0x7fff;
    *(unsigned int *)(void *)arg1 = 0;
    var3 = disp_wait_vsync(0, arg2, arg3, arg4);
    local_18 = var3;
    var4 = next_seeded_random(&local_18);
    *(unsigned short *)(void *)var2 = var4 & 4095;
    next_seeded_random(&local_18);
    next_seeded_random(&local_18);
    var5 = next_seeded_random(&local_18);
    *(unsigned short *)(void *)var1 = (var5 & 127) + 80;
}

static void race_results_update_view(struct RaceLateHookContext *arg1, int arg2)
{
    arg1->field_ae = arg1->field_ae + 12 & 0x3fff;
    if (arg2 > 64400)
        arg1->field_a8 += 0x8000;
}

static unsigned int race_results_has_record_choice(void)
{
    unsigned int result = 1;

    switch (get_race_mode_50d00()) {
    case 0:
    case 2:
    case 11:
        result = 0;
    }
    if (get_race_setup_50d00()[9] == 0)
        result = 0;
    return result;
}

static void race_results_prepare_record_entry(void)
{
    struct Message { int car_id; int amount; char name[16]; } msg;
    char *base = (char *)&g_race_block_base;
    unsigned char *setup;
    struct Message *ptr;
    char *rec;
    int id = -1;
    int money;
    int points, mode;

    setup = get_race_setup_50d00();
    msg.car_id = *(int *)(setup + 92);
    rec = base + 0xc5a8;
    money = *(int *)(rec + 208);
    points = *(unsigned short *)(rec + 224);
    ptr = &msg;
    strcpy(ptr->name, g_license_empty_prefix);
    mode = get_race_mode_50d00();
    switch (mode) {
    case 7:
        ptr->amount = money;
        id = insert_ranked_record_if_better(base + 14984, ptr, 0);
        break;
    case 8:
        ptr->amount = money;
        id = insert_ranked_record_if_better(base + 15148, ptr, 0);
        break;
    case 9:
        ptr->amount = points;
        id = insert_ranked_record_if_better(base + 15312, ptr, 1);
        break;
    }
    *(short *)&g_race_result_state->hold = id;
    g_race_result_state->number[0] = money;
    g_race_result_state->number[1] = points;
}

void race_results_menu_init(int mode)
{
    LatePageState *state = late_menu()->state;
    unsigned int buf = ((unsigned int)g_race_result_state + 1603) & ~3;

    state->countdown = 24;
    state->mode = mode;
    race_init_message_buffer_with_next_page((unsigned int)g_race_champion_next_page, buf);
}

extern void call_cd_stream_play_track(int);

int race_results_menu_update(void)
{
    LatePageState *state = late_menu()->state;
    int action = 0;

    if (state->countdown > 0 && --state->countdown == 0) {
        if (state->mode == 1) {
            action = 4;
        } else {
            char *page = (char *)&g_race_detailed_results_page;
            switch (get_race_mode_50d00()) {
            case 7:
            case 8:
            case 9:
                page = (char *)&g_race_compact_results_page;
                race_results_prepare_record_entry();
                if (*(short *)&g_race_result_state->hold >= 0)
                    page = (char *)&g_race_results_name_entry_page;
                call_cd_stream_play_track(8);
                break;
            }
            push_page__9QuickMenuP12BaseMenuPage(late_menu(), page);
            action = 1;
        }
    }
    return action;
}

void race_results_menu_draw(void)
{
}

void race_detailed_results_init(void)
{
    struct LapEntry {
        int time;
        int rest[4];
    };
    struct PlayerResult {
        short rank;
        short total_laps;
        short lap_count;
        short pad_6;
        struct LapEntry laps[10];
        int best_lap;
        char pad_d4[36];
        int total_time;
    };
    struct State {
        short dual;
        short count;
        int pad_4;
        int total[2];
        int best[2];
        int left[10];
        int right[10];
        short labels[10];
        short labels2[10];
        short shown_count;
        short delay;
    };
    extern void update_progress_flags_and_count(unsigned char *, int, int);
    extern int race_get_logged_lap_time();
    extern void race_init_centered_label_panel(void *, int);
    extern void initMenuDialog(void *, void *);
    extern char g_race_vs_winner_messages[], g_race_detailed_results_shared_panel_text[];
    extern char *g_race_results_rank_labels[];
    extern int g_race_results_rank_colors[];
    extern short g_race_results_shared_panel_timing[], g_race_results_second_panel_timing[], g_race_results_third_panel_timing[];

    char *menu;
    unsigned char *base;
    short *page;
    unsigned char *setup;
    struct PlayerResult *p1, *p2;
    int winner;
    int bgm;
    int is_vs;
    struct State *state;

    winner = 0;
    bgm = 8;
    menu = (char *)g_race_tail_menu;
    base = &g_race_block_base;
    page = *(short **)(menu + 456);
    setup = base + 0xbf7c;
    p1 = (struct PlayerResult *)(base + 0xc5a8);
    p2 = (struct PlayerResult *)(base + 0x10ac0);
    is_vs = setup[10] == 0;

    g_race_result_state->phase = is_vs;
    if (is_vs) {
        char *label = g_race_vs_winner_messages;
        int r1 = p1->rank;
        int r2 = p2->rank;
        if ((r1 > 0) & (r2 > 0)) {
            if (r1 >= r2) {
                unsigned short *scores = (unsigned short *)(base + 184);
#if GT2_NTSC_ARCADE
                label += 24;
#else
                label += 23;
#endif
                scores[35]++;
                winner = 1;
            } else {
                unsigned short *scores = (unsigned short *)(base + 184);
                scores[34]++;
            }
        } else {
            int finished = r1 > 0;
            if (finished) {
                unsigned short *scores = (unsigned short *)(base + 184);
                scores[34]++;
            } else {
                unsigned short *scores = (unsigned short *)(base + 184);
#if GT2_NTSC_ARCADE
                label += 24;
#else
                label += 23;
#endif
                scores[35]++;
                winner = 1;
            }
        }
        initTextSlot((char *)g_race_result_state + 840, &g_race_results_text_box, label);
        *(int *)((char *)g_race_result_state + 860) = g_race_results_rank_colors[0];
        *(struct RaceSettingsPanel *)((char *)g_race_result_state + 880) = g_race_results_main_panel;
        *(short *)((char *)g_race_result_state + 904) = -1;
    } else {
        int place = p1->rank - 1;
        if ((setup[9] == 0) & (setup[10] == 4)) {
            if ((place == 0) & (*(signed char *)(setup + 1406) >= 0)) {
                update_progress_flags_and_count(base + 184, *(signed char *)(setup + 1406), *(signed char *)(setup + 1407));
            }
        }
        if ((unsigned)place >= 6)
            place = 0;
        initTextSlot((char *)g_race_result_state + 840, &g_race_results_text_box, g_race_results_rank_labels[place]);
        *(int *)((char *)g_race_result_state + 860) = g_race_results_rank_colors[place];
        *(struct RaceSettingsPanel *)((char *)g_race_result_state + 880) = g_race_results_main_panel;
        *(short *)((char *)g_race_result_state + 904) = -1;
        if (place != 0)
            bgm = 19;
    }
    state = (struct State *)g_race_result_state;
    state->total[0] = p1->total_time;
    state->total[1] = p2->total_time;
    state->best[0] = p1->best_lap;
    state->best[1] = p2->best_lap;
    if (is_vs) {
        int count = p1->lap_count;
        int start = p1->total_laps - count;
        int i;
        if (count < p2->lap_count) {
            count = p2->lap_count;
            start = p2->total_laps - count;
        }
        state->count = count;
        for (i = 0; ; i++) {
            int lap;
            struct State *left, *right;
            if (i >= count) break;
            lap = i + start;
            left = (struct State *)g_race_result_state;
            left->left[i] = race_get_logged_lap_time(p1, lap);
            right = (struct State *)g_race_result_state;
            right->labels[i] = lap + 1;
            right->right[i] = race_get_logged_lap_time(p2, lap);
            ((struct State *)g_race_result_state)->labels2[i] = lap + 1;
        }
    } else {
        int i = 0;
        int count;
        struct State *single;
        count = p1->lap_count;
        ((struct State *)g_race_result_state)->count = count;
        for (;;) {
            single = (struct State *)g_race_result_state;
            if (i < single->count) {
                int offset = 8 + i * sizeof(struct LapEntry);
                int lap;
                int number;
                int second;

                single->left[i] = *(int *)((char *)p1 + offset);
                lap = p1->total_laps - p1->lap_count;
                single->labels[i] = lap + (number = i + 1);
                single->right[i] = *(int *)((char *)p2 + offset);
                second = p2->total_laps - p2->lap_count + number;
                single->labels2[i] = second;
                i = number;
            } else {
                break;
            }
        }
    }
    page[10] = 0;
    page[11] = -1;
    page[12] = 0;
    race_results_init_player_icon(winner);
    ((void (*)())race_results_init_view)((char *)g_race_result_state + 472);
    {
        unsigned char *data = &g_race_block_base;
        ((void (*)())race_init_centered_label_panel)((char *)g_race_result_state + 692, data + 0xbf9c, menu + 532);
    }
    *(short *)((char *)g_race_result_state + 716) = 0;
    startTextSlotReveal((char *)g_race_result_state + 720, -1);
    race_init_value_panel((char *)g_race_result_state + 760, &g_race_results_title_label);
    {
        char *row = (char *)&g_race_results_shared_panel_label;
        *(char **)(row + 8) = g_race_detailed_results_shared_panel_text;
        race_init_value_panel((char *)g_race_result_state + 908, row);
    }
    g_race_results_shared_panel_timing[1] = -1;
    *(struct RaceSettingsPanel *)((char *)g_race_result_state + 988) = g_race_results_shared_panel;
    *(short *)((char *)g_race_result_state + 1012) = -1;
    race_init_value_panel((char *)g_race_result_state + 1016, &g_race_results_second_panel_label);
    g_race_results_second_panel_timing[1] = -1;
    *(struct RaceSettingsPanel *)((char *)g_race_result_state + 1096) = g_race_results_second_panel;
    {
        struct State *panel = (struct State *)g_race_result_state;
        int count = panel->count;
        *(short *)((char *)panel + 1120) = -1;
        panel->shown_count = 0;
        panel->delay = 0;
        *(short *)g_race_detailed_results_page_state = count;
    }
    initMenuList(g_race_detailed_results_page_state, race_results_lap_list_callback, 0);
    {
        int delay = ((struct State *)g_race_result_state)->delay;
        *(short *)(g_race_detailed_results_page_state + 7) = delay;
    }
    race_init_value_panel((char *)g_race_result_state + 1124, &g_race_results_third_panel_label);
    g_race_results_third_panel_timing[1] = -1;
    *(struct RaceSettingsPanel *)((char *)g_race_result_state + 1204) = g_race_results_third_panel;
    *(short *)((char *)g_race_result_state + 1228) = -1;
    slot_menu_init((char *)g_race_result_state + 1272, &g_race_results_notice, 0);
    initMenuDialog((char *)g_race_result_state + 1420, &g_race_results_prompt);
    call_cd_stream_play_track(bgm);
}

extern void openMenuDialog(void *);
extern void startMenuDialogClose(void *);
extern int updateMenuDialog(void *, TailPadInput *);

int race_detailed_results_update(int active)
{
    extern short g_race_results_shared_panel_timing[], g_race_results_second_panel_timing[], g_race_results_third_panel_timing[];
    extern void menu_advance_transition_timer(void *);
    extern void menu_clamp_selection(void *, int, int);
    extern void race_advance_text_animation_timer(unsigned int);
    extern RacePage g_race_champion_next_page[];
    struct Row { short pad[2], height, rest[9], offset, gap, text[24], end, extra; };
    struct Panel { short pad[2], height, rest[9], offset, gap; };
    struct State { short pad, count; char gap1[140]; short limit; char gap2[546]; struct Panel top; char title[40]; struct Row first; char label[40]; struct Panel left; struct Row second; struct Panel right; struct Row third; struct Panel middle; struct Row fourth; struct Panel bottom; char footer[40], choice[148], confirm[1]; };
    TailMenu *menu = g_race_tail_menu;
    short *page = *(short **)((char *)menu + 456);
#if GT2_VIDEO_PAL
    enum { readyFrame = 136, exitDelay = -14 };
#else
    enum { readyFrame = 163, exitDelay = -17 };
#endif
    TailPadInput *input = 0;
    int done = 0;
    int frame = page[10];
    char *next;
    int result;
    int blocked, ready;

    if (!page[12])
        frame++;
    switch (frame) {
    case 2 * RACE_FADE_FRAMES:
        page[11] = 0;
        break;
    case 4 * RACE_FADE_FRAMES:
        {
            struct Row *row = &((struct State *)g_race_result_state)->first;
            row->offset = 0;
            startTextSlotReveal(row->text, -1);
            row->end = 0;
        }
        break;
    case 5 * RACE_FADE_FRAMES:
        startTextSlotReveal(((struct State *)g_race_result_state)->label, -1);
        ((struct State *)g_race_result_state)->left.offset = 0;
        break;
    case 6 * RACE_FADE_FRAMES:
        {
            struct Row *row = &((struct State *)g_race_result_state)->second;
            row->offset = 0;
            startTextSlotReveal(row->text, -1);
            row->end = 0;
        }
        break;
    case 7 * RACE_FADE_FRAMES:
        g_race_results_shared_panel_timing[1] = 0;
        ((struct State *)g_race_result_state)->right.offset = 0;
        break;
    case 8 * RACE_FADE_FRAMES:
        {
            struct Row *row = &((struct State *)g_race_result_state)->third;
            row->offset = 0;
            startTextSlotReveal(row->text, -1);
            row->end = 0;
        }
        break;
    case 9 * RACE_FADE_FRAMES:
        g_race_results_second_panel_timing[1] = 0;
        ((struct State *)g_race_result_state)->middle.offset = 0;
        break;
    case 10 * RACE_FADE_FRAMES:
        {
            struct Row *row = &((struct State *)g_race_result_state)->fourth;
            row->offset = 0;
            startTextSlotReveal(row->text, -1);
            row->end = 0;
        }
        break;
    case 11 * RACE_FADE_FRAMES:
        startMenuListOpen(g_race_detailed_results_page_state);
        break;
    case 11 * RACE_FADE_FRAMES + 1:
        frame = 11 * RACE_FADE_FRAMES;
        ready = ((struct State *)g_race_result_state)->limit >= ((struct State *)g_race_result_state)->count;
        if (ready) {
            menu_clamp_selection(g_race_detailed_results_page_state, 2, ((struct State *)g_race_result_state)->count - 3);
            frame++;
        }
        break;
    case readyFrame:
        page[12] = 1;
        if (race_results_has_record_choice()) {
            slot_menu_open(((struct State *)g_race_result_state)->choice);
            ((struct State *)g_race_result_state)->choice[125] = 1;
        } else
            openMenuDialog(((struct State *)g_race_result_state)->confirm);
        frame++;
        break;
    }
    page[10] = frame;
    {
        struct State *state = (void *)g_race_result_state;
        menu_advance_gauge_transition(&state->top);
        updateTextSlotTimer(state->title);
    }
    race_update_value_panel(&((struct State *)g_race_result_state)->first);
    updateTextSlotTimer(((struct State *)g_race_result_state)->label);
    menu_advance_gauge_transition(&((struct State *)g_race_result_state)->left);
    race_update_value_panel(&((struct State *)g_race_result_state)->second);
    race_advance_text_animation_timer((unsigned int)g_race_results_shared_panel_timing);
    menu_advance_gauge_transition(&((struct State *)g_race_result_state)->right);
    race_update_value_panel(&((struct State *)g_race_result_state)->third);
    race_advance_text_animation_timer((unsigned int)g_race_results_second_panel_timing);
    menu_advance_gauge_transition(&((struct State *)g_race_result_state)->middle);
    race_update_value_panel(&((struct State *)g_race_result_state)->fourth);
    ready = ((struct State *)g_race_result_state)->limit >= ((struct State *)g_race_result_state)->count;
    if (ready)
        input = &menu->input;
    handleMenuListInput(g_race_detailed_results_page_state, input);
    menu_advance_transition_timer(g_race_results_third_panel_timing);
    menu_advance_gauge_transition(&((struct State *)g_race_result_state)->bottom);
    blocked = frame < readyFrame;
    blocked |= active ^ 1;
    input = &menu->input;
    if (blocked)
        input = 0;
    next = g_race_champion_next_page;
    if (race_results_has_record_choice())
        result = slot_menu_update(((struct State *)g_race_result_state)->choice, input);
    else {
        result = updateMenuDialog(((struct State *)g_race_result_state)->confirm, input);
        switch (result) {
        case -2: break;
        case -1: result = -1; break;
        case 0: result = 1; break;
        }
    }
    switch (result) {
    case -1:
        set_sound_mode(0);
        break;
    case 0:
        next = (char *)&g_race_shared_record_page;
    case 1:
        if (race_results_has_record_choice())
            slot_menu_begin_close(((struct State *)g_race_result_state)->choice);
        else
            startMenuDialogClose(((struct State *)g_race_result_state)->confirm);
        set_sound_mode(3);
        {
            struct State *state = (void *)g_race_result_state;
            struct Panel *panel = &state->top;
            panel->offset = ~panel->height;
            startTextSlotFadeOut(state->title);
        }
        {
            struct Row *row = &((struct State *)g_race_result_state)->first;
            row->offset = ~row->height;
            startTextSlotFadeOut(row->text);
            row->end = exitDelay;
        }
        startTextSlotFadeOut(((struct State *)g_race_result_state)->label);
        {
            struct Panel *panel = &((struct State *)g_race_result_state)->left;
            panel->offset = ~panel->height;
        }
        {
            struct Row *row = &((struct State *)g_race_result_state)->second;
            row->offset = ~row->height;
            startTextSlotFadeOut(row->text);
            row->end = exitDelay;
        }
        {
            struct Label { short height, offset; } *label = (void *)g_race_results_shared_panel_timing;
            label->offset = ~label->height;
        }
        {
            struct Panel *panel = &((struct State *)g_race_result_state)->right;
            panel->offset = ~panel->height;
        }
        {
            struct Row *row = &((struct State *)g_race_result_state)->third;
            row->offset = ~row->height;
            startTextSlotFadeOut(row->text);
            row->end = exitDelay;
        }
        {
            struct Label { short height, offset; } *label = (void *)g_race_results_second_panel_timing;
            label->offset = ~label->height;
        }
        {
            struct Panel *panel = &((struct State *)g_race_result_state)->middle;
            panel->offset = ~panel->height;
        }
        {
            struct Row *row = &((struct State *)g_race_result_state)->fourth;
            row->offset = ~row->height;
            startTextSlotFadeOut(row->text);
            row->end = exitDelay;
        }
        startMenuListClose(g_race_detailed_results_page_state);
        {
            struct Label { short height, offset; } *label = (void *)g_race_results_third_panel_timing;
            label->offset = ~label->height;
        }
        {
            struct Panel *panel = &((struct State *)g_race_result_state)->bottom;
            panel->offset = ~panel->height;
        }
        page[11] = -1;
        push_page__9QuickMenuP12BaseMenuPage(menu, next);
        done = 1;
        break;
    }
    race_results_update_view((void *)((char *)g_race_result_state + 472), *(int *)((char *)menu + 564));
    return done;
}

void race_detailed_results_draw(TailPage *page)
{
    extern void race_draw_centered_label_panel(void *, unsigned long *, int, int, int);
    extern void slot_button_draw(void *, unsigned long *, void *);
    extern void race_draw_value_panel(void *, unsigned int *, int, int, void *);
    extern void menu_draw_transition_gauge();
    extern void race_draw_animated_time_or_speed(short *, int, unsigned int *, int, int, int, int, short *, int, int);
    extern void draw_ui_list(void *, unsigned long *);
    extern void ot_layer_set_clip();
    extern short g_race_results_shared_panel_timing[];
    extern short g_race_results_second_panel_timing[];

    TailMenu *menu = quick_menu();
    LatePageState *sub = ((LateMenu *)menu)->state;
    KeyText *text = ({ &menu->text; });
    unsigned long *draw = page->draw;
    int x = 250;
    int x2;
    short rect[4];

    if (g_race_result_state->phase)
        x = 210;
    race_draw_centered_label_panel((char *)g_race_result_state + 692, draw, 176, 100, (int)text);
    slot_menu_draw((char *)g_race_result_state + 1272, draw, text);
    slot_button_draw((char *)g_race_result_state + 1420, draw, text);
    race_draw_value_panel((char *)g_race_result_state + 760, (unsigned int *)(draw + 2), 40, 136, text);
    drawTextSlot((char *)g_race_result_state + 840, draw, 176, 184, text);
    menu_draw_transition_gauge((char *)g_race_result_state + 880, draw + 1, 96, 136);
    gpu_alloc_draw_mode(draw + 1, 544);
    race_draw_value_panel((char *)g_race_result_state + 908, (unsigned int *)(draw + 2), 40, 210, text);
    menu_draw_transition_gauge((char *)g_race_result_state + 988, draw + 1, 116, 226);
    gpu_alloc_draw_mode(draw + 1, 544);
    race_draw_animated_time_or_speed(g_race_results_shared_panel_timing, (int)(draw + 1), (unsigned int *)text, g_race_result_state->number[0], x, 242, 0, (short *)&g_race_results_medium_number_style, 0, 0);
    x2 = x + 90;
    if (g_race_result_state->phase) {
        race_draw_animated_time_or_speed(g_race_results_shared_panel_timing, (int)(draw + 1), (unsigned int *)text, g_race_result_state->number[1], x2, 242, 0, (short *)&g_race_results_medium_number_style, 0, 0);
    }
    race_draw_value_panel((char *)g_race_result_state + 1016, (unsigned int *)(draw + 2), 40, 257, text);
    menu_draw_transition_gauge((char *)g_race_result_state + 1096, draw + 1, 116, 273);
    gpu_alloc_draw_mode(draw + 1, 544);
    race_draw_animated_time_or_speed(g_race_results_second_panel_timing, (int)(draw + 1), (unsigned int *)text, g_race_result_state->extra, x, 289, 0, (short *)&g_race_results_medium_number_style, 0, 0);
    if (g_race_result_state->phase) {
        race_draw_animated_time_or_speed(g_race_results_second_panel_timing, (int)(draw + 1), (unsigned int *)text, g_race_result_state->ready, x2, 289, 0, (short *)&g_race_results_medium_number_style, 0, 0);
    }
    race_draw_value_panel((char *)g_race_result_state + 1124, (unsigned int *)(draw + 1), 40, 304, text);
    draw_ui_list(g_race_detailed_results_page_state, draw + 2);
    if (sub->mode >= 0) {
        race_draw_model_preview((char *)g_race_result_state + 148, (char *)menu + 192, (char *)menu + 208, (char *)g_race_result_state + 472, 0);
    }
    rect[0] = 0;
    rect[1] = 150;
    rect[2] = 352;
    rect[3] = 300;
    ot_layer_set_clip((char *)menu + 192, rect);
    ot_layer_set_clip((char *)menu + 208, rect);
}

void race_results_name_entry_init(void)
{
    LateNameField *field;
    char *base;

    late_menu()->state->countdown = RACE_FADE_FRAMES * 2;
    initMenuChoiceList((unsigned int)g_race_result_state + 1480, &g_race_results_name_input);
    field = (LateNameField *)((char *)g_race_result_state + 1480);
    base = (char *)&g_race_block_base;
    field->text = base + 0x7c8f;
    field->length = 11;
    field->scale = 256;
}

extern void set_name_slot_text(void *, unsigned int, char *);

int race_results_name_entry_update(void)
{
    LateMenu *menu = late_menu();
    LatePageState *state = menu->state;
    TailPadInput *input = &menu->input;
    int changed = 0;

    if (state->countdown > 0 && --state->countdown == 0) {
        LateNameField *field;
        openTextEntryKeyboard((char *)g_race_result_state + 1480);
        field = (LateNameField *)(1480 + (char *)g_race_result_state);
        field->field_1c = strlen(field->text);
    }
    switch (handleMenuChoiceListInput((char *)g_race_result_state + 1480, input)) {
    case -2:
        break;
    case -1:
        set_sound_mode(0);
        break;
    case 0:
        {
            char *base;
#if GT2_NTSC_ARCADE
            char *entry;

            set_sound_mode(3);
            base = (char *)&g_race_block_base;
            switch (get_race_mode_50d00()) {
            case 7:
                entry = base - *(short *)&g_race_result_state->hold * -20;
                strcpy(entry + 14996, base + 0x7c8f);
                break;
            case 8:
                entry = base - *(short *)&g_race_result_state->hold * -20;
                strcpy(entry + 15160, base + 0x7c8f);
                break;
            case 9:
                entry = base - *(short *)&g_race_result_state->hold * -20;
                strcpy(entry + 15324, base + 0x7c8f);
                break;
            }
            changed = 1;
            closeTextEntryKeyboard((char *)g_race_result_state + 1480);
            push_page__9QuickMenuP12BaseMenuPage(g_race_tail_menu, &g_race_compact_results_page);
#else
            unsigned char *setup;

            set_sound_mode(3);
            base = (char *)&g_race_block_base;
            setup = (unsigned char *)(base + 0xbf7c);
            switch (setup[10]) {
            case 7:
                set_name_slot_text(base + 14984, ((short *)g_race_result_state)[1], base + 0x7c8f);
                break;
            case 8:
                set_name_slot_text(base + 15148, ((short *)g_race_result_state)[1], base + 0x7c8f);
                break;
            case 9:
                set_name_slot_text(base + 15312, ((short *)g_race_result_state)[1], base + 0x7c8f);
                break;
            }
            closeTextEntryKeyboard((char *)g_race_result_state + 1480);
            push_page__9QuickMenuP12BaseMenuPage(g_race_tail_menu, &g_race_compact_results_page);
            changed = 1;
#endif
        }
        break;
    }
    return changed;
}

unsigned int race_results_name_entry_draw(struct RaceLateHookContext *arg1, unsigned int arg2, unsigned int arg3, unsigned int arg4)
{
    unsigned int value = arg1->field_08;

    return drawTransitionScreenDetail((char *)g_race_result_state + 1480, value, arg3, arg4);
}

void race_compact_results_init(void)
{
    struct RowCfg {
        int pad[2];
        char *text;
    };
    struct State {
        short pad0, rank;
        char pad4[468];
        char view[288];
        char first[80];
        char label[20];
        int color;
        char label_pad[16];
        struct RaceSettingsPanel left;
        char second[80];
        struct RaceSettingsPanel right;
        char gap[256];
        char choice[128];
    };
    extern char g_race_compact_results_unranked_text[], g_race_compact_results_second_panel_text[];
    extern char *g_race_results_rank_labels[];
    extern int g_race_results_rank_colors[];
    extern short g_race_results_shared_panel_timing[];

    char *menu = (char *)g_race_tail_menu;
    short *page = *(short **)(menu + 456);
    int rank = ((struct State *)g_race_result_state)->rank;
    int color;
    char *label;
    char *cfg;
    struct RowCfg *row;

    page[10] = 0;
    page[11] = -1;
    page[12] = 0;
    race_init_value_panel(((struct State *)g_race_result_state)->first, &g_race_results_title_label);
    label = g_race_compact_results_unranked_text;
    color = 0x1652c4;
    cfg = (char *)&g_race_results_text_box;
    *(short *)(cfg + 12) = 225;
    if ((unsigned)rank < 10) {
        label = g_race_results_rank_labels[rank];
        color = g_race_results_rank_colors[rank];
        *(short *)(cfg + 12) = 200;
    }
    initTextSlot(((struct State *)g_race_result_state)->label, cfg, label);
    ((struct State *)g_race_result_state)->color = color;
    ((struct State *)g_race_result_state)->left = g_race_results_main_panel;
    ((struct State *)g_race_result_state)->left.index = -1;
    row = (struct RowCfg *)&g_race_results_shared_panel_label;
    row->text = g_race_compact_results_second_panel_text;
    race_init_value_panel(((struct State *)g_race_result_state)->second, row);
    g_race_results_shared_panel_timing[1] = -1;
    ((struct State *)g_race_result_state)->right = g_race_results_shared_panel;
    ((struct State *)g_race_result_state)->right.index = -1;
    slot_menu_init(((struct State *)g_race_result_state)->choice, &g_race_results_notice, 0);
    race_results_init_player_icon(0);
    ((void (*)())race_results_init_view)(((struct State *)g_race_result_state)->view);
}

int race_compact_results_update(int active)
{
    extern short g_race_results_shared_panel_timing[];
    extern void race_advance_text_animation_timer(unsigned int);
    extern RacePage g_race_champion_next_page[];
    struct Row { short pad[2], height, rest[9], offset, gap, text[24], end, extra; };
    struct Panel { short pad[2], height, rest[9], offset, gap; };
    struct State { char pad[760]; struct Row first; char label[40]; struct Panel left; struct Row second; struct Panel right; char gap[256]; char choice[126]; };
    TailMenu *menu = g_race_tail_menu;
    short *page = *(short **)((char *)menu + 456);
#if GT2_VIDEO_PAL
    enum { readyFrame = 96, exitDelay = -14 };
#else
    enum { readyFrame = 115, exitDelay = -17 };
#endif
    int done = 0;
    int frame = page[10];
    char *next;
    int result;
    int blocked;
    TailPadInput *input;

    if (!page[12])
        frame++;
    switch (frame) {
    case 2 * RACE_FADE_FRAMES:
        page[11] = 0;
        break;
    case 4 * RACE_FADE_FRAMES:
        {
            struct Row *row = &((struct State *)g_race_result_state)->first;
            row->offset = 0;
            startTextSlotReveal(row->text, -1);
            row->end = 0;
        }
        break;
    case 5 * RACE_FADE_FRAMES:
        startTextSlotReveal(((struct State *)g_race_result_state)->label, -1);
        ((struct State *)g_race_result_state)->left.offset = 0;
        break;
    case 6 * RACE_FADE_FRAMES:
        {
            struct Row *row = &((struct State *)g_race_result_state)->second;
            row->offset = 0;
            startTextSlotReveal(row->text, -1);
            row->end = 0;
        }
        break;
    case 7 * RACE_FADE_FRAMES:
        g_race_results_shared_panel_timing[1] = 0;
        ((struct State *)g_race_result_state)->right.offset = 0;
        break;
    case readyFrame:
        page[12] = 1;
        slot_menu_open(((struct State *)g_race_result_state)->choice);
        ((struct State *)g_race_result_state)->choice[125] = 1;
        frame = readyFrame + 1;
        break;
    }
    page[10] = frame;
    race_update_value_panel(&((struct State *)g_race_result_state)->first);
    updateTextSlotTimer(((struct State *)g_race_result_state)->label);
    menu_advance_gauge_transition(&((struct State *)g_race_result_state)->left);
    race_update_value_panel(&((struct State *)g_race_result_state)->second);
    race_advance_text_animation_timer((unsigned int)g_race_results_shared_panel_timing);
    menu_advance_gauge_transition(&((struct State *)g_race_result_state)->right);
    blocked = frame < readyFrame;
    blocked |= active ^ 1;
    input = &menu->input;
    if (blocked)
        input = 0;
    next = g_race_champion_next_page;
    result = slot_menu_update(((struct State *)g_race_result_state)->choice, input);
    switch (result) {
    case -1:
        set_sound_mode(0);
        break;
    case 0:
        next = (char *)&g_race_shared_record_page;
    case 1:
        slot_menu_begin_close(((struct State *)g_race_result_state)->choice);
        set_sound_mode(3);
        {
            struct Row *row = &((struct State *)g_race_result_state)->first;
            row->offset = ~row->height;
            startTextSlotFadeOut(row->text);
            row->end = exitDelay;
        }
        startTextSlotFadeOut(((struct State *)g_race_result_state)->label);
        {
            struct Panel *panel = &((struct State *)g_race_result_state)->left;
            panel->offset = ~panel->height;
        }
        {
            struct Row *row = &((struct State *)g_race_result_state)->second;
            row->offset = ~row->height;
            startTextSlotFadeOut(row->text);
            row->end = exitDelay;
        }
        {
            struct Label { short height, offset; } *label = (void *)g_race_results_shared_panel_timing;
            label->offset = ~label->height;
        }
        {
            struct Panel *panel = &((struct State *)g_race_result_state)->right;
            panel->offset = ~panel->height;
        }
        page[11] = -1;
        push_page__9QuickMenuP12BaseMenuPage(menu, next);
        done = 1;
        break;
    }
    race_results_update_view((void *)((char *)g_race_result_state + 472), *(int *)((char *)menu + 564));
    return done;
}

void race_compact_results_draw(TailPage *page)
{
    extern void race_draw_value_panel(void *, unsigned int *, int, int, void *);
    extern void race_draw_animated_time_or_speed(short *, int, unsigned int *, int, int, int, int, short *, int, int);
    extern void ot_layer_set_clip();
    extern short g_race_results_shared_panel_timing[];
    unsigned long *draw = page->draw;
    char *menu = (char *)g_race_tail_menu;
    void *text = menu + 532;
    short *sub = *(short **)(menu + 456);
    int flag = 1;
    int mode;
    unsigned int val;
    short rect[4];

    slot_menu_draw((char *)g_race_result_state + 1272, draw, text);
    race_draw_value_panel((char *)g_race_result_state + 760, (unsigned int *)(draw + 2), 40, 136, text);
    drawTextSlot((char *)g_race_result_state + 840, draw, 176, 184, text);
    menu_draw_transition_gauge((char *)g_race_result_state + 880, draw + 1, 96, 136);
    gpu_alloc_draw_mode(draw + 1, 544);
    race_draw_value_panel((char *)g_race_result_state + 908, (unsigned int *)(draw + 2), 40, 240, text);
    menu_draw_transition_gauge((char *)g_race_result_state + 988, draw + 1, 116, 256);
    gpu_alloc_draw_mode(draw + 1, 544);
    mode = get_race_mode_50d00();
    val = g_race_result_state->number[1];
    switch (mode) {
    case 7:
    case 8:
        val = g_race_result_state->number[0];
        flag = 0;
        break;
    }
    race_draw_animated_time_or_speed(g_race_results_shared_panel_timing, (int)(draw + 1), (unsigned int *)text, val, 176, 272, 0, (short *)&g_race_results_body_number_style, flag, 1);
    if (sub[11] >= 0) {
        race_draw_model_preview((char *)g_race_result_state + 148, menu + 192, menu + 208, (char *)g_race_result_state + 472, 0);
    }
    rect[0] = 0;
    rect[1] = 150;
    rect[2] = 352;
    rect[3] = 300;
    ot_layer_set_clip(menu + 192, rect);
    ot_layer_set_clip(menu + 208, rect);
}

extern unsigned int g_race_settings_color_black, g_race_settings_banner_color_black, g_race_settings_color_light_gray, g_race_settings_color_dark_gray;
extern int ot_alloc_sprite();
extern int drawSpacedText();
static void race_settings_set_category_description(int arg1, int arg2, int arg3, int arg4)
{
    int obj;

    g_race_settings_category_description = arg1;
    if (g_race_settings_menu_active == 0 || g_race_block_base != 0)
        return;
    obj = g_race_double_byte_font;
    resetTextureGlyphCache(obj, arg2, arg3, arg4);
    texture_loader_rasterize_glyph_codes(obj, arg1);
    texture_loader_rasterize_glyph_codes(obj, g_race_settings_selection_description);
}

static void race_settings_set_item_description(int arg1, int arg2, int arg3, int arg4)
{
    int obj;

    g_race_settings_selection_description = arg1;
    if (g_race_settings_menu_active == 0 || g_race_block_base != 0)
        return;
    obj = g_race_double_byte_font;
    resetTextureGlyphCache(obj, arg2, arg3, arg4);
    texture_loader_rasterize_glyph_codes(obj, g_race_settings_category_description);
    texture_loader_rasterize_glyph_codes(obj, arg1);
}

static unsigned int race_forward_third_argument_first(int arg1, unsigned int arg2, unsigned int arg3, unsigned int arg4)
{
    unsigned int var1;

    var1 = apply_car_part_selection(arg3, arg1, arg2, arg4);
    return var1;
}

static int race_settings_count_rows(unsigned int arg1)
{
    int i;

    for (i = 0; i < 8; i++) {
        if (*(void **)(void *)(arg1 + 16 + i * 16) == 0)
            return i;
    }
    return 8;
}

static int race_settings_count_choices(unsigned int arg1, int arg2)
{
    int n = 0;
    void **p = *(void ***)(void *)(arg1 + ((arg2 << 4) + 24));

    for (;;) {
        if (*p == 0)
            return n;
        p += 3;
        n++;
    }
}

static void race_settings_draw_rows(void *menu, void *draw, int selected, int x, int y, int fade, int timer, int settings)
{
    extern Vec3 g_race_font_body;
    struct Choice { char *label; int pad[2]; };
    struct Row { char *label; int pad; struct Choice *choices; short id; unsigned char pad2, flags; };
    struct Menu { int pad[4]; struct Row rows[8]; };
    enum { HIGHLIGHT_FRAMES = GT2_REPLAY_TIMER_TICKS };
    KeyText buf, *text;
    unsigned int color;
    int n = race_settings_count_rows((unsigned)menu);
    int i, shade;

    initKeyText(&buf, 6);
    {
        KeyText *p = &buf;
        p->flags = (p->flags & ~0x600000) | 0x200000;
        p->orderingTable = draw;
    }
    i = 0;
    while (1) {
        struct Choice *choices;
        int choice, dy;
        unsigned int *sprite;
        typeof(g_race_settings_banner_icon) *tile;
        unsigned int ink;
        char *label;

        if (i >= n)
            break;
        choices = ((struct Menu *)menu)->rows[i].choices;
        choice = ((short *)(settings + 0x17b0))[((struct Menu *)menu)->rows[i].id];
        dy = 0;
        color = 0x278500a;
        if ((((struct Menu *)menu)->rows[i].flags >> 6) & 1) {
            color = 0x20c3060;
            dy = 8;
        }

        applyFontStyle(&buf.font, (Vec3 *)&g_race_font_medium);
        ink = menu_interpolate_color((unsigned char *)&g_race_settings_banner_color_black, (unsigned char *)&color, fade, 128);
        text = &buf;
        text->color = ink;
        label = ((struct Menu *)menu)->rows[i].label;
        drawSpacedText(text, label, x + 4, y + dy, 1);

        applyFontStyle(&text->font, &g_race_font_body);
        text->color = menu_interpolate_color((unsigned char *)&g_race_settings_banner_color_black, (unsigned char *)&g_race_settings_color_dark_gray, fade, 128);
        label = choices[choice].label;
        drawSpacedText(text, label, x + 148, y + dy, 1);

        tile = &g_race_settings_banner_icon;
        if (i == selected) {
            int t = HIGHLIGHT_FRAMES - timer;
            if (t < 0)
                t = 0;
            color = menu_interpolate_color((unsigned char *)&g_race_settings_color_black, (unsigned char *)menu + 8, fade, 384);
            color = menu_interpolate_color((unsigned char *)&color, (unsigned char *)&g_race_settings_color_light_gray, t, HIGHLIGHT_FRAMES);
            sprite = (unsigned int *)ot_alloc_sprite(draw, color);
            sprite[0] = x - 8 + ((y + dy - 24) << 16);
            sprite[1] = tile->uv;
            sprite[2] = tile->size;
        } else {
            shade = fade / 6;
            sprite = (unsigned int *)ot_alloc_sprite(draw, shade | shade << 8 | shade << 16);
            sprite[0] = x - 8 + ((y + dy - 24) << 16);
            sprite[1] = tile->uv;
            sprite[2] = tile->size;
        }
        gpu_alloc_draw_mode(draw, tile->page | 544);
        i++;
        x += 4;
        y += 32;
    }
}

static void *race_settings_get_category_page(int arg1, unsigned int arg2, unsigned int arg3, unsigned int arg4)
{
    unsigned int offset = 0xc5394 + 3;
    void *work = (void *)(((unsigned long)&g_race_context + offset) & ~3);
    if (has_car_upgrade_entries_at_148c(work, arg2, arg3, arg4)) {
        if (has_suspension_upgrade_entries(work))
            return g_race_all_settings_pages[arg1];
        else
            return g_race_settings_pages_without_na_tuning[arg1];
    } else
        return g_race_settings_pages_without_turbo[arg1];
}

static unsigned int race_settings_get_category_count(int kind, unsigned int arg1, unsigned int arg2, unsigned int arg3)
{
    unsigned int offset = 0xc5394 + 3;
    void *work = (void *)(((unsigned long)&g_race_context + offset) & ~3);

    return has_car_upgrade_entries_at_148c(work, arg1, arg2, arg3) ? 8 : 7;
}

static unsigned int race_settings_get_preview_power_ps(unsigned int, unsigned int);

static int race_settings_choice_list_callback(void *command, int context, int index)
{
    extern Vec3 g_race_font_body;
    extern signed char g_race_settings_power_preview_enabled;
    extern unsigned int g_race_settings_color_dark_red, g_race_settings_color_brown, g_race_settings_color_gray;
    extern int get_car_part_group_value();
    extern unsigned int GetCarPartOwnershipStatus(void *, int);
    extern void race_draw_double_byte_text(unsigned int, unsigned char *, int, int, int, unsigned int, int);

    struct Choice {
        char *label;
        unsigned char *desc;
        short flag;
        short pad;
    };
    struct Row {
        char *label;
        int pad;
        struct Choice *choices;
        short id;
        signed char icon;
        signed char pad2;
    };
    struct Page {
        int pad0[2];
        unsigned int color;
        int pad1;
        struct Row rows[8];
    };
    struct Menu {
        short pad0[3];
        short selected;
        short pad1[5];
        short base_y;
        short fade_max;
        short pad2[7];
        short fade;
        short state;
        int pad3;
        void *extra;
    };
    struct DrawCtx {
        struct Menu *menu;
        void *draw;
        int pad;
        short x;
        short y;
        short alpha;
        short row_idx;
        signed char enabled;
    };

    KeyText text;
    unsigned int page_color;
    unsigned int fill_color;
    unsigned int text_color;
    int ret;
    unsigned int offset;
    void *work;
    struct Menu *menu;
    void *extra;
    struct Page *page;
    int x;
    struct Choice *choice;
    int y;
    void *draw;

    ret = 0;
    offset = 0xc5394 + 3;
    work = (void *)(((unsigned long)&g_race_context + offset) & ~3);
    menu = ((struct DrawCtx *)context)->menu;
    extra = menu->extra;
    page = ((void *(*)())race_settings_get_category_page)(g_race_settings_category_index);
    page_color = page->color;
    x = ((struct DrawCtx *)context)->x - 48;
    choice = &page->rows[g_race_settings_row_index].choices[index];
    y = ((struct DrawCtx *)context)->y + 8;
    draw = ((struct DrawCtx *)context)->draw;
    initKeyText(&text, 6);
    {
        KeyText *tp = &text;
        tp->flags = (tp->flags & ~0x600000) | 0x200000;
        tp->orderingTable = draw;
        applyFontStyle(&tp->font, &g_race_font_medium);
    }

    switch ((int)command) {
    case 0:
        break;
    case 6:
    case 7:
        ((void (*)())race_settings_set_item_description)(choice->desc);
        break;
    case 8:
        ret = 0;
        if (menu->state < 0)
            break;
        {
            int id = page->rows[g_race_settings_row_index].id;
            int limit;
            int max;

            ret = (get_car_part_group_value(work, id, index) >= 0);
            if (index > 0) {
                unsigned char *base = &g_race_block_base;
                unsigned char *setup = base + 0xbf7c;
                int slot = *(short *)(setup + 1410);
                int idx = *(short *)(setup + 1412);
                unsigned char *tbl = base + 31900;
                if (!slot)
                    tbl = base + 15476;

                {
                    int valid = GetCarPartOwnershipStatus(tbl + (idx * 164 + 4), choice->flag) == 1;
                    if (!valid)
                        ret = 0;
                }
            }
            max = *(short *)(get_race_setup_50d00() + 1414);
            limit = max;
            if (max > 0) {
                int flags = g_race_settings_power_preview_enabled;
                if (flags & 1) {
                    if ((int)race_settings_get_preview_power_ps((unsigned int)extra + 56, index + 1) < 0)
                        ret = 0;
                    if ((int)race_settings_get_preview_power_ps((unsigned int)extra + 56, index + 1) > limit)
                        ret = 0;
                }
            }
            if (id == 3 || id == 4) {
                if (*(unsigned int *)(get_race_setup_50d00() + 1416) & 1) {
                    if (index == 7)
                        ret = 0;
                } else {
                    if (index != 7)
                        ret = 0;
                }
            }
        }
        break;
    case 4:
        if (menu->state >= 0 && index == menu->selected && g_race_settings_menu_active != 0) {
            if (g_race_block_base == 0) {
                unsigned char *desc = choice->desc;
                race_draw_double_byte_text((unsigned int)draw, desc, 176, 420,
                              (menu->fade << 7) / menu->fade_max, g_race_settings_color_gray, 1);
            } else {
                applyFontStyle(&text.font, &g_race_font_body);
                {
                    unsigned int color = menu_interpolate_color(&g_race_settings_color_black, &g_race_settings_color_dark_gray,
                                                       (menu->fade << 7) / menu->fade_max, 128);
                    KeyText *tp = &text;
                    unsigned char *desc;
                    tp->color = color;
                    desc = choice->desc;
                    drawSpacedTextCentered(tp, desc, 176, 444, 1);
                }
            }
        }
        applyFontStyle(&text.font, &g_race_font_medium);
        {
            int open = menu->state >= 0;
            int closing = menu->state < -1;
            if (open | closing) {
                int fade = (menu->fade << 7) / menu->fade_max;
                if (fade > 0) {
                    int id = page->rows[g_race_settings_row_index].id;
                    int timer = ((short *)extra)[8];
                    int avail = (get_car_part_group_value(work, id, index) >= 0);
                    unsigned int border_color;
                    short *rect;
                    short *line;

                    text_color = g_race_settings_color_dark_gray;
                    if (menu->state >= 0) {
                        int dx = fade - 128;
                        x -= dx;
                    }
                    if (((struct DrawCtx *)context)->row_idx == 0) {
                        struct RaceIcon *icon = &g_race_setting_choice_icons[page->rows[g_race_settings_row_index].icon];
                        int base_y = menu->base_y;
                        unsigned int *sprite = (unsigned int *)ot_alloc_sprite(draw, fade | (fade << 8) | (fade << 16) | 0x02000000);

                        int pos = (base_y << 16) - 44;
                        sprite[0] = x + pos;
                        sprite[1] = icon->uv;
                        sprite[2] = icon->size;
                        gpu_alloc_draw_mode(draw, icon->page | 544);
                        line = (short *)gpu_alloc_flat_polyline5(draw, menu_interpolate_color(&g_race_settings_color_black, &page_color, fade, 256));
                        line[2] = line[8] = line[10] = x - 45;
                        line[4] = line[6] = x - 6;
                        line[3] = line[5] = line[11] = base_y - 1;
                        line[7] = line[9] = base_y + 66;
                        gpu_alloc_draw_mode(draw, 544);
                    }
                    fade = (fade * ((struct DrawCtx *)context)->alpha) >> 7;
                    if (!((struct DrawCtx *)context)->enabled)
                        text_color = g_race_settings_color_brown;
                    if (!avail)
                        text_color = g_race_settings_color_dark_red;
                    fill_color = menu_interpolate_color(&g_race_settings_color_black, &page_color, fade, 768);
                    border_color = menu_interpolate_color(&g_race_settings_color_black, &page_color, fade, 384);
                    if (index == menu->selected) {
                        int t = RACE_FADE_FRAMES * 2 - timer;
                        if (t < 0)
                            t = 0;
                        fill_color = menu_interpolate_color(&g_race_settings_color_black, &page_color, fade, 384);
                        fill_color = menu_interpolate_color(&fill_color, &g_race_settings_color_light_gray, t, RACE_FADE_FRAMES * 2);
                    }
                    {
                        unsigned int color = menu_interpolate_color(&g_race_settings_color_black, &text_color, fade, 128);
                        KeyText *tp = &text;
                        char *label;
                        tp->color = color;
                        label = choice->label;
                        drawSpacedText(tp, label, x + 4, y, 1);
                    }
                    rect = (short *)menu_alloc_clip(draw, fill_color);
                    rect[0] = x + 2;
                    rect[1] = y - 20;
                    rect[2] = 93;
                    rect[3] = 23;
                    line = (short *)gpu_alloc_flat_polyline5(draw, border_color);
                    line[2] = line[8] = line[10] = x;
                    line[4] = line[6] = x + 96;
                    line[3] = line[5] = line[11] = y - 22;
                    line[7] = line[9] = y + 4;
                    gpu_alloc_draw_mode(draw, 544);
                    rect = (short *)menu_alloc_clip(draw, 0x02000000);
                    rect[0] = x;
                    rect[1] = y - 22;
                    rect[2] = 96;
                    rect[3] = 26;
                    gpu_alloc_draw_mode(draw, 512);
                }
            }
        }
        break;
    }
    return ret;
}

typedef struct {
    int field_0x0;
    int field_0x4;
    int field_0x8;
} RaceSettingsStatMaxima;

static __inline__ void set_short_val(short *dst, int val)
{
    *dst = val;
}

static void race_settings_select_category(int *menu, int index)
{
    int *page = ((void *(*)())race_settings_get_category_page)(index);

    menu[12] = menu[13];
    menu[13] = page[2];
    ((char *)menu)[5] = index;
    ((void (*)())race_settings_set_category_description)(page[1]);
}

static void race_settings_select_row(void *arg1, int index)
{
    extern short g_race_settings_category_index;
    char *page;

    ((char *)arg1)[6] = index;
    ((short *)arg1)[8] = 0;
    page = ((void *(*)())race_settings_get_category_page)(g_race_settings_category_index);
    ((void (*)())race_settings_set_item_description)(*(int *)(page + (index << 4) + 20));
}

const char g_race_settings_empty_text[] = "";

void race_settings_menu_init(short *menu, unsigned short kind, unsigned short value)
{
    menu[0] = kind;
    g_race_settings_category_index = 0;
    g_race_settings_row_index = 0;
    g_race_settings_menu_active = 1;
    g_race_settings_selection_description = g_race_settings_category_description = (int)g_race_settings_empty_text;
    menu[1] = value;
    *(char *)(menu + 2) = 0;
    menu[7] = -1;
    menu[6] = 0;
    menu[8] = 0;
    *(int *)(menu + 26) = 0;
    ((unsigned int (*)())race_settings_select_category)(menu, 0);
    ((void (*)())race_settings_select_row)(menu, 0);
    menu[4] = ((unsigned int (*)())race_settings_get_category_count)();
    *(__typeof__(g_race_settings_panel) *)(menu + 10) = g_race_settings_panel;
    menu[22] = -1;
    initMenuList(g_race_settings_menu_layout, race_settings_choice_list_callback, menu);
    g_race_settings_bar_layout[12] = -1;
    race_init_settings_preview_loader((unsigned int)(menu + 28), (unsigned int)(menu + 38));
    resetEngineGraphAnimation(&g_race_settings_text_widget);
}

static void race_settings_begin_open(RaceSettingsOpenState *arg1)
{
    arg1->field_0xa = 0;
    arg1->field_0x2c = 0;
    arg1->field_0xe = 0;
}

static void race_settings_begin_close(RaceSettingsCloseState *arg1)
{
    unsigned short *p = &arg1->field_14;

    p[12] = ~p[2];
    *(short *)&arg1->field_0xe = -1;
}

static unsigned int race_step_settings_preview_loader(char *);
static void race_get_settings_preview_maxima(unsigned int, RaceSettingsStatMaxima *);
static void race_queue_settings_previews(void *, int, unsigned, void *);
static void race_clear_settings_previews(char *);

static int race_settings_update_menu(void *menu, TailPadInput *input, int arg3)
{
    extern signed char g_race_settings_power_preview_enabled;
    extern short g_race_settings_bar_layout[];
    extern void startEngineGraphAnimation(void *);
    extern void startEngineGraphFadeOut(void *);
    extern void advanceEngineGraphAnimation(void *);

    struct Row {
        char *label;
        int pad;
        void *choices;
        short id;
        signed char icon;
        unsigned char flags;
    };
    struct Page {
        int pad[4];
        struct Row rows[8];
    };
    struct Key {
        short id;
        short idx;
    };
    struct MenuState {
        short x, y;
        signed char mode;
        signed char cat_sel;
        signed char item_sel;
        signed char pad_7;
        short cat_count;
        short slide;
        short blink1;
        short active;
        short blink2;
        short pad_12;
        char panel[36];
        char loader[10780];
        struct Key keys[16];
    };

    int ret = -1;
    unsigned int offset = 0xc5394 + 3;
    void *work = (void *)(((unsigned long)&g_race_context + offset) & ~3);
    unsigned int btn;
    int sel;

    g_race_settings_menu_active = arg3;
    if (race_step_settings_preview_loader(((struct MenuState *)menu)->loader)) {
        int stats[5];
        short *g;
        race_get_settings_preview_maxima((unsigned int)((struct MenuState *)menu)->loader, (RaceSettingsStatMaxima *)stats);
        g = (short *)&g_race_settings_text_widget;
        set_short_val(&g[16], stats[0]);
        set_short_val(&g[17], stats[1]);
        set_short_val(&g[18], stats[2]);
        startEngineGraphAnimation(g);
    }
    advanceEngineGraphAnimation(&g_race_settings_text_widget);
    menu_advance_gauge_transition(((struct MenuState *)menu)->panel);
    if (((struct MenuState *)menu)->slide < 0)
        ((struct MenuState *)menu)->slide += 1;
    if (((struct MenuState *)menu)->slide > 0)
        ((struct MenuState *)menu)->slide -= 1;
    if (++((struct MenuState *)menu)->blink2 > RACE_FADE_FRAMES * 5)
        ((struct MenuState *)menu)->blink2 = 0;
    if (++((struct MenuState *)menu)->blink1 > GT2_TITLE_BLINK_PERIOD)
        ((struct MenuState *)menu)->blink1 = 0;
    menu_advance_gauge_transition(g_race_settings_bar_layout);
    if (((struct MenuState *)menu)->active < 0) {
        handleMenuListInput(g_race_settings_menu_layout, 0);
        return -1;
    }
    switch (((struct MenuState *)menu)->mode) {
    case 0:
        handleMenuListInput(g_race_settings_menu_layout, 0);
        if (input != 0) {
            btn = input->buttons;
            if (btn & 0x10) {
                ret = -8;
                g_race_settings_menu_active = 0;
            } else if (btn & 0x500) {
                ret = -4;
                g_race_settings_menu_active = 0;
            } else if (btn & 0xa08) {
                ret = -5;
                set_short_val(&g_race_settings_category_index, ((struct MenuState *)menu)->cat_sel);
                ((struct MenuState *)menu)->mode = 1;
                race_settings_select_row(menu, 0);
            } else {
                int old;
                sel = ((struct MenuState *)menu)->cat_sel;
                btn |= input[1].buttons;
                old = sel;
                if (btn & 1) {
                    if (--sel < 0)
                        sel = 0;
                    if (sel != old)
                        ((struct MenuState *)menu)->slide = -(RACE_FADE_FRAMES / 2);
                }
                if (btn & 2) {
                    if (++sel >= ((struct MenuState *)menu)->cat_count)
                        sel = ((struct MenuState *)menu)->cat_count - 1;
                    if (sel != ((struct MenuState *)menu)->cat_sel)
                        ((struct MenuState *)menu)->slide = RACE_FADE_FRAMES / 2;
                }
                if (sel != ((struct MenuState *)menu)->cat_sel) {
                    race_settings_select_category((int *)menu, sel);
                    ret = -2;
                }
            }
        }
        break;
    case 1:
        handleMenuListInput(g_race_settings_menu_layout, 0);
        if (input != 0) {
            btn = input->buttons;
            if (btn & 0x10) {
                ret = -8;
                g_race_settings_menu_active = 0;
            } else if (btn & 0x504) {
                ret = -6;
                ((struct MenuState *)menu)->mode = 0;
            } else if (btn & 0xa00) {
                struct Page *page;
                int id;
                int count;

                set_short_val(&g_race_settings_row_index, ((struct MenuState *)menu)->item_sel);
                page = ((void *(*)())race_settings_get_category_page)(g_race_settings_category_index);
                id = page->rows[g_race_settings_row_index].id;
                count = race_settings_count_choices((unsigned int)page, g_race_settings_row_index);
                g_race_settings_power_preview_enabled = page->rows[g_race_settings_row_index].flags >> 7;
                if (((page->rows[g_race_settings_row_index].flags >> 6) ^ 1) & 1) {
                    unsigned int mode = *(unsigned int *)(get_race_setup_50d00() + 1416) >> 1;
                    mode &= 3;
                    switch (mode) {
                    case 1:
                        if (id == 15 || id == 16) {
                            ret = -7;
                            goto done;
                        }
                        break;
                    case 2:
                        if (id == 13) {
                            ret = -7;
                            goto done;
                        }
                        break;
                    }
                    g_race_settings_bar_layout[12] = 0;
                    {
                        struct List { short count, a, b, sel; };
                        ((struct List *)g_race_settings_menu_layout)->count = count;
                        set_short_val(&((struct List *)g_race_settings_menu_layout)->sel, ((short *)((char *)work + 6064))[id]);
                    }
                    startMenuListOpen(g_race_settings_menu_layout);
                    if (g_race_settings_power_preview_enabled != 0) {
                        int i;
                        for (i = 0; i < count; i++) {
                            ((struct MenuState *)menu)->keys[i].id = id;
                            ((struct MenuState *)menu)->keys[i].idx = i;
                        }
                        race_queue_settings_previews(((struct MenuState *)menu)->loader, count, (unsigned int)work, ((struct MenuState *)menu)->keys);
                    }
                    ret = -5;
                    ((struct MenuState *)menu)->blink2 = 0;
                    ((struct MenuState *)menu)->mode = 2;
                } else {
                    ret = -7;
                }
            } else {
                int n;
                sel = ((struct MenuState *)menu)->item_sel;
                btn |= input[1].buttons;
                if (btn & 1) {
                    if (--sel < 0)
                        sel = 0;
                }
                n = race_settings_count_rows((unsigned int)((void *(*)())race_settings_get_category_page)(g_race_settings_category_index));
                if (btn & 2) {
                    if (++sel >= n)
                        sel = n - 1;
                }
                if (sel != ((struct MenuState *)menu)->item_sel) {
                    race_settings_select_row(menu, sel);
                    ret = -2;
                }
            }
        }
        break;
    case 2:
        {
            int choice = handleMenuListInput(g_race_settings_menu_layout, input);
            switch (choice) {
            case -4:
                ret = -7;
                break;
            case -3:
                ((struct MenuState *)menu)->blink2 = 0;
                ret = -2;
                break;
            case -2:
                break;
            case -1:
                ((struct MenuState *)menu)->blink2 = 0;
                g_race_settings_bar_layout[12] = ~g_race_settings_bar_layout[2];
                startMenuListClose(g_race_settings_menu_layout);
                startEngineGraphFadeOut(&g_race_settings_text_widget);
                race_clear_settings_previews(((struct MenuState *)menu)->loader);
                ((struct MenuState *)menu)->mode = 1;
                race_settings_select_row(menu, ((struct MenuState *)menu)->item_sel);
                ret = -6;
                break;
            default:
                {
                    struct Page *page = ((void *(*)())race_settings_get_category_page)(g_race_settings_category_index);
                    int id = page->rows[g_race_settings_row_index].id;
                    ((void (*)())race_forward_third_argument_first)(id, choice, (unsigned int)work);
                    ((struct MenuState *)menu)->blink2 = 0;
                    g_race_settings_bar_layout[12] = ~g_race_settings_bar_layout[2];
                    startMenuListClose(g_race_settings_menu_layout);
                    startEngineGraphFadeOut(&g_race_settings_text_widget);
                    race_clear_settings_previews(((struct MenuState *)menu)->loader);
                    ((struct MenuState *)menu)->mode = 1;
                    race_settings_select_row(menu, ((struct MenuState *)menu)->item_sel);
                    ret = -5;
                    break;
                }
            }
        }
        break;
    }
done:
    return ret;
}

static char *race_settings_get_preview_primary_text(char *, int);
static unsigned int race_settings_get_preview_secondary_text(unsigned int, unsigned int);
static void race_settings_copy_preview_specs(unsigned int, struct InputStream *, unsigned int);

void race_settings_draw_menu(unsigned int menu, unsigned int draw, unsigned int arg3, unsigned int arg4)
{
    extern unsigned int g_race_settings_color_black, g_race_settings_color_dark_gray, g_race_settings_color_gray, g_race_settings_color_dark_teal_a, g_race_settings_color_dark_teal_b;
    extern short g_race_settings_bar_layout[];
    extern char g_race_settings_spec_formats[];
#if GT2_NTSC_ARCADE
    enum { SECOND_FORMAT = 15 };
#else
    enum { SECOND_FORMAT = 11 };
#endif
    extern char g_race_settings_left_arrow_text[];
    extern char g_race_settings_power_limit_format[];
    extern int g_race_settings_selection_description;
    extern Vec3 g_race_font_body;
    extern int menu_get_gauge_transition_level(void *);
    extern void draw_ui_list(void *, unsigned long *);
    extern void menu_draw_fading_horizontal_arrow(), menu_draw_fading_vertical_arrow();
    extern void drawTextWithFixedWidthDigitsRightAligned();
    extern void race_draw_double_byte_text(unsigned int, unsigned char *, int, int, int, unsigned int, int);
    extern void drawEngineGraphCurve();
    extern void drawEngineGraphAxes();
    extern int drawSpacedTextRightAligned();
    extern struct Icon g_race_menu_icons[];
    struct Row {
        char *label;
        int pad;
        void *choices;
        short id;
        signed char icon;
        unsigned char flags;
    };
    struct Page {
        char *title;
        unsigned char *desc;
        unsigned int color;
        signed char icon;
        char pad[3];
        struct Row rows[8];
    };
    struct Menu {
        short x, y;
        signed char mode;
        signed char cat_sel;
        signed char item_sel;
        signed char pad_7;
        short cat_count;
        short slide;
        short blink1;
        short active;
        short blink2;
        short pad_12;
        short panel[14];
        int colors[2];
        char loader[10780];
    };
    KeyText text;
    struct Spec {
        int pad[3];
        unsigned short a, b, c, d;
        int pad2;
    } spec;
    char buf1[64];
    char buf2[128];
    char arrow, vertical;
    int index;
    struct Page *page;
    int count, outgoing, incoming, x, fade, y;
    int dy, full, first, i, a, b, level, selected, timer;
    int shadow;
    unsigned long *ot;
    struct MapRect *rect;
    char *loader;
    unsigned int offset;
    KeyText *tp;
    int brightness;

    count = 4;
    outgoing = -1;
    index = ((struct Menu *)menu)->cat_sel;
    incoming = -1;
    page = ((struct Page *(*)(int))race_settings_get_category_page)(index);
    dy = ((struct Menu *)menu)->slide * (60 / (RACE_FADE_FRAMES / 2)) - 28;
    y = ((struct Menu *)menu)->y + dy;
    x = ((struct Menu *)menu)->x;

    initKeyText(&text, 6);
    tp = &text;
    tp->flags = (tp->flags & ~0x600000) | 0x200000;
    tp->orderingTable = (void *)draw;
    menu_draw_transition_gauge(g_race_settings_bar_layout, (void *)draw, 0, 210);
    gpu_alloc_draw_mode((void *)draw, 544);
    {
        short *list = (short *)g_race_settings_menu_layout;
        draw_ui_list(list, (unsigned long *)draw);
        shadow = 1;
        if (g_race_settings_bar_layout[12] >= 0) {
            fade = menu_get_gauge_transition_level(g_race_settings_bar_layout);
            applyFontStyle(&tp->font, &g_race_font_body);
            tp->color = menu_interpolate_color((unsigned char *)&g_race_settings_color_black, (unsigned char *)&g_race_settings_color_dark_gray, fade, 128);
            {
                char *label = page->rows[g_race_settings_row_index].label;
                drawSpacedTextCentered(tp, label, 176, 236, shadow);
            }
        }
        loader = ((struct Menu *)menu)->loader;
        if (loader[10] != 0) {
            drawEngineGraphCurve(&g_race_settings_text_widget, draw, race_settings_get_preview_primary_text(loader, 0), 0, 48);
            drawEngineGraphCurve(&g_race_settings_text_widget, draw, race_settings_get_preview_secondary_text((unsigned int)loader, 0), 1, 48);
        }
        if (((struct Menu *)menu)->mode == 2) {
            int idx = list[3] + 1;
            if ((loader + idx)[10] != 0) {
                drawEngineGraphCurve(&g_race_settings_text_widget, draw, race_settings_get_preview_primary_text(loader, idx), 0, 128);
                drawEngineGraphCurve(&g_race_settings_text_widget, draw, race_settings_get_preview_secondary_text((unsigned int)loader, idx), 1, 128);
                race_settings_copy_preview_specs((unsigned int)loader, (struct InputStream *)&spec, idx);
                applyFontStyle(&tp->font, &g_race_font_small);
                tp->color = menu_interpolate_color((unsigned char *)&g_race_settings_color_black, (unsigned char *)&g_race_settings_color_dark_teal_a, (list[18] << 7) / list[10], 128);
                crt_sprintf_gtos_alias(buf1, g_race_settings_spec_formats, spec.a, spec.b);
                drawTextWithFixedWidthDigits(tp, buf1, 120, 390, shadow, -1, 0);
                crt_sprintf_gtos_alias(buf1, g_race_settings_spec_formats + SECOND_FORMAT, (unsigned short)(spec.c / 10), (unsigned short)(spec.c % 10), spec.d);
                drawTextWithFixedWidthDigits(tp, buf1, 120, 410, shadow, -1, 0);
            }
        }
    }
    drawEngineGraphAxes(&g_race_settings_text_widget, draw);
    first = index - 1;
    b = (((struct Menu *)menu)->slide << 7) / (RACE_FADE_FRAMES / 2);
    if (b < 0)
        b = -b;
    a = 128 - b;
    {
        short *panel = ((struct Menu *)menu)->panel;
        int c1, c2;
        fade = menu_get_gauge_transition_level(panel);
        *(int *)(((struct Menu *)menu)->panel + 4) = menu_interpolate_color((unsigned char *)((struct Menu *)menu)->colors, (unsigned char *)(((struct Menu *)menu)->colors + 1), a, 128);
        c1 = (panel[12] >= 0);
        c2 = (panel[12] < -1);
        if (c1 | c2) {
            full = menu_get_gauge_transition_level(panel);
            a = (full * a) >> 7;
            b = (full * b) >> 7;
            if (((struct Menu *)menu)->slide < 0) {
                incoming = index + 3;
                outgoing = first;
                count++;
            }
            if (((struct Menu *)menu)->slide > 0) {
                first = index - 2;
                outgoing = index + 2;
                incoming = first;
                count++;
                y -= 60;
            }
            count += first;
            i = first;
            while (1) {
                if (i >= count)
                    break;
                if ((i >= 0) & (i < ((struct Menu *)menu)->cat_count)) {
                    struct Page *p;
                    struct Icon *icon;
                    int ox;
                    unsigned int *sprite;
                    level = full;
                    p = ((struct Page *(*)(int))race_settings_get_category_page)(i);
                    icon = &g_race_menu_icons[p->icon];
                    if (i == outgoing)
                        level = a;
                    if (i == incoming)
                        level = b;
                    if (i != ((struct Menu *)menu)->cat_sel)
                        level >>= 2;
                    sprite = (unsigned int *)ot_alloc_sprite(draw + 4, level | (level << 8) | (level << 16));
                    ox = (icon->extent.dim.w >> 1) - 42;
                    sprite[0] = (x - ox) + ((y - (icon->extent.dim.h >> 1)) << 16);
                    sprite[1] = icon->uv;
                    sprite[2] = icon->extent.size;
                    gpu_alloc_draw_mode((void *)(draw + 4), icon->page | 32);
                }
                y += 60;
                i++;
            }
            {
                int mode = ((struct Menu *)menu)->mode;
                if (mode < 2) {
                    if (mode >= 0 && g_race_settings_menu_active) {
                        KeyText *tp2 = &text;
                        tp2->flags = (tp2->flags & ~0x600000) | 0x200000;
                        applyFontStyle(&tp2->font, &g_race_font_medium);
                        tp2->color = 0x2503c28;
                        menu_draw_fading_horizontal_arrow(&arrow, draw, 329 - drawSpacedTextRightAligned(tp2, g_race_settings_left_arrow_text, 332, 104, 0), 95, -5, 10, ((struct Menu *)menu)->blink1);
                    }
                }
            }
            y = ((struct Menu *)menu)->y;
            brightness = fade * 96 / 128;
            applyFontStyle(&text.font, &g_race_font_body);
            {
                KeyText *tp3 = &text;
                char *title;
                int tx, ty;
                tp3->color = brightness | (brightness << 8) | (brightness << 16) | 0x2000000;
                tp3->flags = (tp3->flags & ~0x600000) | 0x200000;
                title = page->title;
                tx = x + 68;
                ty = y + 30;
                drawSpacedText(tp3, title, tx, ty, 1);
            }
            if (!g_race_block_base && g_race_settings_menu_active) {
                unsigned int desc_ot = draw + 4;
                unsigned char *desc = page->desc;
                int dx = x + 68;
                int desc_y = y + 38;
                race_draw_double_byte_text(desc_ot, desc, dx, desc_y, brightness, g_race_settings_color_gray, 0);
            }
            ot = (unsigned long *)draw + 1;
            rect = (struct MapRect *)menu_alloc_clip(ot, 0);
            rect->x = x + 26;
            rect->y = ((struct Menu *)menu)->y + 4;
            rect->w = 32;
            rect->h = 56;
            gpu_alloc_draw_mode(ot, 512);
            menu_draw_transition_gauge(((struct Menu *)menu)->panel, ot, x, ((struct Menu *)menu)->y);
            gpu_alloc_draw_mode(ot, 512);
            selected = -1;
            timer = ((struct Menu *)menu)->blink2;
            switch (((struct Menu *)menu)->mode) {
            case 0:
                if (index > 0)
                    menu_draw_fading_vertical_arrow(&vertical, draw, ((struct Menu *)menu)->x + 42, ((struct Menu *)menu)->y + 2, 6, -10, ((struct Menu *)menu)->blink1);
                if (index < ((struct Menu *)menu)->cat_count - 1)
                    menu_draw_fading_vertical_arrow(&vertical, draw, ((struct Menu *)menu)->x + 42, ((struct Menu *)menu)->y + 62, 6, 10, ((struct Menu *)menu)->blink1);
                break;
            case 1:
                selected = ((struct Menu *)menu)->item_sel;
                if (g_race_settings_menu_active) {
                    if (!g_race_block_base)
                        race_draw_double_byte_text(draw, (unsigned char *)g_race_settings_selection_description, 176, 420, 128, 0x278643c, 1);
                    else {
                        applyFontStyle(&text.font, &g_race_font_body);
                        {
                            KeyText *tp4 = &text;
                            tp4->color = 0x278500a;
                            drawSpacedTextCentered(tp4, g_race_settings_selection_description, 176, 444, 1);
                        }
                    }
                }
                break;
            case 2:
                {
                    unsigned char *base = &g_race_block_base;
                    unsigned char *setup = base + 0xbf7c;
                    int limit = *(short *)(setup + 1414);
                    short *list2;
                    if (limit > 0) {
                        unsigned int col;
                        crt_sprintf_gtos_alias(buf2, g_race_settings_power_limit_format, GT2_PS_TO_DISPLAY_POWER(limit));
                        applyFontStyle(&text.font, &g_race_font_medium);
                        col = menu_interpolate_color((unsigned char *)&g_race_settings_color_black, (unsigned char *)&g_race_settings_color_dark_teal_b, fade, 128);
                        {
                            KeyText *tp5 = &text;
                            tp5->color = col;
                            drawTextWithFixedWidthDigitsRightAligned(tp5, buf2, 320, 202, 1, -3, 0);
                        }
                    }
                    list2 = (short *)g_race_settings_menu_layout;
                    {
                        int ratio = (list2[18] << 7) / list2[10];
                        selected = ((struct Menu *)menu)->item_sel;
                        fade -= ratio * 100 / 128;
                    }
                }
                timer = RACE_FADE_FRAMES * 2 / 3;
                break;
            }
            offset = 0xc5394 + 3;
            race_settings_draw_rows(page, (void *)draw, selected, ((struct Menu *)menu)->x + 72, ((struct Menu *)menu)->y + 100, fade, timer, (int)(((unsigned long)&g_race_context + offset) & ~3));
        }
    }
}

static void race_setup_set_category_description(unsigned int arg1)
{
    unsigned char var1;
    unsigned int var2;
    unsigned int var3;
    unsigned int var4;

    var1 = *(void * *)&g_race_setup_menu_active == 0;
    *(unsigned int *)&g_race_setup_category_description = arg1;
    if (!(var1 || *(unsigned char *)&g_race_block_base != 0)) {
        var2 = *(unsigned int *)&g_race_double_byte_font;
        resetTextureGlyphCache(var2);
        texture_loader_rasterize_glyph_codes(var2, arg1);
        var3 = *(unsigned int *)&g_race_setup_item_description;
        var4 = texture_loader_rasterize_glyph_codes(var2, var3);
    }
}

static void race_setup_set_item_description(unsigned int arg1, unsigned int arg2, unsigned int arg3, unsigned int arg4)
{
    unsigned char var1;
    unsigned int var2;
    unsigned int var3;

    var1 = *(void * *)&g_race_setup_menu_active == 0;
    *(unsigned int *)&g_race_setup_item_description = arg1;
    if (!(var1 || *(unsigned char *)&g_race_block_base != 0)) {
        var2 = *(unsigned int *)&g_race_double_byte_font;
        resetTextureGlyphCache(var2);
        var3 = *(unsigned int *)&g_race_setup_category_description;
        texture_loader_rasterize_glyph_codes(var2, var3);
        texture_loader_rasterize_glyph_codes(var2, arg1);
    }
}

const char g_race_setup_integer_format[] = "%d";

static unsigned int race_setup_draw_slider_bar(void *draw, short *range, int fade, int x, int y, int timer, int width, char *left, char *right, int number)
{
    unsigned storage[8], *text;
    union {
        char buf[16];
        struct { short x, y, w, h; unsigned dark, light; } box;
    } scratch;
    int span = range[2] - range[1];
    short *line;
    int align;

    initKeyText(storage, 6);
    text = storage;
    text[4] = (unsigned)draw;
    text[3] = (text[3] & 0xff9fffff) | 0x200000;
    applyFontStyle(text, &g_race_font_small);
    text[5] = menu_interpolate_color(&g_race_setup_color_black, &g_race_setup_color_brown, fade, 256);
    align = 1;
    if (left)
        drawSpacedTextCentered(text, left, x + 8, y + 4, align);
    if (right)
        drawSpacedTextCentered(text, right, x + width - 8, y + 4, align);
    if (number) {
        crt_sprintf_gtos_alias(scratch.buf, g_race_setup_integer_format, range[0] - range[1] + 1);
        applyFontStyle(text, &g_race_font_medium);
        text[5] = menu_interpolate_color(&g_race_setup_color_black, &g_race_setup_color_deep_blue, fade, 128);
        drawTextWithFixedWidthDigits(text, scratch.buf, x + width + 2, y + 19, 0, -3, 0);
    }
    if (span > 0) {
        int pos = x + width * (range[0] - range[1]) / span;
        short *rect = (short *)menu_alloc_clip(draw, menu_interpolate_color(&g_race_setup_color_black, &g_race_setup_color_pale_blue, fade, 128));
        rect[0] = pos - 2;
        rect[1] = y + 5;
        rect[2] = 4;
        rect[3] = 12;
    }
    {
        unsigned color;

        color = g_race_setup_color_charcoal;
        if (timer >= 0)
            color = g_race_setup_color_blue;
        scratch.box.x = x + 1;
        scratch.box.y = y + 9;
        scratch.box.w = width - 2;
        scratch.box.h = 5;
        scratch.box.dark = menu_interpolate_color(&g_race_setup_color_black, &color, fade, 256);
        scratch.box.light = menu_interpolate_color(&g_race_setup_color_black, &color, fade, 128);
        if (timer >= 0) {
            enum { highlightFrames = GT2_REPLAY_TIMER_TICKS };
            int shade = highlightFrames - timer;
            if (shade < 0)
                shade = 0;
            color = scratch.box.dark;
            scratch.box.dark = menu_interpolate_color(&color, &g_race_setup_color_light_gray, shade, highlightFrames);
            color = scratch.box.light;
            scratch.box.light = menu_interpolate_color(&color, &g_race_setup_color_light_gray, shade, highlightFrames);
        }
        drawOpaqueGradientRect(draw, &scratch.box);
    }
    line = (short *)gpu_alloc_flat_polyline5(draw, menu_interpolate_color(&g_race_setup_color_black, &g_race_setup_color_gray_80, fade, 128));
    line[2] = line[8] = line[10] = x;
    line[4] = line[6] = x + width - 1;
    line[3] = line[5] = line[11] = y + 8;
    line[7] = line[9] = y + 14;
    return gpu_alloc_draw_mode(draw, 544);
}

static void race_setup_format_value(char *buf, int value, unsigned int format)
{
    if (value < 0) {
        value = -value;
        *buf++ = '-';
    }
    switch (format & 15) {
    case 0:
        crt_sprintf_gtos_alias(buf, g_race_setup_integer_format, value);
        break;
    case 1:
        crt_sprintf_gtos_alias(buf, "%d.%d", value / 10, value % 10);
        break;
    case 4:
        value *= 5;
    case 2:
        crt_sprintf_gtos_alias(buf, "%d.%02d", value / 100, value % 100);
        break;
    case 3:
        crt_sprintf_gtos_alias(buf, "%d.%03d", value / 1000, value % 1000);
        break;
    }
}

static void race_setup_disable_slider(struct RaceLateHookContext *arg1)
{
    arg1->field_12 = 0xffff;
}

static void race_setup_init_slider(void *data, int a, int b, int type, void *range)
{
    struct Range { short value, min, max, extra; };
    struct Slider { int a, b; char type; struct Range range; short state, timer; } *s = data;
    s->state = s->timer = 0;
    s->a = a;
    s->b = b;
    s->type = type;
    s->range = *(struct Range *)range;
}

typedef struct {
    char pad[10];
    short value, min, max;
    short pad_10;
    short state, timer;
} LateSlider;

static void race_setup_update_slider(LateSlider *control, TailPadInput *input)
{
    int value, step, old;
    unsigned int buttons;

    if (control->state < 0)
        return;
    if (++control->timer > RACE_FADE_FRAMES * 5)
        control->timer = 0;
    if (input) {
        buttons = input->raw0;
        old = value = control->value;
        step = 0;
        if (buttons & 0x10)
            step--;
        if (buttons & 0x1000)
            step++;
        if (buttons & 0xc)
            step *= 10;
        buttons = input[0].buttons | input[1].buttons;
        if (buttons & 4)
            step--;
        if (buttons & 8)
            step++;
        if (step < 0) {
            value = step + old;
            if (value < control->min)
                value = control->min;
        } else if (step > 0) {
            value = step + old;
            if (value > control->max)
                value = control->max;
        }
        if (control->value != value) {
            control->value = value;
            set_sound_mode(8);
        }
    }
}

static unsigned int race_setup_draw_slider(void *const item, void *draw, int x, int y, int active, int fade)
{
    extern int g_race_setup_color_slate_blue, g_race_setup_color_gray_94;
    extern char g_race_setup_gear_slider_left_label[], g_race_setup_slider_endpoint_labels[];
    extern void drawTextWithFixedWidthDigitsRightAligned();
    struct Setting { char *name, *unit; signed char format; short range[4], state, timer; };
    struct MenuSliderTextContext { int font[3]; unsigned :21; unsigned flags:2; unsigned :9; void *draw; unsigned color; int pad; char mode; } storage, *text, *valueText;
#if GT2_EARLY_JP_ARCADE_LAYOUT
    enum { RIGHT_LABEL = 2064 };
#elif GT2_NTSC_ARCADE
    enum { RIGHT_LABEL = 2137 };
#else
    enum { RIGHT_LABEL = 2120 };
#endif
    char buf[64];
    int number = 1;
    int timer;

    initKeyText(&storage, 6);
    text = &storage;
    text->draw = draw;
    applyFontStyle(text, &g_race_font_medium);
    text->flags = 1;
    switch (((struct Setting *)item)->format & 15) {
    case 5:
        text->color = menu_interpolate_color(&g_race_setup_color_black, &g_race_setup_color_brown, fade, 128);
        drawSpacedTextCentered(text, g_race_setup_gear_slider_left_label, x + 8, y, 1);
        drawSpacedTextCentered(text, g_race_setup_gear_slider_left_label + RIGHT_LABEL, x + 120, y, 1);
        break;
    case 7:
        text->color = menu_interpolate_color(&g_race_setup_color_black, &g_race_setup_color_brown, fade, 128);
        drawSpacedTextCentered(text, g_race_setup_slider_endpoint_labels, x + 8, y, 1);
        drawSpacedTextCentered(text, g_race_setup_slider_endpoint_labels + 24, x + 120, y, 1);
        break;
    case 6:
        applyFontStyle(text, &g_race_font_small);
        text->color = menu_interpolate_color(&g_race_setup_color_black, &g_race_setup_color_brown, fade, 128);
        drawSpacedTextCentered(text, g_race_setup_slider_endpoint_labels, x + 4, y, 1);
        drawSpacedTextCentered(text, g_race_setup_slider_endpoint_labels + 24, x + 124, y, 1);
        applyFontStyle(text, &g_race_font_medium);
        text->color = menu_interpolate_color(&g_race_setup_color_black, &g_race_setup_color_slate_blue, fade, 128);
        drawSpacedTextCentered(text, ((struct Setting *)item)->name, x + 64, y, 1);
        break;
    default:
        number = 0;
        valueText = &storage;
        valueText->color = menu_interpolate_color(&g_race_setup_color_black, &g_race_setup_color_slate_blue, fade, 128);
        drawTextWithFixedWidthDigits(valueText, ((struct Setting *)item)->name, x, y, 1, -3, 0);
        race_setup_format_value(buf, ((struct Setting *)item)->range[0], ((struct Setting *)item)->format);
        valueText->color = menu_interpolate_color(&g_race_setup_color_black, &g_race_setup_color_gray_94, fade, 128);
        drawTextWithFixedWidthDigitsRightAligned(valueText, buf, x + 80, y, 1, -3, 0);
        valueText->color = menu_interpolate_color(&g_race_setup_color_black, &g_race_setup_color_brown, fade, 128);
        drawTextWithFixedWidthDigits(valueText, ((struct Setting *)item)->unit, x + 84, y, 0, -2, 0);
    }
    timer = -1;
    if (active)
        timer = ((struct Setting *)item)->timer;
    return race_setup_draw_slider_bar(draw, ((struct Setting *)item)->range, fade, x + 8, y, timer, 112, 0, 0, number);
}

struct RaceSettingItem {
    char pad[12];
    signed char index;
    unsigned char format;
};
const char g_race_setup_unitless_text[] = "";

static void race_setup_format_item_value(struct RaceSettingItem *entry, unsigned char *data, char *buf, int use_front_value, int arg5)
{
    struct SettingTable { char pad[60]; unsigned short values[9]; };
    int value = 0;

    switch (entry->index) {
    case 0:
        value = data[97];
        if (use_front_value)
            value = data[96];
        break;
    case 1:
        value = data[93];
        if (use_front_value)
            value = data[92];
        break;
    case 3:
        value = data[104];
        if (use_front_value)
            value = data[100];
        break;
    case 2:
        value = data[106];
        if (use_front_value)
            value = data[102];
        break;
    case 4:
        value = data[91];
        if (use_front_value)
            value = data[90];
        break;
    case 5:
        value = data[95] - 128;
        if (use_front_value)
            value = data[94] - 128;
        break;
    case 6:
        value = data[109];
        if (use_front_value)
            value = data[108];
        break;
    case 7:
        value = data[81];
        if (use_front_value)
            value = data[80];
        break;
    case 9: case 10: case 11: case 12:
    case 13: case 14: case 15: case 16:
        value = ((struct SettingTable *)data)->values[entry->index - 8];
        break;
    case 17:
        value = data[83];
        if (use_front_value)
            value = data[82];
        break;
    case 22:
        value = data[116];
        break;
    case 23:
        value = data[117];
        break;
    }
    race_setup_format_value(buf, value, entry->format);
}

extern int g_race_setup_color_slate_blue, g_race_setup_color_navy, g_race_setup_color_gray_94;
extern char g_race_setup_gear_slider_left_label[], g_race_setup_slider_endpoint_labels[];
extern int get_car_setting_values_and_bounds();
extern int is_suspension_last_byte_zero();
extern void drawTextWithFixedWidthDigitsRightAligned();
static void race_setup_draw_item_row(void *const item, void *draw, int x, int y, int fade, int active)
{
    unsigned int storage[8], *text, *valueText;
    char buf[64];
    short range[4], ranges[4][4];
    int color;
    struct RaceEntries *race = &g_race_context;
    unsigned char *data = (unsigned char *)(((unsigned long)race + 0xc5397) & ~3);
    int show = 0, left = 0, right = 1, id = 10, other = 14;
    const int rangeX = x + 106;
    char *label;
#if GT2_EARLY_JP_ARCADE_LAYOUT
    enum { RIGHT_LABEL = 2064 };
#elif GT2_NTSC_ARCADE
    enum { RIGHT_LABEL = 2137 };
#else
    enum { RIGHT_LABEL = 2120 };
#endif
    initKeyText(storage, 6);
    text = storage;
    text[4] = (unsigned int)draw;
    text[3] = (text[3] & ~0x600000) | 0x200000;
    applyFontStyle(text, &g_race_font_medium);
    color = g_race_setup_color_navy;
    if (active)
        color = g_race_setup_color_slate_blue;
    text[5] = menu_interpolate_color(&g_race_setup_color_black, &color, fade, 128);
    label = *(char **)item;
    drawTextWithFixedWidthDigits(text, label, x, y, 1, -3, 0);
    switch (((struct RaceSettingItem *)item)->index) {
    case 8:
        get_car_setting_values_and_bounds(data, 9, range);
        race_setup_draw_slider_bar(draw, range, fade, rangeX, y - 16, -1, 112, g_race_setup_gear_slider_left_label, g_race_setup_gear_slider_left_label + RIGHT_LABEL, 1);
        break;
    case 23:
        other = 15;
    case 22:
        if (get_car_setting_values_and_bounds(data, other, range) > 0)
            race_setup_draw_slider_bar(draw, range, fade, rangeX, y - 16, -1, 112, g_race_setup_slider_endpoint_labels, g_race_setup_slider_endpoint_labels + 24, 1);
        break;
    case 21:
        if (get_car_setting_values_and_bounds(data, 13, range) > 0)
            race_setup_draw_slider_bar(draw, range, fade, rangeX, y - 16, -1, 112, g_race_setup_slider_endpoint_labels, g_race_setup_slider_endpoint_labels + 24, 1);
        break;
    case 18:
        left = 0;
        right = 1;
        id = 10;
        show = 1;
    case 19:
        if (!show) {
            left = 2;
            right = 3;
            id = 11;
            show = 1;
        }
    case 20: {
        int i, count, first, second, pos;
        if (!show) {
            left = 4;
            right = 5;
            id = 12;
        }
        pos = 0;
        first = x + 106;
        second = x + 178;
        count = get_car_setting_values_and_bounds(data, id, ranges);
        for (i = 0; i < count; i++) {
            show = 0;
            if (ranges[i][3] == left) {
                show = 1;
                pos = first;
            }
            if (ranges[i][3] == right) {
                show = 1;
                pos = second;
            }
            if (show)
                race_setup_draw_slider_bar(draw, ranges[i], fade, pos, y - 16, -1, 52, g_race_setup_slider_endpoint_labels, g_race_setup_slider_endpoint_labels + 24, 1);
        }
        break;
    }
    case 0:
        show = is_suspension_last_byte_zero(data) == 1;
        if (!show)
            break;
    default:
        race_setup_format_item_value(item, data, buf, 1, 0);
        valueText = storage;
        valueText[5] = menu_interpolate_color(&g_race_setup_color_black, &g_race_setup_color_gray_94, fade, 128);
        drawTextWithFixedWidthDigitsRightAligned(valueText, buf, x + 120, y, 1, -3, 0);
        valueText[5] = menu_interpolate_color(&g_race_setup_color_black, &g_race_setup_color_brown, fade, 128);
        label = ((char **)item)[2];
        drawTextWithFixedWidthDigits(valueText, label, x + 122, y, 0, -2, 0);
        if (((struct RaceSettingItem *)item)->format & 128) {
            race_setup_format_item_value(item, data, buf, 0, 0);
            valueText[5] = menu_interpolate_color(&g_race_setup_color_black, &g_race_setup_color_gray_94, fade, 128);
            drawTextWithFixedWidthDigitsRightAligned(valueText, buf, x + 184, y, 1, -3, 0);
            valueText[5] = menu_interpolate_color(&g_race_setup_color_black, &g_race_setup_color_brown, fade, 128);
            label = ((char **)item)[2];
            drawTextWithFixedWidthDigits(valueText, label, x + 186, y, 0, -2, 0);
        }
    }
}

static int race_setup_count_category_items(char *entry)
{
    int i;
    i = 0;
    for (;;) {
        if (i < 16) {
            if (!*(void **)(16 + entry))
                return i;
            entry += 8;
            i++;
        }
        else
            return 16;
    }
}

static void race_setup_draw_category_items(void *menu, void *draw, int selected, int x, int y, int fade, int timer, int settings_work, signed char *flags)
{
    extern unsigned int g_race_setup_banner_color_brown;
    struct Entry { void *item; short id; };
    struct Category { int header[4]; struct Entry entries[16]; };
    int n = race_setup_count_category_items((char *)menu);
    int i;

    for (i = 0; ; i++) {
        int enabled;
        void *item;
        struct RaceIcon *icon;
        unsigned int *sprite;

        if (i >= n)
            break;
        enabled = *flags++;
        item = ((struct Category *)menu)->entries[i].item;
        if (enabled > 0) {
            short *rect = (short *)menu_alloc_clip(draw, menu_interpolate_color(&g_race_setup_color_black, &g_race_setup_banner_color_brown, fade, 128));
            rect[0] = x - 8;
            rect[1] = y - 12;
            rect[2] = 4;
            rect[3] = 12;
        }
        race_setup_draw_item_row(item, draw, x, y, fade, enabled > 0);
        icon = &g_race_setup_banner_icon;
        if (i == selected) {
            unsigned int color;
            int t = (RACE_FADE_FRAMES * 2 / 3) - timer;
            if (t < 0)
                t = 0;
            color = menu_interpolate_color(&g_race_setup_color_black, (char *)menu + 8, fade, 384);
            color = menu_interpolate_color(&color, &g_race_setup_color_light_gray, t, RACE_FADE_FRAMES * 2 / 3);
            sprite = (unsigned int *)ot_alloc_sprite(draw, color);
            sprite[0] = x - 8 + ((y - 24) << 16);
            sprite[1] = icon->uv;
            sprite[2] = icon->size;
        } else {
            sprite = (unsigned int *)ot_alloc_sprite(
                draw,
                (enabled > 0 ? fade / 5 : fade / 6) |
                ((enabled > 0 ? fade / 5 : fade / 6) << 8) |
                ((enabled > 0 ? fade / 5 : fade / 6) << 16));
            sprite[0] = x - 8 + ((y - 24) << 16);
            sprite[1] = icon->uv;
            sprite[2] = icon->size;
        }
        gpu_alloc_draw_mode(draw, icon->page | 544);
        x += 4;
        y += 30;
    }
}

extern SetupLabel g_setup_lsd_initial_torque_label;
extern SetupLabel g_setup_lsd_acceleration_label;
extern SetupLabel g_setup_lsd_deceleration_label;
extern SetupLabel g_setup_ayc_label;
extern SetupLabel g_setup_asc_label;
extern SetupLabel g_setup_tcs_label;
extern SetupPage g_race_suspension_setup_split_dampers;
extern SetupPage g_race_suspension_setup_single_damper;
extern SetupPage g_race_brake_setup_page;
extern SetupPage g_race_downforce_setup_page;
extern SetupPage g_race_misc_setup_page;
extern SetupPage *g_race_gear_setup_by_count[];
extern SetupPage *g_race_auto_gear_setup_by_count[];
unsigned int has_fully_adjustable_suspension(unsigned int arg1);
unsigned int has_brake_balance_controller(unsigned int arg1);
unsigned int has_fully_adjustable_transmission(unsigned int arg1);
int get_installed_gear_count();
int has_adjustable_differential_settings();
unsigned int has_type_five_differential(unsigned int arg1);
unsigned int has_setting_14_controller(unsigned int arg1);
unsigned int has_setting_15_controller(unsigned int arg1);

static unsigned int race_build_active_setup_pages(unsigned int arg1, unsigned int arg2, unsigned int arg3)
{
    struct Menu { int header[4]; struct { void *label; short id; } items[6]; };
    unsigned int offset = 0xc5394 + 3;
    void *work = (void *)(((unsigned long)&g_race_context + offset) & ~3);
    int index, count, n;

    index = get_installed_gear_count(work);
    ((void **)g_race_active_setup_pages)[0] = &g_race_suspension_setup_single_damper;
    if (has_fully_adjustable_suspension(work))
        ((void **)g_race_active_setup_pages)[0] = &g_race_suspension_setup_split_dampers;
    count = 1;
    if (has_brake_balance_controller(work))
        ((void **)g_race_active_setup_pages)[count++] = &g_race_brake_setup_page;
    ((void **)g_race_active_setup_pages)[count] = g_race_gear_setup_by_count[index];
    if (has_fully_adjustable_transmission(work))
        ((void **)g_race_active_setup_pages)[count] = g_race_auto_gear_setup_by_count[index];
    count++;
    ((void **)g_race_active_setup_pages)[count++] = &g_race_downforce_setup_page;

    n = 0;
    if (has_type_five_differential(work)) {
        ((struct Menu *)&g_race_misc_setup_page)->items[n].label = &g_setup_ayc_label;
        ((struct Menu *)&g_race_misc_setup_page)->items[n++].id = 13;
    } else if (has_adjustable_differential_settings(work)) {
        ((struct Menu *)&g_race_misc_setup_page)->items[0].label = &g_setup_lsd_initial_torque_label;
        ((struct Menu *)&g_race_misc_setup_page)->items[0].id = 10;
        ((struct Menu *)&g_race_misc_setup_page)->items[1].label = &g_setup_lsd_acceleration_label;
        ((struct Menu *)&g_race_misc_setup_page)->items[1].id = 11;
        ((struct Menu *)&g_race_misc_setup_page)->items[2].label = &g_setup_lsd_deceleration_label;
        ((struct Menu *)&g_race_misc_setup_page)->items[2].id = 12;
        n = 3;
    }
    if (has_setting_14_controller(work)) {
        ((struct Menu *)&g_race_misc_setup_page)->items[n].label = &g_setup_asc_label;
        ((struct Menu *)&g_race_misc_setup_page)->items[n++].id = 14;
    }
    if (has_setting_15_controller(work)) {
        ((struct Menu *)&g_race_misc_setup_page)->items[n].label = &g_setup_tcs_label;
        ((struct Menu *)&g_race_misc_setup_page)->items[n++].id = 15;
    }
    ((struct Menu *)&g_race_misc_setup_page)->items[n].label = 0;
    ((struct Menu *)&g_race_misc_setup_page)->items[n].id = -1;
    if (n > 0)
        ((void **)g_race_active_setup_pages)[count++] = &g_race_misc_setup_page;
    return count;
}

static int race_handle_setup_slider_event(int event, void *context, int index)
{
    struct Panel {
        char pad[164];
        struct { LateSlider control; short pad; } sliders[16];
    };
    struct List {
        short pad[3], selected;
        short gap[6], duration;
        short reserved[7], frame, state;
        int extra;
        struct Panel *panel;
    };
    struct Context {
        struct List *list;
        void *draw;
        TailPadInput *input;
        short x, y, alpha;
    };
    int result = 0;
    int x = ((struct Context *)context)->x;
    struct List *list = ((struct Context *)context)->list;
    void *draw = ((struct Context *)context)->draw;
    int y = ((struct Context *)context)->y;
    LateSlider *slider = &list->panel->sliders[index].control;
    TailPadInput *input = 0;

    switch (event) {
    case 0:
        break;
    case 8:
        result = 1;
        break;
    case 3:
        if (index == list->selected)
            input = ((struct Context *)context)->input;
        race_setup_update_slider(slider, input);
        break;
    case 6:
        if (list->selected != index)
            slider->timer = 0;
        break;
    case 4: {
        int opening = list->state >= 0;
        int closing = list->state < -1;
        if (opening | closing) {
            int fade = (list->frame << 7) / list->duration;
            int offset = fade;
            if (offset > 0) {
                offset -= 128;
                if (opening)
                    x -= offset;
                fade = (fade * ((struct Context *)context)->alpha) >> 7;
                race_setup_draw_slider(slider, draw, x, y, index == list->selected, fade);
            }
        }
        break;
    }
    }
    return result;
}

extern unsigned int g_race_setup_menu_layout[];
extern short g_race_setup_bar_layout[];
extern struct RaceSettingsPanel g_race_setup_panel;
extern unsigned short g_race_setup_category_index;
extern unsigned short g_race_setup_row_index;
extern unsigned short g_race_setup_slider_count;
static void race_select_setup_category(char *state, int index);
int initMenuList();

static void race_init_setup_menu(unsigned int arg1, unsigned int arg2, unsigned int arg3)
{
    struct Panel { int data[6]; short index, pad; };
    unsigned int var1;
    int i;
    int offset;

    g_race_setup_slider_count = 0;
    *(unsigned short *)&g_race_setup_category_index = 0;
    g_race_setup_row_index = 0;
    *(unsigned int *)&g_race_setup_menu_active = 1;
    *(unsigned int *)&g_race_setup_category_description = (unsigned int)&g_race_setup_unitless_text;
    *(unsigned int *)&g_race_setup_item_description = (unsigned int)&g_race_setup_unitless_text;
    var1 = race_build_active_setup_pages(arg1, arg2, arg3);
    *(unsigned short *)(void *)arg1 = arg2;
    *(unsigned short *)(void *)(arg1 + 2) = arg3;
    *(unsigned char *)(void *)(arg1 + 4) = 0;
    *(short *)(void *)(arg1 + 10) = -1;
    *(unsigned short *)(void *)(arg1 + 14) = 0;
    *(unsigned short *)(void *)(arg1 + 16) = 0;
    *(unsigned int *)(void *)(arg1 + 580) = 0;
    race_select_setup_category((char *)arg1, 0);
    *(unsigned short *)(void *)(arg1 + 8) = var1;
    for (i = 0, offset = 164; i < 16; i++, offset += 24) {
        race_setup_disable_slider(arg1 + offset);
    }
    initMenuList(&g_race_setup_menu_layout, race_handle_setup_slider_event, arg1);
    g_race_setup_bar_layout[12] = -1;
    *(struct Panel *)(void *)(arg1 + 548) = *(struct Panel *)&g_race_setup_panel;
    *(short *)(void *)(arg1 + 572) = -1;
}

typedef struct {
    unsigned char pad_0x0[10];
    unsigned short field_0xa;
    unsigned short field_0xc;
    unsigned char pad_0xe[558];
    unsigned short field_0x23c;
} RaceSetupOpenState;

static void race_open_setup_menu(RaceSetupOpenState *arg1)
{
    arg1->field_0xc = 0;
    arg1->field_0x23c = 0;
    arg1->field_0xa = 0;
}

typedef struct {
    unsigned char pad_0x0[10];
    unsigned short field_0xa;
    unsigned char pad_0c[536];
    unsigned short field_224;
    unsigned char pad_226[2];
    unsigned short field_0x228;
    unsigned char pad_0x22a[18];
    unsigned short field_0x23c;
} RaceSetupCloseState;

static void race_close_setup_menu(RaceSetupCloseState *arg1)
{
    unsigned short *state = &arg1->field_224;

    state[12] = ~state[2];
    *(short *)&arg1->field_0xa = -1;
}

static void race_select_setup_category(char *state, int index)
{
    struct Menu { int header[4]; struct { void *label; short id; } items[6]; } *menu;
    unsigned int offset = 0xc5394 + 3;
    void *work = (void *)(((unsigned long)&g_race_context + offset) & ~3);
    int cached = 0, value = 0, i;

    menu = ((struct Menu **)g_race_active_setup_pages)[index];
    *(int *)(state + 576) = *(int *)(state + 580);
    *(int *)(state + 580) = menu->header[2];
    state[5] = index;
    for (i = 0; i < race_setup_count_category_items((char *)menu); i++) {
        int key = menu->items[i].id;
        unsigned int id = key;
        if (key == 8) {
            if (!cached) {
                value = state[146 + i] = get_car_setting_values_and_bounds(work, id, state + 18);
                cached = 1;
            } else {
                state[146 + i] = value;
            }
        } else {
            state[146 + i] = get_car_setting_values_and_bounds(work, id, state + 18);
        }
    }
    race_setup_set_category_description(menu->header[1]);
}

typedef struct {
    unsigned char pad_0x0[6];
    unsigned char field_0x6;
    unsigned char pad_0x7[9];
    unsigned short field_0x10;
} RaceSetupItemSelectionState;

static void race_select_setup_item(RaceSetupItemSelectionState *arg1, unsigned int arg2, unsigned int arg3, unsigned int arg4)
{
    unsigned int var1;
    unsigned int var2;

    arg1->field_0x6 = arg2;
    var1 = (unsigned int)(int)*(short *)&g_race_setup_category_index;
    arg1->field_0x10 = 0;
    var2 = arg2 << 3;
    var1 = *(unsigned int *)(4 + (char *)*(void * *)((char *)*(void * *)(void *)((var1 << 2) + (unsigned int)g_race_active_setup_pages) + var2 + 16));
    race_setup_set_item_description(var1, var2, arg3, arg4);
}

extern short g_race_setup_bar_layout[];
extern char *g_race_gear_names[];
extern char g_race_final_drive_label[], g_race_setup_front_label[];

static int race_update_setup_menu(struct MenuState {
        short x, y;
        signed char mode;
        signed char cat_sel;
        signed char item_sel;
        signed char pad_7;
        short cat_count;
        short active;
        short slide;
        short blink1;
        short blink2;
        struct Range { short value, min, max, extra; } ranges[16];
        signed char avail[16];
        char pad_a2[2];
        char sliders[16 * 24];
        char panel[28];
    } *m, TailPadInput *input, int arg3)
{
    extern void reset_car_setting_to_defaults(void *, int);
    extern void apply_car_setting_values(void *, int, void *, int);
    struct ItemDesc { char *name; char *desc; char *unit; signed char index; unsigned char format; };
    struct Entry { struct ItemDesc *item; short id; };
    struct Category { int header[4]; struct Entry entries[16]; };
    int ret = -1, sel, id, n;
    unsigned int offset = 0xc5394 + 3;
    void *work = (void *)(((unsigned long)&g_race_context + offset) & ~3);
    unsigned int btn;

    g_race_setup_menu_active = arg3;
    menu_advance_gauge_transition(m->panel);
    if (m->slide < 0)
        m->slide += 1;
    if (m->slide > 0)
        m->slide -= 1;
    if (++m->blink2 > RACE_FADE_FRAMES * 5)
        m->blink2 = 0;
    if (++m->blink1 > RACE_FADE_FRAMES * 15 / 4)
        m->blink1 = 0;
    menu_advance_gauge_transition(g_race_setup_bar_layout);
    if (m->active < 0) {
        handleMenuListInput(&g_race_setup_menu_layout, 0);
        return -1;
    }
    switch (m->mode) {
    case 0:
        handleMenuListInput(&g_race_setup_menu_layout, 0);
        if (input != 0) {
            btn = input->buttons;
            if (btn & 0x1000) {
                ret = -8;
                g_race_setup_menu_active = 0;
            } else if (btn & 0x500) {
                ret = -4;
                g_race_setup_menu_active = 0;
            } else if (btn & 0xa08) {
                int id = m->cat_sel;
                ret = -5;
                *(short *)&g_race_setup_category_index = id;
                m->mode = 1;
                ((void (*)(void *, int))race_select_setup_item)(m, 0);
            } else {
                int prev_sel;
                btn |= input[1].buttons;
                sel = m->cat_sel;
                prev_sel = sel;
                if (btn & 1) {
                    if (--sel < 0)
                        sel = 0;
                    if (sel != prev_sel)
                        m->slide = -RACE_FADE_FRAMES / 2;
                }
                if (btn & 2) {
                    if (++sel >= m->cat_count)
                        sel = m->cat_count - 1;
                    if (sel != m->cat_sel)
                        m->slide = RACE_FADE_FRAMES / 2;
                }
                if (sel != m->cat_sel) {
                    race_select_setup_category((char *)m, sel);
                    ret = -2;
                }
            }
        }
        break;
    case 1:
        handleMenuListInput(&g_race_setup_menu_layout, 0);
        if (input != 0) {
            btn = input->buttons;
            if (btn & 0x1000) {
                ret = -8;
                g_race_setup_menu_active = 0;
            } else if (btn & 0x504) {
                ret = -6;
                m->mode = 0;
            } else if (btn & 0x10000) {
                id = ((struct Category **)g_race_active_setup_pages)[*(short *)&g_race_setup_category_index]->entries[m->item_sel].id;
                reset_car_setting_to_defaults(work, id);
            } else if (btn & 0xa00) {
                char *label = (char *)&g_race_setup_unitless_text;
                struct Category *cat = ((struct Category **)g_race_active_setup_pages)[*(short *)&g_race_setup_category_index];
                struct ItemDesc *item = cat->entries[m->item_sel].item;
                int selected = 0;
                int count;
                id = cat->entries[m->item_sel].id;
                count = get_car_setting_values_and_bounds(work, id, m->ranges);
                ret = -7;
                if (count > 0) {
                    int i;
                    i = 0;
                    for (;;) {
                        if (i >= count)
                            goto ranges_done;
                        switch (id) {
                        case 8:
                            label = g_race_gear_names[i];
                            if (i == count - 1)
                                label = g_race_final_drive_label;
                            selected = m->item_sel;
                            break;
                        case 9:
                            label = (char *)&g_race_setup_unitless_text;
                            break;
                        case 10:
                        case 11:
                        case 12:
                            switch (m->ranges[i].extra) {
                            case 0:
                            case 2:
                            case 4:
                                label = g_race_setup_front_label;
                                break;
                            case 1:
                            case 3:
                            case 5:
                                label = g_race_setup_front_label + 10;
                                break;
                            }
                            break;
                        default:
                            label = g_race_setup_front_label;
                            if (i > 0)
                                label = g_race_setup_front_label + 10;
                            break;
                        }
                        race_setup_init_slider(m->sliders + i * 24, (int)label, (int)item->unit, item->format & 15, &m->ranges[i]);
                        i++;
                    }
ranges_done:
                    {
                        short *list = (short *)(void *)&g_race_setup_menu_layout;
                        ret = -5;
                        g_race_setup_slider_count = count;
                        m->mode = 2;
                        list[0] = count;
                        list[3] = selected;
                        startMenuListOpen(list);
                    }
                    g_race_setup_bar_layout[12] = 0;
                }
            } else {
                btn |= input[1].buttons;
                sel = m->item_sel;
                if (btn & 1) {
                    if (--sel < 0)
                        sel = 0;
                }
                n = race_setup_count_category_items((char *)((struct Category **)g_race_active_setup_pages)[*(short *)&g_race_setup_category_index]);
                if (btn & 2) {
                    if (++sel >= n)
                        sel = n - 1;
                }
                if (sel != m->item_sel) {
                    ((void (*)(void *, int))race_select_setup_item)(m, sel);
                    ret = -2;
                }
            }
        }
        break;
    case 2:
        switch (handleMenuListInput(&g_race_setup_menu_layout, input)) {
        case -3:
            ret = -2;
            break;
        case -2:
            break;
        case -1:
            m->blink2 = 0;
            g_race_setup_bar_layout[12] = ~g_race_setup_bar_layout[2];
            startMenuListClose(&g_race_setup_menu_layout);
            m->mode = 1;
            ret = -6;
            break;
        default: {
            int i;
            int id = ((struct Category **)g_race_active_setup_pages)[*(short *)&g_race_setup_category_index]->entries[m->item_sel].id;
            for (i = 0; i < (short)g_race_setup_slider_count; i++) {
                m->ranges[i] = *(struct Range *)(m->sliders + 10 + i * 24);
            }
            apply_car_setting_values(work, id, m->ranges, (short)g_race_setup_slider_count);
            m->blink2 = 0;
            g_race_setup_bar_layout[12] = ~g_race_setup_bar_layout[2];
            startMenuListClose(&g_race_setup_menu_layout);
            m->mode = 1;
            ret = -6;
            break;
        }
        }
        break;
    }
    return ret;
}

void race_draw_setup_menu(unsigned int menu, unsigned int draw)
{
    struct Item {
        char *title;
        unsigned char *desc;
        int pad;
        char icon, reserved[3];
        struct { char **label; int value; } choices[1];
    };
    struct TextCtx {
        unsigned int font[3];
        unsigned int flags;
        void *draw;
        unsigned int color;
        unsigned int pad[2];
    };
    extern struct Icon g_race_menu_icons[];
    extern int g_race_setup_color_gray_96, g_race_setup_color_gray_128;
    extern char g_race_setup_right_arrow_text[];
    extern int menu_get_gauge_transition_level(void *);
    extern Vec3 g_race_font_body;
    extern void menu_draw_fading_horizontal_arrow(), menu_draw_fading_vertical_arrow();
    extern void draw_ui_list(void *, unsigned long *);
    extern void race_draw_double_byte_text(unsigned int, unsigned char *, int, int, int, unsigned int, int);
    struct Menu {
        short x, y;
        char mode, index, choice, pad;
        short count, unk, scroll, arrows, timer;
        char reserved[128];
        signed char flags[402];
        short panel[14];
        int colors[2];
    };
    struct TextCtx text;
    char arrow, vertical;
    int index;
    int dy, y;
    struct Item **items;
    struct Item *item;
    int outgoing, incoming, x;
    int first, count, a, b, fade, full, i, level;
    int selected, timer;
    unsigned long *ot;
    struct MapRect *rect;
    short *list;
    unsigned int offset;
    struct TextCtx *tp;

    index = ((struct Menu *)menu)->index;
    dy = ((struct Menu *)menu)->scroll * (60 / (RACE_FADE_FRAMES / 2)) - 28;
    y = ((struct Menu *)menu)->y + dy;
    items = (struct Item **)g_race_active_setup_pages;
    item = items[index];
    x = ((struct Menu *)menu)->x;
    initKeyText(&text, 6);
    tp = &text;
    tp->draw = (void *)draw;
    applyFontStyle(&tp->font, &g_race_font_medium);
    tp->flags = (tp->flags & ~0x600000) | 0x200000;
    outgoing = -1;
    incoming = -1;
    first = index - 1;
    count = 4;
    b = (((struct Menu *)menu)->scroll << 7) / (RACE_FADE_FRAMES / 2);
    if (b < 0)
        b = -b;
    a = 128 - b;
    {
        short *panel = ((struct Menu *)menu)->panel;
        int c1, c2;
        fade = menu_get_gauge_transition_level(panel);
        *(int *)(((struct Menu *)menu)->panel + 4) = menu_interpolate_color(((struct Menu *)menu)->colors, ((struct Menu *)menu)->colors + 1, a, 128);
        c1 = (panel[12] >= 0);
        c2 = (panel[12] < -1);
        if (c1 | c2) {
            full = menu_get_gauge_transition_level(panel);
            a = (full * a) >> 7;
            b = (full * b) >> 7;
            if (((struct Menu *)menu)->scroll < 0) {
                count++;
                outgoing = first;
                incoming = index + 3;
            }
            if (((struct Menu *)menu)->scroll > 0) {
                y -= 60;
                count++;
                first = index - 2;
                outgoing = index + 2;
                incoming = first;
            }
            count += first;
            i = first;
            while (1) {
                if (i >= count)
                    break;
                if ((i >= 0) & (i < ((struct Menu *)menu)->count)) {
                    struct Icon *icon = &g_race_menu_icons[items[i]->icon];
                    int c = full;
                    int ox;
                    unsigned int *sprite;
                    if (i == outgoing)
                        c = a;
                    if (i == incoming)
                        c = b;
                    if (i != ((struct Menu *)menu)->index)
                        c >>= 2;
                    sprite = (unsigned int *)ot_alloc_sprite(draw + 4, c | (c << 8) | (c << 16));
                    ox = (icon->extent.dim.w >> 1) - 42;
                    sprite[0] = (x - ox) + ((y - (icon->extent.dim.h >> 1)) << 16);
                    sprite[1] = icon->uv;
                    sprite[2] = icon->extent.size;
                    gpu_alloc_draw_mode(draw + 4, icon->page | 32);
                }
                y += 60;
                i++;
            }
            {
                int mode = ((struct Menu *)menu)->mode;
                if (mode < 2) {
                    if (mode >= 0 && g_race_setup_menu_active) {
                        struct TextCtx *tp2 = &text;
                        tp2->flags = (tp2->flags & ~0x600000) | 0x200000;
                        applyFontStyle(&tp2->font, &g_race_font_medium);
                        tp2->color = 0x2503c28;
                        drawSpacedTextRightAligned(tp2, g_race_setup_right_arrow_text, 332, 104, 0);
                        menu_draw_fading_horizontal_arrow(&arrow, draw, 335, 95, 5, 10, ((struct Menu *)menu)->arrows);
                    }
                }
            }
            y = ((struct Menu *)menu)->y;
            level = fade * 96 / 128;
            applyFontStyle(&text.font, &g_race_font_body);
            {
                struct TextCtx *tp3 = &text;
                char *title;
                int tx, ty;
                tp3->color = level | (level << 8) | (level << 16) | 0x2000000;
                tp3->flags = (tp3->flags & ~0x600000) | 0x200000;
                title = item->title;
                tx = x + 68;
                ty = y + 30;
                drawSpacedText(tp3, title, tx, ty, 1);
            }
            if (!g_race_block_base && g_race_setup_menu_active) {
                unsigned int desc_ot = draw + 4;
                unsigned char *desc = item->desc;
                int dx = x + 68;
                int desc_y = y + 38;
                race_draw_double_byte_text(desc_ot, desc, dx, desc_y, level, g_race_setup_color_gray_128, 0);
            }
            ot = (unsigned long *)draw + 1;
            rect = menu_alloc_clip(ot, 0);
            rect->x = x + 26;
            rect->y = y + 4;
            rect->w = 32;
            rect->h = 56;
            gpu_alloc_draw_mode(ot, 512);
            menu_draw_transition_gauge(((struct Menu *)menu)->panel, ot, x, y);
            gpu_alloc_draw_mode(ot, 512);
            list = (short *)&g_race_setup_menu_layout;
            draw_ui_list(list, (unsigned long *)draw);
            menu_draw_transition_gauge(g_race_setup_bar_layout, draw, 0, 190);
            gpu_alloc_draw_mode(draw, 544);
            if (g_race_setup_bar_layout[12] >= 0) {
                unsigned int col;
                applyFontStyle(&text.font, &g_race_font_body);
                col = menu_interpolate_color(&g_race_setup_color_black, &g_race_setup_color_gray_96, menu_get_gauge_transition_level(g_race_setup_bar_layout), 128);
                {
                    struct TextCtx *tp4 = &text;
                    char *choice_label;
                    tp4->color = col;
                    choice_label = *item->choices[((struct Menu *)menu)->choice].label;
                    drawSpacedTextCentered(tp4, choice_label, 176, 216, 1);
                }
            }
            selected = -1;
            timer = ((struct Menu *)menu)->timer;
            switch (((struct Menu *)menu)->mode) {
            case 0:
                if (index > 0)
                    menu_draw_fading_vertical_arrow(&vertical, draw, ((struct Menu *)menu)->x + 42, y + 2, 6, -10, ((struct Menu *)menu)->arrows);
                if (index < ((struct Menu *)menu)->count - 1)
                    menu_draw_fading_vertical_arrow(&vertical, draw, ((struct Menu *)menu)->x + 42, y + 62, 6, 10, ((struct Menu *)menu)->arrows);
                break;
            case 1:
                selected = ((struct Menu *)menu)->choice;
                if (g_race_setup_menu_active) {
                    if (!g_race_block_base)
                        race_draw_double_byte_text(draw, (unsigned char *)g_race_setup_item_description, 176, 420, 128, 0x2808080, 1);
                    else {
                        applyFontStyle(&text.font, &g_race_font_body);
                        {
                            struct TextCtx *tp5 = &text;
                            tp5->color = 0x2808080;
                            drawSpacedTextCentered(tp5, g_race_setup_item_description, 176, 444, 1);
                        }
                    }
                }
                break;
            case 2:
                {
                    int ratio = (list[18] << 7) / list[10];
                    selected = ((struct Menu *)menu)->choice;
                    fade -= ratio * 100 / 128;
                }
                timer = GT2_REPLAY_TIMER_TICKS;
                if (g_race_setup_menu_active) {
                    if (!g_race_block_base)
                        race_draw_double_byte_text(draw, (unsigned char *)g_race_setup_item_description, 176, 420, 128, 0x2808080, 1);
                    else {
                        applyFontStyle(&text.font, &g_race_font_body);
                        {
                            struct TextCtx *tp6 = &text;
                            tp6->color = 0x2808080;
                            drawSpacedTextCentered(tp6, g_race_setup_item_description, 176, 444, 1);
                        }
                    }
                }
                break;
            }
            offset = 0xc5394 + 3;
            race_setup_draw_category_items(item, (void *)draw, selected, ((struct Menu *)menu)->x + 72, y + 100, fade, timer,
                ((unsigned long)&g_race_context + offset) & ~3, ((struct Menu *)menu)->flags);
        }
    }
}

extern int g_race_settings_menu_work_base;

unsigned int race_bind_settings_menu_workspace(unsigned int arg1)
{
    *(unsigned int *)&g_race_settings_menu_work_base = arg1;
    return arg1 + 0x2cc4;
}

extern int build_selected_car_part_refs();
extern int buildCarSettingsTable();
extern void compute_car_performance_summary(void *arg1, unsigned char *arg2);
extern void copyTableValuesToRecord(void *, const void *);

static void race_commit_car_settings(void)
{
    struct Parts { short data[224]; };
    struct Input { int data[50]; struct Parts parts; } input;
    struct Summary { unsigned short a, b, c; unsigned char d; } summary;
    struct Record { int data[33]; };
    struct Work { struct Record record; int rest[1497]; };
    struct Entry { int pad[2]; struct Record record; int gap[2]; unsigned short a, c, b; char tail[10]; };
    struct List { int count; struct Entry entries[100]; } *list;
    unsigned char *base = &g_race_block_base;
    unsigned char *setup = base + 0xbf7c;
    struct Entry *current = (struct Entry *)(setup + 92);
    unsigned char *race = (unsigned char *)&g_race_context;
    struct Work *work = (struct Work *)(((unsigned long)race + 0xc5397) & ~3);
    struct Parts *parts = (struct Parts *)(base + 0x14fda);
    int index;
    struct Entry *entry;
    unsigned int flags, power;

    input.parts = *parts;
    build_selected_car_part_refs(work, &input);
    buildCarSettingsTable(&input, parts);
    copyTableValuesToRecord(work, &input);
    current->record = work->record;
     {
        unsigned char *data = &g_race_block_base;
        index = *(short *)(setup + 1412);
        list = (struct List *)(data + 31900);
        switch (*(short *)(setup + 1410)) {
        case 0:
            list = (struct List *)(data + 15476);
            break;
        case 1:
            break;
        default:
            goto done;
        }
    }
    compute_car_performance_summary(work, (unsigned char *)&summary);
    entry = &list->entries[index];
    entry->record = work->record;
    power = entry->b & 0xc000;
    power |= summary.b;
    entry->b = power;
    entry->c = summary.c;
    flags = entry->a & 0xe000;
    flags |= summary.a;
    entry->a = flags;
    entry->a = (entry->a & 0x1fff) | (summary.d << 13);
done:
    if (setup[10] == 1) {
        unsigned char *race = (unsigned char *)&g_race_context;
        unsigned char *base = &g_race_block_base;
        struct Work *dest = (struct Work *)(((unsigned long)base + 0x10bd8) & ~3);
        *dest = *(struct Work *)(((unsigned long)race + 0xc5397) & ~3);
    }
}

extern RacePage g_race_setup_menu_page;
extern void replace_page__9QuickMenuP12BaseMenuPage(struct TailMenu *, struct BaseMenuPage *);
void race_init_settings_menu_page(void)
{
    (*(short **)(456 + (char *)g_race_tail_menu))[10] = GT2_FADE_FRAMES;
    race_settings_menu_init((short *)g_race_settings_menu_work_base, 0, 100);
    {
        unsigned char *context = (unsigned char *)&g_race_context;
        context[0x11d701] = 0;
    }
}

int race_update_settings_menu_page(int active)
{
    LateMenu *menu = late_menu();
    LatePageState *state = menu->state;
    TailPadInput *input = &menu->input;
    int result = 0;
    if (!active)
        input = 0;
    if (state->countdown > 0 && --state->countdown == 0)
        race_settings_begin_open((void *)g_race_settings_menu_work_base);
    switch (race_settings_update_menu((void *)g_race_settings_menu_work_base, input, active)) {
    case -2: set_sound_mode(6); break;
    case -4:
        result = 2;
        race_commit_car_settings();
        race_settings_begin_close((void *)g_race_settings_menu_work_base);
        set_sound_mode(4);
        break;
    case -8:
        replace_page__9QuickMenuP12BaseMenuPage(g_race_tail_menu, &g_race_setup_menu_page);
        result = 5;
        race_commit_car_settings();
        race_settings_begin_close((void *)g_race_settings_menu_work_base);
        set_sound_mode(3);
        break;
    case -5: set_sound_mode(1); break;
    case -6: set_sound_mode(2); break;
    case -7: set_sound_mode(0); break;
    case -1: break;
    }
    return result;
}


void race_draw_settings_menu_page(struct RaceLateHookContext *arg1, unsigned int arg2, unsigned int arg3, unsigned int arg4)
{
    unsigned int var1;
    unsigned int var2;

    var1 = *(unsigned int *)&g_race_settings_menu_work_base;
    var2 = arg1->field_08 + 16;
    race_settings_draw_menu(var1, var2, arg3, arg4);
}

void race_init_setup_menu_page(void)
{
    late_menu()->state->countdown = RACE_FADE_FRAMES;
    race_init_setup_menu(g_race_settings_menu_work_base + 0x2a7c, 0, 100);
}

extern RacePage g_race_settings_menu_page;
int race_update_setup_menu_page(int active)
{
    LateMenu *menu = late_menu();
    LatePageState *state = menu->state;
    TailPadInput *input = &menu->input;
    int result = 0;
    if (!active)
        input = 0;
    if (state->countdown > 0 && --state->countdown == 0)
        race_open_setup_menu((void *)(g_race_settings_menu_work_base + 0x2a7c));
    switch (race_update_setup_menu((void *)(g_race_settings_menu_work_base + 0x2a7c), input, active)) {
    case -2: set_sound_mode(6); break;
    case -4:
        result = 2;
        race_commit_car_settings();
        race_close_setup_menu((void *)(g_race_settings_menu_work_base + 0x2a7c));
        set_sound_mode(4);
        break;
    case -8:
        replace_page__9QuickMenuP12BaseMenuPage(g_race_tail_menu, &g_race_settings_menu_page);
        result = 6;
        race_commit_car_settings();
        race_close_setup_menu((void *)(g_race_settings_menu_work_base + 0x2a7c));
        set_sound_mode(3);
        break;
    case -5: set_sound_mode(1); break;
    case -6: set_sound_mode(2); break;
    case -7: set_sound_mode(0); break;
    case -1: break;
    }
    return result;
}

void race_draw_setup_menu_page(struct RaceLateHookContext *arg1, unsigned int arg2, unsigned int arg3)
{
    unsigned int var1;
    unsigned int var2;

    var1 = *(unsigned int *)&g_race_settings_menu_work_base + 0x2a7c;
    var2 = arg1->field_08 + 16;
    race_draw_setup_menu(var1, var2);
}

static void race_init_settings_preview_loader(unsigned int arg1, unsigned int arg2)
{
    unsigned int var1;
    int var2;

    var2 = 9;
    var1 = arg1 + 9;
    *(unsigned char *)(void *)(8 + arg1) = 0;
    *(unsigned char *)(void *)var1 = 0;
    *(unsigned int *)(void *)(arg1 + 4) = arg2;
    do {
        *(unsigned char *)(void *)(var1 + 10) = 0;
        var2 -= 1;
        var1 -= 1;
    } while (var2 >= 0);
}

static void race_queue_settings_previews(void *arg, int count, unsigned value, void *data)
{
    struct Key { char bytes[4]; };
    struct Entry { struct Key key; char pad[1072]; };
    struct List { unsigned value; struct Entry *entries; unsigned char index, count, flags[1]; };
    struct Key *keys = data;
    int i;

    ((struct List *)arg)->index = 0;
    ((struct List *)arg)->count = count + 1;
    ((struct List *)arg)->value = value;
    ((struct List *)arg)->flags[0] = 0;
    for (i = 0; i < count; ) {
        int next;
        ((struct List *)arg)->entries[i + 1].key = keys[i];
        next = i + 1;
        ((struct List *)arg)->flags[next] = 0;
        i = next;
    }
}

static void race_clear_settings_previews(char *state)
{
    int i;

    state[9] = 0;
    i = 9;
    state += i;
    do {
        state[10] = 0;
        state--;
    } while (--i >= 0);
}

unsigned short compute_car_max_power();
int get_car_part_group_value();
int build_selected_car_part_refs();
int ResamplePairedRpmCurves();
int build_car_part_refs_with_override();
int buildCarSettingsTable();

static unsigned int race_step_settings_preview_loader(char *state)
{
    struct Entry {
        short id, variant;
        char data[654];
        unsigned short power;
        char curves[416];
    };
    int done = 0;
    int loaded = 0;
    int i = state[8];

    if (i < state[9]) {
        struct Entry *entry = &(*(struct Entry **)(4 + state))[i];
        if (i == 0) {
            build_selected_car_part_refs(*(unsigned int *)state, entry->data);
            loaded = 1;
        } else {
            int variant = entry->variant;
            int id = entry->id;
            if (get_car_part_group_value(*(unsigned int *)state, id, variant) >= 0) {
                build_car_part_refs_with_override(*(unsigned int *)state, entry->data, id, variant);
                loaded = 1;
            }
        }
        if (loaded) {
            buildCarSettingsTable(entry->data, entry->data + 196);
            compute_car_max_power(entry->data + 196, entry->data + 644);
            ResamplePairedRpmCurves(entry->power, entry->curves, entry->curves + 32,
                          entry->curves + 64, entry->curves + 96, entry->curves + 256);
            (state + i)[10] = 1;
        }
        if (++state[8] == state[9])
            done = 1;
    }
    return done;
}

static void race_get_settings_preview_maxima(unsigned int arg1, RaceSettingsStatMaxima *arg2)
{
    int a = -1, b = -1, c = -1;
    int i = 0, n = *(char *)(9 + arg1);
    int offset = 0;
    for (;;) {
        char *entry;
        unsigned short *stats;
        int value;
        if (i >= n)
            break;
        entry = *(char **)(arg1 + 4) + offset;
        stats = (unsigned short *)(entry + 648);
        if (*(char *)(arg1 + i + 10)) {
            value = *(short *)((char *)stats + (((unsigned int)stats[5] - 1) << 1) + 12);
            if (a < value) a = value;
            value = stats[0];
            if (b < value) b = value;
            value = stats[2];
            if (c < value) c = value;
        }
        offset += 1076;
        i++;
    }
    arg2->field_0x0 = a;
    arg2->field_0x4 = b;
    arg2->field_0x8 = c;
}

static char *race_settings_get_preview_primary_text(char *state, int index)
{
    char *result = 0;

    if ((state + index)[10])
        result = *(char **)(4 + state) + index * 1076 + 756;
    return result;
}

static unsigned int race_settings_get_preview_secondary_text(unsigned int arg1, unsigned int arg2)
{
    unsigned int result = 0;

    if (*(signed char *)(arg1 + arg2 + 10))
        result = *(unsigned int *)(4 + arg1) + arg2 * 1076 + 916;
    return result;
}

static void race_settings_copy_preview_specs(unsigned int arg1, struct InputStream *arg2, unsigned int arg3)
{
    unsigned char var1;
    unsigned int var2;
    unsigned int var3;
    unsigned short var4;
    unsigned short var5;
    unsigned short var6;
    unsigned short var7;

    var1 = *(signed char *)(void *)(arg1 + (arg3 + 10)) == 0;
    if (!var1) {
        var2 = arg1 + 4;
        var3 = arg3 * 1076;
        var4 = *(unsigned short *)(void *)(var3 + *(unsigned int *)(void *)var2 + 648);
        arg2->ended = var4;
        var5 = *(unsigned short *)(void *)(var3 + *(unsigned int *)(void *)var2 + 650);
        arg2->offset = var5;
        var6 = *(unsigned short *)(void *)(var3 + *(unsigned int *)(void *)var2 + 652);
        arg2->size = var6;
        var7 = *(unsigned short *)(void *)(var3 + *(unsigned int *)(void *)var2 + 654);
        arg2->capacity = var7;
    }
}

static unsigned int race_settings_get_preview_power_ps(unsigned int arg1, unsigned int arg2)
{
    unsigned char var1;
    unsigned int var2;

    var1 = *(signed char *)(void *)(arg1 + arg2 + 10) == 0;
    if (var1) {
        return 0xffffffff;
    }
    var2 = *(unsigned short *)(void *)(648 + arg2 * 1076 + *(unsigned int *)(void *)(arg1 + 4));
    return var2;
}

extern int g_race_result_text_layout[];
extern RaceTextBox g_race_result_body_text_box;
extern RaceMenuLink g_race_result_menu_links[], g_race_retry_menu_links[];
extern char g_race_result_menu_item_offsets[], g_race_retry_menu_item_offsets[];
extern unsigned int g_race_result_menu_layout[], g_race_retry_menu_layout[];
extern void showTextSlotImmediately(void *);
extern void drawTextSlot();
extern void menu_draw_transition_gauge();

static int race_result_menu_item_callback(int action, void *arg, int index)
{
    struct Item {
        int pad;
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
    struct Setup { char pad[10]; unsigned char type; } *setup = (struct Setup *)(base + 0xbf7c);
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
int race_update_result_menu_dispatch(void)
{
    struct Page { int pad[5]; short timer; };
    struct Page *page = (struct Page *)late_menu()->state;
    int result = 0;

    if (page->timer > 0 && --page->timer == 0) {
        RacePage *next = &g_race_result_menu_page;
        switch (get_race_mode_50d00()) {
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

void race_draw_result_menu_dispatch(void)
{
}

extern struct RaceNotice g_race_result_slot_notice[];
extern char g_race_result_settings_visited;
extern void *g_race_preview_icon_data;
extern void startTextSlotReveal(void *, int);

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
        struct Option { int a, b; };
        short *list = (short *)g_race_result_menu_layout;
        char *type = g_race_result_menu_item_offsets;
        list[0] = 6;
        list[2] = 6;
        *(struct Option *)(options + 40) = *(struct Option *)(options + 48);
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

static void race_cycle_four_way_index(void)
{
    unsigned char *base = &g_race_block_base;
    int index = base[0xb5];

    if (++index >= 4)
        index = 0;
    base[0xb5] = index;
}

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
    struct Option { char pad[5]; signed char action; char gap[2]; };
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
            set_sound_mode(3);
            close = 1;
            {
                int value = page[13];
                ((char *)menu)[124] = value;
            }
            push_page__9QuickMenuP12BaseMenuPage(menu, g_race_champion_next_page);
            result = 1;
            break;
        case -1:
            set_sound_mode(2);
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
            set_sound_mode(3);
            close = 1;
            ((char *)menu)[124] = 2;
            push_page__9QuickMenuP12BaseMenuPage(menu, g_race_champion_next_page);
            result = 1;
            break;
        case -1:
            set_sound_mode(2);
            page[12] = 0;
            break;
        default:
            set_sound_mode(1);
            page[12] = 0;
        }
        break;
    default:
        slot_menu_update((char *)g_race_result_state + 1156, 0);
        slot_menu_update((char *)g_race_result_state + 1304, 0);
        choice = handleMenuListInput(g_race_result_menu_layout, input);
        switch (choice) {
        case -2: break;
        case -3: set_sound_mode(6); break;
        case -4:
        case -1: set_sound_mode(0); break;
        default:
            mode = ((struct Option *)g_race_result_menu_links)[choice].action;
            event = (struct Event *)get_race_setup_50d00();
            if (event->type == 1 || event->type == 10) {
                switch (mode) {
                case -5:
                    set_sound_mode(1);
                    race_cycle_four_way_index();
                    break;
                case 1:
                case 4:
                    base = &g_race_block_base;
                    current = (struct Event *)(base + 0xbf7c);
                    if ((current->flags >> 3) & 1) {
                        set_sound_mode(3);
                        close = 1;
                        ((char *)menu)[124] = mode;
                        push_page__9QuickMenuP12BaseMenuPage(menu, g_race_champion_next_page);
                        result = 1;
                    } else {
                        set_sound_mode(1);
                        ((char *)g_race_result_state)[1281] = base[31886] != 0;
                        slot_menu_open((char *)g_race_result_state + 1156);
                        page[12] = 2;
                        page[13] = mode;
                    }
                    break;
                case 2:
                    set_sound_mode(1);
                    slot_menu_open((char *)g_race_result_state + 1304);
                    ((char *)g_race_result_state)[1429] = 1;
                    page[12] = 1;
                    break;
                default: goto select;
                }
            } else {
select:
                set_sound_mode(3);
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
                    int selected = ((struct Option *)g_race_result_menu_links)[choice].action;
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

void race_draw_result_menu_page(TailPage *page)
{
    extern void race_draw_centered_label_panel(void *, unsigned long *, int, int, int);
    extern void draw_ui_list(void *, unsigned long *);
    extern void ot_layer_set_clip();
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

extern char g_race_retry_default_option_text[], g_race_retry_mode_7_label[], g_race_retry_mode_8_label[], g_race_retry_default_mode_label[];

extern void startMenuListOpen(void *);
extern void startMenuListClose(void *);
extern int handleMenuListInput(void *, void *);
extern void race_animate_preview_view(unsigned int, int);
extern RacePage g_race_shared_message_page;
extern RacePage g_race_late_menu_page;
#if GT2_US_ARCADE
extern int g_race_us_arcade_retry_default_option_text;
extern int g_race_us_arcade_retry_mode_7_label;
extern int g_race_us_arcade_retry_mode_8_label;
extern int g_race_us_arcade_retry_default_mode_label;
int initArcadeRingGeometry();
#endif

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
#if GT2_US_ARCADE
        char *label = (char *)&g_race_us_arcade_retry_default_option_text;
        *(char **)(options + 8) = label;
        if (menu[576])
            *(char **)(options + 8) = label - 573;
#else
        char *label = g_race_retry_default_option_text;
        *(char **)(options + 8) = label;
        if (menu[576])
            *(char **)(options + 8) = label - 569;
#endif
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
#if GT2_US_ARCADE
    case 7: name = (char *)&g_race_us_arcade_retry_mode_7_label; break;
    case 8: name = (char *)&g_race_us_arcade_retry_mode_8_label; break;
    default: name = (char *)&g_race_us_arcade_retry_default_mode_label; break;
#else
    case 7: name = g_race_retry_mode_7_label; break;
    case 8: name = g_race_retry_mode_8_label; break;
    default: name = g_race_retry_default_mode_label; break;
#endif
    }
    ((void (*)())race_init_centered_label_panel)((char *)g_race_result_state + 1088, name, menu + 532);
    *(short *)((char *)g_race_result_state + 1112) = 0;
    startTextSlotReveal((char *)g_race_result_state + 1116, -1);
}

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
            set_sound_mode(2);
            page->mode = 0;
            break;
        default: {
            unsigned char *settings = &g_race_block_base;
            unsigned char *event = settings + 0xbfd8;
            event[143] = choice;
            settings[31886] = choice;
            set_sound_mode(3);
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
            set_sound_mode(6);
            break;
        case -4:
        case -1:
            set_sound_mode(0);
            break;
        default:
            {
                struct Entry { char pad[5]; signed char mode; char tail[2]; };
                mode = ((struct Entry *)g_race_retry_menu_links)[choice].mode;
            }
            switch (mode) {
            case 1: {
                unsigned char *settings = &g_race_block_base;
                unsigned char *event = settings + 0xbf7c;
                if (!((*(unsigned *)(event + 1416) >> 3) & 1)) {
                    set_sound_mode(1);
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
            set_sound_mode(3);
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

void race_draw_retry_menu_page(TailPage *page)
{
    extern void race_draw_centered_label_panel(void *, unsigned long *, int, int, int);
    extern void draw_ui_list(void *, unsigned long *);
    extern void ot_layer_set_clip();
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
const char g_race_result_row_number_format[] = "%d.";
extern const char g_race_page_empty_text[];
extern const char g_race_gt_prize_key[];
extern int g_race_hundredths_unit_text;
extern void format_clamped_hundredths();
extern int crt_strcat();
extern int format_lap_record_time();
extern int drawNumericTextRightAligned();

static void race_draw_ranked_record_row(void *draw, int index, int row, int label, int x, int y, int fade, int alternate)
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
#if GT2_VIDEO_PAL
        if (++frame > 45)
            frame = 45;
#else
        if (++frame > 56)
            frame = 56;
#endif
    }
    state->countdown = frame;
    if (frame >= (GT2_VIDEO_PAL ? 14 : 17) && (active & 1) && (input->buttons & 0xf00)) {
        set_sound_mode(3);
        state->countdown = RACE_FADE_FRAMES;
        state->mode = 1;
        action = 2;
    }
    return action;
}

void race_draw_late_menu_page(TailPage *page)
{
    extern int *LookupKeyedRowValues(void *, int);
    struct Row { int id; int pad[4]; };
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

static void race_animate_rotating_view_intro(void *arg0, int arg1)
{
    *(int *)((char *)arg0 + 168) = 0xc0000;
    if (arg1 < RACE_FADE_FRAMES * 15 / 2)
        *(int *)((char *)arg0 + 168) = (arg1 << 19) / (RACE_FADE_FRAMES * 15 / 2) + 0x40000;
    *(short *)((char *)arg0 + 176) = -64;
    if (arg1 < RACE_FADE_FRAMES * 15 / 2)
        *(short *)((char *)arg0 + 176) = -((RACE_FADE_FRAMES * 15 / 2 - arg1) * 6 + 64);
    *(int *)((char *)arg0 + 164) = 0x4ccc;
    *(unsigned short *)((char *)arg0 + 174) = (*(unsigned short *)((char *)arg0 + 174) + 8) & 0x3fff;
}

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

void race_init_prize_result_state(int index, int id, int prize)
{
    *(short *)g_race_result_state->pad_4 = index;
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
    struct PrizeIds { int field0; int ids[6]; } *list = (struct PrizeIds *)(0xbccc + base);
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

static unsigned race_vsync_random_below(unsigned n)
{
    unsigned seed = disp_wait_vsync(0);
    return next_seeded_random(&seed) % n;
}

void gt_init_post_race_prize_page(void)
{
    extern void adjust_clamped_eight_digit_total(void *, int), race_init_prize_result_state(int, int, int);
    extern int append_ranking_table();
    extern void volume_read_file(int, void *), volume_read_entry_alt(int, void *);
    extern void *gpu_upload_tim_block_to_rect(void *, void *);
    extern void gpu_dma_sync(void);
    extern int processTextureRect(void *, void *, int);
    extern int encode_five_character_code(char *);
    extern int volume_find_pair_by_key(int);
    extern int relocate_car_model_and_set_texture_page(void *, int);
    extern int blend_masked_clut_256(void *, void *, int, int), transfer_texture_page_clut_bank(void *, int, int);
    struct PrizeList { int id, ids[6]; signed char count; char pad[3]; char entries[4][164]; };
    struct Result { char pad[0x580]; signed char flag; };
    struct Block { unsigned size; short x, y, w, h; } *block, *first;
    struct PrizeIcon { short kind, count; void *value; unsigned char flag, mode; } *icon;
    struct { short x, y, w, h; } rect;
    unsigned short palette[256];
    unsigned char *base = &g_race_block_base;
    struct PrizeList *list = (struct PrizeList *)(0xbccc + base);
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
#if GT2_US_ARCADE
    volume_read_file(27, tim);
#elif GT2_EARLY_JP_ARCADE_LAYOUT
    volume_read_file(22, tim);
#else
    volume_read_file(32, tim);
#endif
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
    int field0;
    int ids[6];
    signed char count;
    unsigned char pad[3];
    struct RacePrizeEntry entries[4];
};
struct RacePrizeResult { char pad[0x57c]; short value; };
extern void record_race_finish_position(void *, int), add_split_credits(void *, int), update_best_record_nibble(void *, int, int);
extern void adjust_clamped_eight_digit_total(void *, int);
extern int append_ranking_table(void *, struct RacePrizeEntry *);
extern void race_init_prize_result_state(int, int, int), call_cd_stream_play_track(int);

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
    struct RacePrizeResult *result;
    int prize = 0;
    record_race_finish_position(record, rank);
    add_split_credits(record, id);
    result = (struct RacePrizeResult *)(base + 0xbf7c);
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
} RaceRow;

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

static inline void reset_row(RaceRow *row)
{
    row->shown = 0;
    startTextSlotReveal(row->label, -1);
    row->fade = 0;
    set_sound_mode(1);
}

static inline void open_item(int flag)
{
    slot_menu_open(g_race_result_state->item1);
    g_race_result_state->item1[125] = flag;
}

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
        reset_row((RaceRow *)st->row1);
        break;
    case RACE_FADE_FRAMES * 5:
        startTextSlotReveal(st->label, -1);
        set_sound_mode(1);
        break;
    case RACE_FADE_FRAMES * 6:
        reset_row((RaceRow *)st->row2);
        break;
    case RACE_FADE_FRAMES * 7:
    case RACE_FADE_FRAMES * 9:
        set_sound_mode(1);
        break;
    case RACE_FADE_FRAMES * 8:
        reset_row((RaceRow *)st->row3);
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
                set_sound_mode(8);
            else
                set_sound_mode(3);
        }
        break;
    case RACE_FADE_FRAMES * 12 + RACE_FADE_FRAMES / 6:
        if (st->extra) {
            set_sound_mode(3);
            g_race_prize_bar_layout[12] = 0;
        }
        break;
    case RACE_FADE_FRAMES * 17 + RACE_FADE_FRAMES / 6:
        st->hold = 1;
        if (g_race_result_state->ready) {
            open_item(1);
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
        set_sound_mode(0);
        break;
    case 0:
        page = (char *)&g_race_shared_record_page;
    case 1:
        g_race_result_state->done = 1;
        set_sound_mode(3);
        {
            RaceRow *row = (RaceRow *)g_race_result_state->row1;
            row->shown = ~row->base;
            startTextSlotFadeOut(g_race_result_state->row1 + 28);
            row->fade = 1 - RACE_FADE_FRAMES * 3 / 2;
        }
        startTextSlotFadeOut(g_race_result_state->label);
        {
            RaceRow *row = (RaceRow *)g_race_result_state->row2;
            row->shown = ~row->base;
            startTextSlotFadeOut(g_race_result_state->row2 + 28);
            row->fade = 1 - RACE_FADE_FRAMES * 3 / 2;
        }
        {
            RaceRow *row = (RaceRow *)g_race_result_state->row3;
            row->shown = ~row->base;
            startTextSlotFadeOut(g_race_result_state->row3 + 28);
            row->fade = 1 - RACE_FADE_FRAMES * 3 / 2;
        }
        if (g_race_result_state->extra) {
            RaceRow *row = (RaceRow *)g_race_prize_bar_layout;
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

extern void race_license_action_transition_init(void);
extern int race_license_action_transition_update(void);
extern Vec3 g_race_font_body;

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
    (void (*)())race_init_license_records_page, (int (*)())race_update_license_records_page, (void (*)())race_draw_license_test_page,
    0xf07800, RACE_TEXT(0x3be, 0x3c5, 0x3ad)
} };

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
