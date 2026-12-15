#include "global_text.h"

struct GlobalText g_global_text_table;
#include "gt2_config.h"
#include "gt2_timing.h"
#include "timed_state.h"
#include "key_box.h"
#include "resident_hooks.h"

typedef struct { long vx, vy, vz; } Vec3;
typedef struct {
    Vec3 *font;
    char width, height, gap, pad;
    short style, baseline, spacing, fields[4], frame, extra;
    char row, column;
} KeyLayout;
typedef struct {
    short fields[10], duration, other[7], elapsed, selection, tail[2];
    KeyLayout *layout;
} KeyState;
typedef struct {
    KeyState *state;
    void *draw;
    int field8;
    short x, y, alpha;
} KeyContext;
typedef struct { Vec3 font; unsigned int flags; void *orderingTable; unsigned int color; int rest[2]; } KeyText;
extern unsigned char g_keyboardKeyBackgroundColor[], g_keyboardKeyOpeningColor[], g_keyboardFadeBlack[];
extern unsigned int menu_interpolate_color(unsigned char *, unsigned char *, int, int);
extern void initKeyText(KeyText *, int), applyFontStyle(Vec3 *, Vec3 *);
extern void drawSpacedTextCentered(KeyText *, char *, int, int, int), drawFontGlyph(KeyText *, int, int, int);
extern KeyRect *menu_alloc_clip(void *orderingTable, unsigned int rgb);
extern unsigned long *gpu_alloc_draw_mode(unsigned long *ot, int mode);
#define KEY_FRAMES GT2_REFRESH_HZ

static __inline__ void key_text_draw(KeyText *text, void *draw)
{
    text->orderingTable = draw;
    text->flags = (text->flags & ~0x600000) | 0x200000;
}
static __inline__ void key_text_color(KeyText *text, int shade)
{
    text->color = shade | (shade << 8) | (shade << 16) | 0x2000000;
}
static int drawKeyboardRow(int event, KeyContext *ctx, int row)
{
    KeyText text;
    KeyBox box;
    unsigned int color;
    int shade;
    KeyState *state = ctx->state;
    KeyLayout *layout = state->layout;
    int opacity = ctx->alpha;
    void *draw = ctx->draw;
    int width = layout->width, gap = layout->gap, h = layout->height;
    int active, fading, ratio, alpha, x, y, i, scale, w;
    KeyRect *r;
    initKeyText(&text, layout->style);
    applyFontStyle(&text.font, layout->font);
    key_text_draw(&text, draw);
    if (event != 4)
        return 1;
    active = state->selection >= 0;
    fading = state->selection < -1;
    if (active | fading) {
        scale = opacity;
        ratio = (state->elapsed * 128) / state->duration;
        alpha = ratio * scale >> 7;
        if (alpha <= 0)
            return 1;
        shade = alpha * 9 >> 4;
        if (active) {
            color = menu_interpolate_color(g_keyboardKeyOpeningColor, g_keyboardKeyBackgroundColor, ratio, 128);
            w = width;
            color = menu_interpolate_color(g_keyboardFadeBlack, (unsigned char *)&color, scale, 128);
        } else {
            w = width;
            color = menu_interpolate_color(g_keyboardFadeBlack, g_keyboardKeyBackgroundColor, ratio, 128);
            color = menu_interpolate_color(g_keyboardFadeBlack, (unsigned char *)&color, scale, 128);
        }
        i = 0;
        box.dark = (alpha >> 1) | 0x2000000;
        box.light = alpha | (alpha << 8) | (alpha << 16) | 0x2000000;
        scale = (w + gap) * 8;
        x = ctx->x - scale + ((w + gap) >> 1);
        y = ctx->y - (h >> 1);
        if (row == 12) {
            x -= w >> 1;
            i = scale - gap;
            if (row == layout->row) {
                box.rect.h = h;
                box.rect.y = y;
                box.rect.w = i;
                box.rect.x = x + i + gap + (i >> 1);
                if (layout->column < 8)
                    box.rect.x = x + (i >> 1);
                drawAnimatedKeyBoxHighlight(draw, &box, layout->frame * 128 / KEY_FRAMES);
                gpu_alloc_draw_mode(draw, 32);
            }
            key_text_color(&text, shade);
            drawSpacedTextCentered(&text, g_global_text_table.cancel, x + (i >> 1), y + layout->baseline,
                          layout->spacing);
            r = menu_alloc_clip(draw, color);
            r->x = x;
            r->y = y;
            r->w = i;
            r->h = h;
            gpu_alloc_draw_mode(draw, 544);
            x = ctx->x;
            key_text_color(&text, shade);
            drawSpacedTextCentered(&text, g_global_text_table.ok, x + (i >> 1), y + layout->baseline,
                          layout->spacing);
            r = menu_alloc_clip(draw, color);
            r->x = x;
            r->y = y;
            r->w = i;
            r->h = h;
            gpu_alloc_draw_mode(draw, 544);
        } else
            for (;;) {
                if (i >= 16)
                    return 1;
                if ((row == layout->row) & (i == layout->column)) {
                    box.rect.x = x;
                    box.rect.y = y;
                    box.rect.w = w;
                    box.rect.h = h;
                    drawAnimatedKeyBoxHighlight(draw, &box, layout->frame * 128 / KEY_FRAMES);
                    gpu_alloc_draw_mode(draw, 32);
                }
                key_text_color(&text, shade);
                drawFontGlyph(&text, g_keyboardCharacters[row][i++] | 512, x, y + layout->baseline);
                r = menu_alloc_clip(draw, color);
                r->x = x - (w >> 1);
                r->y = y;
                r->w = w;
                r->h = h;
                x += w + gap;
                gpu_alloc_draw_mode(draw, 544);
            }
    }
    return 1;
}

