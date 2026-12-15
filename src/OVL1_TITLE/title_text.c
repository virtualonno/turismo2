#include "gt2_config.h"
#include "title_bar_style.h"

typedef struct { long vx, vy, vz; } Vec3;
typedef struct {
    Vec3 font;
    unsigned int flags;
    void *draw;
    unsigned int color;
    int rest[2];
} TitleText;
extern Vec3 g_title_font_1, g_title_font_2;
extern char g_title_selection_text[];
extern void initKeyText(TitleText *, int);
extern void applyFontStyle(Vec3 *d, Vec3 *s);
extern unsigned int menu_interpolate_color(unsigned char *, unsigned char *, int, int);
extern int drawSpacedText(TitleText *, char *, int, int, int);
extern void drawSpacedTextRightAligned(TitleText *, char *, int, int, int);

void title_draw_bar_alternate_text(void *context, void *draw, int x, int y, int alpha, char *label, int selection)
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

extern char g_title_pair_row_labels[];
extern int crt_sprintf_gtos_alias(char *, const char *, ...);
extern void drawTextWithFixedWidthDigitsRightAligned(TitleText *, char *, int, int, int, int, int);

static void title_draw_pair_value_rows(int *values, void *draw, int x, int y, int alpha, int selection, char *label)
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
#if GT2_EARLY_JP_ARCADE_LAYOUT
    drawSpacedTextRightAligned(text, g_title_pair_row_labels + 4, labelX, y + 20, 1);
#else
    drawSpacedTextRightAligned(text, g_title_pair_row_labels + 5, labelX, y + 20, 1);
#endif
    labelX = x + 110;
    crt_sprintf_gtos_alias(buf, title_number_format, values[0]);
    text->color = menu_interpolate_color(g_title_bar_base_color, g_title_bar_value_color, alpha, first);
    drawTextWithFixedWidthDigitsRightAligned(text, buf, labelX, y, 1, -2, 0);
    crt_sprintf_gtos_alias(buf, title_number_format, values[1]);
    text->color = menu_interpolate_color(g_title_bar_base_color, g_title_bar_value_color, alpha, second);
    drawTextWithFixedWidthDigitsRightAligned(text, buf, labelX, y + 20, 1, -2, 0);
}

typedef struct { short x, y, w, h; } TitleRect;
extern unsigned long *gpu_alloc_draw_mode(unsigned long *ot, int mode);
extern void DrawColoredBox(void *, int, TitleRect *);
extern TitleRect *menu_alloc_clip(void *, unsigned int);
extern void menu_draw_fading_vertical_arrow(void *unused, void *ot, int x, int y, int w, int h, int t);
void title_draw_pair_bar(int *values, void *draw, char *label, int x, int y, int alpha, int cursor, int selection)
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
