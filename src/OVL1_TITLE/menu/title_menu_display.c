#include "menu/menu_draw.h"
#include "race/race_game_state.h"
#include "gt2_config.h"
#include "cd/volume_directory.h"
#include "gt2_volume_ids.h"
#include "gt2_timing.h"
#include "gt2_text_layout.h"
#include "render/vector_copy.h"
#include "title_ui/title_text.h"
#include "title_ui/title_menu_display.h"
#include "title_ui/title_glyph_quad.h"
#include "title_ui/title_menu_controller.h"
#include "menu/screen_transition.h"
#include "title_ui/title_card_prompts.h"
#include "title_ui/title_texture.h"
#include "title_ui/title_page_data.h"
#include "runtime/resident_hooks.h"
#include "../title_internal.h"
#include "../title_bss_externs.h"

enum {
    TITLE_MENU_EVENT_CANCEL = -1,
    TITLE_MENU_EVENT_SELECT = 8,
    TITLE_MENU_MODE_RESET = 0,
    TITLE_MENU_MODE_FIRST = 1,
    TITLE_MENU_MODE_SECOND = 2,
    TITLE_MENU_EVENT_CLOSE = 13
};

static TitleMenuStyle s_title_menu_style = {
    1048732,
    GT2_GAUGE_FRAMES,
    0,
    { 41432600, 33554432, 48160478, 33554432 },
    0,
    0,
};
static TitleMenuLayout s_title_menu_default_layout;
static unsigned int s_title_menu_item_1_words[], s_title_menu_item_2_words[], s_title_menu_item_3_words[], s_title_menu_item_5_words[], s_title_menu_item_4_words[];

static void title_load_init_menu_display(void)
{
    TitleMenuDisplay *menu = (TitleMenuDisplay *)(unsigned char *)g_screen_transition_state;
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
    menu->first = (char *)g_title_menu_default_line_text;
    menu->second = (char *)g_title_menu_default_line_text;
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
    g_screen_transition_state = (struct ScreenTransitionState *)menu;
    return (unsigned char *)menu + 0x1041c;
}

typedef struct TitleMenuSaveContext {
    TitleMenuDisplay display;
    unsigned char *save_block;
    unsigned char save_header[1];
} TitleMenuSaveContext;

void title_load_start_menu(int index)
{
    TitleMenuSaveContext *menu = (TitleMenuSaveContext *)g_screen_transition_state;
    menu->display.mode = index;
    menu->save_block = menu->save_header;
    card_init_game_save_header(menu->save_header);
    title_load_init_menu_display();
    title_menu_select_handler(0);
}

static __inline__ void reset_title_menu(TitleMenuDisplay *menu)
{
    TitleMenuStyle *style = &menu->style;
    if (style->index >= 0)
        style->index = ~style->code;
    menu->first = (char *)g_title_menu_default_line_text;
    menu->second = (char *)g_title_menu_default_line_text;
    apply_paired_screen_transition();
    title_menu_select_handler(-1);
}

int title_load_update_menu(unsigned int *input)
{
    TitleMenuDisplay *menu = (TitleMenuDisplay *)(unsigned char *)g_screen_transition_state;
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
    case TITLE_MENU_EVENT_CANCEL:
        break;
    case TITLE_MENU_EVENT_SELECT:
        switch (menu->mode) {
        case TITLE_MENU_MODE_RESET:
            reset_title_menu(menu);
            result = 2;
            break;
        case TITLE_MENU_MODE_FIRST:
            title_menu_select_handler(8);
            result = 2;
            break;
        case TITLE_MENU_MODE_SECOND:
            title_menu_select_handler(8);
            result = 2;
            break;
        }
        break;
    case TITLE_MENU_EVENT_CLOSE:
        reset_title_menu(menu);
        result = 1;
        break;
    default:
        event = title_menu_select_handler(event);
        goto dispatch;
    }
    return result;
}