static void deleteKeyboardCharacterAt(char *p, int index)
{
    p += index;
    while ((*p = p[1]) != 0)
        ++p;
}

unsigned char g_keyboardCharacters[12][16] = {
    {
        0x20, 0x2b, 0x2d, 0xd7, 0xf7, 0xb1, 0x3d, 0x7e, 0xb0, 0x2e, 0x2c, 0x22, 0x27, 0x60, 0x2a,
        0x5e,
    },
    {
        0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0xa5, 0x80, 0xa3, 0xa2, 0x24,
        0xa4,
    },
    {
        0x28, 0x29, 0x5b, 0x5d, 0x7b, 0x7d, 0x3c, 0x3e, 0x2f, 0x5c, 0x7c, 0x5f, 0x3a, 0x3b, 0x85,
        0xa7,
    },
    {
        0x20, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49, 0x4a, 0x4b, 0x4c, 0x4d, 0x4e,
        0x4f,
    },
    {
        0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5a, 0x20, 0x23, 0x25, 0x26,
        0x20,
    },
    {
        0x20, 0x61, 0x62, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6a, 0x6b, 0x6c, 0x6d, 0x6e,
        0x6f,
    },
    {
        0x70, 0x71, 0x72, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7a, 0x20, 0x40, 0xa9, 0xae,
        0x7f,
    },
    {
        0x20, 0x21, 0xa1, 0x3f, 0xbf, 0xdf, 0xfe, 0xde, 0xb5, 0xb6, 0x83, 0xac, 0x87, 0x86, 0x89,
        0x20,
    },
    {
        0x20, 0xc0, 0xc1, 0xc2, 0xc3, 0xc4, 0xc5, 0xc6, 0xc7, 0x8c, 0xc8, 0xc9, 0xca, 0xcb, 0xcc,
        0xcd,
    },
    {
        0xce, 0xcf, 0xd0, 0xd1, 0xd2, 0xd3, 0xd4, 0xd5, 0xd6, 0xd8, 0xd9, 0xda, 0xdb, 0xdc, 0xdd,
        0x9f,
    },
    {
        0x20, 0xe0, 0xe1, 0xe2, 0xe3, 0xe4, 0xe5, 0xe6, 0xe7, 0x9c, 0xe8, 0xe9, 0xea, 0xeb, 0xec,
        0xed,
    },
    {
        0xee, 0xef, 0xf0, 0xf1, 0xf2, 0xf3, 0xf4, 0xf5, 0xf6, 0xf8, 0xf9, 0xfa, 0xfb, 0xfc, 0xfd,
        0xff,
    },
};
unsigned char g_keyboardKeyBackgroundColor[4] = { 20, 35, 50, 2 };

unsigned char g_keyboardKeyOpeningColor[4] = { 182, 182, 182, 2 };

