#include "gt2_config.h"
#include "gt2_timing.h"
#include "arcade_hooks.h"
#include "arcade_record_view.h"
#include "menu_display.h"
#include "race_key_text.h"

#define ARCADE_VIEW_FRAMES GT2_FADE_FRAMES

typedef struct {
    short first;
    short reserved;
    short second;
} ArcadeRecordPair;

extern struct ArcadeFontTable g_arcade_ui_font_table;
extern char arcade_record_pair_value_format[];
extern int crt_sprintf_gtos_alias(char *, const char *, ...);
extern void drawTextWithFixedWidthDigitsRightAligned(KeyText *, char *, int, int, int, int, int);

void arcade_record_pair_view_reset(ArcadeRecordView *view)
{
    view->active = 0;
    view->frame = 0;
}

void arcade_record_pair_view_show(ArcadeRecordView *view, void *record)
{
    view->active = 1;
    view->frame = 1;
    view->record = record;
}

void arcade_record_pair_view_fade_out(unsigned int view_address)
{
    *(short *)(void *)(2 + view_address) = 0xffff;
}

void arcade_record_pair_view_update(ArcadeRecordView *view)
{
    if (view->active == 1) {
        if (view->frame > 0 && view->frame < ARCADE_VIEW_FRAMES)
            view->frame++;
        if ((view->frame > -ARCADE_VIEW_FRAMES) & (view->frame < 0))
            view->frame--;
    }
}

int arcade_record_pair_view_get_signed_progress(ArcadeRecordView *view)
{
    int frame = view->frame;
    if (view->active != 1)
        return 0;
    if (frame < 0)
        frame += ARCADE_VIEW_FRAMES;
    return view->frame * 128 / ARCADE_VIEW_FRAMES;
}

void arcade_record_pair_view_draw(ArcadeRecordView *view, unsigned int *ot, KeyText *text, int x, int y, int spacing)
{
    int alpha;
    char value_text[64];

    if (view->active != 1)
        return;
    alpha = view->frame;
    if (alpha < 0)
        alpha += ARCADE_VIEW_FRAMES;
    alpha = alpha * 128 / ARCADE_VIEW_FRAMES;
    text->orderingTable = ot;
    text->flags = (text->flags & ~0x600000) | 0x200000;
    applyFontStyle(&text->font, &g_arcade_ui_font_table);
    text->color = menu_interpolate_color(arcade_record_fade_base_color, arcade_record_pair_value_color, alpha, 128);
    crt_sprintf_gtos_alias(value_text, arcade_record_pair_value_format, ((ArcadeRecordPair *)view->record)->first);
    drawTextWithFixedWidthDigitsRightAligned(text, value_text, x, y, 1, -2, 0);
    crt_sprintf_gtos_alias(value_text, arcade_record_pair_value_format, ((ArcadeRecordPair *)view->record)->second);
    drawTextWithFixedWidthDigitsRightAligned(text, value_text, x, y + spacing, 1, -2, 0);
}

#include "sound_driver.h"

void arcade_lap_record_view_reset(struct Prog *view)
{
    view->count = 0;
    view->vol = 0;
}

void arcade_lap_record_view_show(ArcadeRecordView *view, void *record)
{
    view->frame = 1;
    view->active = 1;
    view->record = record;
}

void arcade_lap_record_view_fade_out(unsigned int view_address)
{
    *(short *)(void *)(2 + view_address) = 0xffff;
}

void arcade_lap_record_view_update(ArcadeRecordView *view)
{
    if (view->active == 1) {
        if (view->frame > 0 && view->frame < ARCADE_VIEW_FRAMES)
            view->frame++;
        if ((view->frame > -ARCADE_VIEW_FRAMES) & (view->frame < 0))
            view->frame--;
    }
}


struct ArcadeLapRecord {
    int time, splits[4], car;
    char name[1];
};
#include "arcade_rect.h"
extern char arcade_lap_record_missing_text[];
extern int get_lap_record_split_time(struct ArcadeLapRecord *, int);
extern char *get_car_variant_trailing_data(int);
extern void format_lap_record_time(char *, int);
extern int drawSpacedTextRightAligned(KeyText *, char *, int, int, int);
extern void drawNumericTextRightAligned(KeyText *, char *, int, int, int, int, int, int);
extern struct ArcadeRect *menu_alloc_clip(void *, unsigned int);
extern unsigned long *gpu_alloc_draw_mode(unsigned long *ot, int mode);

