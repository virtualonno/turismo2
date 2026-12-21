#include "menu_draw.h"
#include "crt_string.h"
#include "gt2_config.h"
#include "gt2_timing.h"
#include "font_measure_ctx.h"
#include "bitmap_font.h"
#include "gradient_rect.h"
#include "resident_internal.h"
struct SlotStyle {
    unsigned char speed;
    unsigned char wave_speed;
    unsigned short delay;
    short shadow_spread;
    short hold;
    short fade_duration;
    signed char spacing;
    unsigned char line_height;
    short size;
    void *font_mode;
    int attrs;
    int end_color;
};

struct SlotItem {
    struct SlotStyle style;
    const char *text;
    unsigned char level;
    unsigned char _unk_0x21[1];
    short timer;
    short duration;
    short length;
};

/* Copy the style and attach the text, leaving the slot hidden at its default brightness. */
void initTextSlot(struct SlotItem *slot, struct SlotStyle *style, char *text)
{
    slot->style = *style;
    slot->level = 128;
    slot->text = text;
    slot->timer = -1;
}


/* Restart the reveal and cache the text length. A negative duration derives the timing from the style. */
void startTextSlotReveal(struct SlotItem *slot, int duration)
{
    short len;

    slot->timer = 0;
    len = crt_strlen(slot->text);
    slot->length = len;
    slot->duration = slot->style.delay + (len / slot->style.speed);
    if (duration >= 0) {
        slot->duration = duration;
    }
}

/* Initialize reveal timing and advance directly to the fully visible phase. */
void showTextSlotImmediately(struct SlotItem *slot)
{
    startTextSlotReveal(slot, -1);
    slot->timer = slot->duration;
}

void startTextSlotFadeOut(void *slotData)
{
    struct SlotItem *slot = slotData;

    slot->timer = ~slot->style.delay;
    slot->length = crt_strlen(slot->text);
}

/* Advance the reveal and repeat its hold interval, or count a closing slot up to the hidden state. */
void updateTextSlotTimer(struct SlotItem *slot)
{
    if (slot->timer >= 0) {
        if (++slot->timer >= slot->duration + slot->style.hold) {
            slot->timer = slot->duration;
        }
    } else if (slot->timer < -1) {
        slot->timer++;
    }
}

extern int measureTextSlotWidth(struct SlotItem *, struct FontMeasureCtx *);

struct DrawFont {
    unsigned char _unk_0x00[8];
    unsigned char digit_width;
    unsigned char _unk_0x09[3];
    unsigned int :21;
    unsigned int mode:2;
    unsigned long *ot;
    int color;
    unsigned char _unk_0x18[4];
    unsigned char thick;
};

/* Draws an animated resident text slot with aligned bounds, wipe-in gradient
 * intro, per-character RGB fade ramp, drop shadow, and optional backdrop clip. */
