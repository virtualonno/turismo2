/*
 * Race request menu state, shared result-panel widgets, and post-race prize
 * banner/credit counter state helpers.
 */
#include "psx_scratchpad.h"
#include "../race_mid_internal.h"
#include "race/race_session.h"
#include "race_ui/session_name.h"
#include "render/projection_api.h"
#include "cd/cd_stream.h"
#include "audio/sound_driver.h"
#include <strings.h>

enum {
    RACE_REQUEST_STATE_IDLE = 0,
    RACE_REQUEST_STATE_SUBMITTING = 1,
    RACE_REQUEST_STATE_COMPLETE = 2
};

struct RacePrizeState *g_race_result_state RACE_BSS = 0;
struct TailMenu *g_race_tail_menu RACE_BSS = 0;
int g_race_double_byte_font RACE_BSS = 0;
int g_race_message_auxiliary_state RACE_BSS = 0;

struct RacePreviewScreenDataView {
    unsigned char header[8];
    struct RacePreviewTransformBlock transform;
};

/* Return the request to idle without issuing a CD driver command. */
void race_request_reset(struct RaceRequest *req)
{
    req->state = RACE_REQUEST_STATE_IDLE;
    req->issued = RACE_REQUEST_STATE_IDLE;
}

/* Prepare a buffered CD read for submission by the next request poll. */
void race_request_issue(struct RaceRequest *req, void *buf, unsigned int sector, unsigned int size)
{
    cd_stream_prepare_buffer_read((int)buf, sector, size, 0);
    req->issued = RACE_REQUEST_STATE_SUBMITTING;
}

/* Return 0 when idle, 1 while submitting or waiting, and 2 on completion. Retry when the idle driver reports an error. */
unsigned int race_request_poll_cd_stream(struct RaceRequest * requestAddr, unsigned int unusedArg2, unsigned int unusedArg3, unsigned int unusedArg4)
{
    unsigned int result = 1;
    struct RaceRequest *req = (struct RaceRequest *)requestAddr;

    switch (req->issued) {
    case RACE_REQUEST_STATE_SUBMITTING:
        cd_stream_reset();
        if (cd_stream_cmd(7))
            req->issued = RACE_REQUEST_STATE_COMPLETE;
        break;
    case RACE_REQUEST_STATE_COMPLETE: {
        /* The stream driver advances on VSync, independently of this poll. */
        const volatile CdStreamDriverContext *stream = &g_cd_stream_state;
        if (!stream->busy) {
            if (cd_stream_get_status())
                req->issued = RACE_REQUEST_STATE_SUBMITTING;
            else {
                result = 2;
                req->issued = RACE_REQUEST_STATE_IDLE;
                req->state = RACE_REQUEST_STATE_IDLE;
            }
        }
        break;
    }
    case RACE_REQUEST_STATE_IDLE:
        result = 0;
        req->state = RACE_REQUEST_STATE_IDLE;
        break;
    }
    return result;
}

/* Prepare the preview transform and textured primitive state, then render the part if it passes the bounds test. */
static void race_draw_preview_model_part(unsigned char *screenData, RacePreviewDrawInfo *drawInfo)
{
    struct CarModelLod {
        unsigned short vector_count;
        unsigned short word_count;
        unsigned short counts[8];
        int vectors;
        int words;
        unsigned char *prims[8];
        SVECTOR bounds_min;
        SVECTOR bounds_max;
        unsigned short clip_precision;
        unsigned short clip_scale;
    };
    struct CarModelLodEntry {
        unsigned char header[8];
        struct CarModelLod *lod;
    };
    struct RacePreviewScratch *s = PSX_SCRATCH(struct RacePreviewScratch);
    short modelMatrix[9];
    struct CarModelLod *model;
    struct CarModelLodEntry *entry;
    unsigned int a, b, shade, rgb, u, v;
    s->block = ((struct RacePreviewScreenDataView *)screenData)->transform;
    entry = (struct CarModelLodEntry *)((unsigned char *)drawInfo->modelData + 2152);
    a = drawInfo->material_variant;
    b = drawInfo->brake_lights;
    shade = drawInfo->gloss_intensity;
    u = drawInfo->clut;
    v = drawInfo->texture_page;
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
    matrix_postmultiply_transform((MATRIX *)s, (MATRIX *)(drawInfo + 1));
    MultiplyRotationMatrices3x3(modelMatrix, screenData + 124, drawInfo + 1);
    model = entry->lod;
    SetupModelClipParameters((struct Frustum *)s, model->clip_scale, model->clip_precision, 12);
    s->x = model->vectors;
    s->y = model->words;
    s->next = (unsigned int *)g_prim_buf_ptr;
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
    if (!(TestModelBoundsClip((struct Frustum *)s, &model->bounds_min, &model->bounds_max) & 31))
        render_visible_model_part(model, modelMatrix);
    g_prim_buf_ptr = (unsigned long *)s->next;
}

