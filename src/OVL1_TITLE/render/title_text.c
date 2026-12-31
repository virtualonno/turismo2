#include "menu/menu_draw.h"
#include "gt2_config.h"
#include "gt2_text_layout.h"
#include "title_ui/title_bar_style.h"
#include "menu/menu_arrows_and_transitions.h"
#include "../title_internal.h"

void title_draw_bar_alternate_text(int *context, unsigned long *draw, int x, int y, int alpha, char *label, int selection)
{
    TitleText storage;
    TitleText *text;
    int scale = 128;
    if (selection >= 0)
        scale = 384;
    initKeyText(&storage, 30);
    text = &storage;
    text->draw = draw;
    text->flags = (text->flags & ~0x600000) | 0x200000;
    applyFontStyle(&text->font, &g_title_font_1);
    text->color = menu_interpolate_color(g_title_bar_base_color, g_title_bar_caption_color, alpha, scale);
    drawSpacedText(text, label, x - 118, y + 44, 1);
    applyFontStyle(&text->font, &g_title_font_2);
    text->color = menu_interpolate_color(g_title_bar_base_color, g_title_bar_label_color, alpha, scale);
    drawSpacedTextRightAligned(text, g_title_selection_text, x + 110, y + 44, 1);
}

static void title_draw_pair_value_rows(int *values, unsigned long *draw, int x, int y, int alpha, int selection, char *label)
{
    TitleText storage;
    TitleText *text;
    int labelX;
    char buf[64];
    int second = 128, first = 128;
    if (selection >= 0) {
        first = second = 384;
        switch (selection) {
        case 0: first = 128; break;
        case 1: second = 128; break;
        }
    }
    initKeyText(&storage, 30);
    text = &storage;
    text->draw = draw;
    text->flags = (text->flags & ~0x600000) | 0x200000;
    applyFontStyle(&text->font, &g_title_font_1);
    text->color = menu_interpolate_color(g_title_bar_base_color, g_title_bar_caption_color, alpha, 128);
    drawSpacedText(text, label, x - 118, y + 44, 1);
    applyFontStyle(&text->font, &g_title_font_2);

    labelX = x + 72;
    y += 30;
    text->color = menu_interpolate_color(g_title_bar_base_color, g_title_bar_label_color, alpha, first);
    drawSpacedTextRightAligned(text, g_title_pair_row_labels, labelX, y, 1);
    text->color = menu_interpolate_color(g_title_bar_base_color, g_title_bar_label_color, alpha, second);
    drawSpacedTextRightAligned(text, g_title_pair_row_labels + GT2_TITLE_PAIR_ROW_OFFSET, labelX, y + 20, 1);
    labelX = x + 110;
    crt_sprintf_gtos_alias(buf, g_title_bar_number_format, values[0]);
    text->color = menu_interpolate_color(g_title_bar_base_color, g_title_bar_value_color, alpha, first);
    drawTextWithFixedWidthDigitsRightAligned(text, buf, labelX, y, 1, -2, 0);
    crt_sprintf_gtos_alias(buf, g_title_bar_number_format, values[1]);
    text->color = menu_interpolate_color(g_title_bar_base_color, g_title_bar_value_color, alpha, second);
    drawTextWithFixedWidthDigitsRightAligned(text, buf, labelX, y + 20, 1, -2, 0);
}

void title_draw_pair_bar(int *values, unsigned long *draw, char *label, int x, int y, int alpha, int cursor, int selection)
{
    TitleRect frame, *rect = &frame;
    int work;
    TitleRect *bar;
    int left = x - 128;
    int top = y - 6;
    int cur = left + cursor;
    int mid = left + values[1];
    int right = left + values[0];

    title_draw_pair_value_rows(values, draw, x, y, alpha, selection, label);
    frame.x = x - 129;
    frame.w = 258;
    frame.y = y - 7;
    frame.h = 14;
    DrawColoredBox(draw, menu_interpolate_color(g_title_bar_base_color, g_title_bar_frame_color, alpha, 128), rect);
    frame.x = x - 130;
    frame.w = 260;
    frame.y = y - 8;
    frame.h = 16;
    DrawColoredBox(draw, menu_interpolate_color(g_title_bar_base_color, g_title_bar_frame_color, alpha, 128), rect);
    gpu_alloc_draw_mode(draw, 32);
    if (cursor >= 0) {
        bar = menu_alloc_clip(draw, menu_interpolate_color(g_title_marker_base_color, g_title_bar_marker_color, alpha, 128));
        bar->x = cur;
        bar->y = top;
        bar->w = 1;
        bar->h = 12;
        menu_draw_fading_vertical_arrow(&work, draw, cur, y - 22, 3, 14, 0);
    }
    bar = menu_alloc_clip(draw, menu_interpolate_color(g_title_bar_base_color, g_title_bar_inner_color, alpha, 128));
    bar->x = left;
    bar->w = mid - left;
    bar->y = top;
    bar->h = 12;
    bar = menu_alloc_clip(draw, menu_interpolate_color(g_title_bar_base_color, g_title_bar_outer_color, alpha, 128));
    bar->x = mid;
    bar->w = right - mid;
    bar->y = top;
    bar->h = 12;
    bar = menu_alloc_clip(draw, menu_interpolate_color(g_title_bar_base_color, g_title_bar_background_color, alpha, 128));
    bar->x = left;
    bar->w = 256;
    bar->y = top;
    bar->h = 12;
    gpu_alloc_draw_mode(draw, 0);
}