void drawTextSlot(struct SlotItem *slot, unsigned long *ot, int x, int y, struct DrawFont *ctx)
{
    struct GradientRect grad;
    int count;
    unsigned int flags;
    const char *s;
    int i, height, span, color, blend, mode, width;
    int r, g, b, t, u, shadow, ch;
    unsigned char value;
    short *rect;
    s = slot->text;
    count = slot->timer * slot->style.speed;
    flags = (unsigned short)slot->style.size;
#define DELAY ((short)slot->style.delay)
#define START(n) (((unsigned char *)&slot->style.attrs)[n])
#define END(n) (((unsigned char *)&slot->style.end_color)[n])
    applyFontStyle(ctx, slot->style.font_mode);
    switch (flags & 0x180) {
    case 0x100:
        x -= measureTextSlotWidth(slot, (struct FontMeasureCtx *)ctx);
        break;
    case 0x80:
        x -= measureTextSlotWidth(slot, (struct FontMeasureCtx *)ctx) >> 1;
        break;
    }
    height = ctx->thick ? 2 : 1;
    if (slot->timer < 0) {
        if (slot->timer < -1) {
            int end = DELAY + 1;
            t = end + slot->timer;
            width = measureTextSlotWidth(slot, (struct FontMeasureCtx *)ctx);
            shadow = t;
            shadow = width * shadow / DELAY;
            span = slot->style.shadow_spread * t / DELAY;
            height = (signed char)slot->style.line_height >> 1;
            u = height - height * t / DELAY;
            t = DELAY - t;
            r = START(0) * t / DELAY;
            g = START(1) * t / DELAY;
            b = START(2) * t / DELAY;
            color = r | (g << 8) | (b << 16);
            grad.x = x + shadow;
            grad.w = span + width - shadow;
            grad.y = y - height - u;
            grad.h = u * 2;
            grad.left = 0;
            grad.right = color;
            drawSemiTransparentGradientRect(ot, &grad);
            grad.x = x - span;
            grad.left = color;
            grad.right = 0;
            drawSemiTransparentGradientRect(ot, &grad);
            gpu_alloc_draw_mode(ot, 32);
        }
        return;
    }
    span = ctx->digit_width;
    blend = (flags >> 4) & 2;
    blend <<= 24;
    mode = flags & 3;
    i = 0;
    for (;;) {
        if (i >= slot->length) return;
        shadow = flags >> 6;
        shadow &= 1;
        if (slot->timer >= slot->duration) {
            count = 1;
            t = DELAY;
            u = slot->style.fade_duration;
            shadow = 0;
            if (flags & 8) {
                t = slot->timer - slot->duration - i / slot->style.wave_speed;
                goto setFade;
            }
        } else {
            t = count / slot->style.speed;
setFade:
            u = t;
        }
        if (count <= 0)
            return;
        if (t > DELAY) {
            shadow = 0;
            t = DELAY;
        }
        if (t < 0)
            t = DELAY;
        t = DELAY - t;
        if (slot->timer >= slot->duration) {
            if (u > slot->style.fade_duration)
                u = slot->style.fade_duration;
            if (u < 0)
                u = slot->style.fade_duration;
            u = slot->style.fade_duration - u;
            b = slot->style.fade_duration;
        } else {
            u = t;
            b = DELAY;
        }
        r = START(0) + (END(0) - START(0)) * u / b;
        g = START(1) + (END(1) - START(1)) * u / b;
        b = START(2) + (END(2) - START(2)) * u / b;
        r = r * slot->level >> 8;
        g = g * slot->level >> 8;
        b = b * slot->level >> 8;
        color = r | (g << 8) | (b << 16);
        value = *s;
        ch = (char)value;
        if (ch == ' ') {
            width = span + slot->style.spacing;
        } else {
            ctx->ot = ot + 1;
            ctx->color = color | blend;
            ctx->mode = mode;
            if (flags & 16) {
                drawFontGlyph(ctx, (ch & 255) | 256, x, y);
                width = span;
            } else if (value >= '0' && value <= '9') {
                drawFontGlyph(ctx, (ch & 255) | 512, x + ((span + slot->style.spacing) >> 1), y);
                width = span;
            } else {
                drawFontGlyph(ctx, ch & 255, x, y);
                width = getGlyphAdvance((struct FontMeasureCtx *)ctx, ch, s[1]);
            }
            width += slot->style.spacing;
            if (shadow) {
                int sg, sb;
                int semi = 2 << 24;
                u = r * t / DELAY;
                sg = g * t / DELAY;
                sb = b * t / DELAY;
                shadow = slot->style.shadow_spread * t / DELAY;
                ctx->ot = ot;
                ctx->mode = 1;
                ctx->color = u | (sg << 8) | (sb << 16) | semi;
                drawFontGlyph(ctx, (unsigned char)value, x - shadow, y);
                drawFontGlyph(ctx, (unsigned char)value, x + shadow, y);
            }
        }
        if (flags & 4) {
            rect = menu_alloc_clip(ot, color << 1);
            rect[0] = x;
            rect[1] = y;
            rect[2] = width;
            rect[3] = height;
        }
        s++;
        x += width;
        count--;
        i++;
    }
#undef DELAY
#undef START
#undef END
}

/* Sum glyph advances and spacing, using the fixed digit width for digits and spaces. */
int measureTextSlotWidth(struct SlotItem *slot, struct FontMeasureCtx *ctx)
{
    int width = 0;
    const char *s = slot->text;
    int digit_width;
    char c;

    applyFontStyle(ctx, slot->style.font_mode);
    digit_width = ctx->digit_width;
    while ((c = *s++) != '\0') {
        unsigned char ch = c;
        if (ch >= '0' && ch <= '9') {
            width += digit_width;
        } else if (c == ' ') {
            width += digit_width;
        } else {
            width += getGlyphAdvance(ctx, c, *s);
        }
        width += slot->style.spacing;
    }
    return width;
}

struct UiAnimState {
    short count;
    unsigned short wrap_flags;
    short page_step;
    short cursor;
    unsigned char _unk_0x08[12];
    short fade_frames;
    unsigned short flags;
    short next_row;
    short row_timer;
    short row_delay;
    unsigned char active;
    unsigned char _unk_0x1f[1];
    short step;
    short blink;
    short fade;
    short focus;
    int (*callback)(int, void *, int);
    int arg;
};

struct UiAnimEvent {
    struct UiAnimState *state;
    unsigned long *ot;
    unsigned int *input;
    short x;
    short y;
    short bright;
    short row;
    unsigned char enabled;
};