unsigned char g_keyboardFadeBlack[4] = { 0, 0, 0, 2 };

int g_keyboardGaugeDefaults[7] = { 393216, GT2_FADE_FRAMES, 33554564, 33554466, 13948116, 0, 0 };
int g_keyboardListDefaults[13] = { 262157, 5, 65664, 168165377, 0, GT2_FADE_FRAMES, 0, 0, 0, 0, 0, 0, 0 };
extern void initMenuList(void *, int (*)(int, void *, int), int);

void initMenuChoiceList(void *arg1, void *arg2)
{
    struct Init20 { int w[5]; };
    struct Gauge28 { int w[7]; };
    struct List52 { int w[13]; };
    struct EntryLocal {
        struct Init20 init;
        short fields3, frame, extra;
        char row, column;
        short cursor, field30, width, field34;
        char *text;
        union {
            struct Gauge28 raw;
            short s[14];
        } gauge;
        struct List52 list;
    } *entry = arg1;

    entry->init = *(struct Init20 *)arg2;
    entry->fields3 = -1;
    entry->column = 0;
    entry->row = 0;
    entry->cursor = 0;
    entry->extra = 0;
    entry->frame = 0;
    entry->gauge.raw = *(struct Gauge28 *)g_keyboardGaugeDefaults;
    entry->gauge.s[12] = -1;
    entry->list = *(struct List52 *)g_keyboardListDefaults;
    initMenuList(&entry->list, (int (*)(int, void *, int))drawKeyboardRow, (int)entry);
}

void startMenuListClose();

typedef struct {
    short count, flags, rows, cursor, width, height, gap;
    signed char arrowWidth, arrowHeight;
    short x, y;
} KeyList;

typedef struct {
    KeyLayout layout;
    short cursor, field30, width, field34;
    char *text;
    short gauge[14];
    KeyList list;
} KeyEntry;

extern void startMenuListOpen(void *);

void openTextEntryKeyboard(KeyEntry *entry)
{
    KeyList *list = &entry->list;
    int row;
    entry->gauge[0] = entry->width;
    entry->layout.fields[3] = 0;
    entry->layout.row = 0;
    entry->layout.column = 0;
    entry->cursor = 0;
    entry->layout.extra = 0;
    entry->layout.frame = 0;
    entry->gauge[12] = 0;
    row = entry->layout.row;
    list->cursor = row;
    entry->list.height = entry->layout.height;
    entry->list.gap = entry->layout.pad;
    entry->list.x = entry->layout.fields[0];
    entry->list.y = entry->layout.fields[1] + entry->layout.height - 8;
    startMenuListOpen(list);
}

void closeTextEntryKeyboard(KeyEntry *entry)
{
    short *gauge = entry->gauge;
    gauge[12] = ~gauge[2];
    startMenuListClose(&entry->list);
    entry->layout.fields[3] = -1;
}

extern int handleMenuListInput(short *list, unsigned int *input);
extern void menu_advance_gauge_transition(void *);
extern void set_sound_mode(int index);
extern int crt_strlen(int text);
extern int measureSpacedText(void *font, char *s, int spacing);
extern void setMenuListCursor(void *, int);

