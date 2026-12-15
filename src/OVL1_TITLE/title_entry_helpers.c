#include "gt2_config.h"
#include "title_bar_style.h"
#include "vector_copy.h"
#include "title_text.h"

static void title_clamp_range(int *range);

/* Clamp the center to 64..192 first, then to the supplied limits. Shrink the outer radius to fit on both sides of the center and bound the inner radius by the outer radius. */
static void title_clamp_range(int *range)
{
    int center = range[0];
    if (center < 64) center = 64;
    if (center > 192) center = 192;
    if (center < range[4]) center = range[4];
    if (center > range[3]) center = range[3];
    range[0] = center;
    center = range[0] - range[1];
    if (center < range[4]) {
        center = range[0] - range[4];
        range[1] = center;
    }
    center = range[0] + range[1];
    if (center > range[3]) {
        center = range[3] - range[0];
        range[1] = center;
    }
    if (range[1] < 0) range[1] = 0;
    if (range[1] < range[2]) range[2] = range[1];
    if (range[2] < 0) range[2] = 0;
}

void title_set_range_inner_radius(int *values, int value)
{
    values[2] = value;
    title_clamp_range(values);
}

static void title_clamp_range(int *values);
void title_set_range_outer_radius(int *values, int value)
{
    values[1] = value;
    title_clamp_range(values);
}

void title_set_range_center(int *values, int value)
{
    values[0] = value;
    title_clamp_range(values);
}

void title_set_range_limits(int *range, int high, int low)
{
    if (high < low) {
        int tmp = high;
        high = low;
        low = tmp;
    }
    range[3] = high;
    range[4] = low;
    title_clamp_range(range);
}

extern Vec3 g_title_font_1, g_title_font_2;
extern char g_title_selection_text[];
extern void initKeyText(TitleText *, int);
extern void applyFontStyle(Vec3 *d, Vec3 *s);
extern unsigned int menu_interpolate_color(unsigned char *, unsigned char *, int, int);
extern int drawSpacedText(TitleText *, char *, int, int, int);
extern void drawSpacedTextRightAligned(TitleText *, char *, int, int, int);
void title_draw_labeled_selection(void *context, void *draw, int x, int y, int alpha, char *label, int selection)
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