/* Apply the supplied translation in the matrix's local coordinate system. */
static __inline__ void race_translate_matrix(long *m, int x, int y, int z)
{
    int v[4];
    v[0] = x;
    v[1] = y;
    v[2] = z;
    matrix_translate_local((MATRIX *)m, (long *)v);
}

/* Render the preview using either the part renderer or vehicle LOD renderer. Return the ring draw result when enabled, otherwise zero. */
void race_draw_model_preview(struct RacePreviewModel *model, struct RacePreviewCtx *ctx, char *unusedContext, struct RacePreviewView *view, int usePartRenderer)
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
        struct RacePreviewModelParams params;
        params.info.lod_override = 1;
        params.info.material_variant = 0;
        params.info.brake_lights = 0;
        params.info.draw_shadow = 1;
        params.info.modelData = model->id;
        params.info.clut = model->x;
        params.info.texture_page = model->y;
        params.info.gloss_intensity = model->type;
        matrix_set_identity(params.transform);
        race_translate_matrix(params.transform, 0, compute_scaled_front_wheel_height_delta((void *)params.info.modelData), 0);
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
        drawArcadeRing((char *)model + 12, (unsigned long *)(ctx->data + 160), view->screen, view->flag != 0, view->value);
    }
}

/* Advance the strip fade to one fifth of a second, leaving a frame of -1 disabled. */
void race_advance_strip_fade_timer(struct RaceStripFadeTimer * timer)
{
    if (((struct RaceStripFadeTimer *)timer)->fadeFrames != -1) {
        ((struct RaceStripFadeTimer *)timer)->fadeFrames++;
        if (((struct RaceStripFadeTimer *)timer)->fadeFrames >= RACE_FPS / 5)
            ((struct RaceStripFadeTimer *)timer)->fadeFrames = RACE_FPS / 5;
    }
}

/* Emit 32-pixel textured quads across the strip, including a final tile when the remaining width is zero. */
static void race_draw_tiled_strip(unsigned long *ot, int x, int y, int width, unsigned int color)
{
    struct RaceTiledQuad *p;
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
        p = (struct RaceTiledQuad *)ot_alloc_12word_packet(ot);
        p->top_left_color = p->bottom_left_color = menu_interpolate_color((unsigned char *)&g_race_result_fade_base_color, (unsigned char *)&color, 192, 192) | 0x3e000000;
        p->top_right_color = p->bottom_right_color = menu_interpolate_color((unsigned char *)&g_race_result_fade_base_color, (unsigned char *)&color, 192, 192);
        p->x0 = p->x2 = x;
        p->x1 = p->x3 = x + 32;
        p->y0 = p->y1 = y;
        p->y2 = p->y3 = y + 32;
        p->u0 = p->u2 = 128;
        p->u1 = p->u3 = 160;
        p->v0 = p->v1 = 1;
        p->v2 = p->v3 = 33;
        p->clut = 22;
        p->tpage = 5;
        x += 32;
        width = remainingWidth;
    }
}

/* Draw the tiled strip with its interpolated tint when the fade frame is nonnegative. */
void race_draw_fading_strip(struct RaceStripFadeTimer *timer, unsigned long *ot, int x, int y)
{
    if (timer->fadeFrames >= 0) {
        unsigned int fadedColor = menu_interpolate_color((unsigned char *)&g_race_result_fade_base_color, (unsigned char *)timer, timer->fadeFrames, RACE_FPS / 5);
        race_draw_tiled_strip(ot, x, y, timer->width, fadedColor);
        gpu_alloc_draw_mode(ot, 549);
    }
}