int handleMenuChoiceListInput(KeyEntry *entry, unsigned int *arg2)
{
    KeyText text;
    int result = -2;

    handleMenuListInput((short *)&entry->list, arg2);
    menu_advance_gauge_transition(entry->gauge);
    if (entry->layout.fields[3] < 0) {
        if (entry->layout.fields[3] < -1)
            entry->layout.fields[3]++;
        return -2;
    }

    applyFontStyle(&text.font, entry->layout.font);
    if (++entry->layout.fields[3] > KEY_FRAMES / 5)
        entry->layout.fields[3] = KEY_FRAMES / 5;
    if (++entry->layout.frame > KEY_FRAMES)
        entry->layout.frame = 0;
    if (++entry->layout.extra > KEY_FRAMES * 2 / 3)
        entry->layout.extra = 0;

    if (arg2) {
        unsigned int keys = arg2[1];
        unsigned int repeat = arg2[3];
        unsigned int saved = keys;
        if ((keys |= repeat) & 0x500) {
            if (entry->cursor > 0) {
                set_sound_mode(2);
                deleteKeyboardCharacterAt(entry->text, --entry->cursor);
            } else {
                set_sound_mode(0);
            }
        } else {
            keys = saved;
            if (keys & 0xa00) {
                if (entry->layout.row == 12) {
                    if (entry->layout.column < 8)
                        result = -1;
                    else
                        result = 0;
                } else {
                    int len = crt_strlen((int)entry->text);
                    if (len >= entry->field30) {
                        set_sound_mode(2);
                    } else {
                        char *p = entry->text + len;
                        int i;
                        for (i = len; i >= entry->cursor; i--, p--)
                            p[1] = p[0];
                        entry->text[entry->cursor] = g_keyboardCharacters[entry->layout.row][entry->layout.column];
                        if (measureSpacedText(&text, entry->text, entry->layout.spacing) >= entry->width) {
                            deleteKeyboardCharacterAt(entry->text, entry->cursor);
                            set_sound_mode(0);
                        } else {
                            set_sound_mode(1);
                            entry->cursor++;
                        }
                    }
                }
            } else if (keys & 0x10000) {
                entry->layout.row = 12;
                setMenuListCursor(&entry->list, 12);
                entry->layout.column = 8;
                set_sound_mode(5);
                result = -3;
            } else {
                int row;
                keys |= repeat;
                if (keys & 0x10) {
                    if (--entry->cursor < 0)
                        entry->cursor = 0;
                }
                if (keys & 0x1000) {
                    int len;
                    entry->cursor++;
                    len = crt_strlen((int)entry->text);
                    if (entry->cursor > len)
                        entry->cursor = len;
                }
                row = entry->list.cursor;
                entry->layout.row = row;
                if (keys & 0x4) {
                    if (--entry->layout.column < 0)
                        entry->layout.column = 15;
                    if (entry->layout.row == 12)
                        entry->layout.column = 7;
                }
                if (keys & 0x8) {
                    if (++entry->layout.column > 15)
                        entry->layout.column = 0;
                    if (entry->layout.row == 12)
                        entry->layout.column = 8;
                }
                if (keys & 0x101f) {
                    set_sound_mode(5);
                    result = -3;
                }
            }
        }
    }
    return result;
}

extern void draw_ui_list(void *, unsigned long *);
extern int drawSpacedText(void *font, char *s, int x, int y, int spacing);
extern void menu_draw_transition_gauge(void *arg, unsigned long *draw, int x, int top);

extern void menu_draw_fading_vertical_arrow(void *unused, void *ot, int x, int y, int w, int h, int t);

void drawTransitionScreenDetail(void *detail, unsigned long *draw)
{
    KeyEntry *entry = detail;
    KeyText text;
    int arrow;
    KeyText *t;
    char *cursor;
    unsigned char saved;
    int width;
    int shade, x;
    unsigned int color;

    draw_ui_list(&entry->list, draw);
    if (entry->layout.fields[3] == -1)
        return;

    shade = entry->layout.fields[3];
    if (shade < 0)
        shade = ~shade;
    shade = shade * 80 / (KEY_FRAMES / 5);

    x = entry->layout.fields[0] - (entry->width >> 1);
    initKeyText(&text, entry->layout.style);
    applyFontStyle(&text.font, entry->layout.font);
    t = &text;
    color = (shade >> 1) | (shade << 8) | (shade << 16) | 0x2000000;
    key_text_draw(t, draw);
    t->color = color;
    drawSpacedText(t, entry->text, x, entry->layout.fields[1], entry->layout.spacing);
    t->flags = (t->flags & ~0x600000) | 0x400000;
    t->color = color;
    drawSpacedText(t, entry->text, x, entry->layout.fields[1], entry->layout.spacing);
    menu_draw_transition_gauge(entry->gauge, draw, x, entry->layout.fields[1] - 6);
    gpu_alloc_draw_mode(draw, 544);

    cursor = entry->text + entry->cursor;
    saved = *cursor;
    *cursor = 0;
    width = measureSpacedText(t, entry->text, entry->layout.spacing);
    *cursor = saved;
    menu_draw_fading_vertical_arrow(&arrow, draw, x + width, entry->layout.fields[1] + 10, 4, -7, entry->layout.extra);
    gpu_alloc_draw_mode(draw, 32);
}

void resetEngineGraphAnimation(unsigned short *p)
{
    int base = p[0];
    ((short *)p)[19] = -1;
    p[28] = base + GT2_KEY_HOLD_FRAMES;
}