/* Display the center relative to 128 and both radii as stored. A negative selection gives all three rows the same scale. */
static void title_draw_range_value_rows(int *values, void *draw, int x, int y, int alpha, int selection, char *label)
{
    extern char g_title_range_row_labels[];
    extern int crt_sprintf_gtos_alias(char *, const char *, ...);
    extern void drawTextWithFixedWidthDigitsRightAligned(TitleText *, char *, int, int, int, int, int);
    TitleText storage;
    TitleText *text;
    int labelX;
    char buf[64];
    int first, second, third;
    first = second = third = 128;
    if (selection >= 0) {
        first = second = third = 384;
        switch (selection) {
        case 0: first = 128; break;
        case 1: second = 128; break;
        case 2: third = 128; break;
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
    drawSpacedTextRightAligned(text, g_title_range_row_labels, labelX, y, 1);
    text->color = menu_interpolate_color(g_title_bar_base_color, g_title_bar_label_color, alpha, second);
    drawSpacedTextRightAligned(text, g_title_range_row_labels + 7, labelX, y + 20, 1);
    text->color = menu_interpolate_color(g_title_bar_base_color, g_title_bar_label_color, alpha, third);
#if GT2_EARLY_JP_ARCADE_LAYOUT
    drawSpacedTextRightAligned(text, g_title_range_row_labels + 11, labelX, y + 40, 1);
#else
    drawSpacedTextRightAligned(text, g_title_range_row_labels + 12, labelX, y + 40, 1);
#endif
    labelX = x + 110;
    crt_sprintf_gtos_alias(buf, title_number_format, values[0] - 128);
    text->color = menu_interpolate_color(g_title_bar_base_color, g_title_bar_value_color, alpha, first);
    drawTextWithFixedWidthDigitsRightAligned(text, buf, labelX, y, 1, -2, 0);
    crt_sprintf_gtos_alias(buf, title_number_format, values[1]);
    text->color = menu_interpolate_color(g_title_bar_base_color, g_title_bar_value_color, alpha, second);
    drawTextWithFixedWidthDigitsRightAligned(text, buf, labelX, y + 20, 1, -2, 0);
    crt_sprintf_gtos_alias(buf, title_number_format, values[2]);
    text->color = menu_interpolate_color(g_title_bar_base_color, g_title_bar_value_color, alpha, third);
    drawTextWithFixedWidthDigitsRightAligned(text, buf, labelX, y + 40, 1, -2, 0);
}

void title_draw_marked_value_bar(int *values, void *draw, char *label, int x, int y, int alpha, int cursor, int selection, int mode, int mark1, int mark2)
{
    typedef struct { short x, y, w, h; } TitleRect;
    extern unsigned long *gpu_alloc_draw_mode(unsigned long *, int);
    extern void DrawColoredBox(void *, int, TitleRect *);
    extern TitleRect *menu_alloc_clip(void *, unsigned int);
    extern void menu_draw_fading_vertical_arrow(void *, void *, int, int, int, int, int);

    TitleRect frame, *rect = &frame;
    int work;
    TitleRect *bar;
    int left = x - 128;
    int top = y - 6;
    int cur = left + cursor;
    int center = left + values[0];
    int inner_hi = left + (values[0] + values[2]);
    int inner_lo = left + (values[0] - values[2]);
    int outer_hi = left + (values[0] + values[1]);
    int outer_lo = left + (values[0] - values[1]);
    int lim_hi = left + values[3];
    int lim_lo = left + values[4];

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

    switch (mode) {
    case 2:
        {
            int m = left + mark1;
            if (mark1 >= 0) {
                bar = menu_alloc_clip(draw, menu_interpolate_color(g_title_marker_base_color, g_title_bar_marker_color, alpha, 128));
                bar->w = 1;
                bar->x = m;
                bar->y = top;
                bar->h = 12;
            }
            m = left + mark2;
            if (mark2 >= 0) {
                bar = menu_alloc_clip(draw, menu_interpolate_color(g_title_marker_base_color, g_title_bar_marker_color, alpha, 128));
                bar->w = 1;
                bar->x = m;
                bar->y = top;
                bar->h = 12;
            }
        }
        break;
    case 0:
    case 1:
        title_draw_range_value_rows(values, draw, x, y, alpha, selection, label);
        if (cursor >= 0) {
            bar = menu_alloc_clip(draw, menu_interpolate_color(g_title_marker_base_color, g_title_bar_marker_color, alpha, 128));
            bar->w = 1;
            bar->h = 12;
            bar->y = top;
            bar->x = cur;
            menu_draw_fading_vertical_arrow(&work, draw, cur, y - 22, 3, 14, 0);
        }
        bar = menu_alloc_clip(draw, menu_interpolate_color(g_title_marker_base_color, g_title_bar_center_tick_color, alpha, 128));
        bar->x = center;
        bar->w = 1;
        bar->y = top;
        bar->h = 6;
        bar = menu_alloc_clip(draw, menu_interpolate_color(g_title_bar_base_color, g_title_bar_inner_color, alpha, 128));
        bar->x = inner_lo;
        bar->w = inner_hi - inner_lo;
        bar->y = top;
        bar->h = 12;
        bar = menu_alloc_clip(draw, menu_interpolate_color(g_title_bar_base_color, g_title_bar_outer_color, alpha, 128));
        bar->x = inner_hi;
        bar->w = outer_hi - inner_hi;
        bar->y = top;
        bar->h = 12;
        bar = menu_alloc_clip(draw, menu_interpolate_color(g_title_bar_base_color, g_title_bar_outer_color, alpha, 128));
        bar->x = outer_lo;
        bar->w = inner_lo - outer_lo;
        bar->y = top;
        bar->h = 12;
        if (mode == 1) {
            int w;
            do {
                w = 256 - (lim_hi - left);
            } while (0);
            if (w > 0) {
                bar = menu_alloc_clip(draw, menu_interpolate_color(g_title_bar_base_color, g_title_bar_outside_limits_color, alpha, 128));
                bar->x = lim_hi;
                bar->w = w;
                bar->y = top;
                bar->h = 12;
            }
            w = lim_lo - left;
            if (w > 0) {
                bar = menu_alloc_clip(draw, menu_interpolate_color(g_title_bar_base_color, g_title_bar_outside_limits_color, alpha, 128));
                bar->x = left;
                bar->w = w;
                bar->y = top;
                bar->h = 12;
            }
        }
        break;
    }

    bar = menu_alloc_clip(draw, menu_interpolate_color(g_title_bar_base_color, g_title_bar_background_color, alpha, 128));
    bar->w = 256;
    bar->x = left;
    bar->y = top;
    bar->h = 12;
    gpu_alloc_draw_mode(draw, 0);
}

void title_clamp_pair_values(int *values)
{
    if (values[0] > 255)
        values[0] = 255;
    if (values[0] < 2)
        values[0] = 2;
    if (values[1] >= values[0])
        values[1] = values[0] - 1;
    if (values[1] < 1)
        values[1] = 1;
}

void title_set_pair_split(int *values, int value)
{
    values[1] = value;
    title_clamp_pair_values(values);
}

void title_set_pair_endpoint(int *values, int value)
{
    values[0] = value;
    title_clamp_pair_values(values);
}
unsigned char g_title_bar_base_color[4] = { 0, 0, 0, 2 };
unsigned char g_title_marker_base_color[4] = { 0, 0, 0, 0 };
unsigned char g_title_bar_background_color[4] = { 0, 0, 0, 2 };
unsigned char g_title_bar_frame_color[4] = { 80, 100, 110, 2 };
unsigned char g_title_bar_inner_color[4] = { 0, 12, 234, 2 };
unsigned char g_title_bar_outer_color[4] = { 242, 1, 1, 2 };
unsigned char g_title_bar_outside_limits_color[4] = { 244, 212, 12, 2 };
unsigned char g_title_bar_center_tick_color[4] = { 192, 192, 192, 0 };
unsigned char g_title_bar_marker_color[4] = { 22, 192, 222, 0 };
unsigned char g_title_bar_label_color[4] = { 40, 60, 90, 2 };
unsigned char g_title_bar_value_color[4] = { 80, 80, 96, 2 };
unsigned char g_title_bar_caption_color[4] = { 80, 80, 80, 2 };
char g_title_choice_text_color[4] = { 0x60, 0x30, 0x0a, 0x02 };


const char title_number_format[] = "%d";
