#include "title_ui/title_choice_menu.h"
#include "title_ui/title_selection_types.h"
#include "title_ui/title_bar_style.h"
#include "title/title_entry_access.h"
#include "title_ui/title_choice.h"
#include "title/title_slot.h"
#include "title_ui/title_text.h"
#include "title_ui/title_texture.h"
#include "render/vector_copy.h"
#include "../title_internal.h"
#include "../title_bss_externs.h"

enum {
    TITLE_CHOICE_ICONS_GROUP_CARS = 3,
    TITLE_CHOICE_HIGHLIGHT_NONE = -1,
    TITLE_CHOICE_RANGE_HIGHLIGHT_NONE = -1,
    TITLE_CHOICE_SECOND_HIGHLIGHT_NONE = -1,
    TITLE_CHOICE_HIGHLIGHT_FIRST = 64,
    TITLE_CHOICE_HIGHLIGHT_SECOND = 64,
    TITLE_CHOICE_HIGHLIGHT_THIRD = 64,
    TITLE_CHOICE_THIRD_HIGHLIGHT_NONE = -1,
    TITLE_CHOICE_INDEX_FIRST = 0,
    TITLE_CHOICE_INDEX_SECOND = 1,
    TITLE_CHOICE_INDEX_THIRD = 2
};