void race_init_centered_label_panel(RaceCenteredLabelPanel *state, unsigned char *labelText, KeyText *unused_font)
{
    RaceTransitionGauge *panel = &state->gauge;

    initTextSlot((struct SlotItem *)(panel + 1), (struct SlotStyle *)&g_race_centered_label_style, (char *)labelText);
    *panel = *(RaceTransitionGauge *)&g_race_centered_panel_template;
    panel->width = 256;
    panel->frame = -1;
}

/* Center the panel's text slot at x and draw the transition gauge on the next ordering-table layer. */
void race_draw_centered_label_panel(RaceCenteredLabelPanel *state, unsigned long *ot, int x, int y, int text)
{
    RaceTransitionGauge *panel = &state->gauge;
    int width = measureTextSlotWidth((struct SlotItem *)(panel + 1), (struct FontMeasureCtx *)text);

    drawTextSlot((struct SlotItem *)(panel + 1), ot, x - (width >> 1), y + 8, (struct DrawFont *)text);
    menu_draw_transition_gauge(panel, ot + 1, x - 128, y - (panel->height >> 1));
    gpu_alloc_draw_mode(ot + 1, 544);
}


void race_init_value_panel(struct RaceValuePanelInit *p, struct RaceValuePanelConfig *src)
{
    struct RaceValueTextSlot *slot;

    p->flags = src->flags;
    ((RaceTransitionGauge *)g_race_value_panel_template)->duration = src->style;
    ((struct RaceValueLabelStyle *)&g_race_value_label_style)->style = src->style;
    slot = &p->slot;
    initTextSlot(slot, &g_race_value_label_style, (char *)src->text);
    slot->value = src->value;
    p->panel = *(RaceTransitionGauge *)g_race_value_panel_template;
    p->panel.left_color = src->x;
    p->panel.right_color = src->y;
    p->panel.width = src->width;
    p->panel.frame = -1;
    p->x = src->slot_x;
    p->y = src->slot_y;
    p->timer = -1;
}


