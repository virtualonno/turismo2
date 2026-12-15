#include "gt2_config.h"
#include "race_menu_text.h"
#include "car_update_time_step.h"
#include "gt2_timing.h"
#include "gt2_units.h"
#include "arcade_tt_option_handler.h"
#include "race_late_hooks.h"
#include "race_mid_hooks.h"
#define RACE_FPS GT2_REFRESH_HZ

typedef struct { long vx, vy, vz; } Vec3;
extern Vec3 g_race_font_large, g_race_font_body;

struct RacePrizeState;
struct TailMenu;
struct RacePrizeState *g_race_result_state RACE_BSS = 0;
struct TailMenu *g_race_tail_menu RACE_BSS = 0;
int g_race_double_byte_font RACE_BSS = 0;
int g_race_message_auxiliary_state RACE_BSS = 0;
void *g_arcade_result_active_choices RACE_BSS = 0;
char g_arcade_tt_settings_opened RACE_BSS = 0;
unsigned int g_arcade_tt_transition_handle RACE_BSS = 0;
short g_arcade_tt_option_timer RACE_BSS = 0;
int g_license_prize_texture_buffer RACE_BSS = 0;

struct RaceTimer {
    int pad0;
    short pad4;
    short frames;
};

void cd_stream_prepare_buffer_read(int file, int sector, int size, int flags);

struct RaceRequest {
    unsigned char state;
    unsigned char issued;
};

void race_request_reset(struct RaceRequest *req)
{
    req->state = 0;
    req->issued = 0;
}

void race_request_issue(struct RaceRequest *req, int a, int b, int c)
{
    cd_stream_prepare_buffer_read(a, b, c, 0);
    req->issued = 1;
}

int cd_stream_cmd();
void cd_stream_reset();
int cd_stream_get_status(void);

struct StreamDriver;
struct StreamBusy { char pad[358]; unsigned char busy; };
extern struct StreamDriver g_cd_stream_state;

unsigned int race_request_poll_cd_stream(unsigned int requestAddr, unsigned int arg2, unsigned int arg3, unsigned int arg4)
{
    unsigned int result = 1;
    struct StreamCursor { char state, issued; } *req = (struct StreamCursor *)requestAddr;

    switch (req->issued) {
    case 1:
        cd_stream_reset();
        if (cd_stream_cmd(7))
            req->issued = 2;
        break;
    case 2:
        if (!((volatile struct StreamBusy *)&g_cd_stream_state)->busy) {
            if (cd_stream_get_status())
                req->issued = 1;
            else {
                result = 2;
                req->issued = 0;
                req->state = 0;
            }
        }
        break;
    case 0:
        result = 0;
        req->state = 0;
        break;
    }
    return result;
}

typedef struct {
    unsigned char pad_0x0;
    unsigned char field_0x1;
    unsigned char field_0x2;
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
void matrix_postmultiply_transform();
int SetupModelClipParameters();
int TestModelBoundsClip();
int render_visible_model_part();
int MultiplyRotationMatrices3x3();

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
    } *s = (struct Scratch *)0x1f800000;
    short modelMatrix[9];
    unsigned char *model, *entry;
    unsigned int a, b, shade, rgb, u, v;
    s->block = *(struct Block *)(8 + screenData);
    entry = (unsigned char *)drawInfo->modelData + 2152;
    a = drawInfo->field_0x1;
    b = drawInfo->field_0x2;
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
extern void matrix_rotate_local_y();
extern void matrix_rotate_local_x();
extern void matrix_rotate_local_z();
extern void matrix_translate_local();
extern void projection_set_bounds();
extern void camera_setup_render_target();
extern int compute_scaled_front_wheel_height_delta();
extern void initialize_four_wheel_transforms();
extern void render_vehicle_model_lod();
extern int drawArcadeRing();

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
        params.info.field_0x1 = 0;
        params.info.field_0x2 = 0;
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

void race_advance_strip_fade_timer(struct RaceTimer *timer)
{
    if (timer->frames != -1) {
        timer->frames++;
        if (timer->frames >= RACE_FPS / 5)
            timer->frames = RACE_FPS / 5;
    }
}

typedef struct {
    unsigned char pad_0x0[4];
    short width;
    short fadeFrames;
} RaceFadingStrip;
extern int g_race_result_fade_base_color;
unsigned int menu_interpolate_color();
unsigned long * gpu_alloc_draw_mode();

extern unsigned long *ot_alloc_12word_packet(unsigned long *ot);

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

void race_draw_fading_strip(RaceFadingStrip *timer, unsigned long *ot, int x, int y)
{
    if (timer->fadeFrames >= 0) {
        unsigned int fadedColor = menu_interpolate_color(&g_race_result_fade_base_color, timer, timer->fadeFrames, RACE_FPS / 5);
        race_draw_tiled_strip(ot, x, y, timer->width, fadedColor);
        gpu_alloc_draw_mode(ot, 549);
    }
}

#include "sound_driver.h"
#include <strings.h>
extern int g_race_centered_panel_template[7];
extern RaceTextBox g_race_centered_label_style;
int initTextSlot();

void race_init_centered_label_panel(void *state, int labelText)
{
    struct Panel {
        short field_0, field_2;
        int data[5];
        short field_18, field_1a;
    } *panel = state;

    initTextSlot(panel + 1, &g_race_centered_label_style, labelText);
    *panel = *(struct Panel *)&g_race_centered_panel_template;
    panel->field_0 = 256;
    panel->field_18 = -1;
}

void drawTextSlot();
int measureTextSlotWidth();
void menu_draw_transition_gauge();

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

extern int g_race_value_panel_template[7];
extern RaceTextBox g_race_value_label_style;

void race_init_value_panel(void *state, void *config)
{
    struct Panel {
        short width, height, style, field_6;
        int x, y;
        int pad[2];
        short field_18, field_1a;
    };
    struct Slot {
        int pad[5];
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
    p->panel.field_18 = -1;
    p->x = src->slot_x;
    p->y = src->slot_y;
    p->timer = -1;
}

extern void updateTextSlotTimer(void *);
extern void menu_advance_gauge_transition(void *);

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

extern int g_race_value_panel_fade_color;
extern int g_race_font_medium;
extern void applyFontStyle();
extern int drawSpacedText();
extern void drawTextWithFixedWidthDigitsRightAligned();
extern void drawNumericText();
extern int measureNumericText();
extern int format_lap_record_time();
extern int measureSpacedText();
void race_draw_value_panel(struct Panel { short width, height; int pad, color, a, b, c, d; char label[40]; int value, tint; short frame; unsigned short flags; } *p, unsigned int *ot, int x, int y, void *textContext)
{

    enum { PANEL_TINT_FRAMES = RACE_FPS * 16 / 60 };
    unsigned int *ctx = textContext;
    char buf[64];
    int frame = p->frame;
    int width;
    int scale;
    if (frame < -1)
        frame = ~frame;
    if (frame > 0) {
        ctx[4] = (unsigned int)ot;
        ctx[3] = (ctx[3] & ~0x600000) | 0x200000;
        ctx[5] = menu_interpolate_color(&p->tint, &g_race_value_panel_fade_color, PANEL_TINT_FRAMES - frame, PANEL_TINT_FRAMES);
        scale = 1;
        switch (p->flags & 3) {
        case 1:
            applyFontStyle(ctx, &g_race_font_medium);
            format_lap_record_time(buf, p->value);
            width = measureNumericText(ctx, buf, 6, 5, 0);
            drawNumericText(ctx, buf, x + p->width - 6 - width, y + 9, 6, 5, 0, 0);
            break;
        case 0:
            applyFontStyle(ctx, &g_race_font_body);
            width = measureSpacedText(ctx, p->value, scale);
            drawSpacedText(ctx, p->value, x + p->width - 6 - width, y + 13, scale);
            break;
        default:
            applyFontStyle(ctx, &g_race_font_medium);
            drawTextWithFixedWidthDigitsRightAligned(ctx, p->value, x + p->width - 6, y + 9, scale, -2, 0);
        }
    }
    drawTextSlot(p->label, ot, x + 6, y + 9, ctx);
    menu_draw_transition_gauge(p, ot + 1, x, y - (p->height >> 1));
    gpu_alloc_draw_mode(ot + 1, 544);
    if (p->flags & 4) {
        int color = p->color, a = p->a, c = p->c;
        p->color = 0x2c0c0c0;
        p->a = 0;
        p->c = 0;
        menu_draw_transition_gauge(p, ot + 1, x, y - (p->height >> 1));
        gpu_alloc_draw_mode(ot + 1, 576);
        p->color = color;
        p->a = a;
        p->c = c;
    }
}

extern struct RaceRecord g_race_text_table;
extern const char g_race_decimal_format[];
void applyFontStyle();
int format_lap_record_time();
int measureNumericText();
void drawNumericText();
int drawSpacedText();
int crt_sprintf_gtos_alias();
int drawTextWithFixedWidthDigits();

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
        strcpy(buf, (signed char *)&g_race_text_table);
        text->color = style->number;
        width = drawSpacedText(text, &g_race_text_table, rightX, baselineY, 1);
        crt_sprintf_gtos_alias(buf, g_race_decimal_format, item->value);
        drawTextWithFixedWidthDigits(text, buf, rightX + width + 6, baselineY, 1, style->height, 0);
    }
}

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

extern int g_race_hundredths_unit_text;
int measureTextWithFixedWidthDigits();
void drawTextWithFixedWidthDigitsRightAligned();
int drawNumericTextRightAligned();
void format_clamped_hundredths();
int crt_strcat();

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

void race_init_split_time_row(RaceSplitTimeRow *row, int rank, unsigned int entryAddr, RaceSplitRowColors *rowColors)
{
    row->rank = rank;
    row->entry = entryAddr;
    *(RaceSplitRowColors *)&row->colors = *rowColors;
}

typedef struct {
    unsigned char pad_0x0[16];
    unsigned int field_0x10;
    unsigned int field_0x14;
} RaceSplitTextContext;
int get_lap_record_split_time();

void race_draw_split_time_row(unsigned int row, unsigned int draw, RaceSplitTextContext *textContext, int x, int y, int fadeScale)
{
    struct ResultRow {
        short rank;
        unsigned int *entry;
        unsigned int colors[6];
    };
    char text[256];
    int column;
    unsigned int timeValue;
    struct Flags { unsigned int low:21, mode:2, high:9; };

    textContext->field_0x10 = draw;
    ((struct Flags *)&textContext->pad_0x0[12])->mode = 1;
    applyFontStyle(textContext, &g_race_font_medium);
    if (((struct ResultRow *)row)->rank > 0) {
        crt_sprintf_gtos_alias(text, g_race_decimal_format, ((struct ResultRow *)row)->rank);
        textContext->field_0x14 = menu_interpolate_color(&g_race_result_fade_base_color, &((struct ResultRow *)row)->colors[0], fadeScale, 128);
        drawTextWithFixedWidthDigitsRightAligned(textContext, text, x, y, 1, -2, 0);
    }
    x += 60;
    for (column = 0; ; column++) {
        if (column >= 5)
            return;
        timeValue = *((struct ResultRow *)row)->entry;
        if (column < 4)
            timeValue = get_lap_record_split_time(((struct ResultRow *)row)->entry, column);
        format_lap_record_time(text, timeValue);
        textContext->field_0x14 = menu_interpolate_color(&g_race_result_fade_base_color, &((struct ResultRow *)row)->colors[column + 1], fadeScale, 128);
        drawNumericTextRightAligned(textContext, text, x, y, 6, 5, 0, 0);
        x += 60;
    }
}

