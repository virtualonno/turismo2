/*
 * Race request menu state, shared result-panel widgets, and post-race prize
 * banner/credit counter state helpers.
 */
#include "psx_scratchpad.h"
#include "race_mid_internal.h"
#include "cd_stream.h"
#include "sound_driver.h"
#include <strings.h>

struct RacePrizeState *g_race_result_state RACE_BSS = 0;
struct TailMenu *g_race_tail_menu RACE_BSS = 0;
int g_race_double_byte_font RACE_BSS = 0;
int g_race_message_auxiliary_state RACE_BSS = 0;

struct RaceStripFadeTimer {
    int targetColor;
    short width;
    short frames;
};

void cd_stream_prepare_buffer_read(int file, int sector, int size, int flags);

struct RaceRequest {
    unsigned char state;
    signed char issued;
};

/* Return the request to idle without issuing a CD driver command. */
void race_request_reset(struct RaceRequest *req)
{
    req->state = 0;
    req->issued = 0;
}

/* Prepare a buffered CD read for submission by the next request poll. */
void race_request_issue(struct RaceRequest *req, int a, int b, int c)
{
    cd_stream_prepare_buffer_read(a, b, c, 0);
    req->issued = 1;
}

int cd_stream_cmd(int cmd);
void cd_stream_reset(void);
int cd_stream_get_status(void);

/* Return 0 when idle, 1 while submitting or waiting, and 2 on completion. Retry when the idle driver reports an error. */
unsigned int race_request_poll_cd_stream(unsigned int requestAddr, unsigned int unusedArg2, unsigned int unusedArg3, unsigned int unusedArg4)
{
    unsigned int result = 1;
    struct RaceRequest *req = (struct RaceRequest *)requestAddr;

    switch (req->issued) {
    case 1:
        cd_stream_reset();
        if (cd_stream_cmd(7))
            req->issued = 2;
        break;
    case 2: {
        /* The stream driver advances on VSync, independently of this poll. */
        const volatile CdStreamDriverContext *stream = &g_cd_stream_state;
        if (!stream->busy) {
            if (cd_stream_get_status())
                req->issued = 1;
            else {
                result = 2;
                req->issued = 0;
                req->state = 0;
            }
        }
        break;
    }
    case 0:
        result = 0;
        req->state = 0;
        break;
    }
    return result;
}

typedef struct {
    unsigned char pad_0x0;
    unsigned char packedHighByte;
    unsigned char packedThirdByte;
    unsigned char pad_0x3;
    unsigned char shade;
    unsigned char pad_0x5;
    unsigned short textureU;
    unsigned short textureV;
    unsigned char pad_0xa[2];
    unsigned int modelData;
} RacePreviewDrawInfo;
extern unsigned long *g_prim_buf_ptr;
extern unsigned int *g_prim_buf_end;
void *matrix_postmultiply_transform(void *, void *);
void SetupModelClipParameters(void *, int, int, int);
unsigned int TestModelBoundsClip(void *, void *, void *);
void render_visible_model_part(void *, void *);
void *MultiplyRotationMatrices3x3(void *, void *, void *);

