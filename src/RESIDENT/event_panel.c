#include "global_text.h"
#include "gt2_config.h"
#include "event_panel.h"
#include "gradient_rect.h"
#include "key_box.h"

unsigned short g_course_map_entry_count;
#include "panel_label.h"
#include "level_range.h"
#include "text_draw.h"
#include <strings.h>
#include "resident_hooks.h"

struct LevelCalibration { char header[8]; struct LevelRange range[3]; };
extern struct LevelCalibration pad_level_calibrations[2];
extern char *crt_strcat(char *dest, const char *src);
extern int drawTextWithFixedWidthDigits(void *font, char *s, int x, int y, int spacing, int offset, int mode);
extern KeyRect *menu_alloc_clip(void *orderingTable, unsigned int rgb);
extern unsigned long *gpu_alloc_draw_mode(unsigned long *ot, int mode);

unsigned int eventPanelDividerColor = 42894418;
unsigned int eventPanelActionTextColor = 39215140;
unsigned int eventPanelHeadingTextColor = 39212630;
unsigned int eventPanelHeadingGradientColor = 34879354;
unsigned int eventPanelSectorTextColor = 37231120;
unsigned int eventPanelLabelColor = 34614860;
unsigned int eventPanelBlackColor = 0;

static char *eventPanelLicenseFormats[6] = {
    (void *)&g_global_text_table.s_d, (void *)&g_global_text_table.ia_d, (void *)&g_global_text_table.ib_d, (void *)&g_global_text_table.ic_d,
    (void *)&g_global_text_table.a_d, (void *)&g_global_text_table.b_d,
};
extern int drawSpacedText(void *font, char *s, int x, int y, int spacing);
extern void drawSpacedTextCentered(KeyText *, char *, int, int, int);
extern int measureTextWithFixedWidthDigits(KeyText *, char *, int, int);
extern int crt_sprintf_gtos_alias(char *, const char *, ...);
extern int find_course_index(int arg0);
struct TrackName { char *name; };
extern unsigned short *get_course_entry(int arg1);

void loadPadLevelCalibrations(unsigned char *src)
{
    pad_level_calibrations[0] = *(struct LevelCalibration *)(72 + src);
    pad_level_calibrations[1] = *(struct LevelCalibration *)(src + 154);
}

void drawEventPanelLabel(struct PanelLabel *label, char *name, int width, int x, int y)
{
    KeyRect *rect;
    if (truncateSpacedTextToWidth(label->text, name, label->style, width))
        crt_strcat(name, "...");
    label->text->color = menu_interpolate_color((unsigned char *)&label->color, (unsigned char *)&eventPanelBlackColor, label->fade, 128);
    drawTextWithFixedWidthDigits(label->text, name, x + 5, y, label->style, -2, 0);
    rect = menu_alloc_clip(label->ot, label->mark);
    rect->w = 4;
    rect->h = 6;
    rect->x = x;
    rect->y = y - 12;
    gpu_alloc_draw_mode(label->ot, 544);
}