void race_init_preview_view(RacePreviewViewState *view, int width, int height)
{
    view->field_0xd4 = 1;
    view->field_0xd5 = 1;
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

void race_animate_preview_view(unsigned int viewAddr, int arg2)
{
    unsigned int yawAddr;
    unsigned short nextYaw;
    unsigned int positionZAddr;
    unsigned int nextPositionZ;

    yawAddr = viewAddr + 174;
    nextYaw = (unsigned int)*(unsigned short *)(void *)yawAddr + 16 & 0x3fff;
    *(unsigned short *)(void *)yawAddr = nextYaw;
    if (arg2 < 64401) {
        nextPositionZ = arg2 > 64400;
    } else {
        positionZAddr = viewAddr + 168;
        nextPositionZ = *(unsigned int *)(void *)positionZAddr + 0x8000;
        *(unsigned int *)(void *)positionZAddr = nextPositionZ;
    }
}

extern int g_race_double_byte_font;
extern unsigned char g_race_block_base;
int enqueueTextureGlyphQuad();
int findOrAllocateTextureGlyph();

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

extern struct RacePrizeState *g_race_result_state;
extern void *g_arcade_result_active_choices;
struct RaceChoice { char *text; signed char result, action; };
struct RaceColorChoice { unsigned int color; char *text; signed char enabled, action; };
extern RaceTextBox g_arcade_result_choice_label_style;
extern int g_arcade_result_choice_panel_template[7];
extern void initKeyText();
extern void startTextSlotReveal(void *, int);
extern void startTextSlotFadeOut(void *arg);
extern void showTextSlotImmediately(void *);

static int arcade_result_choice_handler(int action, void *itemArgs, int index)
{
    struct Item {
        int pad;
        unsigned long *ot;
        int unused;
        short x, y, value;
    };
    struct Label {
        int pad[3];
        unsigned short flags, unused;
        int field, color, rest[2];
        char value, tail[7];
    };
    struct Panel {
        int pad;
        short height, unused;
        int data[4];
        short timer, rest;
    };
    struct State {
        struct Label labels[8];
        struct Panel panels[8];
    } *state = (struct State *)g_race_result_state;
    struct Entry { int text; signed char result; } *entries;
    struct MenuSliderTextContext { int data[7]; char mode; } text;
    struct Label *label = &state->labels[index];
    struct Panel *panel = &state->panels[index];
    int result = 0;

    initKeyText(&text, 6);
    text.mode = 1;
    switch (action) {
    case 0:
        entries = g_arcade_result_active_choices;
        initTextSlot(label, &g_arcade_result_choice_label_style, entries[index].text);
        *panel = *(struct Panel *)&g_arcade_result_choice_panel_template[0];
        panel->timer = -1;
        break;
    case 1:
        startTextSlotReveal(label, -1);
        panel->timer = 0;
        break;
    case 2:
        startTextSlotFadeOut(label);
        panel->timer = ~panel->height;
        break;
    case 3:
        updateTextSlotTimer(label);
        menu_advance_gauge_transition(panel);
        break;
    case 4: {
        struct Item *item = itemArgs;
        int value = item->value;
        label->value = value;
        drawTextSlot(label, item->ot, item->x, item->y + 24, &text);
        menu_draw_transition_gauge(panel, item->ot + 1, item->x - 8, item->y - 2);
        gpu_alloc_draw_mode(item->ot + 1, 544);
        break;
    }
    case 5:
        label->color = 0x707070;
        label->flags &= ~8;
        break;
    case 6:
        label->color = 0x907040;
        label->flags |= 8;
        showTextSlotImmediately(label);
        break;
    case 7:
        label->color = 0x907040;
        label->flags |= 8;
        break;
    case 8:
        entries = g_arcade_result_active_choices;
        result = entries[index].result;
        break;
    }
    return result;
}

extern struct TailMenu *g_race_tail_menu;
struct TailMenu {
    unsigned char pad_00[424];
    unsigned int inputState;
    unsigned char pad_1ac[28];
    short *currentPage;
};
struct RacePrizeState {
    unsigned char pad_00[1100];
    char nameField;
    unsigned char pad_44d[139];
    char *licenseTitle;
    unsigned char pad_4dc[972];
    char field_8a8;
};
extern void call_cd_stream_play_track(int);

const char g_race_result_empty_text[] = "";
const char g_arcade_tt_empty_panel_suffix[] = "";
const char g_arcade_tt_choice_empty_text[] = "";

void arcade_result_begin_transition(int transitionMode)
{
    short *page = *(short **)((char *)g_race_tail_menu + 0x1c8);

    page[11] = transitionMode;
    page[10] = RACE_FPS / 3;
    race_init_message_buffer((unsigned int)g_race_result_state + 1768);
    call_cd_stream_play_track(8);
}

extern RacePage g_arcade_result_choice_page;
extern void push_page__9QuickMenuP12BaseMenuPage(struct TailMenu *, struct BaseMenuPage *);

unsigned int arcade_result_step_transition(void)
{
    struct TailMenu *menu = g_race_tail_menu;
    short *page = menu->currentPage;
    unsigned int action = 0;

    if (page[10] > 0 && --page[10] == 0) {
        if (page[11] == 1)
            action = 4;
        else {
            push_page__9QuickMenuP12BaseMenuPage(menu, &g_arcade_result_choice_page);
            action = 1;
        }
    }
    return action;
}

void arcade_result_draw_transition(void)
{
}

extern void call_cd_stream_stop(void);

void arcade_result_begin_stream_stop(void)
{
    short *page = *(short **)((char *)g_race_tail_menu + 0x1c8);

    page[10] = RACE_FPS / 3;
    call_cd_stream_stop();
}

typedef struct TailMenu TailMenu;
extern TailMenu *g_race_tail_menu;

unsigned int arcade_result_step_exit_delay(void)
{
    short *page = g_race_tail_menu->currentPage;

    return --page[10] < 0 ? 4 : 0;
}

void arcade_result_draw_exit_delay(void)
{
}

extern int g_arcade_tt_show_results;

void arcade_result_init_page(unsigned int resumePage)
{
    struct Icon { short kind, count; void *value; char flag, mode; };
    extern RacePageLabel g_arcade_result_rank_panel_config, g_arcade_result_first_time_panel_config, g_arcade_result_second_time_panel_config, g_arcade_result_mode0_first_value_panel_config, g_arcade_result_mode0_second_value_panel_config;
    extern struct RaceNotice g_race_result_slot_notice[];
    extern struct RaceChoice g_arcade_result_default_choices[], g_arcade_result_series_choices[], g_arcade_result_series_final_choices[], g_arcade_result_mode11_choices[];
    extern short g_arcade_result_choice_list[];
    extern char *g_arcade_result_rank_labels[];
    extern char g_arcade_series_result_title[], g_race_single_round_result_title[], g_arcade_single_race_value_format[], g_arcade_result_unranked_text[];
    extern void *g_race_preview_icon_data;
    extern int initMenuList(), initArcadeRingGeometry();
    extern void slot_menu_init(void *, void *, int);
    struct TailMenu *menu = g_race_tail_menu;
    short *page = menu->currentPage;
    char *text = g_arcade_series_result_title;
    int choiceCount;

    page[10] = RACE_FPS * 4 / 15;
    page[11] = -1;
    page[12] = 0;
    {
        unsigned char *base = &g_race_block_base;
#if GT2_EARLY_JP_ARCADE_LAYOUT
        short *race = (short *)(base + 0xc514);
        unsigned char *event = base + 0xbf7c;
#else
        unsigned char *event = base + 0xbf7c;
        short *race = (short *)(base + 0xc514);
#endif
        int mode;
        switch (mode = event[10]) {
        case 11:
#if GT2_US_ARCADE
            text += 2954;
#elif GT2_EARLY_JP_ARCADE_LAYOUT
            text += 2284;
#else
            text += 2932;
#endif
            choiceCount = 2;
            g_arcade_result_active_choices = g_arcade_result_mode11_choices;
            g_arcade_result_choice_page.title = text;
            break;
        case 2: {
            int last = race[0] + 1 >= race[1];
            if (last) {
                choiceCount = 3;
                g_arcade_result_active_choices = g_arcade_result_series_final_choices;
                g_arcade_result_choice_page.title = text;
            } else {
                choiceCount = 4;
                g_arcade_result_active_choices = g_arcade_result_series_choices;
                g_arcade_result_choice_page.title = text;
            }
            break;
        }
#if GT2_STANDARD_LAYOUT
        case 0:
            choiceCount = 4;
            g_arcade_result_active_choices = g_arcade_result_default_choices;
#if GT2_US_ARCADE
            g_arcade_result_choice_page.title = text - 2769;
#else
            g_arcade_result_choice_page.title = text - 2751;
#endif
            break;
#endif
        default:
            choiceCount = 4;
            g_arcade_result_active_choices = g_arcade_result_default_choices;
#if GT2_EARLY_JP_ARCADE_LAYOUT
            g_arcade_result_choice_page.title = text - 2727;
#else
            g_arcade_result_choice_page.title = g_race_single_round_result_title;
#endif
            break;
        }
    }
    if (!resumePage) {
        g_arcade_result_choice_list[0] = choiceCount;
        g_arcade_result_choice_list[2] = choiceCount;
        initMenuList(g_arcade_result_choice_list, arcade_result_choice_handler, 0);
    }
    slot_menu_init((char *)g_race_result_state + 1620, g_race_result_slot_notice, 0);
    {
        char *state = (char *)g_race_result_state;
        struct Icon *icon = (struct Icon *)(state + 544);
        icon->mode = 64;
        icon->flag = 1;
        icon->kind = 0x7fd7;
        *(short *)((char *)icon + 2) = 9;
        icon->value = g_race_preview_icon_data;
        initArcadeRingGeometry(state + 556, 0xa0000);
    }
    race_init_preview_view((void *)((char *)g_race_result_state + 868), 200, 200);
    {
        unsigned char *base = &g_race_block_base;
        unsigned char *event = base + 0xbf7c;
        ((void (*)())race_init_centered_label_panel)((char *)g_race_result_state + 1088, event + 32, (char *)menu + 532);
        {
            char *state = (char *)g_race_result_state;
            *(short *)(state + 1112) = 0;
            startTextSlotReveal(state + 1116, -1);
        }
        if (!event[10]) {
            unsigned short *values = (unsigned short *)(base + 184);
            crt_sprintf_gtos_alias((char *)g_race_result_state + 1556, g_arcade_single_race_value_format, values[34]);
            g_arcade_result_mode0_first_value_panel_config.suffix = (char *)g_race_result_state + 1556;
            race_init_value_panel((char *)g_race_result_state + 1396, &g_arcade_result_mode0_first_value_panel_config);
            crt_sprintf_gtos_alias((char *)g_race_result_state + 1588, g_arcade_single_race_value_format, values[35]);
            g_arcade_result_mode0_second_value_panel_config.suffix = (char *)g_race_result_state + 1588;
            race_init_value_panel((char *)g_race_result_state + 1476, &g_arcade_result_mode0_second_value_panel_config);
        } else {
            unsigned char *result = base + 0xc5a8;
            int index;
            g_arcade_result_rank_panel_config.suffix = g_arcade_result_unranked_text;
            g_arcade_result_first_time_panel_config.suffix = *(char **)(result + 248);
            g_arcade_result_second_time_panel_config.suffix = *(char **)(result + 208);
            index = *(short *)result;
            if (index > 0) g_arcade_result_rank_panel_config.suffix = g_arcade_result_rank_labels[index - 1];
            race_init_value_panel((char *)g_race_result_state + 1156, &g_arcade_result_rank_panel_config);
            race_init_value_panel((char *)g_race_result_state + 1236, &g_arcade_result_first_time_panel_config);
            race_init_value_panel((char *)g_race_result_state + 1316, &g_arcade_result_second_time_panel_config);
        }
    }
}

extern short g_arcade_result_choice_list[26];
extern RacePage g_race_champion_next_page[];
extern RacePage g_race_shared_message_page;
extern void startMenuListOpen(void *), startMenuListClose(void *), set_sound_mode(int), slot_menu_open(void *);
extern int handleMenuListInput(void *, void *), slot_menu_update(void *, void *);

unsigned int arcade_result_update_page(unsigned int active)
{
    int result = 0, close = 0;
    TailMenu *menu = g_race_tail_menu;
    short *page = menu->currentPage;
    void *input = (char *)menu + 424;
    struct Event { char pad[10]; unsigned char mode; } *event;
    unsigned char *base;
    int reset;
    int singleRace, choice, mode;
    char *headerPanel;
    struct Panel {
        short pad[2], value, gap[9], timer, reserved;
        char label[48];
        short offset;
    } *panel1, *panel2, *panel3, *panel4, *panel5, *panel6, *panel7, *panel8, *panel9, *panel10;

    base = &g_race_block_base;
    event = (struct Event *)(base + 0xbf7c);
    singleRace = event->mode == 0;
    if (page[10] > 0 && --page[10] == 0) {
        startMenuListOpen(g_arcade_result_choice_list);
        reset = -1;
        g_arcade_result_choice_list[14] = reset;
        page[11] = 0;
        if (singleRace) {
            panel1 = (struct Panel *)((char *)g_race_result_state + 1396);
            panel1->timer = 0;
            startTextSlotReveal(panel1->label, reset);
            panel1->offset = 0;
            panel2 = (struct Panel *)((char *)g_race_result_state + 1476);
            panel2->timer = 0;
            startTextSlotReveal(panel2->label, -1);
            panel2->offset = 0;
        } else {
            panel3 = (struct Panel *)((char *)g_race_result_state + 1156);
            panel3->timer = 0;
            startTextSlotReveal(panel3->label, -1);
            panel3->offset = 0;
            panel4 = (struct Panel *)((char *)g_race_result_state + 1236);
            panel4->timer = 0;
            startTextSlotReveal(panel4->label, -1);
            panel4->offset = 0;
            panel5 = (struct Panel *)((char *)g_race_result_state + 1316);
            panel5->timer = 0;
            startTextSlotReveal(panel5->label, -1);
            panel5->offset = 0;
        }
    }
    headerPanel = (char *)g_race_result_state + 1088;
    menu_advance_gauge_transition(headerPanel);
    updateTextSlotTimer(headerPanel + 28);
    if (singleRace) {
        race_update_value_panel((char *)g_race_result_state + 1396);
        race_update_value_panel((char *)g_race_result_state + 1476);
    } else {
        race_update_value_panel((char *)g_race_result_state + 1156);
        race_update_value_panel((char *)g_race_result_state + 1236);
        race_update_value_panel((char *)g_race_result_state + 1316);
    }
    race_animate_preview_view((unsigned)g_race_result_state + 868, *(int *)((char *)menu + 564));
    if (!active)
        input = 0;
    if (page[12] == 1) {
        handleMenuListInput(g_arcade_result_choice_list, 0);
        choice = slot_menu_update((char *)g_race_result_state + 1620, input);
        switch (choice) {
        case -3:
        case -2:
            break;
        case 0:
            set_sound_mode(3);
            close = 1;
            ((char *)menu)[124] = 2;
            push_page__9QuickMenuP12BaseMenuPage(menu, (struct BaseMenuPage *)g_race_champion_next_page);
            result = 1;
            break;
        case -1:
            set_sound_mode(2);
            page[12] = 0;
            break;
        default:
            set_sound_mode(1);
            page[12] = 0;
            break;
        }
    } else {
        slot_menu_update((char *)g_race_result_state + 1620, 0);
        choice = handleMenuListInput(g_arcade_result_choice_list, input);
        switch (choice) {
        case -2:
            break;
        case -3:
            set_sound_mode(6);
            break;
        case -4:
        case -1:
            set_sound_mode(0);
            break;
        default:
            mode = ((signed char *)g_arcade_result_active_choices)[choice * 8 + 5];
            {
                unsigned char *settings = &g_race_block_base;
                    struct Event *current = (struct Event *)(settings + 0xbf7c);
                if (current->mode == 2 && mode == 2) {
                    set_sound_mode(1);
                    slot_menu_open((char *)g_race_result_state + 1620);
                    {
                        int open = 1;
                        ((char *)g_race_result_state)[1745] = open;
                        page[12] = open;
                    }
                } else {
                    close = 1;
                    set_sound_mode(3);
                    if (mode == -2) {
                        push_page__9QuickMenuP12BaseMenuPage(menu, &g_race_shared_message_page);
                        result = 1;
                    } else {
                        int selected = ((signed char *)g_arcade_result_active_choices)[choice * 8 + 5];
                        ((char *)menu)[124] = selected;
                        push_page__9QuickMenuP12BaseMenuPage(menu, (struct BaseMenuPage *)g_race_champion_next_page);
                        result = 1;
                    }
                }
            }
        }
    }
    if (close) {
        startMenuListClose(g_arcade_result_choice_list);
        headerPanel = (char *)g_race_result_state + 1088;
        *(short *)(headerPanel + 24) = ~*(short *)(headerPanel + 4);
        startTextSlotFadeOut(headerPanel + 28);
        if (singleRace) {
            panel6 = (struct Panel *)((char *)g_race_result_state + 1396);
            panel6->timer = ~panel6->value;
            startTextSlotFadeOut(panel6->label);
            panel6->offset = ~(RACE_FPS * 16 / 60);
            panel7 = (struct Panel *)((char *)g_race_result_state + 1476);
            panel7->timer = ~panel7->value;
            startTextSlotFadeOut(panel7->label);
            panel7->offset = ~(RACE_FPS * 16 / 60);
        } else {
            panel8 = (struct Panel *)((char *)g_race_result_state + 1156);
            panel8->timer = ~panel8->value;
            startTextSlotFadeOut(panel8->label);
            panel8->offset = ~(RACE_FPS * 16 / 60);
            panel9 = (struct Panel *)((char *)g_race_result_state + 1236);
            panel9->timer = ~panel9->value;
            startTextSlotFadeOut(panel9->label);
            panel9->offset = ~(RACE_FPS * 16 / 60);
            panel10 = (struct Panel *)((char *)g_race_result_state + 1316);
            panel10->timer = ~panel10->value;
            startTextSlotFadeOut(panel10->label);
            panel10->offset = ~(RACE_FPS * 16 / 60);
        }
        page[11] = -1;
    }
    return result;
}

extern void slot_menu_draw(void *, unsigned long *, void *);
extern void draw_ui_list(void *, unsigned long *);
extern void ot_layer_set_clip();

void arcade_result_draw_page(unsigned long **ctx)
{
    struct Event { unsigned char pad[10], mode; };
    unsigned long *ot = ctx[2];
    char *state = (char *)g_race_tail_menu;
    short *page = *(short **)(state + 456);
    unsigned char *base;
    struct Event *event;
    char *text = state + 532;
    short rect[4];
    char *alternate = text;

    slot_menu_draw((char *)g_race_result_state + 1620, ot, text);
    race_draw_centered_label_panel((char *)g_race_result_state + 1088, ot, 176, 104, (int)text);
    base = &g_race_block_base;
    event = (struct Event *)(base + 0xbf7c);
    if (!event->mode) {
        race_draw_value_panel((void *)((char *)g_race_result_state + 1396), (unsigned int *)(ot + 1), 32, 390, text);
        race_draw_value_panel((void *)((char *)g_race_result_state + 1476), (unsigned int *)(ot + 1), 208, 390, text);
    } else {
        race_draw_value_panel((void *)((char *)g_race_result_state + 1156), (unsigned int *)(ot + 1), 48, 390, alternate);
        race_draw_value_panel((void *)((char *)g_race_result_state + 1236), (unsigned int *)(ot + 1), 168, 390, alternate);
        race_draw_value_panel((void *)((char *)g_race_result_state + 1316), (unsigned int *)(ot + 1), 168, 418, alternate);
    }
    draw_ui_list(g_arcade_result_choice_list, ot);
    if (page[11] >= 0)
        race_draw_model_preview((char *)g_race_result_state + 544, state + 192, state + 208, (char *)g_race_result_state + 868, 0);
    rect[0] = 124;
    rect[1] = 160;
    rect[2] = 200;
    rect[3] = 200;
    ot_layer_set_clip(state + 192, rect);
    ot_layer_set_clip(state + 208, rect);
}

void arcade_tt_prepare(int first_race)
{
    struct RaceFlags { char pad[6]; signed char retry; };
    unsigned char *base = &g_race_block_base;
    struct RaceFlags *flags = (struct RaceFlags *)(0xbcc4 + base);

    *(unsigned char *)&g_arcade_tt_show_results = first_race;
    flags->retry = 0;
}

unsigned int arcade_tt_should_retry(void)
{
    struct RaceFlags { char pad[6]; signed char retry; };
    unsigned char *base = &g_race_block_base;
    struct RaceFlags *flags = (struct RaceFlags *)(0xbcc4 + base);

    return flags->retry != 0;
}

extern unsigned int g_arcade_tt_transition_handle;

void arcade_tt_begin_transition(int transitionMode)
{
    short *page = *(short **)((char *)g_race_tail_menu + 0x1c8);
    unsigned int handle;

    page[11] = transitionMode;
    page[10] = GT2_REFRESH_HZ / 3;
    handle = race_bind_settings_menu_workspace((unsigned int)g_race_result_state + 2920);
    g_arcade_tt_transition_handle = handle;
    race_init_message_buffer(handle);
    race_init_secondary_message_buffer(handle);
}

extern RacePage g_arcade_tt_name_entry_page, g_arcade_tt_split_results_page, g_arcade_tt_choice_page;
unsigned int arcade_tt_step_transition(void)
{
    struct LapResult {
        char finish_place, best_lap_updated;
    };
    short *page = g_race_tail_menu->currentPage;
    unsigned int result = 0;

    if (page[10] > 0 && --page[10] == 0) {
        if (page[11] == 1) {
            result = 4;
        } else {
            if (*(char *)&g_arcade_tt_show_results) {
                unsigned char *base;
                struct LapResult *lap;
                int offset = 0xc508;
                int updated;

                call_cd_stream_play_track(8);
                *(int *)g_race_result_state = 1;
                base = &g_race_block_base;
                lap = (struct LapResult *)(base + offset);
                updated = lap->best_lap_updated;
                updated ^= 1;
                if (!updated)
                    push_page__9QuickMenuP12BaseMenuPage(g_race_tail_menu, &g_arcade_tt_name_entry_page);
                else
                    push_page__9QuickMenuP12BaseMenuPage(g_race_tail_menu, &g_arcade_tt_split_results_page);
            } else {
                call_cd_stream_play_track(8);
                push_page__9QuickMenuP12BaseMenuPage(g_race_tail_menu, &g_arcade_tt_choice_page);
            }
            result = 1;
        }
    }
    return result;
}

void arcade_tt_draw_transition(void)
{
}

void arcade_tt_begin_stream_stop(void)
{
    short *page = *(short **)((char *)g_race_tail_menu + 0x1c8);

    page[10] = RACE_FPS / 3;
    call_cd_stream_stop();
}

unsigned int arcade_tt_step_exit_delay(void)
{
    short *page = g_race_tail_menu->currentPage;

    return --page[10] < 0 ? 4 : 0;
}

void arcade_tt_draw_exit_delay(void)
{
}

int drawTransitionScreenDetail();

extern unsigned int initMenuChoiceList(unsigned int, void *);
extern RaceNameInput g_arcade_tt_name_field_config[];

void arcade_tt_init_name_entry(void)
{
    struct NameField {
        char pad[30];
        short length;
        short scale;
        char *text;
    };
    short *page = *(short **)((char *)g_race_tail_menu + 0x1c8);
    struct NameField *state;
    char *base;

    page[10] = RACE_FPS * 2 / 5;
    initMenuChoiceList((unsigned int)g_race_result_state + 1100, g_arcade_tt_name_field_config);
    state = (struct NameField *)((char *)g_race_result_state + 1100);
    base = (char *)&g_race_block_base;
    state->text = base + 0x7c8f;
    state->length = 11;
    state->scale = 256;
}

extern void openTextEntryKeyboard(void *);
extern void closeTextEntryKeyboard(void *);
extern int handleMenuChoiceListInput(void *, unsigned int *);
extern void set_sound_mode(int index);
extern void *get_current_course_record(void);
extern int crt_strlen(const char *);

unsigned int arcade_tt_update_name_entry(void)
{
    struct NameField {
        char pad[28];
        short cursor, length, scale;
        char *text;
    };
    struct Entry {
        char pad[20];
        int value;
        char name[12];
    };
    short *page = g_race_tail_menu->currentPage;
    unsigned int *input = &g_race_tail_menu->inputState;
    unsigned int result = 0;
    struct NameField *state;
    char *base;
    char *record;
    struct Entry *entry;

    if (page[10] > 0 && --page[10] == 0) {
        openTextEntryKeyboard(&g_race_result_state->nameField);
        state = (struct NameField *)(1100 + (char *)g_race_result_state);
        state->cursor = crt_strlen(state->text);
    }
    switch (handleMenuChoiceListInput(&g_race_result_state->nameField, input)) {
    case -2:
        break;
    case -1:
        set_sound_mode(0);
        break;
    case 0:
        set_sound_mode(3);
        entry = get_current_course_record();
        base = (char *)&g_race_block_base;
        strcpy(entry->name, (signed char *)base + 0x7c8f);
        entry = get_current_course_record();
        record = base + 0xbf7c;
        entry->value = *(int *)(record + 92);
        strcpy(record + 1340, (signed char *)record + 236);
        closeTextEntryKeyboard(&g_race_result_state->nameField);
        push_page__9QuickMenuP12BaseMenuPage(g_race_tail_menu, &g_arcade_tt_split_results_page);
        result = 1;
        break;
    }
    return result;
}

unsigned int arcade_tt_draw_name_entry(unsigned int drawContext, unsigned int arg2, unsigned int arg3)
{
    unsigned int entry1;
    unsigned int drawLayer;
    unsigned int nameFieldAddr;
    unsigned int drawResult;

    drawLayer = *(unsigned int *)(void *)(8 + drawContext);
    nameFieldAddr = *(unsigned int *)&g_race_result_state + 1100;
    drawResult = drawTransitionScreenDetail(nameFieldAddr, drawLayer, arg3, entry1);
    return drawResult;
}

static unsigned int arcade_tt_split_row_handler(unsigned int event, struct InputStream *eventArgs, unsigned int selection, unsigned int unused)
{
    struct PanelState {
        char pad0[20];
        short duration;
        char pad16[14];
        short elapsed;
        short visibility;
    };
    struct DrawArgs {
        struct PanelState *state;
        unsigned int draw;
        char pad8[6];
        short y;
        short scale;
    };
    struct MenuSliderTextContext {
        int font[3];
        unsigned int flags;
        void *draw;
        unsigned int color;
        int field_18;
        unsigned char mode;
    } text, *p;
    extern void initKeyText();
    struct DrawArgs *args = (struct DrawArgs *)eventArgs;
    unsigned int draw = args->draw;
    struct PanelState *state = args->state;
    int y = args->y + 8;
    unsigned int result = 0;

    initKeyText(&text, 6);
    p = &text;
    p->mode = 1;
    switch (event) {
    case 4: {
        int visibility = state->visibility;
        unsigned int visible = visibility >= 0;
        visible |= visibility < -1;

        if (visible) {
            int fade = (state->elapsed * 128) / state->duration;
            int color = (args->scale * fade) >> 7;
            unsigned int rowOffset = selection * 32;
            rowOffset += 316;
            race_draw_split_time_row((unsigned int)((char *)g_race_result_state + rowOffset),
                          draw, (RaceSplitTextContext *)p, 34, y, color);
        }
        break;
    }
    case 8:
        result = 1;
        break;
    }

    return result;
}

#include "arcade_tt_option_types.h"
extern int g_arcade_tt_fade_base_color;
extern char *g_arcade_tt_option_labels[];
extern short g_arcade_tt_option_timer;
void initKeyText();
int drawSpacedTextCentered();
extern void *menu_alloc_clip(void *, unsigned int);
int gpu_alloc_flat_polyline5();

static void arcade_tt_find_best_split_times(unsigned *best)
{
    struct Results {
        int pad;
        short count, pad6;
        unsigned char entries[10][20];
        unsigned char current[20];
    };
    unsigned char *base = &g_race_block_base;
    struct Results *results = (struct Results *)(0xc5a8 + base);
    int i, splitIndex;
    unsigned splitTime;
    unsigned *bestSplit;
    unsigned unsetTime = -1;

    for (i = 3; i >= 0; i--)
        best[i] = unsetTime;

    i = 0;
    while (1) {
        splitIndex = 0;
        if (i >= results->count) break;
        while (1) {
            if (splitIndex >= 4) break;
            splitTime = get_lap_record_split_time(results->entries[i], splitIndex);
            if (splitTime < best[splitIndex])
                best[splitIndex] = splitTime;
            splitIndex++;
        }
        i++;
    }
    bestSplit = best;
    while (1) {
        if (splitIndex >= 4) break;
        splitTime = get_lap_record_split_time(results->current, splitIndex);
        if (splitTime < *bestSplit)
            *bestSplit = splitTime;
        bestSplit++;
        splitIndex++;
    }
}

static void arcade_tt_set_split_row_colors(int *colors, int highlightTotal, void *resultEntry, unsigned *bestSplits)
{
    int splitIndex;
    colors[0] = 0x214465a;
    colors[5] = 0x25a5a5a;
    if (highlightTotal)
        colors[5] = 0x2013060;
    for (splitIndex = 0; splitIndex < 4; splitIndex++) {
        colors[splitIndex + 1] = 0x25a5a5a;
        if (bestSplits[splitIndex] >= get_lap_record_split_time(resultEntry, splitIndex))
            colors[splitIndex + 1] = 0x2013060;
    }
}

extern short g_arcade_tt_split_list[];
struct SizedRaceLabel {
    unsigned int layout, flags;
    char *label;
    unsigned int color;
    const char *suffix;
    unsigned int background;
    int index;
    short width, height;
};
extern struct SizedRaceLabel g_arcade_tt_record_car_panel_config[], g_arcade_tt_record_name_panel_config[];
extern RacePageLabel g_arcade_tt_player_panel_config[], g_arcade_tt_record_panel_config[];
extern char g_arcade_tt_record_detail_labels[];
extern struct RacePanel { int data[6]; short index, pad; } g_arcade_tt_split_panel_template;
extern struct RaceFooter { int data[4]; short pad, index; } g_arcade_tt_footer_template;
extern int initMenuList();

void arcade_tt_init_split_results(void)
{
    struct Results {
        short pad, total, count, selected;
        char rows[10][20], player[20];
    };
    unsigned bestSplits[4];
    int colors[6], ctx[8];
    unsigned char *base = &g_race_block_base;
    struct Results *results = (struct Results *)(base + 0xc5a8);
    int selected = results->selected;
    int i, firstRankIndex, width;
    void *row;
    ((void (*)())race_init_centered_label_panel)((char *)g_race_result_state + 4, base + 0xbf9c, (char *)g_race_tail_menu + 532);
    *(short *)((char *)g_race_result_state + 28) = 0;
    startTextSlotReveal((char *)g_race_result_state + 32, -1);
    arcade_tt_find_best_split_times(bestSplits);
    {
        char *panel = (char *)g_race_result_state;
        int count = results->count;
        *(short *)(panel + 312) = count;
    }
    firstRankIndex = results->total - results->count;
    for (i = 0;; i++) {
        int rank;
        if (i >= *(short *)((char *)g_race_result_state + 312))
            break;
        rank = firstRankIndex + i;
        row = results->rows[i];
        arcade_tt_set_split_row_colors(colors, rank == selected, row, bestSplits);
        race_init_split_time_row((void *)((char *)g_race_result_state + 316 + i * 32), rank + 1, (unsigned)row, (void *)colors);
    }
    arcade_tt_set_split_row_colors(colors, 1, results->player, bestSplits);
    race_init_split_time_row((void *)((char *)g_race_result_state + 636), selected + 1, (unsigned)results->player, (void *)colors);
    *(struct RacePanel *)((char *)g_race_result_state + 668) = g_arcade_tt_split_panel_template;
    *(short *)((char *)g_race_result_state + 692) = -1;
    race_init_value_panel((char *)g_race_result_state + 696, g_arcade_tt_player_panel_config);
    for (i = 4; i >= 0; i--)
        colors[i] = 0x025a5a5a;
    colors[5] = 0x02011660;
    {
        void *panel = (char *)g_race_result_state + 776;
        race_init_split_time_row(panel, -1, (unsigned)get_current_course_record(), (void *)colors);
    }
    *(struct RacePanel *)((char *)g_race_result_state + 808) = g_arcade_tt_split_panel_template;
    *(short *)((char *)g_race_result_state + 832) = -1;
    race_init_value_panel((char *)g_race_result_state + 836, g_arcade_tt_record_panel_config);
    applyFontStyle(ctx, &g_race_font_medium);
    i = measureSpacedText(ctx, g_arcade_tt_record_detail_labels, 1);
    width = measureSpacedText(ctx, g_arcade_tt_record_detail_labels + 11, 1);
    if (i < width)
        i = width;
    g_arcade_tt_record_car_panel_config->width = i + 4;
    g_arcade_tt_record_name_panel_config->width = i + 4;
    *(short *)((char *)g_race_result_state + 916) = i + 32;
    race_init_value_panel((char *)g_race_result_state + 920, g_arcade_tt_record_car_panel_config);
    race_init_value_panel((char *)g_race_result_state + 1000, g_arcade_tt_record_name_panel_config);
    {
        int count = *(short *)((char *)g_race_result_state + 312);
        g_arcade_tt_split_list[0] = count;
    }
    initMenuList(g_arcade_tt_split_list, arcade_tt_split_row_handler, 0);
    *(struct RaceFooter *)((char *)g_race_result_state + 1080) = g_arcade_tt_footer_template;
    ((struct RaceFooter *)((char *)g_race_result_state + 1080))->index = -1;
    ((short *)g_race_tail_menu->currentPage)[10] = RACE_FPS * 2 / 5;
}

extern void startMenuListOpen(void *);
extern void startMenuListClose(void *);
extern int handleMenuListInput(void *, void *);
extern void menu_clamp_selection(void *, int, int);
extern void menu_advance_rect_transition(void *);

unsigned int arcade_tt_update_split_results(unsigned int flags)
{
    enum { panel_offset = GT2_EXIT_DELAY_FRAMES };
    short *page = g_race_tail_menu->currentPage;
    unsigned *input = (unsigned *)((char *)g_race_tail_menu + 424);
    int result = 0;
    char *p, *footer, *base;
    struct Panel {
        short pad[2], value, gap[9], timer, reserved;
        char label[48];
        short offset;
    } *panel2, *panel3, *panel4, *panel5, *panel6, *panel7,
      *panel8, *panel9, *panel10, *panel11, *panel12;
    int accept, cancel;

    if (page[10] > 0) {
        switch (--page[10]) {
        case 0:
            startMenuListOpen(g_arcade_tt_split_list);
            break;
        case 8:
            base = (char *)g_race_result_state;
            *(short *)(base + 692) = 0;
            *(short *)(base + 832) = 0;
            break;
        case 12:
            panel2 = (struct Panel *)((char *)g_race_result_state + 696);
            panel2->timer = 0;
            startTextSlotReveal(panel2->label, -1);
            panel2->offset = 0;
            panel3 = (struct Panel *)((char *)g_race_result_state + 836);
            panel3->timer = 0;
            startTextSlotReveal(panel3->label, -1);
            panel3->offset = 0;
            panel4 = (struct Panel *)((char *)g_race_result_state + 920);
            panel4->timer = 0;
            startTextSlotReveal(panel4->label, -1);
            panel4->offset = 0;
            panel5 = (struct Panel *)((char *)g_race_result_state + 1000);
            panel5->timer = 0;
            startTextSlotReveal(panel5->label, -1);
            panel5->offset = 0;
            *(short *)((char *)g_race_result_state + 1098) = 0;
            break;
        }
    }
    handleMenuListInput(g_arcade_tt_split_list, input);
    menu_clamp_selection(g_arcade_tt_split_list, 3, *(short *)((char *)g_race_result_state + 312) - 3);
    menu_advance_rect_transition((char *)g_race_result_state + 1080);
    menu_advance_gauge_transition((char *)g_race_result_state + 668);
    race_update_value_panel((char *)g_race_result_state + 696);
    menu_advance_gauge_transition((char *)g_race_result_state + 808);
    race_update_value_panel((char *)g_race_result_state + 836);
    race_update_value_panel((char *)g_race_result_state + 920);
    race_update_value_panel((char *)g_race_result_state + 1000);
    p = (char *)g_race_result_state;
    menu_advance_gauge_transition(p + 4);
    updateTextSlotTimer(p + 32);

    if (!page[10] && (flags & 1)) {
        accept = (input[1] & 0xa00) != 0;
        cancel = (input[1] & 0x500) != 0;
        if (accept | cancel) {
            if (cancel) {
                if (*(int *)g_race_result_state) {
                    set_sound_mode(0);
                    return result;
                }
                set_sound_mode(4);
            } else if (accept) {
                set_sound_mode(3);
            }
            panel6 = (struct Panel *)((char *)g_race_result_state + 4);
            panel6->timer = ~panel6->value;
            startTextSlotFadeOut(panel6->label);
            startMenuListClose(g_arcade_tt_split_list);
            panel7 = (struct Panel *)((char *)g_race_result_state + 668);
            panel7->timer = ~panel7->value;
            panel8 = (struct Panel *)((char *)g_race_result_state + 696);
            panel8->timer = ~panel8->value;
            startTextSlotFadeOut(panel8->label);
            panel8->offset = panel_offset;
            panel9 = (struct Panel *)((char *)g_race_result_state + 808);
            panel9->timer = ~panel9->value;
            panel10 = (struct Panel *)((char *)g_race_result_state + 836);
            panel10->timer = ~panel10->value;
            startTextSlotFadeOut(panel10->label);
            panel10->offset = panel_offset;
            panel11 = (struct Panel *)((char *)g_race_result_state + 920);
            panel11->timer = ~panel11->value;
            startTextSlotFadeOut(panel11->label);
            panel11->offset = panel_offset;
            panel12 = (struct Panel *)((char *)g_race_result_state + 1000);
            panel12->timer = ~panel12->value;
            startTextSlotFadeOut(panel12->label);
            panel12->offset = panel_offset;
            footer = (char *)g_race_result_state + 1080;
            *(short *)(footer + 18) = ~*(short *)(footer + 16);
            if (*(int *)g_race_result_state) {
                push_page__9QuickMenuP12BaseMenuPage(g_race_tail_menu, &g_arcade_tt_choice_page);
                result = 1;
            } else {
                result = 2;
            }
        }
    }
    return result;
}

extern int g_arcade_tt_split_heading_color, g_arcade_tt_record_detail_color;
extern char g_arcade_tt_split_heading_format[], g_arcade_tt_final_column_heading[];
extern int drawSpacedTextRightAligned();
extern int menu_draw_centered_transition_rect();
extern int menu_get_gauge_transition_level();

void arcade_tt_draw_split_results(unsigned int drawContext)
{
    struct MenuSliderTextContext {
        int font[3];
        unsigned int flags;
        unsigned int draw;
        unsigned int color;
        int pad;
        unsigned char mode;
    } text, *p1, *p2;
    char speedText[64];
    char headingText[64];
    struct PanelState {
        char pad0[20];
        short duration;
        char pad16[14];
        short elapsed;
        short visibility;
    };
    struct Panel {
        char pad[24];
        short timer;
    };
    struct Entry {
        unsigned int time;
        char pad4[12];
        unsigned short speed;
        char pad12[6];
        char name[12];
    };
#if GT2_US_ARCADE
    enum { SPEED_LABEL_OFFSET = 768 };
#elif GT2_EARLY_JP_ARCADE_LAYOUT
    enum { SPEED_LABEL_OFFSET = 744 };
#else
    enum { SPEED_LABEL_OFFSET = 762 };
#endif
    unsigned int draw = *(unsigned int *)(drawContext + 8);
    struct PanelState *panel_state;
    struct Panel *panel;
    char *state;
    int i, x;

    initKeyText(&text, 6);
    p1 = &text;
    p1->mode = 1;
    race_draw_centered_label_panel((char *)g_race_result_state + 4, draw, 176, 94, p1);
    panel_state = (struct PanelState *)g_arcade_tt_split_list;
    draw_ui_list(panel_state, (unsigned long *)(draw + 8));
    if (panel_state->visibility >= 0) {
        int fade = (panel_state->elapsed << 7) / panel_state->duration;
        p1->draw = draw;
        p1->flags = (p1->flags & ~0x600000) | 0x200000;
        p1->color = menu_interpolate_color(&g_arcade_tt_fade_base_color, &g_arcade_tt_split_heading_color, fade, 128);
        applyFontStyle(p1, &g_race_font_medium);
        drawSpacedTextRightAligned(p1, &g_race_text_table, 42, 136, 1);
        x = 74;
        for (i = 0; i < 4; i++, x += 60) {
            crt_sprintf_gtos_alias(headingText, g_arcade_tt_split_heading_format, i + 1);
            drawSpacedTextCentered(&text, headingText, x, 136, 1);
        }
        drawSpacedTextCentered(&text, g_arcade_tt_final_column_heading, x, 136, 1);
    }
    menu_draw_transition_gauge((char *)g_race_result_state + 668, draw, 0, 304);
    gpu_alloc_draw_mode(draw, 544);
    state = (char *)g_race_result_state;
    panel = (struct Panel *)(state + 668);
    {
        int timer = panel->timer;
        unsigned int visible = timer >= 0;
        visible |= timer < -1;
        if (visible) {
            char *unit;
            unsigned char *result;
            char *row = state + 636;
            race_draw_split_time_row((unsigned int)row, draw, (RaceSplitTextContext *)&text, 34, 320, menu_get_gauge_transition_level(panel));
            result = &g_race_block_base;
            result += 0xc5a8;
            format_clamped_hundredths(speedText, *(unsigned short *)(result + 224));
            unit = (char *)&g_race_hundredths_unit_text;
            crt_strcat(speedText, unit);
            if (~*(unsigned int *)(result + 208)) {
                drawTextWithFixedWidthDigitsRightAligned(&text, speedText, 336, 300, 1, -3, 0);
                drawSpacedTextRightAligned(&text, unit + SPEED_LABEL_OFFSET, 264, 300, 1);
            }
        }
    }
    p2 = &text;
    race_draw_value_panel((void *)((char *)g_race_result_state + 696), (unsigned int *)draw, 20, 290, p2);
    menu_draw_centered_transition_rect((char *)g_race_result_state + 1080, draw);
    menu_draw_transition_gauge((char *)g_race_result_state + 808, draw, 0, 364);
    gpu_alloc_draw_mode(draw, 544);
    state = (char *)g_race_result_state;
    panel = (struct Panel *)(state + 808);
    {
        int timer = panel->timer;
        unsigned int visible = timer >= 0;
        visible |= timer < -1;
        if (visible) {
            char *unit;
            struct Entry *entry;
            char *row = state + 776;
            race_draw_split_time_row((unsigned int)row, draw, (RaceSplitTextContext *)p2, 34, 380, menu_get_gauge_transition_level(panel));
            entry = (struct Entry *)get_current_course_record();
            format_clamped_hundredths(speedText, entry->speed);
            unit = (char *)&g_race_hundredths_unit_text;
            crt_strcat(speedText, unit);
            entry = (struct Entry *)get_current_course_record();
            if (~entry->time) {
                unsigned char *car_name;
                unsigned int color;
                short *rect;
                drawTextWithFixedWidthDigitsRightAligned(p2, speedText, 336, 360, 1, -3, 0);
                drawSpacedTextRightAligned(p2, unit + SPEED_LABEL_OFFSET, 264, 360, 1);
                car_name = &g_race_block_base;
                car_name += 0xc4b8;
                color = menu_interpolate_color(&g_arcade_tt_fade_base_color, &g_arcade_tt_record_detail_color, menu_get_gauge_transition_level((char *)g_race_result_state + 808), 128);
                p2->color = color;
                drawSpacedText(p2, car_name, *(short *)((char *)g_race_result_state + 916) + 6, 404, 1);
                rect = (short *)menu_alloc_clip((void *)draw, color);
                rect[0] = *(short *)((char *)g_race_result_state + 916);
                rect[1] = 392;
                rect[2] = 4;
                rect[3] = 6;
                entry = (struct Entry *)get_current_course_record();
                drawSpacedText(p2, entry->name, *(short *)((char *)g_race_result_state + 916) + 6, 426, 1);
                rect = (short *)menu_alloc_clip((void *)draw, color);
                rect[0] = *(short *)((char *)g_race_result_state + 916);
                rect[1] = 414;
                rect[2] = 4;
                rect[3] = 6;
                gpu_alloc_draw_mode(draw, 544);
                race_draw_value_panel((void *)((char *)g_race_result_state + 920), (unsigned int *)draw, 20, 396, p2);
                race_draw_value_panel((void *)((char *)g_race_result_state + 1000), (unsigned int *)draw, 20, 418, p2);
            }
        }
    }
    race_draw_value_panel((void *)((char *)g_race_result_state + 836), (unsigned int *)draw, 20, 350, &text);
}

extern RaceTextBox g_arcade_tt_choice_label_style;
extern int g_arcade_tt_choice_panel_template[7];
extern struct RaceColorChoice g_arcade_tt_choices[];
static int arcade_tt_choice_handler(int action, void *itemArgs, int index)
{
    int maxLabelWidth, i;
    struct Entry { int pad, text; signed char result; };
    struct Item {
        int pad;
        unsigned long *ot;
        int unused;
        short x, y, value;
    };

    unsigned long *ot;
    int x, y;
    struct Label {
        int pad[3];
        unsigned short flags, unused;
        int field, color, rest[2];
        char value, tail[7];
    };
    struct Panel {
        short width, pad;
        short height, unused;
        int data[4];
        short timer, rest;
    };
    struct State {
        char pad[1832];
        struct Label labels[16];
        struct Panel panels[16];
    } *state = (struct State *)g_race_result_state;
    struct MenuSliderTextContext { int data[7]; char mode, pad[3]; } text, *p;
    struct Label *label = &state->labels[index];
    struct Panel *panel = &state->panels[index];

    int result;
    result = maxLabelWidth = 0;
    ot = ((struct Item *)itemArgs)->ot;
    x = ((struct Item *)itemArgs)->x;
    y = ((struct Item *)itemArgs)->y;
    initKeyText(&text, 6);
    p = &text;
    p->mode = 1;
    applyFontStyle(p, &g_race_font_body);
    switch (action) {
    case 0: {
        struct Entry *entries;
        i = 0;
        entries = (struct Entry *)g_arcade_tt_choices;
        for (; i < 9; i++, entries++) {
            int labelWidth = measureSpacedText(&text, entries->text, 2);
            if (maxLabelWidth < labelWidth) maxLabelWidth = labelWidth;
        }
        initTextSlot(label, &g_arcade_tt_choice_label_style, ((struct Entry *)g_arcade_tt_choices)[index].text);
        *panel = *(struct Panel *)&g_arcade_tt_choice_panel_template;
        panel->width = maxLabelWidth + 16;
        panel->timer = -1;
        break;
    }
    case 1:
        startTextSlotReveal(label, -1);
        panel->timer = 0;
        break;
    case 2:
        startTextSlotFadeOut(label);
        panel->timer = ~panel->height;
        break;
    case 3:
        updateTextSlotTimer(label);
        menu_advance_gauge_transition(panel);
        break;
    case 4: {
        int value = ((struct Item *)itemArgs)->value;
        label->value = value;
        drawTextSlot(label, ot, x, y + 24, &text);
        menu_draw_transition_gauge(panel, ot + 1, x - 8, y - 2);
        gpu_alloc_draw_mode(ot + 1, 544);
        break;
    }
    case 5:
        label->color = 0x707070;
        label->flags &= ~8;
        break;
    case 6:
        label->color = 0x907040;
        label->flags |= 8;
        showTextSlotImmediately(label);
        break;
    case 7:
        label->color = 0x907040;
        label->flags |= 8;
        break;
    case 8: {
        struct Entry *entry = (struct Entry *)g_arcade_tt_choices;
        result = entry[index].result;
        break;
    }
    }
    return result;
}

#if GT2_LOCALE_EU
unsigned int arcade_tt_option_handler(int event, ArcadeTimeTrialOptionArgs *args, int index)
#else
static unsigned int arcade_tt_option_handler(int event, ArcadeTimeTrialOptionArgs *args, int index)
#endif
{
    struct MenuSliderTextContext { unsigned pad[3], flags, list, color, rest[2]; } text, *p;
    unsigned base, highlight, fill, gray;
    int top;
    int x = args->field_0xc;
    short *item = (short *)args->field_0x0;
    int y = args->field_0xe;
    unsigned list = args->field_0x4;
    int result = 0;
    int scale, phase;
    unsigned color;
    ArcadeTimeTrialOptionRect *rect;
    ArcadeTimeTrialOptionOutline *poly;

    initKeyText(&text, 6);
    p = &text;
    p->list = list;
    p->flags = (p->flags & ~0x600000) | 0x200000;
    applyFontStyle(p, &g_race_font_medium);
    top = y + 8;
    switch (event) {
    case 1: case 2: break;
    case 8:
        result = 1;
        break;
    case 4: {
        int visible = ((unsigned)~item[19] >> 31) | (item[19] < -1);
        if (visible) {
            scale = (item[18] << 7) / item[10];
            if (scale <= 0) break;
            base = 0x323c50;
            highlight = 0x2a2a2a2;
            gray = 0x646464;
            if (item[19] >= 0)
                x += (128 - scale) >> 1;
            fill = menu_interpolate_color(&g_arcade_tt_fade_base_color, &base, scale, 512);
            color = menu_interpolate_color(&g_arcade_tt_fade_base_color, &base, scale, 256);
            phase = g_arcade_tt_option_timer;
            if (phase > GT2_FADE_FRAMES) phase = GT2_FADE_FRAMES;
            if (index == item[3]) {
                fill = menu_interpolate_color(&g_arcade_tt_fade_base_color, &base, scale, 128);
                color = menu_interpolate_color(&highlight, &fill, phase, GT2_FADE_FRAMES);
            }
            p->color = menu_interpolate_color(&g_arcade_tt_fade_base_color, &gray, scale, 128);
            drawSpacedTextCentered(p, ((unsigned *)g_arcade_tt_option_labels)[index], x + 40, top + 20, 1);
            rect = (void *)menu_alloc_clip(list, color);
            rect->field_0x0 = x + 2;
            rect->field_0x2 = top + 2;
            rect->field_0x4 = 77;
            rect->field_0x6 = 21;
            poly = (void *)gpu_alloc_flat_polyline5(list, fill);
            poly->field_0x4 = poly->field_0x10 = poly->field_0x14 = x;
            poly->field_0x8 = poly->field_0xc = x + 80;
            poly->field_0x6 = poly->field_0xa = poly->field_0x16 = top;
            poly->field_0xe = poly->field_0x12 = top + 24;
            gpu_alloc_draw_mode(list, 544);
            rect = (void *)menu_alloc_clip(list, 0x2000000);
            rect->field_0x0 = x;
            rect->field_0x2 = top;
            rect->field_0x4 = 80;
            rect->field_0x6 = 24;
            gpu_alloc_draw_mode(list, 512);
        }
        break;
    }
    }
    return result;
}

extern char g_arcade_tt_settings_opened;
extern unsigned char g_arcade_tt_choice_4_enabled;
extern short g_arcade_tt_choice_list[], g_arcade_tt_option_list[];
extern void *g_race_preview_icon_data;
extern int initArcadeRingGeometry();

void arcade_tt_init_choice_page(unsigned int resumePage, unsigned int arg2)
{
    struct Icon { short kind, count; void *value; char flag, mode; };
    struct TailMenu *menu = g_race_tail_menu;
    short *page = menu->currentPage;
    unsigned char *base, *data, *settings;
    int validSelection, type, index;
    short *entryCount;
    char *state;
    struct Icon *icon;
    *(int *)g_race_result_state = 0;
    page[10] = RACE_FPS * 4 / 15;
    page[11] = -1;
    page[12] = 0;
    if (!resumePage) {
        g_arcade_tt_settings_opened = 0;
        initMenuList(g_arcade_tt_choice_list, arcade_tt_choice_handler, 0);
    }
    initMenuList(g_arcade_tt_option_list, arcade_tt_option_handler, 0);
    validSelection = 1;
    base = &g_race_block_base;
    data = base + 0xbf7c;
    type = *(short *)(data + 1410);
    index = *(short *)(data + 1412);
    entryCount = (short *)(base + 31900);
    switch (type) {
    case 0: entryCount = (short *)(base + 15476); break;
    case 1: break;
    default: validSelection = 0; goto done;
    }
    if ((index < 0) | (index >= *entryCount))
        validSelection = 0;
done:
    g_arcade_tt_choices[2].enabled = validSelection;
    g_arcade_tt_choices[0].enabled = !g_arcade_tt_settings_opened;
    g_arcade_tt_choices[6].enabled = !g_arcade_tt_settings_opened;
    g_arcade_tt_choices[4].enabled = g_arcade_tt_choice_4_enabled;
    settings = &g_race_block_base;
    {
        char *options = (char *)settings + 0xbcc4;
        if (options[6])
            g_arcade_tt_choices[4].enabled = 0;
    }
    {
        char *panel = (char *)g_race_result_state;
        icon = (struct Icon *)(panel + 1220);
        {
            int mode = 64;
            icon->mode = mode;
        }
        icon->flag = 1;
        *(short *)(panel + 1220) = 0x7fd7;
        *(short *)((char *)icon + 2) = 9;
        icon->value = g_race_preview_icon_data;
        initArcadeRingGeometry(panel + 1232, 0x80000);
    }
    race_init_preview_view((void *)((char *)g_race_result_state + 1544), 200, 200);
    ((void (*)())race_init_centered_label_panel)((char *)g_race_result_state + 1764, settings + 0xbf9c, (char *)menu + 532);
    state = (char *)g_race_result_state;
    *(short *)(state + 1788) = 0;
    startTextSlotReveal(state + 1792, -1);
}

extern unsigned char g_race_type_selection;
extern struct RacePage g_race_settings_menu_page;
extern RacePage g_race_shared_message_page, g_race_time_trial_message_page, g_race_transition_message_page, g_arcade_tt_exit_page;

int arcade_tt_update_choice_page(int active)
{
    struct TailMenu *menu = g_race_tail_menu;
    short *page = menu->currentPage;
    char *input = (char *)menu + 424;
    int result = 0;
    char *state;
    int choice;

    if (page[10] > 0 && --page[10] == 0) {
        startMenuListOpen(g_arcade_tt_choice_list);
        ((short *)g_arcade_tt_choice_list)[14] = -1;
        page[11] = 0;
    }
    state = (char *)g_race_result_state;
    menu_advance_gauge_transition(state + 1764);
    updateTextSlotTimer(state + 1792);
    race_animate_preview_view((unsigned int)g_race_result_state + 1544, *(int *)((char *)menu + 564));
    if (!active)
        input = 0;
    if (page[12] == 1) {
        if (++g_arcade_tt_option_timer > RACE_FPS * 3 / 4)
            g_arcade_tt_option_timer = 0;
        handleMenuListInput(g_arcade_tt_choice_list, 0);
        choice = handleMenuListInput(g_arcade_tt_option_list, input);
        switch (choice) {
        case -2: break;
        case -3:
            set_sound_mode(5);
            break;
        case -1:
            set_sound_mode(2);
            page[12] = 0;
            startMenuListClose(g_arcade_tt_option_list);
            break;
        default:
            g_race_type_selection = choice;
            set_sound_mode(1);
            page[12] = 0;
            startMenuListClose(g_arcade_tt_option_list);
            break;
        }
    } else {
        handleMenuListInput(g_arcade_tt_option_list, 0);
        choice = handleMenuListInput(g_arcade_tt_choice_list, input);
        switch (choice) {
        case -2: break;
        case -3:
            set_sound_mode(6);
            break;
        case -4:
        case -1:
            set_sound_mode(0);
            break;
        default: {
            int close = 1;
            char action = g_arcade_tt_choices[choice].action;
            switch (action) {
            case -7: {
                unsigned char *base = &g_race_block_base;
                g_arcade_tt_option_timer = 0;
                set_sound_mode(1);
                page[12] = 1;
                {
                    short *list = (short *)g_arcade_tt_option_list;
                    list[3] = base[181];
                    startMenuListOpen(list);
                }
                close = 0;
                break;
            }
            case -5:
                g_arcade_tt_settings_opened = 1;
                push_page__9QuickMenuP12BaseMenuPage(g_race_tail_menu, &g_race_settings_menu_page);
                result = 1;
                break;
            case -4:
                push_page__9QuickMenuP12BaseMenuPage(g_race_tail_menu, &g_arcade_tt_split_results_page);
                result = 1;
                break;
            case -2:
                push_page__9QuickMenuP12BaseMenuPage(menu, &g_race_shared_message_page);
                result = 1;
                race_init_message_buffer(g_arcade_tt_transition_handle);
                break;
            case -6:
                push_page__9QuickMenuP12BaseMenuPage(menu, &g_race_time_trial_message_page);
                result = 1;
                race_init_secondary_message_buffer(g_arcade_tt_transition_handle);
                break;
            case -3:
                push_page__9QuickMenuP12BaseMenuPage(menu, &g_race_transition_message_page);
                result = 1;
                break;
            default:
                ((char *)menu)[124] = action;
                push_page__9QuickMenuP12BaseMenuPage(menu, &g_arcade_tt_exit_page);
                result = 1;
                break;
            }
            if (close) {
                short *panel;
                char *race_state;
                set_sound_mode(3);
                race_state = (char *)g_race_result_state;
                panel = (short *)(race_state + 1764);
                panel[12] = ~panel[2];
                startTextSlotFadeOut(race_state + 1792);
                startMenuListClose(g_arcade_tt_choice_list);
                page[11] = -1;
            }
            break;
        }
        }
    }
    return result;
}

extern int ot_alloc_sprite();
extern unsigned long *gpu_alloc_draw_mode(unsigned long *ot, int mode);
void arcade_tt_draw_choice_page(unsigned long **ctx)
{
    struct Sprite { short x, y; unsigned char u, v; short clut, w, h; } *sprite;
    unsigned long *ot = ctx[2];
    char *state = (char *)g_race_tail_menu;
    short *page = *(short **)(state + 456);
    short *menu;
    char *draw;
    unsigned long *layer;
    short rect[4];
    int shade;

    draw_ui_list(g_arcade_tt_option_list, ot);
    race_draw_centered_label_panel((char *)g_race_result_state + 1764, ot, 176, 94, (int)(state + 532));
    menu = (short *)g_arcade_tt_choice_list;
    draw_ui_list(menu, ot);
    draw = state;
    if (page[11] >= 0) {
        char *other = state + 208;
        state += 192;
        race_draw_model_preview((char *)g_race_result_state + 1220, state, other, (char *)g_race_result_state + 1544, 0);
    }
    rect[0] = 138;
    rect[1] = 240;
    rect[2] = 200;
    rect[3] = 200;
    state = draw + 192;
    ot_layer_set_clip(state, rect);
    shade = (menu[18] << 7) / menu[10];
    layer = ot + 2;
    sprite = (struct Sprite *)ot_alloc_sprite(layer, shade | shade << 8 | shade << 16 | 0x2000000);
    sprite->x = 148;
    sprite->y = 108;
    sprite->clut = 16412;
    sprite->u = 0;
    sprite->v = 1;
    sprite->w = 188;
    sprite->h = 200;
    gpu_alloc_draw_mode(layer, 55);
}

#include "race_game_state.h"
#include "packed_table.h"
#include <memory.h>
struct StrideTable {
    char *base;
    unsigned short stride;
};

struct TableDirectory {
    char header[6];
    unsigned short selector;
    struct StrideTable tables[1];
};

#include "packed_table_directory.h"

#include "car.h"

extern struct PackedTableDirectory *g_license_test_table_directory;
extern struct TableDirectory *override_table_directory;
extern int table_directory_mode;
extern unsigned char g_five_character_decode_table[];
extern struct CarSetup g_race_options;

struct CarSpec *packed_directory_find_row_by_name(struct PackedTableDirectory *group, const char *name);
signed char *packed_directory_get_name_entry(struct PackedTableDirectory *group, int row);
char *stride_table_get_row(struct StrideTable *table, int index);
void *resolve_packed_event_row(int model);
void build_packed_car_record(void *source, int *paint);
void buildCarSettingsFromRecord(int *paint, unsigned char *dst);
void copy_string_to_second_16byte_field(struct RaceSessionConfig *config, signed char *text);
void set_session_course_by_name(struct RaceSessionConfig *config, signed char *text);

#include <strings.h>

extern const char *g_license_test_prefixes[6];
extern int crt_strcmp(const char *, const char *);

static int gtmenu_prefix_index(const char *name)
{
    char prefix[16];
    int i, result = 0;

    strcpy(prefix, name);
    prefix[3] = 0;
    for (i = 0; i < 6; i++) {
        if (crt_strcmp(g_license_test_prefixes[i], prefix) == 0)
            result = i;
    }
    return result;
}

struct RaceSessionConfig *race_configure_license_test_session(const char *testKey)
{
    struct RaceGameState *state = &g_game_state;
    struct PackedTableDirectory *group = g_license_test_table_directory;
    struct RaceSessionConfig *config = &state->config;
    struct CarSpec *spec = packed_directory_find_row_by_name(group, testKey);
    struct RaceSessionCar *car;
    struct StrideTable *table;
    unsigned int model;
    int interval, dispatch;
    int testNumber, color, wheel;
    char *modelRow;

    memset(config, 0, sizeof(*config));
    config->seed = state->seed;
    config->frame_interval = interval = 2;
    config->mode_dispatch = dispatch = 1;
    config->race_type = 3;
    config->has_countdown = spec->setup.no_countdown == 0;
    config->field_0e = 0;
    copy_string_to_second_16byte_field(config, packed_directory_get_name_entry(group, spec->name_row));
    set_session_course_by_name(config, packed_directory_get_name_entry(group, spec->maker_row));
    strcpy(config->car_name, (char *)packed_directory_get_name_entry(group, spec->label_row));
    config->car_maker = gtmenu_prefix_index(testKey);
    testNumber = (testKey[3] - '0') * 10 - '0';
    testNumber += testKey[4];
    config->car_number = testNumber;
    config->field_0f = spec->setup.field_01;
    config->field_57c = -1;
    config->garage_slot_a = -1;
    config->garage_slot_b = -1;
    config->field_5a = dispatch;
    config->field_586 = 0;
    config->flags = (config->flags | dispatch) & ~6;
    config->field_580 = 0;
    table = table_directory_mode == interval ? &override_table_directory->tables[1] : &group->tables[1];
    model = spec->model;
    color = model >> 26;
    model &= 0x3ffffff;
    modelRow = stride_table_get_row(table, model - 1);
    car = &config->car;
    memset(car, 0, sizeof(*car));
    car->body = *(int *)modelRow;
    car->color = g_five_character_decode_table[color];
    car->active = 1;
    car->field_8d = 0;
    build_packed_car_record(resolve_packed_event_row(model), car->paint);
    car->field_8e = 3;
    car->field_8f = 0;
    wheel = car->wheel;
    if (wheel > 0)
        car->body = ((int *)table_lookup_row(5, wheel))[2];
    g_race_options = spec->setup;
    {
        struct RaceGameState *game = &g_game_state;
        buildCarSettingsFromRecord(config->car.paint, &game->carSettings);
    }
    return config;
}

const char g_license_test_format_s[] = "LIS%02d";
const char g_license_test_format_ia[] = "LIA%02d";
const char g_license_test_format_ib[] = "LIB%02d";
const char g_license_test_format_ic[] = "LIC%02d";
const char g_license_test_format_a[] = "LJA%02d";
const char g_license_test_format_b[] = "LJB%02d";

const char g_license_prefix_s[] = "LIS";
const char g_license_prefix_ia[] = "LIA";
const char g_license_prefix_ib[] = "LIB";
const char g_license_prefix_ic[] = "LIC";
const char g_license_prefix_a[] = "LJA";
const char g_license_prefix_b[] = "LJB";
const char g_license_empty_panel_suffix[] = "";
extern const char *g_license_test_key_formats[6];
extern struct CarSpec *packed_directory_find_row_by_name(struct PackedTableDirectory *, const char *);
extern signed char *packed_directory_get_name_entry(struct PackedTableDirectory *group, int row);

void race_load_license_test_info(void *dest, unsigned int licenseGroup, int testNumber)
{
    struct RaceEntry {
        short type;
        int values[3];
        char name[32];
        char label[32];
    } *out = dest;
    char buffer[16];
    char *key = buffer;
    struct PackedTableDirectory *group;
    unsigned short *row;
    unsigned char *testSetup;

    crt_sprintf_gtos_alias(key, g_license_test_key_formats[licenseGroup], testNumber);
    group = g_license_test_table_directory;
    row = (unsigned short *)packed_directory_find_row_by_name(group, key);
    testSetup = (unsigned char *)row + 68;
    out->type = testSetup[0];
    out->values[0] = race_decode_record_time_ms(testSetup, 1);
    out->values[1] = race_decode_record_time_ms(testSetup, 2);
    out->values[2] = race_decode_record_time_ms(testSetup, 3);
    strcpy(out->label, packed_directory_get_name_entry(group, row[0]));
    strcpy(out->name, packed_directory_get_name_entry(group, row[1]));
}

extern int g_license_fade_base_color;
extern int g_license_test_number_color;
extern char g_license_test_number_format_s[];
extern char g_license_test_number_format_ia[];
extern char g_license_test_number_format_ib[];
extern char g_license_test_number_format_ic[];
extern char g_license_test_number_format_a[];
extern char g_license_test_number_format_b[];
extern char *g_license_test_number_formats[6];
extern void menu_draw_fading_horizontal_arrow();

void race_draw_license_test_number(unsigned long *draw, int x, int y, int licenseGroup, int testIndex, int fade, int arrows)
{
    char buf[64];
    struct MenuSliderTextContext {
        int font[3];
        unsigned int flags;
        unsigned long *draw;
        unsigned int color;
        int pad;
        char enabled;
    } text, *p = &text;
    int arrow[2];
    int width;

    initKeyText(p, 6);
    p->enabled = 1;
    text.flags = (text.flags & ~0x600000) | 0x200000;
    applyFontStyle(p, &g_race_font_large);
    text.draw = draw;
    text.color = menu_interpolate_color(&g_license_fade_base_color, &g_license_test_number_color, fade, 128);
    crt_sprintf_gtos_alias(buf, g_license_test_number_formats[licenseGroup], testIndex + 1);
    width = drawTextWithFixedWidthDigits(p, buf, x, y, 2, 1, 4);
    if (arrows >= 0) {
        menu_draw_fading_horizontal_arrow(arrow, draw, x + width + 5, y - 22, 6, 10, arrows);
        menu_draw_fading_horizontal_arrow(arrow, draw, x - 4, y - 22, -6, 10, arrows);
    }
    gpu_alloc_draw_mode(draw, 544);
}

extern struct RaceEntries g_race_context;
extern void cache_texture_glyph_4bpp();
extern void glyph_rasterize_4bpp();
extern void resetTextureGlyphCache(void *);
extern int texture_loader_rasterize_glyph_codes(void *, const unsigned char *);

void race_prepare_license_test_text(unsigned int group, int testIndex)
{
    struct Page {
        char pad[1240];
        unsigned char *main;
        unsigned char *lines[8];
        short count;
    };
    struct Record {
        unsigned short main;
        short count;
        unsigned short lines[8];
    };
    unsigned long offset = 0xca397;
    unsigned char *textBank = (unsigned char *)(((unsigned long)&g_race_context + offset) & ~3);
    struct Bank { char pad[8]; struct Record records[1][10]; };
    char *font;
    int i;
    int count;
    ((struct Page *)g_race_result_state)->main = textBank + ((struct Bank *)textBank)->records[group][testIndex].main;
    count = ((struct Bank *)textBank)->records[group][testIndex].count;
    ((struct Page *)g_race_result_state)->count = count;
    font = (char *)g_race_double_byte_font;
    if (!g_race_block_base) {
        *(void (**)())(font + 0x9824) = cache_texture_glyph_4bpp;
        resetTextureGlyphCache(font);
        texture_loader_rasterize_glyph_codes(font, ((struct Page *)g_race_result_state)->main);
        i = 0;
        while (1) {
            unsigned char *line;
            if (i >= ((struct Page *)g_race_result_state)->count) break;
            line = textBank + ((struct Bank *)textBank)->records[group][testIndex].lines[i];
            ((struct Page *)g_race_result_state)->lines[i] = line;
            texture_loader_rasterize_glyph_codes(font, line);
            i++;
        }
        *(void (**)())(font + 0x9824) = glyph_rasterize_4bpp;
    }
#if GT2_STANDARD_LAYOUT
    else {
        int j = 0;
        while (1) {
            unsigned char *line;
            if (j >= ((struct Page *)g_race_result_state)->count) break;
            line = textBank + ((struct Bank *)textBank)->records[group][testIndex].lines[j];
            ((struct Page *)g_race_result_state)->lines[j] = line;
            j++;
        }
    }
#endif
}

extern int g_license_instruction_color;

void race_draw_license_title_glyphs(unsigned int drawLayer, unsigned int glyphX, unsigned int glyphY, unsigned int fadeScale)
{
    unsigned int font;
    unsigned int textCursor;
    unsigned int glyphCode;
    unsigned int glyph;
    unsigned int tint;
    unsigned int quadAddr;
    unsigned int texturePageAddr;
    unsigned int texturePage;
    unsigned short left;
    unsigned short top;
    unsigned short right;
    unsigned short bottom;

    font = *(unsigned int *)&g_race_double_byte_font;
    if (*(unsigned char *)&g_race_block_base != 0) {
        return;
    }
    textCursor = *(unsigned int *)(1240 + (char *)*(void **)&g_race_result_state);
    for (;;) {
        if (*(unsigned char *)(void *)textCursor == 0) {
            return;
        }
        glyphCode = (unsigned int)*(unsigned char *)(void *)textCursor << 8 | (unsigned int)*(unsigned char *)(void *)(textCursor + 1);
        glyph = findOrAllocateTextureGlyph(font, glyphCode);
        if (glyph != 0) {
            tint = menu_interpolate_color(&g_license_fade_base_color, &g_license_instruction_color, fadeScale, 128);
            quadAddr = enqueueTextureGlyphQuad(glyph, drawLayer, tint);
            texturePageAddr = quadAddr + 18;
            texturePage = *(unsigned short *)(void *)texturePageAddr;
            left = glyphX;
            *(unsigned short *)(void *)(quadAddr + 4) = left;
            top = glyphY;
            *(unsigned short *)(void *)(quadAddr + 6) = top;
            right = glyphX + 15;
            *(unsigned short *)(void *)(quadAddr + 12) = right;
            *(unsigned short *)(void *)(quadAddr + 14) = top;
            *(unsigned short *)(void *)(quadAddr + 20) = left;
            bottom = glyphY + 24;
            *(unsigned short *)(void *)(quadAddr + 22) = bottom;
            *(unsigned short *)(void *)(quadAddr + 28) = right;
            *(unsigned short *)(void *)(quadAddr + 30) = bottom;
            *(unsigned short *)(void *)texturePageAddr = (texturePage & 0xff9f) | 32;
        }
        glyphX += 12;
        textCursor += 2;
    }
}

#if GT2_STANDARD_LAYOUT
void race_draw_license_title_text(void *draw, int x, int y, int shade)
{
    struct MenuSliderTextContext {
        int font[3];
        unsigned int flags;
        void *draw;
        unsigned char r, g, b, pad;
        int field_18;
        unsigned char mode;
    } text, *p;

    if (!g_race_block_base)
        return;

    initKeyText(&text, 6);
    p = &text;
    p->mode = 1;
    p->draw = draw;
    applyFontStyle(p, &g_race_font_medium);
    p->r = shade;
    p->g = shade;
    p->b = shade;
    drawSpacedText(p, g_race_result_state->licenseTitle, x, y, 1);
}
#endif

static void race_draw_license_body_glyph(unsigned int drawLayer, unsigned int tint, unsigned int glyphX, unsigned int glyphY, unsigned int glyph)
{
    unsigned int glyphHandle;
    unsigned int quadAddr;
    unsigned int texturePageAddr;
    unsigned int texturePage;
    unsigned short top;
    unsigned short left;
    unsigned short right;
    unsigned short bottom;

    glyphHandle = glyph;
    quadAddr = enqueueTextureGlyphQuad(glyphHandle, drawLayer, tint, glyphY);
    texturePageAddr = quadAddr + 18;
    texturePage = *(unsigned short *)(void *)texturePageAddr;
    top = glyphY;
    *(unsigned short *)(void *)(6 + quadAddr) = top;
    *(unsigned short *)(void *)(quadAddr + 14) = top;
    left = glyphX;
    *(unsigned short *)(void *)(quadAddr + 4) = left;
    right = glyphX + 15;
    *(unsigned short *)(void *)(quadAddr + 12) = right;
    *(unsigned short *)(void *)(quadAddr + 20) = left;
    bottom = glyphY + 15;
    *(unsigned short *)(void *)(quadAddr + 22) = bottom;
    *(unsigned short *)(void *)(quadAddr + 28) = right;
    *(unsigned short *)(void *)(quadAddr + 30) = bottom;
    *(unsigned short *)(void *)texturePageAddr = texturePage & 0xff9f | 32;
}

extern int g_license_target_time_color;
int menu_draw_gradient_box();

extern int g_license_instruction_rule_color;
void race_draw_license_instruction_glyphs(void *draw, int left, int y, int shade)
{
    struct Lines { char pad[1244]; unsigned char *label[8]; short count; };
    unsigned int font = (unsigned int)g_race_double_byte_font;
    int i;
    int x = left;

    if (g_race_block_base)
        return;
    i = 0;
    for (;;) {
        struct Lines *lines = (struct Lines *)g_race_result_state;
        unsigned char *p;
        short *rect;
        if (i >= lines->count)
            return;
        left = x;
        p = lines->label[i];
        for (;;) {
            unsigned int glyph;
            if (!*p) break;
            glyph = findOrAllocateTextureGlyph(font, (p[0] << 8) | p[1]);
            if (glyph) {
                race_draw_license_body_glyph((unsigned int)draw, menu_interpolate_color(&g_license_fade_base_color, &g_license_instruction_color, (shade * 3072) >> 12, 128), left, y, glyph);
                race_draw_license_body_glyph((unsigned int)draw, menu_interpolate_color(&g_license_fade_base_color, &g_license_instruction_color, shade >> 2, 128), left, y - 1, glyph);
                race_draw_license_body_glyph((unsigned int)draw, menu_interpolate_color(&g_license_fade_base_color, &g_license_instruction_color, shade >> 2, 128), left, y + 1, glyph);
            }
            left += 12;
            p += 2;
        }
        rect = (short *)menu_alloc_clip(draw, menu_interpolate_color(&g_license_fade_base_color, &g_license_instruction_rule_color, shade, 384));
        rect[0] = x;
        rect[1] = y + 16;
        rect[2] = 324;
        rect[3] = 1;
        gpu_alloc_draw_mode(draw, 32);
        y += 22;
        i++;
    }
}

#if GT2_STANDARD_LAYOUT
void race_draw_license_instruction_text(void *draw, int x, int y, int shade)
{
    struct MenuSliderTextContext {
        int font[3];
        unsigned flags;
        void *draw;
        union { unsigned color; unsigned char rgb[4]; } ink;
        int pad;
        unsigned char mode;
    } text, *p;
    struct Lines { char pad[1244]; char *label[8]; short count; };
    int i;
    short left = x;

    if (!g_race_block_base)
        return;
    initKeyText(&text, 6);
    p = &text;
    p->mode = 1;
    p->flags = (p->flags & ~0x600000) | 0x200000;
    p->draw = draw;
    applyFontStyle(p, &g_race_font_medium);
    p->ink.rgb[0] = shade;
    p->ink.rgb[1] = shade;
    p->ink.rgb[2] = shade;
    p->ink.color = menu_interpolate_color(&g_license_fade_base_color, &g_license_instruction_color, shade, 128);
    i = 0;
    for (;;) {
        struct Lines *lines = (struct Lines *)g_race_result_state;
        short *rect;
        if (i >= lines->count)
            return;
        drawSpacedText(&text, lines->label[i], x, y, 1);
        rect = (short *)menu_alloc_clip(draw, menu_interpolate_color(&g_license_fade_base_color, &g_license_instruction_rule_color, shade, 384));
        rect[0] = left;
        rect[1] = y;
        rect[2] = 324;
        rect[3] = 1;
        gpu_alloc_draw_mode(draw, 32);
        i++;
        y += 22;
    }
    return;
}
#endif

extern RaceTextBox g_license_choice_label_style;
extern int g_license_choice_panel_template[7];
extern struct RaceChoice g_license_menu_choices[];
int race_license_choice_handler(int action, void *itemArgs, int index)
{
    int result = 0;
    struct Item {
        int pad;
        unsigned long *ot;
        int unused;
        short x, y, value;
    };
    unsigned long *ot = ((struct Item *)itemArgs)->ot;
    int x = ((struct Item *)itemArgs)->x, y = ((struct Item *)itemArgs)->y;
    struct Label {
        int pad[3];
        unsigned short flags, unused;
        int field, color, rest[2];
        char value, tail[7];
    };
    struct Panel {
        int pad;
        short height, unused;
        int data[4];
        short timer, rest;
    };
    struct State {
        char pad[504];
        struct Label labels[8];
        struct Panel panels[8];
    } *state = (struct State *)g_race_result_state;
    struct MenuSliderTextContext { int data[7]; char mode; } text;
    struct Label *label = &state->labels[index];
    struct Panel *panel = &state->panels[index];

    initKeyText(&text, 6);
    text.mode = 1;
    switch (action) {
    case 0:
        initTextSlot(label, &g_license_choice_label_style, g_license_menu_choices[index].text);
        *panel = *(struct Panel *)&g_license_choice_panel_template[0];
        panel->timer = -1;
        break;
    case 1:
        startTextSlotReveal(label, -1);
        panel->timer = 0;
        break;
    case 2:
        startTextSlotFadeOut(label);
        panel->timer = ~panel->height;
        break;
    case 3:
        updateTextSlotTimer(label);
        menu_advance_gauge_transition(panel);
        break;
    case 4: {
        if (index) {
            int value = ((struct Item *)itemArgs)->value;
            label->value = value;
            drawTextSlot(label, ot, x, y + 16, &text);
            menu_draw_transition_gauge(panel, ot + 1, x - 8, y - 4);
            gpu_alloc_draw_mode(ot + 1, 544);
        }
        break;
    }
    case 5:
        label->color = 0x707070;
        label->flags &= ~8;
        break;
    case 6:
        label->color = 0x907040;
        label->flags |= 8;
        showTextSlotImmediately(label);
        break;
    case 7:
        label->color = 0x907040;
        label->flags |= 8;
        break;
    case 8:
        result = g_license_menu_choices[index].result;
        break;
    }
    return result;
}

static unsigned int race_draw_license_target_time(unsigned int drawLayer, const char *targetTime, unsigned int markerColor, int x, int fadeScale, unsigned int *draw)
{
    char text[64];
    struct {
        short x, y, w, h;
        unsigned int field_8;
    } rect;
    int width;

    draw[5] = menu_interpolate_color(&g_license_fade_base_color, &g_license_target_time_color, fadeScale, 128);
    format_lap_record_time(text, targetTime);
    width = drawNumericTextRightAligned(draw, text, x, 292, 6, 5, 0, 0);
    rect.x = x - width - 10;
    rect.y = 278;
    rect.w = 8;
    rect.h = 14;
    rect.field_8 = markerColor;
    return menu_draw_gradient_box(drawLayer, &rect, fadeScale);
}

extern int g_license_car_info_color;
extern char g_license_car_info_strings[];
unsigned int race_draw_license_car_and_targets(unsigned int draw, void *testInfo, int x, int fade, int group, int index)
{
    struct Entry { char name[64]; short power, type; };
    struct Info { unsigned short speed; const char *label[3]; };
    struct MenuSliderTextContext { unsigned int pad[3], flags, draw, color, field18; char mode; } text, *p, *q;
    char buf[64];
    unsigned char *base = &g_race_block_base;
    struct Entry (*entries)[10] = (void *)((unsigned int)(base + 0x10bd8) & ~3);
    unsigned int color;
    char *label;
    struct Entry *entry;
    int driveType;

    initKeyText(&text, 6);
    p = &text;
    p->mode = 1;
    p->flags = (p->flags & ~0x600000) | 0x200000;
    applyFontStyle(p, &g_race_font_medium);
    p->draw = draw;
    color = menu_interpolate_color(&g_license_fade_base_color, &g_license_car_info_color, fade, 128);
    p->color = color;
    drawSpacedText(p, entries[group] + index, x + 10, 192, 1);
    entry = (struct Entry *)((char *)entries + (index * sizeof(struct Entry) + group * sizeof(*entries)));
    crt_sprintf_gtos_alias(buf, g_license_car_info_strings + 23, GT2_PS_TO_DISPLAY_POWER(entry->power));
    drawTextWithFixedWidthDigits(&text, buf, x + 100, 214, 1, -3, 0);
    label = g_license_car_info_strings;
    switch (driveType = entry->type) {
    case 0: label = g_license_car_info_strings + 5; break;
    case 3: label = g_license_car_info_strings + 10; break;
    case 2: label = g_license_car_info_strings + 14; break;
    case 4: label = g_license_car_info_strings + 18; break;
    }
    drawSpacedText(&text, label, x + 16, 214, 1);
    q = &text;
    q->color = color;
#if GT2_US_ARCADE
    crt_sprintf_gtos_alias(buf, g_license_car_info_strings + 29, ((struct Info *)testInfo)->speed * 10000 / 16093);
#elif GT2_LOCALE_US
    crt_sprintf_gtos_alias(buf, g_license_car_info_strings + 28, ((struct Info *)testInfo)->speed * 10000 / 16093);
#else
    crt_sprintf_gtos_alias(buf, g_license_car_info_strings + 28, ((struct Info *)testInfo)->speed);
#endif
    drawSpacedText(q, buf, x + 10, 270, 1);
    race_draw_license_target_time(draw, ((struct Info *)testInfo)->label[0], 6872, x + 72, fade, (unsigned int *)q);
    race_draw_license_target_time(draw, ((struct Info *)testInfo)->label[1], 23150, x + 144, fade, (unsigned int *)q);
    return race_draw_license_target_time(draw, ((struct Info *)testInfo)->label[2], 2357, x + 216, fade, (unsigned int *)q);
}

extern char g_license_rank_icons[60];
extern int g_license_selected_rank_border_color;
static int s_license_rank_border_color;
int ot_alloc_sprite();

void race_draw_license_rank_strip(unsigned int draw, int x, int y, unsigned int fadeScale, int licenseGroup, int selectedTest)
{
    struct Slot {
        char pad, icon;
        char data[162];
    };
    struct Icon {
        unsigned int uv;
        unsigned int size;
        unsigned short page, pad;
    };
    struct Size { unsigned short w, h; };
    struct Line {
        unsigned int color;
        short x0, y0, x1, y1, x2, y2, x3, y3, x4, y4;
    };
    struct Sprite { unsigned int xy, uv, size; };

    unsigned char *base = &g_race_block_base;
    struct Slot *slot = (struct Slot *)(base + (0x1418 + licenseGroup * 1640));
    int row = y;
    int i = 0;

    for (;;) {
        int iconIndex, color, edge;
        struct Line *line;

        if (i >= 10)
            break;

        iconIndex = slot->icon - 1;
        color = s_license_rank_border_color;
        if (selectedTest == i)
            color = g_license_selected_rank_border_color;

        line = (struct Line *)gpu_alloc_flat_polyline5(draw, menu_interpolate_color(&g_license_fade_base_color, &color, fadeScale, 128));
        edge = x + 20;
        line->x1 = line->x2 = edge;
        line->x0 = line->x3 = line->x4 = x;
        line->y0 = line->y1 = line->y4 = row;
        edge = row + 28;
        line->y2 = line->y3 = edge;

        if (iconIndex >= 0) {
            struct Sprite *sprite = (struct Sprite *)ot_alloc_sprite(draw, fadeScale | fadeScale << 8 | fadeScale << 16);
            struct Size *size = (struct Size *)(g_license_rank_icons + 4);
            int dx = ((short)size[iconIndex * 3].w >> 1) - 10;
            int sx = x - dx;
            int dy = ((short)*(unsigned short *)(g_license_rank_icons + 6 + iconIndex * 12) >> 1) - 14;
            int sy = row - dy;
            struct Icon *icon = (struct Icon *)g_license_rank_icons + iconIndex;

            sprite->xy = sx + ((unsigned int)sy << 16);
            sprite->uv = icon->uv;
            sprite->size = icon->size;
            gpu_alloc_draw_mode(draw, icon->page | 32);
        }
        x += 22;
        slot++;
        i++;
    }
}

static unsigned int race_license_group_all_passed(unsigned int licenseGroup)
{
    struct Entry { char pad, flag, rest[162]; };
    struct Table { char pad[5144]; struct Entry rows[1][10]; };
    int i, allPassed = 1;

    for (i = 0; ; i++) {
        struct Table *t = (struct Table *)&g_race_block_base;
        struct Entry *p = &t->rows[licenseGroup][i];
        if (i >= 10)
            break;
        if (!p->flag)
            allPassed = 0;
    }
    return allPassed;
}

static int race_license_group_all_gold(int group)
{
    struct Entry { char pad; signed char state; char rest[162]; };
    int allGold = 1;
    int i = 0;
    unsigned char *base = &g_race_block_base;
    struct Entry *entry = (struct Entry *)(base + (0x1418 + group * 1640));

    for (;;) {
        if (i < 10) {
            if (entry->state < 4)
            allGold = 0;
        entry++;
        i++;
        } else { return allGold; }
    }

    return allGold;
}

static void race_update_license_test_rank(void)
{
    unsigned char *base = &g_race_block_base;
    unsigned char *cfg = base + 0xbf7c;
    struct Result { char pad, rank; unsigned char attempts; char rest[161]; };
    struct Result *record = (struct Result *)(base + (5144 + cfg[11] * 1640)) + cfg[12];
    unsigned char *result = base + 0xc508;
    unsigned char *testSetup = (unsigned char *)packed_directory_find_row_by_name(g_license_test_table_directory, (char *)cfg + 16) + 68;
    unsigned int time = *(unsigned int *)(result + 8);
    unsigned finalTime = time;
    int rank = time < race_decode_record_time_ms(testSetup, 4);

    if (time < race_decode_record_time_ms(testSetup, 3))
        rank = 2;
    if (time < race_decode_record_time_ms(testSetup, 2))
        rank = 3;
    if (finalTime < race_decode_record_time_ms(testSetup, 1))
        rank = 4;
    if ((record->rank == 0) & (rank == 1)) {
        int passed, attemptCount, requiredAttempts;
        if (record->attempts < 255)
            record->attempts++;
        attemptCount = record->attempts;
        requiredAttempts = testSetup[48];
        passed = attemptCount >= requiredAttempts;
        if (passed)
            record->rank = 1;
        else
            rank = 0;
    }
    if (record->rank < rank)
        record->rank = rank;
}

int append_ranking_table();

static unsigned int race_check_license_all_gold_prize(void)
{
    unsigned char *base = &g_race_block_base;

    return append_ranking_table(base + 0x3c74, base + 0xbcec);
}

extern int g_license_process_test_result;

void arcade_rally_prepare(unsigned char arg1)
{
    *(unsigned char *)&g_license_process_test_result = arg1;
}

extern const char *g_license_prize_model_keys[];
extern int g_license_prize_texture_buffer;
void volume_read_entry_alt();
int volume_find_pair_by_key();
void gpu_dma_sync(void);
int processTextureRect();
int encode_five_character_code();
int relocate_car_model_and_set_texture_page();
int transfer_texture_page_clut_bank();
int blend_masked_clut_256();

static void race_load_license_prize_preview(unsigned int licenseGroup, unsigned int arg2, unsigned int arg3, unsigned int arg4)
{
    struct PrizeIcon { short kind, count; void *value; unsigned char flag, mode; } *icon;
    unsigned short *entry;
    struct { short x, y, w, h; } rect;
    unsigned short palette[256];
    void *modelBuffer;
    char *state, *textureBank;
    unsigned int offset;

    entry = (unsigned short *)volume_find_pair_by_key(encode_five_character_code(((unsigned int *)g_license_prize_model_keys)[licenseGroup]));
    volume_read_entry_alt(entry[2] + 1, g_license_prize_texture_buffer);
    textureBank = (char *)g_license_prize_texture_buffer;
    rect.x = 512;
    rect.y = 256;
    rect.w = 64;
    rect.h = 224;
    processTextureRect(&rect, textureBank + 0x43a0, 0);
    gpu_dma_sync();
    blend_masked_clut_256(palette, g_license_prize_texture_buffer + 32, 0, 0);
    transfer_texture_page_clut_bank(palette, 24, 0);
    offset = 0xcf394 + 3;
    modelBuffer = (void *)((offset + (unsigned long)&g_race_context) & ~3);
    volume_read_entry_alt(entry[2], modelBuffer);
    relocate_car_model_and_set_texture_page(modelBuffer, 24);
    state = (char *)g_race_result_state;
    icon = (struct PrizeIcon *)(1680 + state);
    {
        int mode = 64;
        icon->mode = mode;
    }
    icon->flag = 1;
    icon->kind = 0x7fd7;
    icon->count = 9;
    icon->value = modelBuffer;
    initArcadeRingGeometry(state + 1692, 0xa0000);
    race_init_preview_view((RacePreviewViewState *)((char *)g_race_result_state + 2004), 352, 480);
    g_race_result_state->field_8a8 = 0;
}

unsigned int arcade_rally_begin_result_transition(unsigned short transitionMode)
{
    short *page = *(short **)((char *)g_race_tail_menu + 0x1c8);
    unsigned char *state = (unsigned char *)g_race_result_state;
    unsigned int handle;

    state[44] = 0;
    state[0] = 0;
    handle = (unsigned int)g_race_result_state + 2224;
    page[11] = transitionMode;
    page[10] = RACE_FPS / 3;
    g_license_prize_texture_buffer = handle;
    race_init_message_buffer(handle);
    return race_init_message_buffer_with_next_page(0, handle);
}

unsigned int arcade_rally_step_result_transition(void)
{
    extern RacePage g_license_result_menu_page[];
    extern RacePage g_license_record_name_entry_page;
    extern int find_rank_table_insert_index(void *, void *);
    int result = 0;
    int sound = 20;
    short *page = g_race_tail_menu->currentPage;
    unsigned char *base = &g_race_block_base;
    unsigned char *settings = base + 0xbf7c;
    int licenseGroup = settings[11];
    if (page[10] > 0 && --page[10] == 0) {
        if (page[11] == 1)
            result = 4;
        else {
            struct Mode { int pad, mode; } *mode = (void *)(base + 0xc508);
            if (mode->mode != 1)
                *(char *)&g_license_process_test_result = 0;
            if (*(char *)&g_license_process_test_result) {
                int previouslyPassed, previouslyAllGold, allPassed, allGold;
                struct Flags { char first, pad[43], second; };
                previouslyPassed = race_license_group_all_passed(licenseGroup);
                previouslyAllGold = race_license_group_all_gold(licenseGroup);
                race_update_license_test_rank();
                allPassed = race_license_group_all_passed(licenseGroup);
                allGold = race_license_group_all_gold(licenseGroup);
                if (allPassed)
                    ((char *)g_race_result_state)[0] = !previouslyPassed;
                if (allGold) {
                    struct Flags *flags;
                    ((struct Flags *)g_race_result_state)->second = !previouslyAllGold;
                    flags = (struct Flags *)g_race_result_state;
                    if (flags->second)
                        flags->second = race_check_license_all_gold_prize();
                }
                if (((unsigned char *)g_race_result_state)[0] | ((unsigned char *)g_race_result_state)[44])
                    ((void (*)())race_load_license_prize_preview)(licenseGroup);
                {
                    unsigned char *records = &g_race_block_base;
                    if (find_rank_table_insert_index(records + (5144 + settings[11] * 1640) + settings[12] * 164, records + 0xc5b0) < 0)
                        push_page__9QuickMenuP12BaseMenuPage(g_race_tail_menu, (struct BaseMenuPage *)g_license_result_menu_page);
                    else {
                        push_page__9QuickMenuP12BaseMenuPage(g_race_tail_menu, &g_license_record_name_entry_page);
                        sound = 8;
                    }
                }
            } else
                push_page__9QuickMenuP12BaseMenuPage(g_race_tail_menu, (struct BaseMenuPage *)g_license_result_menu_page);
            result = 1;
            call_cd_stream_play_track(sound);
        }
    }
    return result;
}

void arcade_rally_draw_result_transition(void)
{
}

const char g_license_prize_key_s[] = "gt-sn";
const char g_license_prize_key_ia[] = "gtian";
const char g_license_prize_key_ib[] = "gtibn";
const char g_license_prize_key_ic[] = "gticn";
const char g_license_prize_key_a[] = "gt-an";
const char g_license_prize_key_b[] = "gt-bn";
const char g_race_number_dot_format[] = "%d.";
extern char g_race_result_slot_notice_first_choice[], g_race_result_slot_notice_second_choice[];
#if GT2_EARLY_JP_ARCADE_LAYOUT
extern char g_race_early_jp_type_1_label[], g_race_early_jp_type_2_label[], g_race_early_jp_type_3_label[];
#endif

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
    0xc0000, RACE_TIMING(0x10, 0xd), 0x604a2a, 0x412215, 0xb5b5b5, 0, 0
};