#define LIST_FPS GT2_REFRESH_HZ

#define LIST_ROW_DELAY (LIST_FPS / 10)
#define LIST_SCROLL_FRAMES (8 * LIST_FPS / 60)
#define LIST_FOCUS_FRAMES (3 * LIST_FPS / 4)
#define LIST_CLOSE_FRAMES (65 * LIST_FPS / 60)

/* Reset list animation and selection, install the callback and initialize each row unless suppressed. */
void initMenuList(void *state_ptr, int (*callback)(int, void *, int), int arg)
{
    struct UiAnimState *state = state_ptr;
    struct UiAnimEvent ev;
    int i;

    ev.state = state;
    state->focus = -1;
    state->cursor = 0;
    state->blink = 0;
    state->step = 0;
    state->next_row = 0;
    state->row_delay = LIST_ROW_DELAY;
    state->row_timer = LIST_ROW_DELAY;
    state->fade = 0;
    state->callback = callback;
    state->arg = arg;
    if (!(state->flags & 1)) {
        for (i = 0; i < state->count; i++) {
            state->callback(0, &ev, i);
        }
    }
}

/* Restart the staggered row reveal and notify the current row unless opening notifications are disabled. */
void startMenuListOpen(void *state_ptr)
{
    struct UiAnimState *state = state_ptr;
    struct UiAnimEvent ev;

    ev.state = state;
    state->row_delay = LIST_ROW_DELAY;
    state->row_timer = LIST_ROW_DELAY;
    state->blink = 0;
    state->step = 0;
    state->next_row = 0;
    state->fade = 0;
    state->focus = 0;
    state->blink = LIST_FPS / 2;
    if (!(state->flags & 0x80)) {
        state->callback(7, &ev, state->cursor);
    }
}

/* The unprototyped resident caller passes the list address as an unsigned int. */
void startMenuListClose(list)
unsigned int list;
{
    struct UiAnimState *state = (struct UiAnimState *)list;
    struct UiAnimEvent ev;
    int i;

    ev.state = state;
    state->focus = -LIST_CLOSE_FRAMES;
    state->fade = state->fade_frames;
    if (!(state->flags & 4)) {
        for (i = 0; i < state->count; i++) {
            if (i != state->cursor) {
                state->callback(2, &ev, i);
            }
        }
    }
}

/* Return the list brightness on a 0128 scale, deriving the closing fade from the focus countdown. */
int getMenuListFadeLevel(struct UiAnimState *state)
{
    int fadeFrame;

    if (state->focus < -1) {
        int t = state->fade_frames - (GT2_REFRESH_HZ - 1);
        fadeFrame = t - state->focus;
        if (fadeFrame < 0) {
            fadeFrame = 0;
        }
        if (fadeFrame > state->fade_frames) {
            fadeFrame = state->fade_frames;
        }
    } else {
        fadeFrame = state->fade;
    }
    return (fadeFrame << 7) / state->fade_frames;
}

/* Steps menu-list scroll, blink, and reveal timers, dispatches directional
 * wrap-around cursor moves, and returns confirm, cancel, or selection codes. */