/* Prepare the preview transform and textured primitive state, then render the part if it passes the bounds test. */
static void race_draw_preview_model_part(unsigned char *screenData, RacePreviewDrawInfo *drawInfo)
{
    struct Block { int words[26]; };
    struct Scratch {
        struct Block block;
        unsigned int *next, *end;
        int x, y;
        char pad[800];
        signed char state, mask;
        unsigned int a, b, tri, quad;
        unsigned short u, v;
    } *s = PSX_SCRATCH(struct Scratch);
    short modelMatrix[9];
    unsigned char *model, *entry;
    unsigned int a, b, shade, rgb, u, v;
    s->block = *(struct Block *)(8 + screenData);
    entry = (unsigned char *)drawInfo->modelData + 2152;
    a = drawInfo->packedHighByte;
    b = drawInfo->packedThirdByte;
    shade = drawInfo->shade;
    u = drawInfo->textureU;
    v = drawInfo->textureV;
    s->state = 0;
    s->a = a << 24;
    s->b = b << 16;
    rgb = shade | shade << 8 | shade << 16;
    s->tri = rgb | 0x26000000;
    s->quad = rgb | 0x2e000000;
    s->u = u;
    s->v = v | 32;
    if (shade)
        s->mask = -1;
    else
        s->mask = 0;
    matrix_postmultiply_transform(s, drawInfo + 1);
    MultiplyRotationMatrices3x3(modelMatrix, screenData + 124, drawInfo + 1);
    model = *(unsigned char **)(entry + 8);
    SetupModelClipParameters(s, *(unsigned short *)(model + 78), *(unsigned short *)(model + 76), 12);
    s->x = *(int *)(model + 20);
    s->y = *(int *)(model + 24);
    s->next = g_prim_buf_ptr;
    s->end = g_prim_buf_end - 2048;
    modelMatrix[0] >>= 3;
    modelMatrix[1] >>= 3;
    modelMatrix[2] >>= 3;
    modelMatrix[3] = -(modelMatrix[3] >> 3);
    modelMatrix[4] = -(modelMatrix[4] >> 3);
    modelMatrix[5] = -(modelMatrix[5] >> 3);
    modelMatrix[6] >>= 3;
    modelMatrix[7] >>= 3;
    modelMatrix[8] >>= 3;
    if (!(TestModelBoundsClip(s, model + 60, model + 68) & 31))
        render_visible_model_part(model, modelMatrix);
    g_prim_buf_ptr = (unsigned long *)s->next;
}

extern long *matrix_set_identity(long *m);
void *matrix_rotate_local_y(void *, int);
void *matrix_rotate_local_x(void *, int);
void *matrix_rotate_local_z(void *, int);
void *matrix_translate_local(void *, void *);
void projection_set_bounds(void *, int, int, int, int, int, int);
void camera_setup_render_target(void *, void *, void *, int);
int compute_scaled_front_wheel_height_delta(void *);
void initialize_four_wheel_transforms(void *);
int render_vehicle_model_lod(void *, void *, int);
int drawArcadeRing(void *, unsigned long *, void *, int, unsigned long);

/* Apply the supplied translation in the matrix's local coordinate system. */
static __inline__ void race_translate_matrix(long *m, int x, int y, int z)
{
    int v[4];
    v[0] = x;
    v[1] = y;
    v[2] = z;
    matrix_translate_local(m, v);
}

struct RacePreviewModel {
    unsigned short x, y;
    int id;
    char pad;
    unsigned char type;
};

struct RacePreviewCtx {
    int pad[2];
    char *data;
};

struct RacePreviewView {
    int pad;
    short screen[78];
    struct { int x, y, z; } pos;
    short rot[3];
    char gap[14];
    short params[10];
    char enabled, flag;
    int value;
};

/* Render the preview using either the part renderer or vehicle LOD renderer. Return the ring draw result when enabled, otherwise zero. */
int race_draw_model_preview(struct RacePreviewModel *model, struct RacePreviewCtx *ctx, void *unusedContext, struct RacePreviewView *view, int usePartRenderer)
{
    long viewMatrix[8];
    int enabled, a, b, c, d;
    short *screen;

    matrix_set_identity(viewMatrix);
    matrix_rotate_local_y(viewMatrix, -view->rot[1]);
    matrix_rotate_local_x(viewMatrix, -view->rot[0]);
    matrix_rotate_local_z(viewMatrix, -view->rot[2]);
    {
        long *m = viewMatrix;
        race_translate_matrix(m, view->pos.x, view->pos.y, view->pos.z);
        a = view->params[0];
        b = view->params[1];
        c = view->params[2];
        d = view->params[3];
        screen = view->screen;
        screen[0] = a;
        screen[1] = b;
        screen[2] = c;
        screen[3] = d;
        projection_set_bounds(screen, view->params[4], view->params[5], view->params[6], view->params[7], view->params[8], view->params[9]);
        camera_setup_render_target(screen, m, ctx->data, 16);
    }
    {
        struct Params { RacePreviewDrawInfo info; long transform[8]; long work[16]; long extra[8]; } params;
        params.info.pad_0x0 = 1;
        params.info.packedHighByte = 0;
        params.info.packedThirdByte = 0;
        params.info.pad_0x3 = 1;
        params.info.modelData = model->id;
        params.info.textureU = model->x;
        params.info.textureV = model->y;
        params.info.shade = model->type;
        matrix_set_identity(params.transform);
        race_translate_matrix(params.transform, 0, compute_scaled_front_wheel_height_delta(params.info.modelData), 0);
        initialize_four_wheel_transforms(&params);
        matrix_set_identity(params.extra);
        if (usePartRenderer)
            race_draw_preview_model_part((unsigned char *)screen, &params.info);
        else
            render_vehicle_model_lod(screen, &params, 0);
    }
    enabled = view->enabled;
    if (enabled) {
        matrix_set_identity(viewMatrix);
        matrix_rotate_local_x(viewMatrix, -view->rot[0]);
        {
            long *m = viewMatrix;
            race_translate_matrix(m, view->pos.x, view->pos.y, view->pos.z);
            camera_setup_render_target(view->screen, m, ctx->data, 16);
        }
        enabled = drawArcadeRing((char *)model + 12, ctx->data + 160, view->screen, view->flag != 0, view->value);
    }
    return enabled;
}