RaceTextBox g_race_centered_label_style = {
    { RACE_TIMING(0x100640, 0xd0640), RACE_TIMING(0x2d0020, 0x250020), RACE_TIMING(0x10020028, 0x10020021), 0x40 },
    &g_race_font_medium, 0xd7af91, 0xd7d7ff
};

int g_race_value_panel_template[7] = {
    0x160000, RACE_TIMING(0x10, 0xd), 0x21018b6, 0x2010115, 0x2b5b5b5, 0x2000000, 0
};

RaceTextBox g_race_value_label_style = {
    { RACE_TIMING(0x100640, 0xd0640), RACE_TIMING(0x2d0020, 0x250020), RACE_TIMING(0x10010028, 0x10010021), 0x61 },
    &g_race_font_medium, 0xb9b9b9, 0xd7d7ff
};

int g_race_value_panel_fade_color = 0x10101;

struct RaceNotice g_race_notice = {
    0x1a400b0, { RACE_TEXT(0x1813, 0x183f, 0x1562), RACE_TEXT(0x180d, 0x1839, 0x155c), RACE_TEXT(0x1810, 0x183c, 0x155f) },
    { 0x2c0a07a, 0x2c8c8c8, 0x2c00000, 0x2a08c78 }, 0x1000c, 0x10, &g_race_font_medium, 5
};