void race_update_value_panel(RaceValuePanel *state)
{
    short *timer;

    updateTextSlotTimer((struct SlotItem *)state->label);
    menu_advance_gauge_transition((short *)state);
    timer = &state->frame;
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
void race_draw_value_panel(RaceValuePanel *p, unsigned int *ot, int x, int y, KeyText *textContext)
{
    enum { PANEL_TINT_FRAMES = RACE_FPS * 16 / 60 };
    unsigned int *ctx = (unsigned int *)textContext;
    char buf[64];
    int frame = ((RaceValuePanel *)p)->frame;
    int width;
    int scale;
    if (frame < -1)
        frame = ~frame;
    if (frame > 0) {
        ctx[4] = (unsigned int)ot;
        ctx[3] = (ctx[3] & ~0x600000) | 0x200000;
        ctx[5] = menu_interpolate_color((unsigned char *)&((RaceValuePanel *)p)->tint, (unsigned char *)&g_race_value_panel_fade_color, PANEL_TINT_FRAMES - frame, PANEL_TINT_FRAMES);
        scale = 1;
        switch (((RaceValuePanel *)p)->flags & 3) {
        case 1:
            applyFontStyle((Vec3 *)ctx, (Vec3 *)&g_race_font_medium);
            format_lap_record_time(buf, ((RaceValuePanel *)p)->value);
            width = measureNumericText(ctx, buf, 6, 5, 0);
            drawNumericText(ctx, buf, x + ((RaceValuePanel *)p)->gauge.width - 6 - width, y + 9, 6, 5, 0, 0);
            break;
        case 0:
            applyFontStyle((Vec3 *)ctx, &g_race_font_body);
            width = measureSpacedText((KeyText *)ctx, (char *)((RaceValuePanel *)p)->value, scale);
            drawSpacedText(ctx, (char *)((RaceValuePanel *)p)->value, x + ((RaceValuePanel *)p)->gauge.width - 6 - width, y + 13, scale);
            break;
        default:
            applyFontStyle((Vec3 *)ctx, (Vec3 *)&g_race_font_medium);
            drawTextWithFixedWidthDigitsRightAligned(ctx, (const char *)((RaceValuePanel *)p)->value, x + ((RaceValuePanel *)p)->gauge.width - 6, y + 9, scale, -2, 0);
        }
    }
    drawTextSlot(((RaceValuePanel *)p)->label, (unsigned long *)ot, x + 6, y + 9, ctx);
    menu_draw_transition_gauge(p, (unsigned long *)(ot + 1), x, y - (((RaceValuePanel *)p)->gauge.height >> 1));
    gpu_alloc_draw_mode((unsigned long *)(ot + 1), 544);
    if (((RaceValuePanel *)p)->flags & 4) {
        int color = ((RaceValuePanel *)p)->gauge.left_color, a = ((RaceValuePanel *)p)->gauge.right_color, c = ((RaceValuePanel *)p)->gauge.end_color;
        ((RaceValuePanel *)p)->gauge.left_color = 0x2c0c0c0;
        ((RaceValuePanel *)p)->gauge.right_color = 0;
        ((RaceValuePanel *)p)->gauge.end_color = 0;
        menu_draw_transition_gauge(p, (unsigned long *)(ot + 1), x, y - (((RaceValuePanel *)p)->gauge.height >> 1));
        gpu_alloc_draw_mode((unsigned long *)(ot + 1), 576);
        ((RaceValuePanel *)p)->gauge.left_color = color;
        ((RaceValuePanel *)p)->gauge.right_color = a;
        ((RaceValuePanel *)p)->gauge.end_color = c;
    }
}

/* Right-align the lap time and draw the accompanying label and number only when the number is nonnegative. */
void race_draw_time_with_optional_number(struct RaceNumberedTimeItem *item, unsigned int drawLayer, RaceBitfieldKeyText *text, int rightX, int baselineY, struct RaceNumberedTimeStyle *style, int blendMode)
{
    char buf[16];
    int width;

    applyFontStyle(&text->font, (Vec3 *)style->font);
    text->orderingTable = (unsigned long *)drawLayer;
    text->mode = blendMode;
    format_lap_record_time(buf, item->name);
    width = measureNumericText(text, buf, style->x, style->y, 0);
    text->color = style->label;
    drawNumericText(text, buf, rightX - width, baselineY, style->x, style->y, 0, 0);
    if (item->value >= 0) {
        rightX -= style->width;
        strcpy(buf, (char *)&g_selected_race_text_record);
        text->color = style->number;
        width = drawSpacedText(text, (char *)&g_selected_race_text_record, rightX, baselineY, 1);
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
    signedFrame = *(short *)frameAddr;
    rawFrame = *(unsigned short *)frameAddr;
    if (signedFrame < 0) {
        if (signedFrame > -2) {
        return;
    }
    *(unsigned short *)frameAddr = (unsigned int)rawFrame + 1;
    } else {
        nextFrame = rawFrame + 1;
        *(short *)frameAddr = nextFrame;
        belowLimit = nextFrame < *(short *)timerAddr;
        frameLimit = *(unsigned short *)timerAddr;
        if (!belowLimit) {
            *(unsigned short *)frameAddr = frameLimit;
        }
        return;
    }
}

struct RaceAnimatedNumberStyle { short metrics[8]; Vec3 *font_style; };

/* Draw the animated result value, optionally centered. Negative animation frames suppress the glow and -1 hides the value. */
void race_draw_animated_time_or_speed(short *timer, int layer, unsigned int *ctx, int value, int x, int y, int mode, short *style, int showSpeed, int center)
{
    char buf[16];
    int glow = 1;
    int fadeAmount;
    applyFontStyle((Vec3 *)ctx, ((struct RaceAnimatedNumberStyle *)style)->font_style);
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
        crt_strcat(buf, (char *)&g_race_hundredths_unit_text);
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
    ctx[5] = menu_interpolate_color((unsigned char *)style, (unsigned char *)&g_race_result_fade_base_color, fadeAmount, 128);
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

/* Draw a positive rank followed by four splits and the total time, fading each column toward its own color. */
void race_draw_split_time_row(struct RaceSplitTimeRowView *row, unsigned int draw, struct RaceSplitTextContext *textContext, int x, int y, int fadeScale)
{
    char text[256];
    int column;
    unsigned int timeValue;

    ((RaceSplitTextContext *)textContext)->drawLayer = draw;
    ((struct RaceTextBlendFlags *)&((RaceSplitTextContext *)textContext)->fontAndDrawState[12])->mode = 1;
    applyFontStyle((Vec3 *)textContext, (Vec3 *)&g_race_font_medium);
    if (((struct RaceSplitTimeRowView *)row)->rank > 0) {
        crt_sprintf_gtos_alias(text, g_race_decimal_format, ((struct RaceSplitTimeRowView *)row)->rank);
        ((RaceSplitTextContext *)textContext)->textColor = menu_interpolate_color((unsigned char *)&g_race_result_fade_base_color, (unsigned char *)&((struct RaceSplitTimeRowView *)row)->colors[0], fadeScale, 128);
        drawTextWithFixedWidthDigitsRightAligned(textContext, text, x, y, 1, -2, 0);
    }
    x += 60;
    for (column = 0; ; column++) {
        if (column >= 5)
            return;
        timeValue = *((struct RaceSplitTimeRowView *)row)->entry;
        if (column < 4)
            timeValue = get_lap_record_split_time((struct SlotSet *)((struct RaceSplitTimeRowView *)row)->entry, column);
        format_lap_record_time(text, timeValue);
        ((RaceSplitTextContext *)textContext)->textColor = menu_interpolate_color((unsigned char *)&g_race_result_fade_base_color, (unsigned char *)&((struct RaceSplitTimeRowView *)row)->colors[column + 1], fadeScale, 128);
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
    view->offsetX = 0;
    view->offsetY = 0;
    view->offsetZ = 0;
    view->positionY = 0;
    view->positionX = 0;
    view->screenOffsetX = 0;
    view->screenOffsetY = 0;
    view->positionZ = 0xb0000;
    view->screenWidth = width;
    view->screenHeight = height;
    view->clipLeft = -(width >> 1);
    view->clipRight = width >> 1;
    view->active_flags = 0;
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
    nextYaw = (unsigned int)*(unsigned short *)yawAddr + 16 & 0x3fff;
    *(unsigned short *)yawAddr = nextYaw;
    if (menuAnimationValue < 64401) {
        nextPositionZ = menuAnimationValue > 64400;
    } else {
        positionZAddr = viewAddr + 168;
        nextPositionZ = *(unsigned int *)positionZAddr + 0x8000;
        *(unsigned int *)positionZAddr = nextPositionZ;
    }
}

/* Draw two-byte glyph codes at a 12-pixel advance, optionally centering the whole string. */
void race_draw_double_byte_text(unsigned int ot, unsigned char *text, int x, int y, int alpha, unsigned int color, int center)
{
    unsigned int base = 0x02000000;
    int font = g_race_double_byte_font;
    int width = 0;
    unsigned char *glyphBytes;
    if (g_race_block_base[0])
        return;
    if (center) {
        unsigned char *scan;
        for (scan = text; *scan; scan += 2)
            width += 12;
        x -= width >> 1;
    }
    glyphBytes = text;
    for (;;) {
        struct TextureGlyph *glyph;
        if (!*glyphBytes)
            break;
        glyph = findOrAllocateTextureGlyph((struct TextureState *)font, (glyphBytes[0] << 8) | glyphBytes[1]);
        if (glyph) {
            unsigned int tint = menu_interpolate_color((unsigned char *)&base, (unsigned char *)&color, alpha, 128);
            unsigned short *glyphQuad = (unsigned short *)enqueueTextureGlyphQuad((struct SpriteTile *)glyph, (unsigned long *)ot, tint);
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
    gpu_alloc_draw_mode((unsigned long *)ot, 576);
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