/* Advance the strip fade to one fifth of a second, leaving a frame of -1 disabled. */
void race_advance_strip_fade_timer(void *timer)
{
    if (((struct RaceStripFadeTimer *)timer)->frames != -1) {
        ((struct RaceStripFadeTimer *)timer)->frames++;
        if (((struct RaceStripFadeTimer *)timer)->frames >= RACE_FPS / 5)
            ((struct RaceStripFadeTimer *)timer)->frames = RACE_FPS / 5;
    }
}

typedef struct {
    unsigned char targetColor[4];
    short width;
    short fadeFrames;
} RaceFadingStrip;
unsigned int menu_interpolate_color(void *, void *, int, int);
unsigned long *gpu_alloc_draw_mode(unsigned long *, int);

extern unsigned long *ot_alloc_12word_packet(unsigned long *ot);

/* Emit 32-pixel textured quads across the strip, including a final tile when the remaining width is zero. */
static void race_draw_tiled_strip(unsigned long *ot, int x, int y, int width, unsigned int color)
{
    struct Quad {
        unsigned int color0;
        short x0, y0;
        unsigned char u0, v0;
        unsigned short attr0;
        unsigned int color1;
        short x1, y1;
        unsigned char u1, v1;
        unsigned short attr1;
        unsigned int color2;
        short x2, y2;
        unsigned char u2, v2;
        unsigned short attr2;
        unsigned int color3;
        short x3, y3;
        unsigned char u3, v3;
        unsigned short attr3;
    } *p;
    int halfWidth = width >> 1;
    int remainingWidth, left, right;
    if (halfWidth <= 0)
        halfWidth = 1;
    while (width >= 0) {
        left = (width << 7) / halfWidth;
        if (left > 128)
            left = 128;
        if (left < 0)
            left = 0;
        remainingWidth = width - 32;
        right = (remainingWidth << 7) / halfWidth;
        if (right > 128)
            right = 128;
        if (right < 0)
            right = 0;
        p = (struct Quad *)ot_alloc_12word_packet(ot);
        p->color0 = p->color2 = menu_interpolate_color(&g_race_result_fade_base_color, &color, 192, 192) | 0x3e000000;
        p->color1 = p->color3 = menu_interpolate_color(&g_race_result_fade_base_color, &color, 192, 192);
        p->x0 = p->x2 = x;
        p->x1 = p->x3 = x + 32;
        p->y0 = p->y1 = y;
        p->y2 = p->y3 = y + 32;
        p->u0 = p->u2 = 128;
        p->u1 = p->u3 = 160;
        p->v0 = p->v1 = 1;
        p->v2 = p->v3 = 33;
        p->attr0 = 22;
        p->attr1 = 5;
        x += 32;
        width = remainingWidth;
    }
}