RacePageLabel g_arcade_result_rank_panel_config = {
    0x1018b6, 0x10115, RACE_TEXT(0x297, 0x29a, 0x283), 0x7d7d7d,
    RACE_TEXT(0x2e0, 0x2e6, 0x2cf), 0x636363, 0, RACE_TIMING(0x180070, 0x140070)
};

RacePageLabel g_arcade_result_first_time_panel_config = {
    0x927c66, 0x29150b, RACE_TEXT(0x2b3, 0x2b9, 0x2a2), 0x737373,
    (char *)0x3e245, 0x2165266, 1, RACE_TIMING(0x1800a0, 0x1400a0)
};

RacePageLabel g_arcade_result_second_time_panel_config = {
    0x927c66, 0x29150b, RACE_TEXT(0x2a1, 0x2a5, 0x28e), 0x737373,
    (char *)0x132485, 0x2165266, 1, RACE_TIMING(0x1800a0, 0x1400a0)
};

RacePageLabel g_arcade_result_mode0_first_value_panel_config = {
    0x1018b6, 0x10115, RACE_TEXT(0xc01, 0xc17, 0xbd8), 0x7d7d7d,
    RACE_TEXT(0x2e0, 0x2e6, 0x2cf), 0x636363, 2, RACE_TIMING(0x180080, 0x140080)
};