typedef struct {
    unsigned short revealFrames;
    unsigned char pad_0x2[36];
    unsigned short animationFrame;
    unsigned char pad_0x28[16];
    unsigned short frameLimit;
} EngineGraphAnimationState;
static void computeEngineGraphScales(short *state);

unsigned int startEngineGraphAnimation(EngineGraphAnimationState *arg1)
{
    unsigned int var1;
    unsigned int var2;

    computeEngineGraphScales((short *)arg1);
    var1 = arg1->revealFrames;
    arg1->animationFrame = 0;
    var2 = var1 + GT2_KEY_HOLD_FRAMES;
    arg1->frameLimit = var2;
    return var2;
}

void startEngineGraphFadeOut(short *state)
{
    if (state[19] >= 0) {
        state[19] = -GT2_FADE_OUT_FRAMES;
    }
}

static void drawEngineGraphValueAxis(KeyState *state, unsigned long *draw, int layer);
static void drawEngineGraphRpmAxis(KeyState *state, unsigned long *draw);

void advanceEngineGraphAnimation(short *state)
{
    int gap;

    gap = GT2_REPLAY_TIMER_TICKS;
    if (state[19] < 0) {
        if (state[19] < -1)
            state[19]++;
    } else {
        if (++state[19] > state[28])
            state[19] = state[0] + gap;
    }
}

static void computeEngineGraphScales(short *state)
{
    int step, count;
    step = state[17] > 300 ? 50 : 20;
    count = state[17] * 11 / 10 / step + 1;
    state[20] = count * step;
    state[21] = count;
    state[22] = step;
    step = state[18] > 400 ? 5 : 2;
    count = state[18] * 12 / 10 * 11 / 10 / (step * 10) + 1;
    state[23] = count * step;
    state[24] = count;
    state[25] = step;
    count = state[16] * 11 / 10000 + 1;
    state[26] = count;
    state[27] = count * 4;
}

static unsigned char s_engineGraphHighlightColor[4] = { 220, 220, 220, 2 };
extern int measureTextWithFixedWidthDigits(KeyText *, char *, int, int);
extern int drawTextWithFixedWidthDigits(KeyText *, char *, int, int, int, int, int);
extern int crt_sprintf_gtos_alias(char *, const char *, ...);