/* Draw the tiled strip with its interpolated tint when the fade frame is nonnegative. */
void race_draw_fading_strip(void *timer, unsigned long *ot, int x, int y)
{
    if (((RaceFadingStrip *)timer)->fadeFrames >= 0) {
        unsigned int fadedColor = menu_interpolate_color(&g_race_result_fade_base_color, timer, ((RaceFadingStrip *)timer)->fadeFrames, RACE_FPS / 5);
        race_draw_tiled_strip(ot, x, y, ((RaceFadingStrip *)timer)->width, fadedColor);
        gpu_alloc_draw_mode(ot, 549);
    }
}

void initTextSlot(void *, void *, char *);

void race_init_centered_label_panel(void *state, int labelText)
{
    struct Panel {
        short field_0, field_2;
        int data[5];
        short transitionFrame, field_1a;
    } *panel = state;

    initTextSlot(panel + 1, &g_race_centered_label_style, labelText);
    *panel = *(struct Panel *)&g_race_centered_panel_template;
    panel->field_0 = 256;
    panel->transitionFrame = -1;
}

void drawTextSlot(void *, unsigned long *, int, int, void *);
int measureTextSlotWidth(void *, void *);
void menu_draw_transition_gauge(void *, unsigned long *, int, int);

/* Center the panel's text slot at x and draw the transition gauge on the next ordering-table layer. */
void race_draw_centered_label_panel(void *state, unsigned long *ot, int x, int y, int text)
{
    struct Panel {
        short width, height;
        int data[6];
    } *panel = state;
    int width = measureTextSlotWidth(panel + 1, text);

    drawTextSlot(panel + 1, ot, x - (width >> 1), y + 8, text);
    menu_draw_transition_gauge(panel, ot + 1, x - 128, y - (panel->height >> 1));
    gpu_alloc_draw_mode(ot + 1, 544);
}


void race_init_value_panel(void *state, void *config)
{
    struct Panel {
        short width, height, style, field_6;
        int x, y;
        int pad[2];
        short transitionFrame, field_1a;
    };
    struct Slot {
        int attempts[5];
        int value;
        int rest[4];
    };
    struct {
        struct Panel panel;
        struct Slot slot;
        int x, y;
        short timer, field_4e;
    } *p = state;
    struct {
        int x, y;
        int text, value;
        int slot_x, slot_y;
        short field_18, field_1a;
        short width, style;
    } *src = config;
    struct Slot *slot;
    struct Style {
        short field_0, style;
    };

    p->field_4e = src->field_18;
    ((struct Panel *)g_race_value_panel_template)->style = src->style;
    ((struct Style *)&g_race_value_label_style)->style = src->style;
    slot = &p->slot;
    initTextSlot(slot, &g_race_value_label_style, src->text);
    slot->value = src->value;
    p->panel = *(struct Panel *)g_race_value_panel_template;
    p->panel.x = src->x;
    p->panel.y = src->y;
    p->panel.width = src->width;
    p->panel.transitionFrame = -1;
    p->x = src->slot_x;
    p->y = src->slot_y;
    p->timer = -1;
}


void race_update_value_panel(void *state)
{
    short *timer;

    updateTextSlotTimer((char *)state + 28);
    menu_advance_gauge_transition(state);
    timer = (short *)((char *)state + 76);
    if ((*timer) < 0) {
        if ((*timer) < -1) {
            (*timer)++;
        }
    } else {
        if (++(*timer) > (RACE_FPS * 16 / 60)) {
            (*timer) = (RACE_FPS * 16 / 60);
        }
    }
}

