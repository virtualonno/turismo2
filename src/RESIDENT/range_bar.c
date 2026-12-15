#include "key_box.h"

#include "gradient_rect.h"
#include "range_bar.h"
unsigned int g_volume_base_lba;
struct BarRange { short total, current; };
extern unsigned int eventPanelBlackColor;
extern unsigned int menu_interpolate_color(const unsigned char *start, const unsigned char *end, int step, int total);
extern KeyRect *menu_alloc_clip(void *orderingTable, unsigned int rgb);
extern unsigned long *gpu_alloc_draw_mode(unsigned long *ot, int mode);

void menu_draw_range_bar(struct BarRange *range, unsigned long *ot, int x, int y, int fade, int start, int span)
{
    struct GradientRect segmentGradient;
    KeyRect *backgroundRect;
    int left = x - 128, top = y - 4;
    int blackBlendLevel = 128 - fade;
    int firstSegmentWidth;
    if (blackBlendLevel < 0)
        blackBlendLevel = 0;
    firstSegmentWidth = ((range->current - start) << 8) / range->total;
    segmentGradient.x = left;
    segmentGradient.y = top;
    segmentGradient.w = firstSegmentWidth;
    segmentGradient.h = 8;
    segmentGradient.left = menu_interpolate_color(rangeBarOuterColor, (unsigned char *)&eventPanelBlackColor, blackBlendLevel, 128);
    segmentGradient.right = menu_interpolate_color(rangeBarFirstEndColor, (unsigned char *)&eventPanelBlackColor, blackBlendLevel, 128);
    drawSemiTransparentGradientRect(ot, &segmentGradient);
    segmentGradient.x = left + firstSegmentWidth;
    segmentGradient.w = (((range->current - start + span) << 8) / range->total) - firstSegmentWidth;
    segmentGradient.left = menu_interpolate_color(rangeBarSecondStartColor, (unsigned char *)&eventPanelBlackColor, blackBlendLevel, 128);
    segmentGradient.right = menu_interpolate_color(rangeBarOuterColor, (unsigned char *)&eventPanelBlackColor, blackBlendLevel, 128);
    drawSemiTransparentGradientRect(ot, &segmentGradient);
    gpu_alloc_draw_mode(ot, 544);
    backgroundRect = menu_alloc_clip(ot, 0);
    backgroundRect->x = left;
    backgroundRect->w = 256;
    backgroundRect->y = top;
    backgroundRect->h = 8;
    backgroundRect = menu_alloc_clip(ot, menu_interpolate_color(rangeBarBorderColor, (unsigned char *)&eventPanelBlackColor, blackBlendLevel, 128));
    backgroundRect->x = x - 129;
    backgroundRect->w = 258;
    backgroundRect->y = y - 6;
    backgroundRect->h = 12;
}
unsigned char rangeBarOuterColor[4] = { 160, 1, 1, 0 };
unsigned char rangeBarSecondStartColor[4] = { 190, 90, 40, 0 };
unsigned char rangeBarFirstEndColor[4] = { 92, 0, 0, 0 };
unsigned char rangeBarBorderColor[4] = "HFF";