int arcade_lap_record_view_get_signed_progress(ArcadeRecordView *view)
{
    int frame = view->frame;
    if (view->active != 1)
        return 0;
    if (frame < 0)
        frame += ARCADE_VIEW_FRAMES;
    return view->frame * 128 / ARCADE_VIEW_FRAMES;
}

void arcade_lap_record_view_draw(ArcadeRecordView *view, unsigned long *ot, KeyText *text, int x, int y)
{
    char time_text[256];
    int time_column, time, width, alpha, driver_y = y, car_label_y = y + 24;
    int time_y = car_label_y + 24;
    unsigned int color;
    struct ArcadeRect *label_marker;
    char *car_label, *driver_name;
    struct ArcadeLapRecord *record;

    if (view->active != 1)
        return;
    alpha = view->frame;
    if (alpha < 0)
        alpha += ARCADE_VIEW_FRAMES;
    alpha = alpha * 128 / ARCADE_VIEW_FRAMES;
    text->orderingTable = ot;
    text->flags = (text->flags & ~0x600000) | 0x200000;
    applyFontStyle(&text->font, &g_arcade_ui_font_table);
    text->color = menu_interpolate_color(arcade_record_fade_base_color, arcade_lap_record_split_color, alpha, 128);
    time_column = 0;
    for (;;) {
        int column_time;
        if (time_column >= 5)
            break;
        column_time = ((struct ArcadeLapRecord *)view->record)->time;
        if (time_column < 4)
            column_time = get_lap_record_split_time(view->record, time_column);
        if (time_column == 4)
            text->color = menu_interpolate_color(arcade_record_fade_base_color, arcade_lap_record_total_time_color, alpha, 128);
        format_lap_record_time(time_text, column_time);
        drawNumericTextRightAligned(text, time_text, x, time_y, 6, 5, 0, 0);
        x += 60;
        time_column++;
    }
    x -= 57;
    record = view->record;
    if (~record->time) {
        car_label = get_car_variant_trailing_data(record->car);
        color = menu_interpolate_color(arcade_record_fade_base_color, arcade_lap_record_label_color, alpha, 128);
        text->color = color;
        width = drawSpacedTextRightAligned(text, car_label, x, car_label_y, 1);
        label_marker = menu_alloc_clip(ot, color);
        label_marker->x = x - width - 8;
        label_marker->y = car_label_y - 12;
        label_marker->w = 4;
        label_marker->h = 6;
        gpu_alloc_draw_mode(ot, 544);
        driver_name = ((struct ArcadeLapRecord *)view->record)->name;
        color = menu_interpolate_color(arcade_record_fade_base_color, arcade_lap_record_label_color, alpha, 128);
        text->color = color;
        width = drawSpacedTextRightAligned(text, driver_name, x, driver_y, 1);
        label_marker = menu_alloc_clip(ot, color);
        label_marker->x = x - width - 8;
        label_marker->y = driver_y - 12;
        label_marker->w = 4;
        label_marker->h = 6;
        gpu_alloc_draw_mode(ot, 544);
    } else {
        text->color = menu_interpolate_color(arcade_record_fade_base_color, arcade_lap_record_label_color, alpha, 128);
        drawSpacedTextRightAligned(text, arcade_lap_record_missing_text, x, car_label_y, 1);
    }
}

unsigned char arcade_record_fade_base_color[4] = { 0, 0, 0, 2 };
unsigned char arcade_lap_record_split_color[4] = { 22, 40, 80, 2 };
unsigned char arcade_lap_record_total_time_color[4] = { 0x60, 0x60, 0x60, 0x02 };
unsigned char arcade_lap_record_label_color[4] = { 96, 60, 30, 2 };
unsigned char arcade_record_pair_value_color[4] = { 0x60, 0x60, 0x60, 0x02 };