/* Select spaced text, lap time, or fixed-width digits from the low two flag bits. Bit 2 requests a second gauge pass. */
void race_draw_value_panel(void *p, unsigned int *ot, int x, int y, void *textContext)
{
    struct Panel { short width, height; int pad, color, a, b, c, d; char label[40]; int value, tint; short frame; unsigned short flags; };
    enum { PANEL_TINT_FRAMES = RACE_FPS * 16 / 60 };
    unsigned int *ctx = textContext;
    char buf[64];
    int frame = ((struct Panel *)p)->frame;
    int width;
    int scale;
    if (frame < -1)
        frame = ~frame;
    if (frame > 0) {
        ctx[4] = (unsigned int)ot;
        ctx[3] = (ctx[3] & ~0x600000) | 0x200000;
        ctx[5] = menu_interpolate_color(&((struct Panel *)p)->tint, &g_race_value_panel_fade_color, PANEL_TINT_FRAMES - frame, PANEL_TINT_FRAMES);
        scale = 1;
        switch (((struct Panel *)p)->flags & 3) {
        case 1:
            applyFontStyle(ctx, &g_race_font_medium);
            format_lap_record_time(buf, ((struct Panel *)p)->value);
            width = measureNumericText(ctx, buf, 6, 5, 0);
            drawNumericText(ctx, buf, x + ((struct Panel *)p)->width - 6 - width, y + 9, 6, 5, 0, 0);
            break;
        case 0:
            applyFontStyle(ctx, &g_race_font_body);
            width = measureSpacedText(ctx, (const char *)((struct Panel *)p)->value, scale);
            drawSpacedText(ctx, (char *)((struct Panel *)p)->value, x + ((struct Panel *)p)->width - 6 - width, y + 13, scale);
            break;
        default:
            applyFontStyle(ctx, &g_race_font_medium);
            drawTextWithFixedWidthDigitsRightAligned(ctx, (const char *)((struct Panel *)p)->value, x + ((struct Panel *)p)->width - 6, y + 9, scale, -2, 0);
        }
    }
    drawTextSlot(((struct Panel *)p)->label, (unsigned long *)ot, x + 6, y + 9, ctx);
    menu_draw_transition_gauge(p, ot + 1, x, y - (((struct Panel *)p)->height >> 1));
    gpu_alloc_draw_mode(ot + 1, 544);
    if (((struct Panel *)p)->flags & 4) {
        int color = ((struct Panel *)p)->color, a = ((struct Panel *)p)->a, c = ((struct Panel *)p)->c;
        ((struct Panel *)p)->color = 0x2c0c0c0;
        ((struct Panel *)p)->a = 0;
        ((struct Panel *)p)->c = 0;
        menu_draw_transition_gauge(p, ot + 1, x, y - (((struct Panel *)p)->height >> 1));
        gpu_alloc_draw_mode(ot + 1, 576);
        ((struct Panel *)p)->color = color;
        ((struct Panel *)p)->a = a;
        ((struct Panel *)p)->c = c;
    }
}

extern const char g_race_decimal_format[];
int crt_sprintf_gtos_alias(char *, const char *, ...);
void drawTextWithFixedWidthDigits(void *, char *, int, int, int, int, int);

/* Right-align the lap time and draw the accompanying label and number only when the number is nonnegative. */
void race_draw_time_with_optional_number(void *itemData, unsigned int drawLayer, void *textContext, int rightX, int baselineY, void *styleData, int blendMode)
{
    struct Item {
        int name;
        short value;
    } *item = itemData;
    struct MenuSliderTextContext {
        int pad[3];
        unsigned int low:21, mode:2, high:9;
        unsigned int draw;
        int color;
    } *text = textContext;
    struct Style {
        int label;
        int number;
        short x, y, width, height;
        void *font;
    } *style = styleData;
    char buf[16];
    int width;

    applyFontStyle(text, style->font);
    text->draw = drawLayer;
    text->mode = blendMode;
    format_lap_record_time(buf, item->name);
    width = measureNumericText(text, buf, style->x, style->y, 0);
    text->color = style->label;
    drawNumericText(text, buf, rightX - width, baselineY, style->x, style->y, 0, 0);
    if (item->value >= 0) {
        rightX -= style->width;
        strcpy(buf, (signed char *)&g_selected_race_text_record);
        text->color = style->number;
        width = drawSpacedText(text, &g_selected_race_text_record, rightX, baselineY, 1);
        crt_sprintf_gtos_alias(buf, g_race_decimal_format, item->value);
        drawTextWithFixedWidthDigits(text, buf, rightX + width + 6, baselineY, 1, style->height, 0);
    }
}