int handleMenuListInput(void *list, unsigned int *input)
{
    struct UiAnimEvent ev;
    int result = -2;
    int prev = 0;
    int cmd = -1;
    int i, sel;
    unsigned int keys;

    ev.state = (struct UiAnimState *)list;
    ev.input = input;
    ((struct UiAnimState *)list)->active = 0;
    if (!(((struct UiAnimState *)list)->flags & 8)) {
        for (i = 0; i < ((struct UiAnimState *)list)->count; i++) {
            ((struct UiAnimState *)list)->callback(3, &ev, i);
        }
    }

    if (((struct UiAnimState *)list)->step < 0) {
        ((struct UiAnimState *)list)->step++;
    }
    if (((struct UiAnimState *)list)->step > 0) {
        ((struct UiAnimState *)list)->step--;
    }
    if (++((struct UiAnimState *)list)->blink > LIST_FPS) {
        ((struct UiAnimState *)list)->blink = 0;
    }

    if (((struct UiAnimState *)list)->focus < 0) {
        if (((struct UiAnimState *)list)->focus != -1) {
            ((struct UiAnimState *)list)->focus++;
            if (!(((struct UiAnimState *)list)->flags & 4) && ((struct UiAnimState *)list)->focus == 2 - LIST_FPS) {
                ((struct UiAnimState *)list)->callback(2, &ev, ((struct UiAnimState *)list)->cursor);
            }
            if (--((struct UiAnimState *)list)->fade < 0) {
                ((struct UiAnimState *)list)->fade = 0;
            }
        }
    } else {
        if (++((struct UiAnimState *)list)->fade > ((struct UiAnimState *)list)->fade_frames) {
            ((struct UiAnimState *)list)->fade = ((struct UiAnimState *)list)->fade_frames;
        }
        if (++((struct UiAnimState *)list)->focus > LIST_FOCUS_FRAMES) {
            ((struct UiAnimState *)list)->focus = 0;
        }

        if (input) {
            ((struct UiAnimState *)list)->active = 1;
            keys = input[1];
            if (keys & 0x500) {
                result = -1;
            } else {
                sel = ((struct UiAnimState *)list)->cursor;
                if (keys & 0xa00) {
                    result = sel;
                    if (!((struct UiAnimState *)list)->callback(8, &ev, result)) {
                        result = -4;
                    }
                } else {
                    keys |= input[3];
                    if (keys & 1) {
                        prev = sel;
                        cmd = 5;
                        if (--sel < 0) {
                            if (((struct UiAnimState *)list)->wrap_flags & 4) {
                                sel = ((struct UiAnimState *)list)->count - 1;
                            } else {
                                sel = 0;
                            }
                        }
                        if (sel != ((struct UiAnimState *)list)->cursor) {
                            result = -3;
                            ((struct UiAnimState *)list)->step = -LIST_SCROLL_FRAMES;
                            ((struct UiAnimState *)list)->blink = 0;
                        }
                    }
                    if (keys & 2) {
                        prev = sel;
                        cmd = 5;
                        if (++sel >= ((struct UiAnimState *)list)->count) {
                            sel = ((struct UiAnimState *)list)->count - 1;
                            if (((struct UiAnimState *)list)->wrap_flags & 4) {
                                sel = 0;
                            }
                        }
                        if (sel != ((struct UiAnimState *)list)->cursor) {
                            result = -3;
                            ((struct UiAnimState *)list)->step = LIST_SCROLL_FRAMES;
                            ((struct UiAnimState *)list)->blink = 0;
                        }
                    }
                    if (((struct UiAnimState *)list)->wrap_flags & 0x10) {
                        if (keys & 4) {
                            cmd = 5;
                            sel = (prev = sel) - ((struct UiAnimState *)list)->page_step - 1;
                            if (sel < 0) {
                                sel = 0;
                            }
                            result = -3;
                            ((struct UiAnimState *)list)->step = -LIST_SCROLL_FRAMES;
                            ((struct UiAnimState *)list)->blink = 0;
                        }
                        if (keys & 8) {
                            prev = sel;
                            cmd = 5;
                            sel = sel + ((struct UiAnimState *)list)->page_step - 1;
                            if (sel >= ((struct UiAnimState *)list)->count) {
                                sel = ((struct UiAnimState *)list)->count - 1;
                            }
                            result = -3;
                            ((struct UiAnimState *)list)->step = LIST_SCROLL_FRAMES;
                            ((struct UiAnimState *)list)->blink = 0;
                        }
                    }
                    if (cmd >= 0) {
                        ((struct UiAnimState *)list)->callback(cmd, &ev, prev);
                        ((struct UiAnimState *)list)->callback(6, &ev, sel);
                    }
                    ((struct UiAnimState *)list)->cursor = sel;
                }
            }
        }

        if (((struct UiAnimState *)list)->next_row < ((struct UiAnimState *)list)->count) {
            do {
                if (--((struct UiAnimState *)list)->row_timer <= 0) {
                    if (!(((struct UiAnimState *)list)->flags & 2)) {
                        ((struct UiAnimState *)list)->callback(1, &ev, ((struct UiAnimState *)list)->next_row);
                    }
                    ((struct UiAnimState *)list)->row_timer = ((struct UiAnimState *)list)->row_delay;
                    ((struct UiAnimState *)list)->next_row++;
                }
            } while ((((struct UiAnimState *)list)->next_row < ((struct UiAnimState *)list)->count) & (((struct UiAnimState *)list)->row_timer < 0));
        }
    }
    return result;
}

/* Clamp the requested row, restart blinking and notify the old and new rows when selection changes. */
void setMenuListCursor(void *state_ptr, int index)
{
    struct UiAnimState *state = state_ptr;
    struct UiAnimEvent ev;
    int cursor = state->cursor;
    int prev = cursor;

    ev.state = state;
    if (index >= state->count) {
        index = state->count - 1;
    }
    if (index < 0) {
        index = 0;
    }
    if (index < cursor) {
        state->step = -GT2_REPLAY_TIMER_TICKS;
    }
    if (index > cursor) {
        state->step = GT2_REPLAY_TIMER_TICKS;
    }
    state->blink = 0;
    if (index != prev) {
        state->callback(5, &ev, prev);
        state->callback(6, &ev, index);
    }
    state->cursor = index;
}
