#include "race_game_state.h"
#include "gt2_config.h"
#include "vector_copy.h"
#include "title_text.h"
#include "title_menu_display.h"
#include "title_glyph_quad.h"
#include "title_menu_select.h"
#include "screen_transition.h"
#include "title_card_prompts.h"
#include "title_texture.h"

extern unsigned char *g_title_load_state_ptr;

extern unsigned char *card_get_saved_best_records(void *, void *);

static TitleMenuStyle s_title_menu_style = {
    1048732,
    GT2_VIDEO_PAL ? 11 : 14,
    0,
    { 41432600, 33554432, 48160478, 33554432 },
    0,
    0,
};
static TitleMenuLayout s_title_menu_default_layout;
static unsigned int s_title_menu_item_1_words[], s_title_menu_item_2_words[], s_title_menu_item_3_words[], s_title_menu_item_5_words[], s_title_menu_item_4_words[];
extern unsigned int g_title_menu_default_line_text[];
extern void slot_menu_init(TitleMenuItem *, unsigned int *, int);

extern void initKeyText(TitleText *, int);
extern void applyFontStyle(Vec3 *d, Vec3 *s);
extern int drawSpacedText(TitleText *, char *, int, int, int);
extern unsigned long *gpu_alloc_draw_mode(unsigned long *ot, int mode);
extern void drawSpacedTextCentered(void *font, char *s, int x, int y, int spacing);
extern void menu_advance_gauge_transition(void *);
extern int slot_menu_update(TitleMenuItem *item, void *input);
extern void slot_menu_draw(TitleMenuItem *, void *, TitleText *);
extern void menu_draw_transition_gauge(TitleMenuStyle *, void *, int, int);

static void title_load_init_menu_display(void)
{
    TitleMenuDisplay *menu = (TitleMenuDisplay *)g_title_load_state_ptr;
    TitleMenuItem *item;
    menu->style = s_title_menu_style;
    menu->style.index = -1;
    slot_menu_init(&menu->items[0], g_title_menu_display_words, 0);
    item = &menu->items[1];
    slot_menu_init(item, s_title_menu_item_1_words, 0);
    item->active = 1;
    slot_menu_init(&menu->items[2], s_title_menu_item_2_words, 0);
    slot_menu_init(&menu->items[3], s_title_menu_item_3_words, 0);
    slot_menu_init(&menu->items[5], s_title_menu_item_5_words, 0);
    menu->layout = s_title_menu_default_layout;
    slot_menu_init(&menu->items[4], s_title_menu_item_4_words, 0);
    menu->first = g_title_menu_default_line_text;
    menu->second = g_title_menu_default_line_text;
    apply_paired_screen_transition();
}

unsigned char *title_load_bind_menu_setup(TitleMenuSetup *setup)
{
    TitleMenuHeader *menu = setup->menu;
    g_title_menu_record_c = *setup->records[0];
    g_title_menu_record_a = *setup->records[1];
    g_title_menu_record_b = *setup->records[2];
    menu->data = setup->data;
    menu->state = setup->state;
    menu->value = setup->value;
    g_title_load_state_ptr = (unsigned char *)menu;
    return (unsigned char *)menu + 0x1041c;
}

extern void card_init_game_save_header(void *buffer);
void title_load_start_menu(int index)
{
    unsigned char *menu = g_title_load_state_ptr;
    *(short *)menu = index;
    *(void **)(0x418 + menu) = menu + 0x41c;
    card_init_game_save_header(menu + 0x41c);
    title_load_init_menu_display();
    title_menu_select_handler(0);
}

static __inline__ void reset_title_menu(TitleMenuDisplay *menu)
{
    TitleMenuStyle *style = &menu->style;
    if (style->index >= 0)
        style->index = ~style->code;
    menu->first = g_title_menu_default_line_text;
    menu->second = g_title_menu_default_line_text;
    apply_paired_screen_transition();
    title_menu_select_handler(-1);
}

int title_load_update_menu(void *input)
{
    TitleMenuDisplay *menu = (TitleMenuDisplay *)g_title_load_state_ptr;
    int result = 0;
    int event;

    menu_advance_gauge_transition(&menu->style);
    menu->items[0].value = slot_menu_update(&menu->items[0], input);
    menu->items[1].value = slot_menu_update(&menu->items[1], input);
    menu->items[2].value = slot_menu_update(&menu->items[2], input);
    menu->items[3].value = slot_menu_update(&menu->items[3], input);
    menu->items[5].value = slot_menu_update(&menu->items[5], input);
    menu->items[4].value = slot_menu_update(&menu->items[4], input);
    event = menu->handler(1, 0);
dispatch:
    switch (event) {
    case -1:
        break;
    case 8:
        switch (menu->mode) {
        case 0:
            reset_title_menu(menu);
            result = 2;
            break;
        case 1:
            title_menu_select_handler(8);
            result = 2;
            break;
        case 2:
            title_menu_select_handler(8);
            result = 2;
            break;
        }
        break;
    case 13:
        reset_title_menu(menu);
        result = 1;
        break;
    default:
        event = ((int (*)(int))title_menu_select_handler)(event);
        goto dispatch;
    }
    return result;
}