/* Advance negative frames toward the inactive frame -1 and clamp nonnegative frames to the configured duration. */
void race_advance_text_animation_timer(unsigned int timerAddr)
{
    unsigned int frameAddr;
    int signedFrame;
    unsigned short rawFrame;
    short nextFrame;
    unsigned char belowLimit;
    unsigned short frameLimit;

    frameAddr = timerAddr + 2;
    signedFrame = *(short *)(void *)frameAddr;
    rawFrame = *(unsigned short *)(void *)frameAddr;
    if (signedFrame < 0) {
        if (signedFrame > -2) {
        return;
    }
    *(unsigned short *)(void *)frameAddr = (unsigned int)rawFrame + 1;
    } else {
        nextFrame = rawFrame + 1;
        *(short *)(void *)frameAddr = nextFrame;
        belowLimit = nextFrame < *(short *)(void *)timerAddr;
        frameLimit = *(unsigned short *)(void *)timerAddr;
        if (!belowLimit) {
            *(unsigned short *)(void *)frameAddr = frameLimit;
        }
        return;
    }
}

int measureTextWithFixedWidthDigits(void *, char *, int, int);
void drawNumericTextRightAligned(void *, char *, int, int, int, int, int, int);
void format_clamped_hundredths(char *, unsigned int);
char *crt_strcat(char *, char *);

/* Draw the animated result value, optionally centered. Negative animation frames suppress the glow and -1 hides the value. */
void race_draw_animated_time_or_speed(short *timer, int layer, unsigned int *ctx, int value, int x, int y, int mode, short *style, int showSpeed, int center)
{
    char buf[16];
    int glow = 1;
    int fadeAmount;
    applyFontStyle(ctx, *(int *)(8 + style));
    ctx[4] = layer;
    if (timer[1] == -1)
        return;
    fadeAmount = timer[1];
    if (fadeAmount < 0) {
        fadeAmount = ~fadeAmount;
        glow = 0;
    }
    if (showSpeed) {
        format_clamped_hundredths(buf, value);
        crt_strcat(buf, &g_race_hundredths_unit_text);
        if (center)
            x += measureTextWithFixedWidthDigits(ctx, buf, style[7], 0) >> 1;
    } else {
        format_lap_record_time(buf, value);
        if (center)
            x += measureNumericText(ctx, buf, style[4], style[5], 0) >> 1;
    }
    fadeAmount = 128 - (fadeAmount << 7) / timer[0];
    if (timer[1] < timer[0] && (glow & 1)) {
        ctx[5] = fadeAmount | fadeAmount << 8 | fadeAmount << 16 | 0x2000000;
        ctx[3] = (ctx[3] & ~0x600000) | 0x200000;
        if (showSpeed) {
            drawTextWithFixedWidthDigitsRightAligned(ctx, buf, x - (fadeAmount >> 1), y, style[7], -2, 0);
            drawTextWithFixedWidthDigitsRightAligned(ctx, buf, x + (fadeAmount >> 1), y, style[7], -2, 0);
        } else {
            drawNumericTextRightAligned(ctx, buf, x - (fadeAmount >> 2), y, style[4], style[5], 0, 0);
            drawNumericTextRightAligned(ctx, buf, x + (fadeAmount >> 2), y, style[4], style[5], 0, 0);
        }
    }
    ctx[5] = menu_interpolate_color(style, &g_race_result_fade_base_color, fadeAmount, 128);
    ctx[3] = (ctx[3] & ~0x600000) | ((mode & 3) << 21);
    if (showSpeed)
        drawTextWithFixedWidthDigitsRightAligned(ctx, buf, x, y, style[7], -3, 0);
    else
        drawNumericTextRightAligned(ctx, buf, x, y, style[4], style[5], 0, 0);
}

/* Bind the rank and lap record to the row and copy the colors for the rank, four splits and total. */
void race_init_split_time_row(RaceSplitTimeRow *row, int rank, unsigned int entryAddr, RaceSplitRowColors *rowColors)
{
    row->rank = rank;
    row->entry = entryAddr;
    *(RaceSplitRowColors *)&row->colors = *rowColors;
}

int get_lap_record_split_time(void *, int);