static void drawEngineGraphValueAxis(KeyState *state, unsigned long *draw, int layer)
{
    struct KeyGraph {
        short span, x, top, width, height;
        signed char style, lineGap, spacing, fontHeight;
        Vec3 *font;
        unsigned int color[2];
        short pad[5], level, grid[6];
    };
    enum { gridFade = GT2_REPLAY_TIMER_TICKS };
    char buf[256];
    KeyText text;
    unsigned int color;
    int step, scale, height;
    unsigned int dim, label;
    int bar, base;
    char *unit;
    int count, x, i, value, limit;
    KeyRect *r;

    height = ((struct KeyGraph *)state)->height;
    if (layer) {
        unit = g_global_text_table.lb_ft;
        count = ((struct KeyGraph *)state)->grid[4];
        step = ((struct KeyGraph *)state)->grid[5];
        scale = ((struct KeyGraph *)state)->grid[3];
        x = ((struct KeyGraph *)state)->x + ((struct KeyGraph *)state)->width - 2;
        color = ((struct KeyGraph *)state)->color[1];
    } else {
        count = ((struct KeyGraph *)state)->grid[1];
        step = ((struct KeyGraph *)state)->grid[2];
        scale = ((struct KeyGraph *)state)->grid[0];
        x = ((struct KeyGraph *)state)->x;
        color = ((struct KeyGraph *)state)->color[0];
        unit = g_global_text_table.hp;
    }
    base = ((struct KeyGraph *)state)->top + (((struct KeyGraph *)state)->fontHeight >> 1);
    initKeyText(&text, ((struct KeyGraph *)state)->style);
    text.orderingTable = draw;
    applyFontStyle(&text.font, ((struct KeyGraph *)state)->font);
    text.flags = (text.flags & ~0x600000) | 0x200000;
    bar = height / count - 2;
    if (bar <= 0)
        bar = 1;
    limit = ((struct KeyGraph *)state)->top + height;
    value = step;
    for (i = 1;; i++) {
        int width, pos, shade, y, tx;

        if (count < i)
            break;
        pos = ((struct KeyGraph *)state)->span * i / count;
        tx = ((struct KeyGraph *)state)->level - pos;
        if (tx < 0)
            break;
        shade = gridFade - tx;
        if (shade < 0)
            shade = 0;
        dim = menu_interpolate_color((unsigned char *)&color, s_engineGraphHighlightColor, shade, gridFade);
        label = menu_interpolate_color((unsigned char *)&color, s_engineGraphHighlightColor, shade, gridFade * 2);
        y = ((struct KeyGraph *)state)->top + height - height * value / scale;
        r = menu_alloc_clip(draw, dim);
        r->x = x;
        r->y = y;
        r->w = 2;
        r->h = bar;
        shade = ((struct KeyGraph *)state)->fontHeight;
        pos = y + (shade >> 1);
        if ((pos < limit) & (base + shade + (shade >> 2) < pos)) {
            crt_sprintf_gtos_alias(buf, "%d", value);
            if (layer) {
                tx = x + 4;
                limit = x + 2;
            } else {
                limit = measureTextWithFixedWidthDigits(&text, buf, 1, 0);
                width = limit + 4;
                tx = x - width;
                limit = x - 2;
            }
            text.color = label;
            drawTextWithFixedWidthDigits(&text, buf, tx, pos, 0, ((struct KeyGraph *)state)->spacing, 0);
            r = menu_alloc_clip(draw, dim);
            r->x = limit;
            r->y = y;
            r->w = 2;
            r->h = 1;
            limit = pos - shade - ((struct KeyGraph *)state)->lineGap;
        }
        if (i == count) {
            if (layer)
                tx = x + 3;
            else {
                width = measureSpacedText(&text, unit, 1) + 2;
                tx = x - width;
            }
            text.color = label;
            drawSpacedText(&text, unit, tx, base, 1);
        }
        value += step;
    }
}

unsigned char g_engineGraphFadeBlack[4] = { 0, 0, 0, 2 };
int g_movie_sector_offsets[] = {
    0x00000000, 0x00000848, 0x00001090, 0x000018d8, 0x00002120, 0x00002968, 0x000031b0, 0x000039f8,
    0x00004240, 0x00004a88, 0x000052d0, 0x00005b18, 0x00006360, 0x00006ba8, 0x000073f0, 0x00007c38,
    0x00008480, 0x00008cc8, 0x00009510, 0x00009d58, 0x0000a5a0, 0x0000ade8, 0x0000b630, 0x0000be78,
    0x0000c6c0,
#if GT2_LOCALE_US
    0x000121a6, 0x0001bb84, 0x00027efc,
#elif GT2_LOCALE_JP
    0x0001417c, 0x0001b832, 0x00026ff2,
#else
    0x00012d62, 0x0001c0aa,
#endif
};
extern unsigned long *gpu_alloc_flat_line_vertices(unsigned long *ot, unsigned long rgb);
static void drawEngineGraphRpmAxis(KeyState *state, unsigned long *draw)
{
    struct KeyGraph {
        short span, x, top, width, height;
        signed char style, lineGap, spacing, fontHeight;
        Vec3 *font;
        unsigned int color[3];
        short pad[3], level, grid[6], count;
    };
    char buf[256];
    KeyText text;
    unsigned int tick, label, line;
    int bar, base, limit;
    int bottom, fontOffset, i, count = ((struct KeyGraph *)state)->count;
    enum { gap = GT2_REPLAY_TIMER_TICKS };

    initKeyText(&text, ((struct KeyGraph *)state)->style);
    text.orderingTable = draw;
    applyFontStyle(&text.font, ((struct KeyGraph *)state)->font);
    text.flags = (text.flags & ~0x600000) | 0x200000;
    bar = ((struct KeyGraph *)state)->width / count - 1;
    limit = ((struct KeyGraph *)state)->x;
    bottom = ((struct KeyGraph *)state)->top + ((struct KeyGraph *)state)->height;
    fontOffset = ((struct KeyGraph *)state)->fontHeight + 3;
    base = bottom + fontOffset;
    for (i = 0;; i++) {
        int pos, shade, x, width;
        KeyRect *r;
        if (i >= count)
            break;
        pos = ((struct KeyGraph *)state)->span * i / count;
        shade = ((struct KeyGraph *)state)->level - pos;
        if (shade < 0)
            break;
        if (shade > gap)
            shade = gap;
        tick = menu_interpolate_color(g_engineGraphFadeBlack, (unsigned char *)&((struct KeyGraph *)state)->color[2], shade, gap);
        label = menu_interpolate_color(g_engineGraphFadeBlack, (unsigned char *)&((struct KeyGraph *)state)->color[2], shade, gap * 2);
        line = menu_interpolate_color(g_engineGraphFadeBlack, (unsigned char *)&((struct KeyGraph *)state)->color[2], shade, gap * 4);
        x = ((struct KeyGraph *)state)->x + ((struct KeyGraph *)state)->width * i / count;
        r = menu_alloc_clip(draw, tick);
        r->x = x;
        r->y = ((struct KeyGraph *)state)->top + ((struct KeyGraph *)state)->height;
        r->w = bar;
        r->h = 2;
        crt_sprintf_gtos_alias(buf, "%d", i);
        width = measureSpacedText(&text, buf, ((struct KeyGraph *)state)->spacing);
        pos = x - (width >> 1) - 1;
        if (limit < pos) {
            int offset;
            short *p;
            text.color = label;
            drawSpacedText(&text, buf, pos, base, ((struct KeyGraph *)state)->spacing);
            limit = pos + width + 1;
            offset = gap - shade;
            offset = offset * offset / gap;
            p = (short *)gpu_alloc_flat_line_vertices(draw, line);
            p[0] = p[2] = x;
            p[1] = ((struct KeyGraph *)state)->top + ((struct KeyGraph *)state)->height * offset / gap;
            p[3] = ((struct KeyGraph *)state)->top + ((struct KeyGraph *)state)->height;
        }
        if (i == count - 1) {
            text.color = label;
            shade = measureSpacedText(&text, g_global_text_table.text_1000rpm, 1);
            shade = ((struct KeyGraph *)state)->x + ((struct KeyGraph *)state)->width - shade - 5;
            drawSpacedText(&text, g_global_text_table.text_1000rpm, shade,
                          ((struct KeyGraph *)state)->top + ((struct KeyGraph *)state)->height - 2, 1);
        }
    }
}