RacePageLabel g_arcade_result_mode0_second_value_panel_config = {
    0xc0180c, 0x15010b, RACE_TEXT(0xc0d, 0xc23, 0xbe4), 0x7d7d7d,
    RACE_TEXT(0x2e0, 0x2e6, 0x2cf), 0x636363, 2, RACE_TIMING(0x180080, 0x140080)
};

struct RaceNotice g_race_result_slot_notice[1] = { {
    0x15e00b0, { RACE_TEXT(0xcce, 0xce4, 0xca5), g_race_result_slot_notice_first_choice, g_race_result_slot_notice_second_choice },
    { 0x20000c0, 0x2c8c8c8, 0x20000c0, 0x2a08c78 }, 0x1000c, 0x10, &g_race_font_medium, 5
} };

RaceTextBox g_arcade_result_choice_label_style = {
    { RACE_TIMING(0x100640, 0xd0640), RACE_TIMING(0x2d0020, 0x250020), RACE_TIMING(0x18020028, 0x18020021), 0x61 },
    &g_race_font_body, 0x707070, 0xd7d7ff
};

int g_arcade_result_choice_panel_template[7] = {
    0x1c00b4, RACE_TIMING(0x10, 0xd), 0x2401610, 0x10101, 0x949494, 0, 0
};

