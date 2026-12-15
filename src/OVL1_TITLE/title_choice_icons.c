#include "title_choice_menu.h"
#include "title_selection_types.h"
#include "title_bar_style.h"
#include "title_entry_access.h"
#include "title_choice.h"
#include "title_slot.h"
#include "title_text.h"
#include "title_texture.h"
#include "vector_copy.h"
extern struct TitleChoice g_title_slot_choices[];
struct TitleChoiceMenu {
    short choice, slot, mode, reserved;
    int range[5], first[2], second[2]; char entries[3][28];
};
extern short g_title_range_raw_input, g_title_first_pair_raw_input, g_title_second_pair_raw_input;
extern const unsigned char *g_title_choice_prompt;
extern int g_title_range_first_limit;
extern char g_title_binding_exit_label[], g_title_range_label[], g_title_first_pair_label[], g_title_second_pair_label[], g_title_choice_heading[];
struct TitleRecord { unsigned uv; short w, h; unsigned short page; };
extern Vec3 g_title_font_2;
typedef struct { unsigned int xy, uv_clut, wh; } TitleSpritePrim;
typedef struct { Vec3 font; unsigned flags; void *draw; unsigned color; int pad; unsigned char shadow; } TitleLabelText;
extern TitleSpritePrim *ot_alloc_sprite(void *, unsigned int);
void initKeyText(void *, int);
void drawTextWithFixedWidthDigitsRightAligned(void *font, char *s, int x, int y, int spacing, int style, int mode);
void applyFontStyle(void *, void *);
unsigned int menu_interpolate_color(void *, void *, int, int);
void drawSpacedTextCentered(TitleLabelText *, char *, int, int, int);
void menu_draw_transition_gauge(void *, void *, int, int);
unsigned long *gpu_alloc_draw_mode(unsigned long *ot, int mode);
void draw_title_choice_menu(struct TitleChoiceMenu *menu, void *draw, int x, int y, int level)
{
    int showRange = 1, showFirst = 1, showSecond = 1, showLabel = 0;
    int mode = 0;
    int range = (unsigned short)g_title_range_raw_input;
    int first = (unsigned short)g_title_first_pair_raw_input;
    int second = (unsigned short)g_title_second_pair_raw_input;
    int low = -1, high = -1;
    int rangeHighlight = -1, firstHighlight = -1, secondHighlight = -1;
    int titleColor;
    int enabled, *values;

    TitleLabelText storage, *text;
    struct TitleRecord *icon;

    initKeyText(&storage, 30);
    text = &storage;
    text->draw = draw;
    text->flags = (text->flags & ~0x600000) | 0x200000;
    switch (menu->mode) {
    case 3: break;
    case 0:
    case 1:
        titleColor = 0x747474;
        goto drawTitle;
    case 2:
        applyFontStyle(text, &g_title_font_2);
        text->color = menu_interpolate_color(g_title_bar_base_color, g_title_choice_text_color, level, 128);
        drawSpacedTextCentered(text, g_title_choice_heading, 176, 132, showSecond);
        titleColor = 0x747474;
    drawTitle:
        TitleDrawTextureGlyphText(draw, g_title_choice_prompt, 176, 430, showSecond, titleColor);
        break;
    }
    switch (menu->mode) {
    case 0:
        mode = 2;
        showRange = showFirst = showSecond = 0;
        low = range;
        break;
    case 1:
        mode = 2;
        showRange = showFirst = showSecond = 0;
        low = g_title_range_first_limit;
        high = range;
        break;
    case 2:
        showLabel = 1;
        mode = 1;
        switch (g_title_slot_choices[menu->choice].group) {
        case 0: rangeHighlight = g_title_slot_choices[menu->choice].index; firstHighlight = 64; secondHighlight = 64; break;
        case 1: rangeHighlight = 64; firstHighlight = g_title_slot_choices[menu->choice].index; secondHighlight = 64; break;
        case 2: rangeHighlight = 64; secondHighlight = g_title_slot_choices[menu->choice].index; firstHighlight = 64; break;
        case 3: firstHighlight = rangeHighlight = 64; secondHighlight = 64; break;
        }
        break;
    case 3:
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
        int scale = g_title_slot_choices[menu->choice].group == 3 ? 128 : 384;
        applyFontStyle(&storage, &g_title_font_2);
        color = menu_interpolate_color(g_title_bar_base_color, g_title_bar_label_color, level, scale);
        label = &storage;
        label->color = color;
        drawTextWithFixedWidthDigitsRightAligned(label, g_title_binding_exit_label, x + 72, y - 16, 1, -2, 0);
    }
}