/* Draw a positive rank followed by four splits and the total time, fading each column toward its own color. */
void race_draw_split_time_row(unsigned int row, unsigned int draw, void *textContext, int x, int y, int fadeScale)
{
    struct RaceSplitTimeRow {
        short rank;
        unsigned int *entry;
        unsigned int colors[6];
    };
    char text[256];
    int column;
    unsigned int timeValue;
    struct Flags { unsigned int low:21, mode:2, high:9; };

    ((RaceSplitTextContext *)textContext)->drawLayer = draw;
    ((struct Flags *)&((RaceSplitTextContext *)textContext)->fontAndDrawState[12])->mode = 1;
    applyFontStyle(textContext, &g_race_font_medium);
    if (((struct RaceSplitTimeRow *)row)->rank > 0) {
        crt_sprintf_gtos_alias(text, g_race_decimal_format, ((struct RaceSplitTimeRow *)row)->rank);
        ((RaceSplitTextContext *)textContext)->textColor = menu_interpolate_color(&g_race_result_fade_base_color, &((struct RaceSplitTimeRow *)row)->colors[0], fadeScale, 128);
        drawTextWithFixedWidthDigitsRightAligned(textContext, text, x, y, 1, -2, 0);
    }
    x += 60;
    for (column = 0; ; column++) {
        if (column >= 5)
            return;
        timeValue = *((struct RaceSplitTimeRow *)row)->entry;
        if (column < 4)
            timeValue = get_lap_record_split_time(((struct RaceSplitTimeRow *)row)->entry, column);
        format_lap_record_time(text, timeValue);
        ((RaceSplitTextContext *)textContext)->textColor = menu_interpolate_color(&g_race_result_fade_base_color, &((struct RaceSplitTimeRow *)row)->colors[column + 1], fadeScale, 128);
        drawNumericTextRightAligned(textContext, text, x, y, 6, 5, 0, 0);
        x += 60;
    }
}

/* Set the initial preview pose, projection bounds and ring tint for the supplied screen dimensions. */
void race_init_preview_view(RacePreviewViewState *view, int width, int height)
{
    view->ringEnabled = 1;
    view->ringMode = 1;
    view->tint = 0xa2a2a2;
    view->rotationX = 94;
    view->rotationY = 0x1500;
    view->rotationZ = 0;
    view->field_0xb4 = 0;
    view->field_0xb8 = 0;
    view->field_0xbc = 0;
    view->positionY = 0;
    view->positionX = 0;
    view->field_0xc0 = 0;
    view->field_0xc2 = 0;
    view->positionZ = 0xb0000;
    view->screenWidth = width;
    view->screenHeight = height;
    view->clipLeft = -(width >> 1);
    view->clipRight = width >> 1;
    view->field_0x0 = 0;
    view->clipNear = 400;
    view->clipFar = 0x7fff;
    height = height * 62 / 100;
    view->clipMaxY = height * 80 / 100;
    view->clipMinY = -(height / 5);
}

/* Wrap the preview yaw each tick and increase the view depth once the menu animation exceeds 64400. */
void race_animate_preview_view(unsigned int viewAddr, int menuAnimationValue)
{
    unsigned int yawAddr;
    unsigned short nextYaw;
    unsigned int positionZAddr;
    unsigned int nextPositionZ;

    yawAddr = viewAddr + 174;
    nextYaw = (unsigned int)*(unsigned short *)(void *)yawAddr + 16 & 0x3fff;
    *(unsigned short *)(void *)yawAddr = nextYaw;
    if (menuAnimationValue < 64401) {
        nextPositionZ = menuAnimationValue > 64400;
    } else {
        positionZAddr = viewAddr + 168;
        nextPositionZ = *(unsigned int *)(void *)positionZAddr + 0x8000;
        *(unsigned int *)(void *)positionZAddr = nextPositionZ;
    }
}

unsigned long *enqueueTextureGlyphQuad(void *, unsigned long *, unsigned long);
void *findOrAllocateTextureGlyph(void *, int);