struct RaceChoice g_arcade_result_default_choices[4] = {
    { RACE_TEXT(0x201, 0x204, 0x1f0), 1, 0 },
    { RACE_TEXT(0x20e, 0x211, 0x1fd), 1, 1 },
    { RACE_TEXT(0x23d, 0x240, 0x22c), 1, -2 },
    { RACE_TEXT(0x1a2, 0x1a6, 0x1a5), 1, 2 }
};

struct RaceChoice g_arcade_result_series_choices[4] = {
    { RACE_TEXT(0x201, 0x204, 0x1f0), 1, 0 },
    { RACE_TEXT(0xcba, 0xcd0, 0xc91), 1, 4 },
    { RACE_TEXT(0x23d, 0x240, 0x22c), 1, -2 },
    { RACE_TEXT(0x1a2, 0x1a6, 0x1a5), 1, 2 }
};

struct RaceChoice g_arcade_result_series_final_choices[3] = {
    { RACE_TEXT(0x201, 0x204, 0x1f0), 1, 0 },
    { RACE_TEXT(0x23d, 0x240, 0x22c), 1, -2 },
    { RACE_TEXT(0x198, 0x19c, 0x19b), 1, 4 }
};

struct RaceChoice g_arcade_result_mode11_choices[2] = {
    { RACE_TEXT(0x201, 0x204, 0x1f0), 1, 0 },
    { RACE_TEXT(0x198, 0x19c, 0x19b), 1, 4 }
};