void draw_title_choice_menu(struct TitleChoiceMenu *menu, unsigned long *draw, int x, int y, int level)
{
    int showRange = 1, showFirst = 1, showSecond = 1, showLabel = 0;
    int mode = 0;
    int range = (unsigned short)g_title_range_raw_input;
    int first = (unsigned short)g_title_first_pair_raw_input;
    int second = (unsigned short)g_title_second_pair_raw_input;
    int low = -1, high = -1;
    int rangeHighlight = TITLE_CHOICE_RANGE_HIGHLIGHT_NONE, firstHighlight = TITLE_CHOICE_HIGHLIGHT_NONE, secondHighlight = TITLE_CHOICE_SECOND_HIGHLIGHT_NONE;
    int titleColor;
    int enabled, *values;

    TitleLabelText storage, *text;
    struct TitleBindingIcon *icon;

    initKeyText(&storage, 30);
    text = &storage;
    text->draw = draw;
    text->flags = (text->flags & ~0x600000) | 0x200000;
    switch (menu->mode) {
    case TITLE_CHOICE_ICONS_GROUP_CARS: break;
    case TITLE_CHOICE_INDEX_FIRST:
    case TITLE_CHOICE_INDEX_SECOND:
        titleColor = 0x747474;
        goto drawTitle;
    case TITLE_CHOICE_INDEX_THIRD:
        applyFontStyle(text, &g_title_font_2);
        text->color = menu_interpolate_color(g_title_bar_base_color, g_title_choice_text_color, level, 128);
        drawSpacedTextCentered(text, g_title_choice_heading, 176, 132, showSecond);
        titleColor = 0x747474;
    drawTitle:
        TitleDrawTextureGlyphText(draw, g_title_choice_prompt, 176, 430, showSecond, titleColor);
        break;
    }
    switch (menu->mode) {
    case TITLE_CHOICE_INDEX_FIRST:
        mode = 2;
        showRange = showFirst = showSecond = 0;
        low = range;
        break;
    case TITLE_CHOICE_INDEX_SECOND:
        mode = 2;
        showRange = showFirst = showSecond = 0;
        low = g_title_range_first_limit;
        high = range;
        break;
    case TITLE_CHOICE_INDEX_THIRD:
        showLabel = 1;
        mode = 1;
        switch (g_title_slot_choices[menu->choice].group) {
        case TITLE_CHOICE_INDEX_FIRST: rangeHighlight = g_title_slot_choices[menu->choice].index; firstHighlight = TITLE_CHOICE_HIGHLIGHT_FIRST; secondHighlight = TITLE_CHOICE_HIGHLIGHT_SECOND; break;
        case TITLE_CHOICE_INDEX_SECOND: rangeHighlight = TITLE_CHOICE_HIGHLIGHT_FIRST; firstHighlight = g_title_slot_choices[menu->choice].index; secondHighlight = TITLE_CHOICE_HIGHLIGHT_SECOND; break;
        case TITLE_CHOICE_INDEX_THIRD: rangeHighlight = TITLE_CHOICE_HIGHLIGHT_FIRST; secondHighlight = g_title_slot_choices[menu->choice].index; firstHighlight = TITLE_CHOICE_HIGHLIGHT_FIRST; break;
        case TITLE_CHOICE_ICONS_GROUP_CARS: firstHighlight = rangeHighlight = TITLE_CHOICE_HIGHLIGHT_FIRST; secondHighlight = TITLE_CHOICE_HIGHLIGHT_SECOND; break;
        }
        break;
    case TITLE_CHOICE_ICONS_GROUP_CARS:
        range = first = second = -1;
        break;
    }
    enabled = title_entry_is_slot_code_enabled(menu->slot);
    values = menu->range;
    if (enabled)
        title_draw_marked_value_bar(values, draw, g_title_range_label, x, y, level, range, rangeHighlight, mode, low, high);
    else
        title_draw_labeled_selection(values, draw, x, y, level, g_title_range_label, rangeHighlight);
    if (showRange) {
        menu_draw_transition_gauge(menu->entries[0], draw, x - 122, y + 20);
        gpu_alloc_draw_mode(draw, 544);
    }
    if (showFirst) {
        if (title_entry_is_first_slot_enabled(menu->slot)) {
            title_draw_pair_bar(menu->first, draw, g_title_first_pair_label, x, y + 96, level, first, firstHighlight);
            icon = title_lookup_binding_icon(title_entry_get_flag(menu->slot));
            if (icon) {
                TitleSpritePrim *prim = ot_alloc_sprite(draw, level | (level << 8) | (level << 16));
                prim->xy = x - (icon->w >> 1) + ((y + 132 - (icon->h >> 1)) << 16);
                prim->uv_clut = icon->uv;
                prim->wh = *(unsigned *)&icon->w;
                gpu_alloc_draw_mode(draw, icon->page | 32);
            }
        } else {
            title_draw_bar_alternate_text(menu->first, draw, x, y + 96, level, g_title_first_pair_label, firstHighlight);
        }
        menu_draw_transition_gauge(menu->entries[1], draw, x - 122, y + 116);
        gpu_alloc_draw_mode(draw, 544);
    }
    if (showSecond) {
        if (title_entry_is_second_slot_enabled(menu->slot)) {
            title_draw_pair_bar(menu->second, draw, g_title_second_pair_label, x, y + 180, level, second, secondHighlight);
            icon = title_lookup_binding_icon(title_entry_get_binding_code(menu->slot));
            if (icon) {
                TitleSpritePrim *prim = ot_alloc_sprite(draw, level | (level << 8) | (level << 16));
                prim->xy = x - (icon->w >> 1) + ((y + 216 - (icon->h >> 1)) << 16);
                prim->uv_clut = icon->uv;
                prim->wh = *(unsigned *)&icon->w;
                gpu_alloc_draw_mode(draw, icon->page | 32);
            }
        } else {
            title_draw_bar_alternate_text(menu->second, draw, x, y + 180, level, g_title_second_pair_label, secondHighlight);
        }
        menu_draw_transition_gauge(menu->entries[2], draw, x - 122, y + 200);
        gpu_alloc_draw_mode(draw, 544);
    }
    if (showLabel) {
        TitleLabelText *label;
        int color;
        int scale = g_title_slot_choices[menu->choice].group == TITLE_CHOICE_ICONS_GROUP_CARS ? 128 : 384;
        applyFontStyle(&storage, &g_title_font_2);
        color = menu_interpolate_color(g_title_bar_base_color, g_title_bar_label_color, level, scale);
        label = &storage;
        label->color = color;
        drawTextWithFixedWidthDigitsRightAligned(label, g_title_binding_exit_label, x + 72, y - 16, 1, -2, 0);
    }
}