extern char *g_title_menu_gauge_labels[];
extern int menu_get_gauge_transition_level(TitleMenuStyle *);
extern unsigned int menu_interpolate_color(unsigned int *, unsigned int *, int, int);

unsigned int title_load_draw_menu(unsigned long *ot, unsigned int arg2, unsigned int arg3)
{
    TitleText storage;
    unsigned int black = 0x02000000;
    unsigned int color = 0x0242362a;
    TitleMenuDisplay *menu = (TitleMenuDisplay *)g_title_load_state_ptr;
    TitleText *text;
    int level;
    int align;

    initKeyText(&storage, ((TitleMenuHeader *)menu)->value);
    applyFontStyle(&storage.font, (Vec3 *)&g_title_menu_record_b);
    text = &storage;
    text->draw = ot;
    ((struct Flags { unsigned int pad : 21, mode : 2; } *)&text->flags)->mode = 1;
    *(char *)&text->rest[1] = 1;
    text->color = 0x025c5248;
    align = 1;
    if (!g_game_state.pad_00) {
        title_draw_texture_glyph_text(ot, menu->first, 176, 198, align, 0x747474);
        title_draw_texture_glyph_text(ot, menu->second, 176, 234, align, 0x747474);
    } else {
        drawSpacedTextCentered(text, menu->first, 176, 214, align);
        drawSpacedTextCentered(text, menu->second, 176, 250, align);
    }
    level = menu_get_gauge_transition_level(&menu->style);
    if (level) {
        if (!g_game_state.pad_00) {
            title_draw_texture_glyph_text(ot, g_title_menu_gauge_labels[*(short *)&menu->reserved[8]], 28, 102, 0, level | (level << 8) | (level << 16));
        } else {
            TitleText *label;
            unsigned int tint = menu_interpolate_color(&black, &color, level, 128);
            label = &storage;
            label->color = tint;
            drawSpacedText(label, g_title_menu_gauge_labels[*(short *)&menu->reserved[8]], 28, 126, 1);
        }
        menu_draw_transition_gauge(&menu->style, ot, 24, 110);
        gpu_alloc_draw_mode(ot, 544);
    }
    slot_menu_draw(&menu->items[0], ot, &storage);
    slot_menu_draw(&menu->items[1], ot, &storage);
    slot_menu_draw(&menu->items[2], ot, &storage);
    slot_menu_draw(&menu->items[3], ot, &storage);
    slot_menu_draw(&menu->items[5], ot, &storage);
    slot_menu_draw(&menu->items[4], ot, &storage);
    return menu->handler(2, (int)ot);
}

unsigned char *title_load_get_saved_car_list(void)
{
    void *block = *(void **)(0x418 + g_title_load_state_ptr);
    return card_get_saved_best_records(block, block);
}

extern unsigned int card_get_saved_records(void *, void *);
unsigned int title_load_get_saved_records(void)
{
    void *block = *(void **)(0x418 + g_title_load_state_ptr);
    return card_get_saved_records(block, block);
}

extern unsigned int card_get_saved_record_table(void *, void *);
unsigned int title_load_get_saved_record_table(void)
{
    void *block = *(void **)(0x418 + g_title_load_state_ptr);
    return card_get_saved_record_table(block, block);
}

extern void *card_get_saved_record_list_a(void *, void *);
void *title_load_get_saved_record_list_a(void)
{
    void *block = *(void **)(0x418 + g_title_load_state_ptr);
    return card_get_saved_record_list_a(block, block);
}

extern void *card_get_saved_record_list_b(void *, void *);
void *title_load_get_saved_record_list_b(void)
{
    void *block = *(void **)(0x418 + g_title_load_state_ptr);
    return card_get_saved_record_list_b(block, block);
}

extern void *card_get_saved_record_list_c(void *, void *);
void *title_load_get_saved_record_list_c(void)
{
    void *block = *(void **)(0x418 + g_title_load_state_ptr);
    return card_get_saved_record_list_c(block, block);
}

unsigned char *title_load_get_completion_flags(void)
{
    return g_title_load_state_ptr + 0x61c;
}

extern int g_title_load_file_indices[];
extern void volume_read_file_alt(int, signed char *);

signed char title_load_read_selected_file(signed char *buf)
{
#if GT2_EARLY_JP_ARCADE_LAYOUT
    volume_read_file_alt(25, buf);
#else
    int i = g_game_state.pad_00;
    volume_read_file_alt(g_title_load_file_indices[i], buf);
#endif
    return buf[512];
}