/* Draw two-byte glyph codes at a 12-pixel advance, optionally centering the whole string. */
void race_draw_double_byte_text(unsigned int ot, unsigned char *text, int x, int y, int alpha, unsigned int color, int center)
{
    unsigned int base = 0x02000000;
    int font = g_race_double_byte_font;
    int width = 0;
    unsigned char *glyphBytes;
    if (g_race_block_base)
        return;
    if (center) {
        unsigned char *scan;
        for (scan = text; *scan; scan += 2)
            width += 12;
        x -= width >> 1;
    }
    glyphBytes = text;
    for (;;) {
        int glyph;
        if (!*glyphBytes)
            break;
        glyph = findOrAllocateTextureGlyph(font, (glyphBytes[0] << 8) | glyphBytes[1]);
        if (glyph) {
            unsigned int tint = menu_interpolate_color(&base, &color, alpha, 128);
            unsigned short *glyphQuad = (unsigned short *)enqueueTextureGlyphQuad(glyph, ot, tint);
            glyphQuad[2] = x;
            glyphQuad[3] = y;
            glyphQuad[6] = x + 15;
            glyphQuad[7] = y;
            glyphQuad[10] = x;
            glyphQuad[11] = y + 31;
            glyphQuad[14] = x + 15;
            glyphQuad[15] = y + 31;
            glyphQuad[9] = (glyphQuad[9] & 0xff9f) | 0x20;
        }
        x += 12;
        glyphBytes += 2;
    }
    gpu_alloc_draw_mode(ot, 576);
}

int g_race_result_fade_base_color = 0x2000000;

char * g_race_results_rank_labels[10] = {
    RACE_TEXT(0x2e0, 0x2e6, 0x2cf), RACE_TEXT(0x2e4, 0x2ea, 0x2d3),
    RACE_TEXT(0x2e8, 0x2ee, 0x2d7), RACE_TEXT(0x2ec, 0x2f2, 0x2db),
    RACE_TEXT(0x2f0, 0x2f6, 0x2df), RACE_TEXT(0x2f4, 0x2fa, 0x2e3),
    RACE_TEXT(0x2f8, 0x2fe, 0x2e7), RACE_TEXT(0xdae, 0xdd1, 0xd79),
    RACE_TEXT(0xdb3, 0xdd6, 0xd7d), RACE_TEXT(0xdb8, 0xddb, 0xd81)
};

int g_race_results_rank_colors[10] = {
    0x1e8ca0, 0xb48264, 0x145a82, 0x787878, 0x787878,
    0x787878, 0x787878, 0x787878, 0x787878, 0x787878
};

int g_race_centered_panel_template[7] = {
    0xc0000, GT2_RACE_TIMING(0x10, 0xd), 0x604a2a, 0x412215, 0xb5b5b5, 0, 0
};

RaceTextBox g_race_centered_label_style = {
    { GT2_RACE_TIMING(0x100640, 0xd0640), GT2_RACE_TIMING(0x2d0020, 0x250020), GT2_RACE_TIMING(0x10020028, 0x10020021), 0x40 },
    &g_race_font_medium, 0xd7af91, 0xd7d7ff
};

int g_race_value_panel_template[7] = {
    0x160000, GT2_RACE_TIMING(0x10, 0xd), 0x21018b6, 0x2010115, 0x2b5b5b5, 0x2000000, 0
};

RaceTextBox g_race_value_label_style = {
    { GT2_RACE_TIMING(0x100640, 0xd0640), GT2_RACE_TIMING(0x2d0020, 0x250020), GT2_RACE_TIMING(0x10010028, 0x10010021), 0x61 },
    &g_race_font_medium, 0xb9b9b9, 0xd7d7ff
};

int g_race_value_panel_fade_color = 0x10101;

struct RaceNotice g_race_notice = {
    0x1a400b0, { RACE_TEXT(0x1813, 0x183f, 0x1562), RACE_TEXT(0x180d, 0x1839, 0x155c), RACE_TEXT(0x1810, 0x183c, 0x155f) },
    { 0x2c0a07a, 0x2c8c8c8, 0x2c00000, 0x2a08c78 }, 0x1000c, 0x10, &g_race_font_medium, 5
};
