#include "gt2_config.h"
#include "gt2_timing.h"
#include "text_draw.h"

typedef struct MenuDialogState {
    char pad0[0x26];
    short partState;
    char pad28[4];
    unsigned short flags;
    char pad2e[4];
    short blinkTimer;
} MenuDialogState;

typedef struct MenuSliderResetState {
    char pad0[4];
    short currentValue;
    short minimumValue;
    char pad8[0x14];
    short blinkTimer;
} MenuSliderResetState;

typedef struct ResidentSlots {
    char pad0[0x14];
    signed char slot[32];
    short count;
} ResidentSlots;

typedef struct FadeTri {
    long tag;
    short x0, y0;
    short x1, y1;
    short x2, y2;
} FadeTri;

void *gpu_alloc_flat_triangle(void *ot, long color);

void menu_draw_fading_vertical_arrow(void *unused, void *ot, int x, int y, int halfWidth, int tipOffsetY, int fadeTime)
{
    int intensity = GT2_ARROW_FADE_END - fadeTime;
    FadeTri *p;

    if (intensity > GT2_ARROW_FADE_STEPS) {
        intensity = GT2_ARROW_FADE_STEPS;
    }
    if (intensity < 0) {
        intensity = 0;
    }
    intensity = intensity * 255 / GT2_ARROW_FADE_STEPS;
    p = gpu_alloc_flat_triangle(ot, intensity | (intensity >> 1) << 8 | 0x2000000);
    p->x0 = x;
    p->y0 = y + tipOffsetY;
    p->x1 = x + halfWidth;
    p->y1 = y;
    p->x2 = x - halfWidth;
    p->y2 = y;
}

void menu_draw_fading_horizontal_arrow(void *unused, void *ot, int x, int y, int tipOffsetX, int halfHeight, int fadeTime)
{
    int intensity = GT2_ARROW_FADE_END - fadeTime;
    FadeTri *p;

    if (intensity > GT2_ARROW_FADE_STEPS) {
        intensity = GT2_ARROW_FADE_STEPS;
    }
    if (intensity < 0) {
        intensity = 0;
    }
    intensity = intensity * 255 / GT2_ARROW_FADE_STEPS;
    p = gpu_alloc_flat_triangle(ot, intensity | (intensity >> 1) << 8 | 0x2000000);
    p->x0 = x + tipOffsetX;
    p->y0 = y;
    p->x1 = x;
    p->y1 = y + halfHeight;
    p->x2 = x;
    p->y2 = y - halfHeight;
}

extern unsigned long *allocGradientQuad(unsigned long *ot);
extern unsigned long *gpu_alloc_draw_mode(unsigned long *ot, int mode);
typedef struct { short x, y, w, h; } KeyRect;
extern KeyRect *menu_alloc_clip(void *, unsigned int);

void menu_draw_gradient_box(unsigned long *ot, void *box, int level)
{
    struct Box { KeyRect rect; unsigned color; } *src = box;
    struct Quad { unsigned c0; short x0, y0; unsigned c1; short x1, y1; unsigned c2; short x2, y2; unsigned c3; short x3, y3; } *v;
    KeyRect *backingRect;
    int r = ((src->color & 31) * level) >> 4;
    int g = ((src->color & 0x3e0) * level) >> 9;
    int b = ((src->color & 0x7c00) * level) >> 14;
    int gray = (244 * level) >> 7;

    if (gray > 255) gray = 255;
    if (r > 255) r = 255;
    if (g > 255) g = 255;
    if (b > 255) b = 255;
    v = (struct Quad *)allocGradientQuad(ot);
    v->c0 = gray | (gray << 8) | (gray << 16) | 0x38000000;
    v->c1 = r | (g << 8) | (b << 16);
    v->c2 = 0;
    v->c3 = 0;
    v->x0 = v->x2 = src->rect.x + 1;
    v->x1 = v->x3 = src->rect.x + src->rect.w - 1;
    v->y0 = v->y1 = src->rect.y + 1;
    v->y2 = v->y3 = src->rect.y + src->rect.h - 1;
    backingRect = menu_alloc_clip(ot, 0);
    backingRect->x = src->rect.x;
    backingRect->w = src->rect.w;
    backingRect->y = src->rect.y;
    backingRect->h = src->rect.h;
    gpu_alloc_draw_mode(ot, 512);
}