#include "title_page_data.h"
extern unsigned char g_arcade_record_gauge_label_0[];
#if GT2_EARLY_JP_ARCADE_LAYOUT
#define TITLE_STRING_OFFSET(normal, us, jp) (jp)
#elif GT2_US_ARCADE
#define TITLE_STRING_OFFSET(normal, us, jp) (us)
#else
#define TITLE_STRING_OFFSET(normal, us, jp) (normal)
#endif
unsigned int g_title_menu_display_words[12] = {
    0x17c00b0,
    (unsigned int)(g_arcade_record_gauge_label_0 + TITLE_STRING_OFFSET(347, 354, 355)),
    (unsigned int)(g_arcade_record_gauge_label_0 + TITLE_STRING_OFFSET(263, 263, 264)),
    (unsigned int)(g_arcade_record_gauge_label_0 + TITLE_STRING_OFFSET(458, 466, 463)),
    0x20000c0, 0x2c8c8c8, 0x20000c0, 0x2a08c78,
    0x1000c, 0x10, (unsigned int)&g_title_menu_record_a, 0x6
};
static unsigned int s_title_menu_item_1_words[12] = {
    0x17c00b0,
    (unsigned int)(g_arcade_record_gauge_label_0 + TITLE_STRING_OFFSET(184, 184, 185)),
    (unsigned int)(g_arcade_record_gauge_label_0 + TITLE_STRING_OFFSET(208, 208, 209)),
    (unsigned int)(g_arcade_record_gauge_label_0 + TITLE_STRING_OFFSET(221, 221, 222)),
    0x20c82aa, 0x2c8c8c8, 0x280400c, 0x2a08c78,
    0x1000c, 0x10, (unsigned int)&g_title_menu_record_a, 0x6
};
static unsigned int s_title_menu_item_2_words[12] = {
    0x17c00b0,
    (unsigned int)(g_arcade_record_gauge_label_0 + TITLE_STRING_OFFSET(234, 234, 235)),
    (unsigned int)(g_arcade_record_gauge_label_0 + TITLE_STRING_OFFSET(263, 263, 264)),
    (unsigned int)(g_arcade_record_gauge_label_0 + TITLE_STRING_OFFSET(458, 466, 463)),
    0x20c82aa, 0x2c8c8c8, 0x20c4080, 0x2a08c78,
    0x1000c, 0x10, (unsigned int)&g_title_menu_record_a, 0x6
};
static unsigned int s_title_menu_item_3_words[12] = {
    0x17c00b0,
    (unsigned int)(g_arcade_record_gauge_label_0 + TITLE_STRING_OFFSET(171, 171, 172)),
    (unsigned int)(g_arcade_record_gauge_label_0 + TITLE_STRING_OFFSET(263, 263, 264)),
    (unsigned int)(g_arcade_record_gauge_label_0 + TITLE_STRING_OFFSET(458, 466, 463)),
    0x20c82aa, 0x2c8c8c8, 0x280400c, 0x2a08c78,
    0x1000c, 0x10, (unsigned int)&g_title_menu_record_a, 0x6
};
static unsigned int s_title_menu_item_5_words[12] = {
    0x17c00b0,
    (unsigned int)TITLE_LABEL(0x7f3, 0x819, 0x820),
    (unsigned int)(g_arcade_record_gauge_label_0 + TITLE_STRING_OFFSET(263, 263, 264)),
    (unsigned int)(g_arcade_record_gauge_label_0 + TITLE_STRING_OFFSET(458, 466, 463)),
    0x20000c0, 0x2c8c8c8, 0x20000c0, 0x2a08c78,
    0x1000c, 0x10, (unsigned int)&g_title_menu_record_a, 0x6
};
static unsigned int s_title_menu_item_4_words[12] = {
    0x17c00b0,
    (unsigned int)(g_arcade_record_gauge_label_0 + TITLE_STRING_OFFSET(281, 287, 288)),
    (unsigned int)(g_arcade_record_gauge_label_0 + TITLE_STRING_OFFSET(338, 345, 346)),
    (unsigned int)(g_arcade_record_gauge_label_0 + TITLE_STRING_OFFSET(342, 349, 350)),
    0x20c82aa, 0x2c8c8c8, 0x280400c, 0x2a08c78,
    0x1000c, 0x10, (unsigned int)&g_title_menu_record_a, 0x6
};
static TitleMenuLayout s_title_menu_default_layout = {
    { 18350176, 1572868, 5, 9457676, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};
char *g_title_menu_gauge_labels[2] = { (char *)g_arcade_record_gauge_label_0, (char *)g_arcade_record_gauge_label_0 + 17 };
extern int title_load_error_prompt(int, unsigned int *), title_load_select_card_slot(int);
extern int title_load_read_block(int, int), title_load_confirm_save_read(int), title_load_read_save(int, int);
TitleMenuHandler g_title_menu_handlers[12] = {
    (void *)&title_load_delay_before_slot_selection, (void *)&title_load_error_prompt, (void *)&title_load_select_card_slot, (void *)&title_load_check_card_and_save,
    (void *)&title_load_card_status_retry_prompt, (void *)&title_load_save_not_found_prompt, (void *)&title_load_confirm_block_read, (void *)&title_load_read_block,
    (void *)&title_load_mode_prompt, (void *)&title_load_continue_prompt, (void *)&title_load_confirm_save_read, (void *)&title_load_read_save,
};
#if GT2_US_ARCADE
int g_title_load_file_indices[7] = { 31, 32, 30, 30, 30, 30, 30 };
#elif GT2_STANDARD_LAYOUT
int g_title_load_file_indices[7] = { 36, 37, 35, 35, 35, 35, 35 };
#endif