void drawEventPanel(struct MenuDrawStyle *style, unsigned long *ot, KeyText *text, struct PanelInfo *info, int x, int y, int fade, int mode)
{
    struct GradientRect rect;
    char buf[256];
    struct PanelLabel label;
    unsigned int background, shade, line;
    int fadeLevel = 128 - fade;
    char *eventTypeName;
    if (fadeLevel < 0)
        fadeLevel = 0;
    text->flags = (text->flags & ~0x600000) | 0x200000;
    text->orderingTable = ot;
    line = menu_interpolate_color((unsigned char *)&eventPanelDividerColor, (unsigned char *)&eventPanelBlackColor, fadeLevel, 128);
    label.ot = ot;
    label.text = text;
    label.style = style->bodyStyle;
    label.fade = fadeLevel;
    label.color = menu_interpolate_color((unsigned char *)&eventPanelLabelColor, (unsigned char *)&eventPanelBlackColor, fadeLevel, 128);
    label.mark = label.color;
    switch (mode) {
    case 0:
        applyFontStyle(&text->font, style->heading);
        text->color = menu_interpolate_color((unsigned char *)&eventPanelHeadingTextColor, (unsigned char *)&eventPanelBlackColor, fadeLevel, 128);
        drawSpacedText(text, (char *)info, x - 128, y - 10, style->headingStyle);
        rect.x = x - 128; rect.w = 256; rect.y = y - 18; rect.h = 8;
        rect.left = menu_interpolate_color((unsigned char *)&eventPanelHeadingGradientColor, (unsigned char *)&eventPanelBlackColor, fadeLevel, 128);
        rect.right = eventPanelBlackColor;
        drawOpaqueGradientRect(ot, &rect);
        gpu_alloc_draw_mode(ot, 512);
        rect.x = x - 128; rect.w = 256; rect.h = 1;
        rect.left = rect.right = line;
        rect.y = y - 6;
        drawSemiTransparentGradientRect(ot, &rect);
        rect.y = y + 14;
        drawSemiTransparentGradientRect(ot, &rect);
        rect.y = y + 38;
        drawSemiTransparentGradientRect(ot, &rect);
        gpu_alloc_draw_mode(ot, 512);
        applyFontStyle(&text->font, style->body);
        text->color = menu_interpolate_color((unsigned char *)&eventPanelSectorTextColor, (unsigned char *)&eventPanelBlackColor, fadeLevel, 128);
        crt_sprintf_gtos_alias(buf, g_global_text_table.d_sector, info->number);
        {
            int offset = measureTextWithFixedWidthDigits(text, buf, style->bodyStyle, 0) - 124;
            drawTextWithFixedWidthDigits(text, buf, x - offset, y + 38, style->bodyStyle, -2, 0);
        }
        if (info->special == 1) {
#if GT2_EARLY_JP_ARCADE_LAYOUT
            eventTypeName = g_global_text_table.d_sector + 69;
#else
            eventTypeName = g_global_text_table.d_sector + 73;
#endif
        } else {
#if GT2_EARLY_JP_ARCADE_LAYOUT
            eventTypeName = g_global_text_table.d_sector + 78;
#else
            eventTypeName = g_global_text_table.d_sector + 89;
#endif
            switch (info->type) {
            case 6: eventTypeName = g_global_text_table.time_trial; break;
            case 3: eventTypeName = g_global_text_table.license; break;
            case 0: eventTypeName = g_global_text_table.text_2p; break;
            case 1: case 10: eventTypeName = g_global_text_table.test_run; break;
            case 7: eventTypeName = g_global_text_table.text_0_400m; break;
            case 8: eventTypeName = g_global_text_table.text_0_1000m; break;
            case 9: eventTypeName = g_global_text_table.max_speed; break;
            case 2: case 4: case 5: case 11:
                break;
            }
        }
        drawEventPanelLabel(&label, eventTypeName, 72, x - 122, y + 14);
        if (info->type == 3) {
            unsigned int licenseClassIndex = info->id >> 16;
            unsigned int value = info->id & 255;
            if (licenseClassIndex >= 6) licenseClassIndex = 0;
            crt_sprintf_gtos_alias(buf, eventPanelLicenseFormats[licenseClassIndex], value);
        } else {
            strcpy(buf, ((struct TrackName *)get_course_entry(find_course_index(info->id)))->name);
        }
        drawEventPanelLabel(&label, buf, 172, x - 122, y + 38);
        FormatReplayEntryDisplayText(info, buf);
        drawEventPanelLabel(&label, buf, 148, x - 32, y + 14);
        break;
    case 1:
        applyFontStyle(&text->font, style->heading);
        text->color = menu_interpolate_color((unsigned char *)&eventPanelActionTextColor, (unsigned char *)&eventPanelBlackColor, fadeLevel, 128);
        drawSpacedTextCentered(text, g_global_text_table.new_file, x, y - 10, style->headingStyle);
        break;
    case 3:
        applyFontStyle(&text->font, style->heading);
        text->color = menu_interpolate_color((unsigned char *)&eventPanelActionTextColor, (unsigned char *)&eventPanelBlackColor, fadeLevel, 128);
        drawSpacedTextCentered(text, g_global_text_table.exit, x, y - 10, style->headingStyle);
        break;
    case 2:
        applyFontStyle(&text->font, style->heading);
        text->color = menu_interpolate_color((unsigned char *)&eventPanelActionTextColor, (unsigned char *)&eventPanelBlackColor, fadeLevel, 128);
        drawSpacedTextCentered(text, g_global_text_table.ok_2, x, y - 10, style->headingStyle);
        break;
    }
    background = menu_interpolate_color((unsigned char *)&style->color, (unsigned char *)&eventPanelBlackColor, fadeLevel, 128);
    shade = menu_interpolate_color((unsigned char *)&background, (unsigned char *)&eventPanelBlackColor, 96, 128);
    rect.x = x - 144; rect.y = y - 42; rect.w = 288; rect.h = 84;
    rect.left = background;
    rect.right = shade;
    drawOpaqueGradientRect(ot, &rect);
    gpu_alloc_draw_mode(ot, 544);
}