void menu_advance_rect_transition(short *p)
{
    if (p[9] < 0) {
        if (p[9] < -1)
            p[9]++;
    } else {
        p[9]++;
        if (p[9] > p[8])
            p[9] = p[8];
    }
}

extern unsigned int menu_interpolate_color(unsigned char *, unsigned char *, int, int);
void menu_draw_centered_transition_rect(short *p, void *ot)
{
    int duration, transitionTime;
    int width, remaining;
    KeyRect *rect;
    transitionTime = p[9];
    duration = p[8];
    if (transitionTime == -1) {
        return;
    }
    width = p[6] * transitionTime / duration;
    remaining = duration - transitionTime;
    if (transitionTime < 0) {
        width = p[6] * ~transitionTime / duration;
        remaining = duration + (transitionTime + 1);
    }
    rect = menu_alloc_clip(ot, menu_interpolate_color((unsigned char *)p, (unsigned char *)(p + 2), remaining, duration));
    rect->x = p[4] - (width >> 1);
    rect->y = p[5];
    rect->w = width;
    rect->h = p[7];
}

void menu_advance_transition_timer(short *timer)
{
    if (timer[1] < 0) {
        if (timer[1] < -1)
            timer[1]++;
    } else {
        timer[1]++;
        if (timer[1] > timer[0])
            timer[1] = timer[0];
    }
}

unsigned int menu_get_transition_level(short *timer)
{
    int level = 0;
    if (timer[1] >= 0)
        level = timer[1] * 128 / timer[0];
    if (timer[1] < -1)
        level = ~timer[1] * 128 / timer[0];
    return level;
}

void menu_advance_gauge_transition(short *p)
{
    if (p[12] < 0) {
        if (p[12] < -1)
            p[12]++;
    } else {
        p[12]++;
        if (p[12] > p[2])
            p[12] = p[2];
    }
}

int menu_get_gauge_transition_level(void *gaugeData)
{
    short *p = gaugeData;
    int level = 0;
    if (p[12] < 0) {
        if (p[12] < -1)
            level = ~p[12];
    } else {
        level = p[12];
    }
    return level * 128 / p[2];
}

void menu_draw_transition_gauge(void *gaugeData, unsigned long *draw, int x, int top)
{
    struct Gauge { short w, h, duration; unsigned short flags; unsigned left, right, start, end; short t; } *g = gaugeData;
    struct Quad { unsigned c0; short x0, y0; unsigned c1; short x1, y1; unsigned c2; short x2, y2; unsigned c3; short x3, y3; } *v;
    int w = g->w, h = g->h;
    int duration = g->duration;
    unsigned transitionColor = g->start;
    int transitionTime = g->t;
    unsigned long *ot = draw;
    int y = top;
    int remaining, left, right, margin;

    if (g->t == -1) return;
    remaining = g->duration - transitionTime;
    if (transitionTime < 0) {
        remaining = g->duration + (g->t + 1);
        transitionColor = g->end;
    }
    if (g->flags & 1) {
        left = x - w;
        right = x;
    } else {
        left = x;
        right = left + w;
    }
    margin = w * remaining / duration;
    left -= margin;
    right += margin;
    v = (struct Quad *)allocGradientQuad(ot);
    v->c0 = v->c2 = menu_interpolate_color((unsigned char *)&g->left, (unsigned char *)&transitionColor, remaining, duration) | 0x38000000;
    v->c1 = v->c3 = menu_interpolate_color((unsigned char *)&g->right, (unsigned char *)&transitionColor, remaining, duration);
    v->x0 = v->x2 = left;
    v->x1 = v->x3 = right;
    v->y0 = v->y1 = y;
    v->y2 = v->y3 = y + h;
}

void menu_reset_meter_slots(ResidentSlots *meter)
{
    int slotIndex;

    meter->count = 0;
    for (slotIndex = 0; slotIndex < 32; slotIndex++) {
        meter->slot[slotIndex] = -1;
    }
}
