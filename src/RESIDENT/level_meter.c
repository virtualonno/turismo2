#include "gt2_config.h"
#include "gt2_timing.h"
#include "key_rect.h"
#include <sys/types.h>

#define METER_BAR_MAX GT2_MENU_DELAY_FRAMES

struct LevelMeter {
    short x, y, w, h;
    short step;
    short pad;
    u_char base[4];
    int max;
    signed char bar[32];
    short hidden;
};

void level_meter_update(struct LevelMeter *meter, int remaining)
{
    int level, activation_threshold, bar_index;
    unsigned int max;

    if (meter->hidden < 0)
        return;
    max = meter->max;
    level = max - remaining;
    if (level < 0)
        level = 0;
    if (level > (int)max)
        level = max;
    if (max < 40000)
        activation_threshold = (unsigned int)(level * level) / max;
    else
        activation_threshold = (unsigned int)(level * (level / 256)) / (max >> 8);
    for (bar_index = 0; bar_index < 32; bar_index++) {
        if (meter->bar[bar_index] < 0) {
            if (activation_threshold >= (int)((unsigned int)(bar_index * meter->max) >> 5))
                meter->bar[bar_index] = 0;
        } else {
            if (++meter->bar[bar_index] >= METER_BAR_MAX + 1)
                meter->bar[bar_index] = METER_BAR_MAX;
        }
    }
}

unsigned int menu_interpolate_color(unsigned char *, unsigned char *, int, int);
KeyRect *menu_alloc_clip(void *ot, unsigned int rgb);

void level_meter_draw(struct LevelMeter *meter, unsigned int *ot)
{
    u_int blend_colors[2];
    int x, y, step, bar_index;

    x = meter->x;
    blend_colors[1] = 0xd4d4d4;
    blend_colors[0] = 0;
    step = meter->step;
    y = meter->y;
    if (meter->hidden < 0)
        return;
    for (bar_index = 0; bar_index < 32; bar_index++) {
        int bar_frame = meter->bar[bar_index];
        int bar_color = menu_interpolate_color(meter->base, (u_char *)&blend_colors[0], 96, 128);
        KeyRect *bar_rect;

        if (bar_frame >= 0)
            bar_color = menu_interpolate_color(meter->base, (u_char *)&blend_colors[1], METER_BAR_MAX - bar_frame, METER_BAR_MAX);
        bar_rect = menu_alloc_clip(ot, bar_color);
        bar_rect->x = x;
        bar_rect->y = y;
        bar_rect->w = meter->w;
        bar_rect->h = meter->h;
        x += step;
    }
}