void drawEngineGraphCurve(short *graph, unsigned long *draw, short *samples, int layer, int fade)
{
    enum { fade_steps = GT2_VIDEO_PAL ? 6 : 8 };
    unsigned int color, dim;
    int scale, height, i, valid, y, x;

    valid = x = y = 0;
    height = graph[4];
    if (graph[19] < 0)
        return;
    if (layer) {
        scale = graph[23] * 10;
        color = ((unsigned int *)(graph + 10))[1];
    } else {
        scale = graph[20];
        color = ((unsigned int *)(graph + 10))[0];
    }
    for (i = 0; i < graph[27]; i++) {
        int shade, remaining = graph[19] - graph[0] * i / graph[27];
        if (remaining < 0)
            break;
        shade = fade_steps - remaining;
        if (shade < 0)
            shade = 0;
        dim = menu_interpolate_color((unsigned char *)&color, s_engineGraphHighlightColor, shade, fade_steps);
        dim = menu_interpolate_color(g_engineGraphFadeBlack, (unsigned char *)&dim, fade, 128);
        if (i * 250 <= graph[16]) {
            int oldX = x, oldY = y, prev = valid;
            x = graph[1] + graph[3] * i / graph[27];
            y = graph[2] + height - height * samples[i] / scale;
            valid = samples[i] >= 0;
            if (i > 0 && (valid & prev)) {
                short *line = (short *)gpu_alloc_flat_line_vertices(draw, dim);
                line[0] = oldX;
                line[2] = x;
                line[1] = oldY;
                line[3] = y;
            }
        }
    }
    gpu_alloc_draw_mode(draw, 32);
}

void drawEngineGraphAxes(KeyState *state, unsigned long *draw)
{
    if (state->selection == -1)
        return;
    if (state->selection >= -1) {
        drawEngineGraphValueAxis(state, draw, 0);
        drawEngineGraphValueAxis(state, draw, 1);
        drawEngineGraphRpmAxis(state, draw);
        gpu_alloc_draw_mode(draw, 32);
    }
}