unsigned int title_load_draw_menu(unsigned long *ot, unsigned int unused_a, unsigned int unused_b)
{
    TitleText storage;
    unsigned int black = 0x02000000;
    unsigned int color = 0x0242362a;
    TitleMenuDisplay *menu = (TitleMenuDisplay *)(unsigned char *)g_screen_transition_state;
    TitleText *text;
    int level;
    int align;

    initKeyText(&storage, ((TitleMenuHeader *)menu)->value);
    applyFontStyle(&storage.font, (Vec3 *)&g_title_menu_record_b);
    text = &storage;
    text->draw = ot;
    ((TitleTextFlagBits *)&text->flags)->mode = 1;
    *(char *)&text->rest[1] = 1;
    text->color = 0x025c5248;
    align = 1;
    if (!g_game_state.language_id) {
        title_draw_texture_glyph_text(ot, (const unsigned char *)menu->first, 176, 198, align, 0x747474);
        title_draw_texture_glyph_text(ot, (const unsigned char *)menu->second, 176, 234, align, 0x747474);
    } else {
        drawSpacedTextCentered(text, menu->first, 176, 214, align);
        drawSpacedTextCentered(text, menu->second, 176, 250, align);
    }
    level = menu_get_gauge_transition_level(&menu->style);
    if (level) {
        if (!g_game_state.language_id) {
            title_draw_texture_glyph_text(ot, g_title_menu_gauge_labels[menu->card_slot], 28, 102, 0, level | (level << 8) | (level << 16));
        } else {
            TitleText *label;
            unsigned int tint = menu_interpolate_color(&black, &color, level, 128);
            label = &storage;
            label->color = tint;
            drawSpacedText(label, g_title_menu_gauge_labels[menu->card_slot], 28, 126, 1);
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
    unsigned char *block = ((TitleMenuSaveContext *)g_screen_transition_state)->save_block;
    return card_get_saved_best_records(block, block);
}

unsigned int title_load_get_saved_records(void)
{
    unsigned char *block = ((TitleMenuSaveContext *)g_screen_transition_state)->save_block;
    return card_get_saved_records(block, block);
}

unsigned int title_load_get_saved_record_table(void)
{
    unsigned char *block = ((TitleMenuSaveContext *)g_screen_transition_state)->save_block;
    return card_get_saved_record_table(block, block);
}

struct TitleRankedRecordList *title_load_get_saved_record_list_a(void)
{
    unsigned char *block = ((TitleMenuSaveContext *)g_screen_transition_state)->save_block;
    return (struct TitleRankedRecordList *)card_get_saved_record_list_a(block, block);
}

struct TitleRankedRecordList *title_load_get_saved_record_list_b(void)
{
    unsigned char *block = ((TitleMenuSaveContext *)g_screen_transition_state)->save_block;
    return (struct TitleRankedRecordList *)card_get_saved_record_list_b(block, block);
}

struct TitleRankedRecordList *title_load_get_saved_record_list_c(void)
{
    unsigned char *block = ((TitleMenuSaveContext *)g_screen_transition_state)->save_block;
    return (struct TitleRankedRecordList *)card_get_saved_record_list_c(block, block);
}

unsigned char *title_load_get_completion_flags(void)
{
    return (unsigned char *)g_screen_transition_state + 0x61c;
}

int title_load_read_selected_file(signed char *buf)
{
#if !GT2_HAS_LOCALIZED_TITLE_FILES
    volume_inflate_file(GT2_VOL_TITLE_LOAD_IMAGE, buf);
#else
    int i = g_game_state.language_id;
    volume_inflate_file(g_title_load_file_indices[i], buf);
#endif
    return buf[512];
}

unsigned int g_title_menu_display_words[12] = {
    0x17c00b0,
    (unsigned int)(g_arcade_record_gauge_label_0 + GT2_TEXT_OFFSET(347, 354, 355)),
    (unsigned int)(g_arcade_record_gauge_label_0 + GT2_TEXT_OFFSET(263, 263, 264)),
    (unsigned int)(g_arcade_record_gauge_label_0 + GT2_TEXT_OFFSET(458, 466, 463)),
    0x20000c0, 0x2c8c8c8, 0x20000c0, 0x2a08c78,
    0x1000c, 0x10, (unsigned int)&g_title_menu_record_a, 0x6
};
static unsigned int s_title_menu_item_1_words[12] = {
    0x17c00b0,
    (unsigned int)(g_arcade_record_gauge_label_0 + GT2_TEXT_OFFSET(184, 184, 185)),
    (unsigned int)(g_arcade_record_gauge_label_0 + GT2_TEXT_OFFSET(208, 208, 209)),
    (unsigned int)(g_arcade_record_gauge_label_0 + GT2_TEXT_OFFSET(221, 221, 222)),
    0x20c82aa, 0x2c8c8c8, 0x280400c, 0x2a08c78,
    0x1000c, 0x10, (unsigned int)&g_title_menu_record_a, 0x6
};
static unsigned int s_title_menu_item_2_words[12] = {
    0x17c00b0,
    (unsigned int)(g_arcade_record_gauge_label_0 + GT2_TEXT_OFFSET(234, 234, 235)),
    (unsigned int)(g_arcade_record_gauge_label_0 + GT2_TEXT_OFFSET(263, 263, 264)),
    (unsigned int)(g_arcade_record_gauge_label_0 + GT2_TEXT_OFFSET(458, 466, 463)),
    0x20c82aa, 0x2c8c8c8, 0x20c4080, 0x2a08c78,
    0x1000c, 0x10, (unsigned int)&g_title_menu_record_a, 0x6
};
static unsigned int s_title_menu_item_3_words[12] = {
    0x17c00b0,
    (unsigned int)(g_arcade_record_gauge_label_0 + GT2_TEXT_OFFSET(171, 171, 172)),
    (unsigned int)(g_arcade_record_gauge_label_0 + GT2_TEXT_OFFSET(263, 263, 264)),
    (unsigned int)(g_arcade_record_gauge_label_0 + GT2_TEXT_OFFSET(458, 466, 463)),
    0x20c82aa, 0x2c8c8c8, 0x280400c, 0x2a08c78,
    0x1000c, 0x10, (unsigned int)&g_title_menu_record_a, 0x6
};
static unsigned int s_title_menu_item_5_words[12] = {
    0x17c00b0,
    (unsigned int)TITLE_LABEL(0x7f3, 0x819, 0x820),
    (unsigned int)(g_arcade_record_gauge_label_0 + GT2_TEXT_OFFSET(263, 263, 264)),
    (unsigned int)(g_arcade_record_gauge_label_0 + GT2_TEXT_OFFSET(458, 466, 463)),
    0x20000c0, 0x2c8c8c8, 0x20000c0, 0x2a08c78,
    0x1000c, 0x10, (unsigned int)&g_title_menu_record_a, 0x6
};
static unsigned int s_title_menu_item_4_words[12] = {
    0x17c00b0,
    (unsigned int)(g_arcade_record_gauge_label_0 + GT2_TEXT_OFFSET(281, 287, 288)),
    (unsigned int)(g_arcade_record_gauge_label_0 + GT2_TEXT_OFFSET(338, 345, 346)),
    (unsigned int)(g_arcade_record_gauge_label_0 + GT2_TEXT_OFFSET(342, 349, 350)),
    0x20c82aa, 0x2c8c8c8, 0x280400c, 0x2a08c78,
    0x1000c, 0x10, (unsigned int)&g_title_menu_record_a, 0x6
};
static TitleMenuLayout s_title_menu_default_layout = {
    { 18350176, 1572868, 5, 9457676, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};
char *g_title_menu_gauge_labels[2] = { (char *)g_arcade_record_gauge_label_0, (char *)g_arcade_record_gauge_label_0 + 17 };
TitleMenuHandler g_title_menu_handlers[12] = {
    (TitleMenuHandler)title_load_delay_before_slot_selection, (TitleMenuHandler)title_load_error_prompt, (TitleMenuHandler)title_load_select_card_slot, (TitleMenuHandler)title_load_check_card_and_save,
    (TitleMenuHandler)title_load_card_status_retry_prompt, (TitleMenuHandler)title_load_save_not_found_prompt, (TitleMenuHandler)title_load_confirm_block_read, (TitleMenuHandler)title_load_read_block,
    (TitleMenuHandler)title_load_mode_prompt, (TitleMenuHandler)title_load_continue_prompt, (TitleMenuHandler)title_load_confirm_save_read, (TitleMenuHandler)title_load_read_save,
};
#if GT2_HAS_LOCALIZED_TITLE_FILES
int g_title_load_file_indices[7] = GT2_VOL_TITLE_LOAD;
#endif