short g_arcade_result_choice_list[26] = { 4, 4, 4, 0, 128, 32, 4, 2566, 48, 160, RACE_TIMING(100, 83), 0 };

char * g_arcade_result_rank_labels[6] = {
    RACE_TEXT(0x2e0, 0x2e6, 0x2cf), RACE_TEXT(0x2e4, 0x2ea, 0x2d3),
    RACE_TEXT(0x2e8, 0x2ee, 0x2d7), RACE_TEXT(0x2ec, 0x2f2, 0x2db),
    RACE_TEXT(0x2f0, 0x2f6, 0x2df), RACE_TEXT(0x2f4, 0x2fa, 0x2e3)
};

RacePage g_menu_arc_result = {
    (void (*)())arcade_result_begin_transition, (int (*)())arcade_result_step_transition, (void (*)())arcade_result_draw_transition,
    0, 0
};

RacePage g_race_champion_next_page[1] = { {
    (void (*)())arcade_result_begin_stream_stop, (int (*)())arcade_result_step_exit_delay, (void (*)())arcade_result_draw_exit_delay,
    0, 0
} };

RacePage g_arcade_result_choice_page = {
    (void (*)())arcade_result_init_page, (int (*)())arcade_result_update_page, (void (*)())arcade_result_draw_page,
    0xf4be73, RACE_TEXT(0x1d9, 0x1dd, 0x1dc)
};

