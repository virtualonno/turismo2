#include "gt2_config.h"
#include "gt2_timing.h"
#include "arcade_record_flags.h"
#include "arcade_movie_close.h"
#include "gradient_rect.h"
#include "arcade_rect.h"


void arcade_request_movie_stop(ArcadeFlags *flags, int unused)
{
    if (flags->active)
        flags->stopRequested = 1;
    flags->phase = 0;
}

extern int g_arcade_movie_work;

struct ArcadeMovieFlags {
    signed char phase;
    signed char active;
    signed char stopRequested;
    signed char movieInitialized;
    void *movieInitData;
    short movieInitParam;
};

void arcade_update_flags(struct ArcadeMovieFlags *flags, signed char *ctx)
{
    if (flags->active & flags->stopRequested) {
        if (flags->movieInitialized) {
            arcade_movie_close(&g_arcade_movie_work);
            flags->movieInitialized = 0;
        }
        ctx[550] = 0;
        flags->active = 0;
        flags->stopRequested = 0;
        return;
    }
    switch (flags->phase) {
    case 1:
        if (!flags->stopRequested && !ctx[550]) {
            ctx[550] = 1;
            flags->active = 1;
            flags->phase++;
        }
        break;
    case 2:
        arcade_movie_init(&g_arcade_movie_work, flags->movieInitParam, flags->movieInitData);
        flags->movieInitialized = 1;
        flags->phase++;
        break;
    case 3:
        break;
    default:
        flags->phase = 0;
    }
}

void arcade_draw_flags(struct ArcadeMovieFlags *flags)
{
    if (flags->phase == 3 && ((unsigned int)flags->movieInitialized % 2))
        arcade_movie_process_frame(&g_arcade_movie_work);
}

typedef struct {
    unsigned short texturePage;
    unsigned char pad_0x2[6];
    unsigned short x;
    unsigned short y;
    unsigned char u;
    unsigned char v;
    unsigned short clut;
    unsigned short width;
    unsigned short height;
} ArcadeMovieSprite;
extern int g_arcade_movie_sprite_enabled;
int menu_alloc_textured_sprite();

void arcade_draw_movie_sprite(unsigned int arg1, unsigned int arg2, unsigned short arg3, unsigned int baseY)
{
    int g = (*(unsigned char *)&g_arcade_movie_sprite_enabled != 0);
    int ok = 0;
    ArcadeMovieSprite *movieSprite;

    if (*(signed char *)arg1 == 3) {
        ok = g & 1;
    }
    if (ok) {
        movieSprite = (ArcadeMovieSprite *)menu_alloc_textured_sprite(arg2, 0x1808080);
        movieSprite->texturePage = 282;
        movieSprite->y = baseY + 4;
        movieSprite->width = 112;
        movieSprite->x = arg3;
        movieSprite->u = 0;
        movieSprite->v = 0;
        movieSprite->clut = 0;
        movieSprite->height = 96;
    }
}

void arcade_record_reset_swatches(ArcadeRecord *rec)
{
    rec->swatchTimer = -1;
    rec->selectedIndex = 0;
}

void arcade_record_set_entries(ArcadeRecord *rec, int count, const short *entries)
{
    int i;

    if ((count <= 0) | !entries)
        return;
    rec->swatchTimer = 0;
    rec->count = count;
    for (i = 0; i < count; ++i)
        rec->entries[i] = entries[i];
}

void arcade_record_set_swatch_exit_timer(ArcadeRecord *rec)
{
    rec->swatchTimer = GT2_EXIT_DELAY_FRAMES;
}

struct ArcadeOutline { unsigned long color; short x0, y0, x1, y1, x2, y2, x3, y3, x4, y4; };
extern void drawSemiTransparentGradientRect(unsigned long *ot, struct GradientRect *rect);
extern struct ArcadeRect *menu_alloc_clip(void *, unsigned int);
extern struct ArcadeOutline *gpu_alloc_flat_polyline5(unsigned long *, unsigned int);
extern unsigned long *gpu_alloc_draw_mode(unsigned long *ot, int mode);

void arcade_record_update_swatch_timer(ArcadeRecord *rec)
{
    if (rec->swatchTimer < 0) {
        if (rec->swatchTimer < -1)
            rec->swatchTimer++;
    } else {
        rec->swatchTimer++;
        if (rec->swatchTimer > GT2_MENU_RESUME_FRAMES)
            rec->swatchTimer = GT2_MENU_RESUME_FRAMES;
    }
}

void arcade_record_set_selected_swatch(ArcadeRecord *rec, int value)
{
    rec->selectedIndex = value;
}

void arcade_record_draw_color_swatches(ArcadeRecord *rec, unsigned long *ot, int x, int y)
{
    enum { fade = GT2_REPLAY_TIMER_TICKS, duration = GT2_MENU_DELAY_FRAMES };
    int i;
    if (rec->swatchTimer < 0)
        return;
    y -= rec->count * 10;
    for (i = 0; ; ++i) {
        int age;
        if (i >= rec->count) break;
        age = rec->swatchTimer - i * duration / rec->count;
        if (age >= 0) {
            struct GradientRect gradient;
            struct ArcadeRect *rect;
            struct ArcadeOutline *line;
            unsigned int c;
            int r, g, b;
            int t = fade - age;
            if (t < 0) t = 0;
            c = (unsigned short)rec->entries[i];
            r = (c & 31) << 3;
            g = (c & 992) >> 2;
            b = (c & 0xf800) >> 7;
            r += (255 - r) * t / fade;
            g += (255 - g) * t / fade;
            b += (255 - b) * t / fade;
            gradient.x = x;
            gradient.y = y;
            gradient.w = 8;
            gradient.h = 6;
            gradient.left = r | (g << 8) | (b << 16);
            gradient.right = (r >> 2) | ((g >> 2) << 8) | ((b >> 2) << 16);
            drawSemiTransparentGradientRect(ot, &gradient);
            rect = menu_alloc_clip(ot, 0);
            rect->x = x;
            rect->y = y;
            rect->w = 8;
            rect->h = 6;
            t = i == rec->selectedIndex ? 128 : 40;
            line = gpu_alloc_flat_polyline5(ot, t | (t << 8) | (t << 16));
            line->x0 = line->x3 = line->x4 = x - 1;
            line->x1 = line->x2 = x + 8;
            line->y0 = line->y1 = line->y4 = y - 1;
            line->y2 = line->y3 = y + 6;
        }
        y += 10;
    }
    gpu_alloc_draw_mode(ot, 32);
}
