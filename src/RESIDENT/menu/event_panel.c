#include "menu/menu_draw.h"
#include "menu/global_text.h"
#include "gt2_config.h"
#include "gt2_text_layout.h"
#include "menu/event_panel.h"
#include "render/gradient_rect.h"
#include "menu/key_box.h"
#include "menu/panel_label.h"
#include "menu/level_range.h"
#include "render/text_draw.h"
#include <strings.h>
#include "gt2_crt.h"
#include "runtime/resident_hooks.h"
#include "../resident_internal.h"

enum {
    EVENT_PANEL_MODE_EVENT = 0,
    EVENT_PANEL_MODE_NEW_FILE = 1,
    EVENT_PANEL_MODE_OK = 2,
    EVENT_PANEL_MODE_EXIT = 3,
    EVENT_TYPE_SPLIT_SCREEN = 0,
    EVENT_TYPE_FREE_RUN = 1,
    EVENT_TYPE_EVENT_RACE = 2,
    EVENT_TYPE_LICENSE_TEST = 3,
    EVENT_TYPE_ARCADE_RACE = 4,
    EVENT_TYPE_TIME_TRIAL = 6,
    EVENT_TYPE_MACHINE_TEST_400M = 7,
    EVENT_TYPE_MACHINE_TEST_1000M = 8,
    EVENT_TYPE_MACHINE_TEST_MAX_SPEED = 9,
    EVENT_TYPE_PRACTICE = 10,
    EVENT_TYPE_UNCLASSIFIED = 5,
    EVENT_TYPE_SPECIAL_EVENT = 11
};

unsigned short g_course_map_entry_count;

unsigned int eventPanelDividerColor = 42894418;
unsigned int eventPanelActionTextColor = 39215140;
unsigned int eventPanelHeadingTextColor = 39212630;
unsigned int eventPanelHeadingGradientColor = 34879354;
unsigned int eventPanelSectorTextColor = 37231120;
unsigned int eventPanelLabelColor = 34614860;
unsigned int eventPanelBlackColor = 0;

static char *eventPanelLicenseFormats[6] = {
    (char *)&g_global_text_table.s_d, (char *)&g_global_text_table.ia_d, (char *)&g_global_text_table.ib_d, (char *)&g_global_text_table.ic_d,
    (char *)&g_global_text_table.a_d, (char *)&g_global_text_table.b_d,
};

void loadPadLevelCalibrations(unsigned char *src)
{
    pad_level_calibrations[0] = ((struct PadCalibrationSaveView *)src)->port0;
    pad_level_calibrations[1] = ((struct PadCalibrationSaveView *)src)->port1;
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
    case EVENT_PANEL_MODE_EVENT:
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
            eventTypeName = (char *)g_global_text_table.d_sector + GT2_EVENT_TYPE_OFFSET_1;
        } else {
            eventTypeName = (char *)g_global_text_table.d_sector + GT2_EVENT_TYPE_OFFSET_2;
            switch (info->type) {
            case EVENT_TYPE_TIME_TRIAL: eventTypeName = g_global_text_table.time_trial; break;
            case EVENT_TYPE_LICENSE_TEST: eventTypeName = g_global_text_table.license; break;
            case EVENT_TYPE_SPLIT_SCREEN: eventTypeName = g_global_text_table.text_2p; break;
            case EVENT_TYPE_FREE_RUN: case EVENT_TYPE_PRACTICE: eventTypeName = g_global_text_table.test_run; break;
            case EVENT_TYPE_MACHINE_TEST_400M: eventTypeName = g_global_text_table.text_0_400m; break;
            case EVENT_TYPE_MACHINE_TEST_1000M: eventTypeName = g_global_text_table.text_0_1000m; break;
            case EVENT_TYPE_MACHINE_TEST_MAX_SPEED: eventTypeName = g_global_text_table.max_speed; break;
            case EVENT_TYPE_EVENT_RACE: case EVENT_TYPE_ARCADE_RACE: case EVENT_TYPE_UNCLASSIFIED: case EVENT_TYPE_SPECIAL_EVENT:
                break;
            }
        }
        drawEventPanelLabel(&label, eventTypeName, 72, x - 122, y + 14);
        if (info->type == EVENT_TYPE_LICENSE_TEST) {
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
    case EVENT_PANEL_MODE_NEW_FILE:
        applyFontStyle(&text->font, style->heading);
        text->color = menu_interpolate_color((unsigned char *)&eventPanelActionTextColor, (unsigned char *)&eventPanelBlackColor, fadeLevel, 128);
        drawSpacedTextCentered(text, g_global_text_table.new_file, x, y - 10, style->headingStyle);
        break;
    case EVENT_PANEL_MODE_EXIT:
        applyFontStyle(&text->font, style->heading);
        text->color = menu_interpolate_color((unsigned char *)&eventPanelActionTextColor, (unsigned char *)&eventPanelBlackColor, fadeLevel, 128);
        drawSpacedTextCentered(text, g_global_text_table.exit, x, y - 10, style->headingStyle);
        break;
    case EVENT_PANEL_MODE_OK:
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