int g_arcade_tt_fade_base_color = 0x2000000;

int g_arcade_tt_split_heading_color = 0x2603a16;

int g_arcade_tt_record_detail_color = 0x2464646;

short g_arcade_tt_split_list[26] = { 40, 4, 6, 0, 128, 16, 4, 2566, 176, 150, RACE_TIMING(8, 6), 141 };

struct RaceFooter g_arcade_tt_footer_template = { { 0x2422e1e, 0x2c0c0c0, 0x14e00b0, 0x20140 }, RACE_TIMING(8, 6), 0 };

struct RacePanel g_arcade_tt_split_panel_template = { { 0x100160, RACE_TIMING(12, 10), 0x2000000, 0, 0xbcbcbc, 0 }, 0, 0 };

RacePageLabel g_arcade_tt_player_panel_config[1] = { {
    0x1018b6, 0x10115, RACE_TEXT(0x346, 0x34c, 0x334), 0x7d7d7d,
    g_arcade_tt_empty_panel_suffix, 0x636363, 0, RACE_TIMING(0xc0070, 0xa0070)
} };

RacePageLabel g_arcade_tt_record_panel_config[1] = { {
    0x927c66, 0x29150b, RACE_TEXT(0x359, 0x35f, 0x347), 0x737373,
    g_arcade_tt_empty_panel_suffix, 0x2165266, 0, RACE_TIMING(0xc0070, 0xa0070)
} };

struct SizedRaceLabel g_arcade_tt_record_car_panel_config[1] = { {
    0x4c220a, 0x29150b, RACE_TEXT(0x36d, 0x373, 0x35b), 0x737373,
    g_arcade_tt_empty_panel_suffix, 0x2165266, 0, 96, RACE_TIMING(12, 10)
} };

struct SizedRaceLabel g_arcade_tt_record_name_panel_config[1] = { {
    0x4c220a, 0x29150b, RACE_TEXT(0x378, 0x37e, 0x366), 0x737373,
    g_arcade_tt_empty_panel_suffix, 0x2165266, 0, 96, RACE_TIMING(12, 10)
} };

RaceNameInput g_arcade_tt_name_field_config[1] = { { &g_race_font_body, 0x2012610, 6, 30, 2, 176, 176, 0 } };

short g_arcade_tt_choice_list[26] = { 9, 4, 9, 0, 128, 28, 4, 2566, 32, 100, RACE_TIMING(12, 10), 0 };

short g_arcade_tt_option_list[26] = { 4, 0, 4, 0, 128, 24, 4, 2566, 190, 230, RACE_TIMING(8, 6), 1 };

RaceTextBox g_arcade_tt_choice_label_style = {
    { RACE_TIMING(0x100640, 0xd0640), RACE_TIMING(0x2d0020, 0x250020), RACE_TIMING(0x18020028, 0x18020021), 0x61 },
    &g_race_font_body, 0x707070, 0xd7d7ff
};

int g_arcade_tt_choice_panel_template[7] = {
    0x1c00b4, RACE_TIMING(0x10, 0xd), 0x240342e, 0x1f1515, 0x949494, 0, 0
};

struct RaceColorChoice g_arcade_tt_choices[9] = {
    { 0x2544617, RACE_TEXT(0x201, 0x204, 0x1f0), 1, 0 },
    { 0x200056f, RACE_TEXT(0x20e, 0x211, 0x1fd), 1, 1 },
    { 0x200315d, RACE_TEXT(0xba1, 0xbb5, 0xb79), 1, -5 },
    { 0x2373b3d, RACE_TEXT(0x451, 0x458, 0x440), 1, -4 },
    { 0x2343024, RACE_TEXT(0xb86, 0xb9a, 0xb62), 1, -6 },
    { 0x2312c29, RACE_TEXT(0xb6c, 0xb80, 0xb4f), 1, -3 },
    { 0x2343024, RACE_TEXT(0x23d, 0x240, 0x22c), 1, -2 },
    { 0x23d383b, RACE_TEXT(0xbb2, 0xbc6, 0xb8a), 1, -7 },
    { 0x25b5b5b, RACE_TEXT(0x1a2, 0x1a6, 0x1a5), 1, 2 }
};

int g_arcade_tt_show_results = 0;

char *g_arcade_tt_option_labels[4] = {
    RACE_TEXT(0x18fe, 0x192c, 0x1544),
#if GT2_EARLY_JP_ARCADE_LAYOUT
    g_race_early_jp_type_1_label, g_race_early_jp_type_2_label, g_race_early_jp_type_3_label
#else
    RACE_TEXT(0x187e, 0x18aa, 0), RACE_TEXT(0x1885, 0x18b1, 0), RACE_TEXT(0x188c, 0x18b8, 0)
#endif
};

RacePage g_menu_arc_tt = {
    (void (*)())arcade_tt_begin_transition, (int (*)())arcade_tt_step_transition, (void (*)())arcade_tt_draw_transition,
    0, 0
};

RacePage g_arcade_tt_exit_page = {
    (void (*)())arcade_tt_begin_stream_stop, (int (*)())arcade_tt_step_exit_delay, (void (*)())arcade_tt_draw_exit_delay,
    0, 0
};

RacePage g_arcade_tt_name_entry_page = {
    (void (*)())arcade_tt_init_name_entry, (int (*)())arcade_tt_update_name_entry, (void (*)())arcade_tt_draw_name_entry,
    0x4066dd, RACE_TEXT(0x37f, 0x385, 0x36d)
};

RacePage g_arcade_tt_split_results_page = {
    (void (*)())arcade_tt_init_split_results, (int (*)())arcade_tt_update_split_results, (void (*)())arcade_tt_draw_split_results,
    0xdd8e0b, RACE_TEXT(0x395, 0x39b, 0x383)
};

RacePage g_arcade_tt_choice_page = {
    (void (*)())arcade_tt_init_choice_page, (int (*)())arcade_tt_update_choice_page, (void (*)())arcade_tt_draw_choice_page,
    0xdd8e0b, RACE_TEXT(0x3ad, 0x3b4, 0x39c)
};

char g_license_rank_icons[60] = {
    0x00, 0x00, 0x18, 0x6a, 0x10, 0x00, 0x18, 0x00, 0x16, 0x00, 0x00, 0x00, 0x10, 0x00, 0x19, 0x6a,
    0x10, 0x00, 0x18, 0x00, 0x16, 0x00, 0x00, 0x00, 0x20, 0x00, 0x1a, 0x6a, 0x10, 0x00, 0x18, 0x00,
    0x16, 0x00, 0x00, 0x00, 0x30, 0x00, 0x1b, 0x6a, 0x10, 0x00, 0x18, 0x00, 0x16, 0x00, 0x00, 0x00,
    0x40, 0x00, 0x1c, 0x6a, 0x10, 0x00, 0x18, 0x00, 0x16, 0x00, 0x00, 0x00,
};

struct RaceIcon g_race_finish_banner_u80_v0[1] = { { 0x6a1d0050, 0x540080, 0x16 } };

struct RaceIcon g_race_finish_banner_u0_v84[1] = { { 0x6a1e5400, 0x540080, 0x16 } };

struct RaceIcon g_race_finish_banner_u128_v84[1] = { { 0x6a1f5480, 0x540080, 0x16 } };

struct RaceIcon g_race_finish_square_banner[1] = { { 0x6a580000, 0x540054, 0x17 } };

int g_license_header_rule_base_color = 0;

int g_license_header_rule_color = 0xc0;

int g_license_fade_base_color = 0x2000000;

int g_license_instruction_color = 0x2505050;

int g_license_test_number_color = 0x2505028;

int g_license_car_info_color = 0x2505050;

int g_license_target_time_color = 0x25e4a36;

int g_license_instruction_rule_color = 0x240402c;

int g_license_split_row_label_color = 0x2502c1a;

int g_license_split_row_number_color = 0x2005050;

int g_license_split_row_box_color = 0x642a0c;

int g_license_selected_rank_border_color = 0xf4f4f4;

static int s_license_rank_border_color = 0x404040;

const char * g_license_test_key_formats[6] = {
    g_license_test_format_s, g_license_test_format_ia, g_license_test_format_ib,
    g_license_test_format_ic, g_license_test_format_a, g_license_test_format_b
};

const char *g_license_test_prefixes[6] = {
    g_license_prefix_s, g_license_prefix_ia, g_license_prefix_ib,
    g_license_prefix_ic, g_license_prefix_a, g_license_prefix_b
};

char *g_license_test_number_formats[6] = {
    g_license_test_number_format_s, g_license_test_number_format_ia, g_license_test_number_format_ib, g_license_test_number_format_ic, g_license_test_number_format_a, g_license_test_number_format_b
};

int g_license_main_panel_template[7] = {
    0x1c0160, RACE_TIMING(0x10, 0xd), 0x23c2a22, 0x22c160e, 0x949494, 0, 0
};

RacePageLabel g_license_upper_value_panel_label[1] = { {
    0x21018b6, 0x10115, RACE_TEXT(0x4d9, 0x4e2, 0x4c3), 0x737373,
    g_license_empty_panel_suffix, 0x2165266, 4, RACE_TIMING(0xc008e, 0xa008e)
} };

RacePageLabel g_license_lower_value_panel_label[1] = { {
    0x22a54a2, 0xb1529, RACE_TEXT(0x4ee, 0x4f7, 0x4d8), 0x737373,
    g_license_empty_panel_suffix, 0x2165266, 4, RACE_TIMING(0xc008e, 0xa008e)
} };

int g_license_instruction_panel_template[7] = {
    0x960160, RACE_TIMING(0x10, 0xd), 0x5a4a3e, 0x3e362a, 0, 0, 0
};

RaceNameInput g_race_name_input_layout[1] = { { &g_race_font_body, 0x2012610, 6, 30, 2, 176, 176, 0 } };

struct RaceNotice g_license_prize_slot_notice[1] = { {
    0x1a400b0, { RACE_TEXT(0x1aa, 0x1ae, 0x1ad), RACE_TEXT(0x1c2, 0x1c6, 0x1c5), RACE_TEXT(0x1ce, 0x1d2, 0x1d1) },
    { 0x20c82aa, 0x2c8c8c8, 0x280400c, 0x2a08c78 }, 0x10004, 0x10, &g_race_font_medium, 5
} };

RaceTextBox g_license_prize_group_text_box[1] = { {
    { RACE_TIMING(0x180101, 0x140101), RACE_TIMING(0x3c0030, 0x320030), RACE_TIMING(0x30020028, 0x30020021), 0xc8 },
    &g_race_font_large, 0x2a8ec0, 0xd7d7d7
} };

RaceTextBox g_license_prize_gauge_caption_box[1] = { {
    { RACE_TIMING(0x180104, 0x140104), RACE_TIMING(0x3c0030, 0x320030), RACE_TIMING(0x18020028, 0x18020021), 0xc8 },
    &g_race_font_body, 0xc09870, 0xd7d7d7
} };

RaceTextBox g_license_choice_label_style = {
    { RACE_TIMING(0x80640, 0x60640), RACE_TIMING(0x2d0020, 0x250020), RACE_TIMING(0x18000028, 0x18000021), 0x61 },
    &g_race_font_medium, 0x707070, 0xd7d7ff
};

int g_license_choice_panel_template[7] = {
    0x180060, RACE_TIMING(0x8, 0x6), 0x2303030, 0x2181818, 0, 0, 0
};

struct RaceChoice g_license_menu_choices[7] = {
    { 0, 1, -3 },
    { RACE_TEXT(0x201, 0x204, 0x1f0), 1, 0 },
    { RACE_TEXT(0x447, 0x44e, 0x436), 1, 1 },
    { RACE_TEXT(0x451, 0x458, 0x440), 1, -4 },
    { RACE_TEXT(0x23d, 0x240, 0x22c), 1, -2 },
    { RACE_TEXT(0x45d, 0x464, 0x44c), 1, -5 },
    { RACE_TEXT(0x1a2, 0x1a6, 0x1a5), 1, 2 }
};

short g_license_choice_list[26] = { 7, 4, 7, 0, 128, 24, 2, 2566, 20, 80, RACE_TIMING(12, 10), 0 };

int g_license_process_test_result = 0;

const char * g_license_prize_model_keys[6] = {
    g_license_prize_key_s, g_license_prize_key_ia, g_license_prize_key_ib,
    g_license_prize_key_ic, g_license_prize_key_a, g_license_prize_key_b
};

char * g_license_prize_group_texts[6] = {
    RACE_TEXT(0xd29, 0xd41, 0xcfe), RACE_TEXT(0xd42, 0xd5b, 0xd17),
    RACE_TEXT(0xd58, 0xd73, 0xd2b), RACE_TEXT(0xd6e, 0xd8b, 0xd3f),
    RACE_TEXT(0xd84, 0xda3, 0xd53), RACE_TEXT(0xd99, 0xdba, 0xd66)
};

RacePage g_menu_arc_rally = {
    (void (*)())arcade_rally_begin_result_transition, (int (*)())arcade_rally_step_result_transition, (void (*)())arcade_rally_draw_result_transition,
    0, 0
};
