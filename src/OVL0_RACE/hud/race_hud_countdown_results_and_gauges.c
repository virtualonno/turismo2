#include "race_hud_split_internal.h"


/* Add four seconds of countdown frames to the configured start delay. */
void race_hud_init_countdown(short *count, unsigned short delay)
{
    *count = delay + 4 * GT2_REFRESH_HZ;
}

/* Draw a countdown or finish announcement at the horizontal screen center using the supplied color. */
static inline void race_hud_draw_centered_announcement(KeyText *text, char *str, int y, unsigned int color)
{
    text->color = color;
    drawSpacedTextCentered(text, str, 160, y, 0);
}

/* Advance the countdown by the race frame interval. Play warning cues at seven, six and five seconds, then the start cue and music at four seconds. */
void race_hud_update_countdown_audio(short *count, unsigned char *view)
{
    enum { frames = GT2_REFRESH_HZ };
    int current_frames = *count;
    int previous_frames;

    if (current_frames <= 0)
        return;
    previous_frames = current_frames;
    current_frames -= race_active_block(g_race_block_base)->frame_interval;
    if (current_frames < 0)
        current_frames = 0;
    *count = current_frames;
    if (current_frames < 4 * frames && previous_frames >= 4 * frames) {
        race_play_stereo_sound_pair(1);
        race_music_request_default_loop(view);
    } else if ((current_frames < 5 * frames && previous_frames >= 5 * frames) ||
               (current_frames < 6 * frames && previous_frames >= 6 * frames) ||
               (current_frames < 7 * frames && previous_frames >= 7 * frames)) {
        race_play_stereo_sound_pair(0);
    }
}

/* Draw the countdown digits followed by the start or replay announcement and its two-stage fade. A negative count disables the display. */
void race_hud_draw_countdown(short *count, unsigned long *draw)
{
    KeyText storage;
    KeyText *text;
    char digit[256];
    char *start_label = race_hud_start_finish_and_results_labels;
    enum { frames = GT2_REFRESH_HZ, y = GT2_HUD_START_Y };
    int remaining_frames, phase_step;
    int r, g, b;
    unsigned int color;

    if (g_split_recording_disabled) {
#if GT2_HAS_EMBEDDED_RACE_LABELS
        start_label = race_replay_label;
#else
        start_label += GT2_TEXT_OFFSET(6123, 6164, 0);
#endif
    }
    if (*count < 0)
        return;
    initKeyText(&storage, -1);
    text = &storage;
    text->orderingTable = draw;
    text->flags = (text->flags & ~0x600000) | 0x200000;
    applyFontStyle(&text->font, &race_hud_announcement_font_style);
    remaining_frames = *count;
    if (remaining_frames > 4 * frames) {
        phase_step = (remaining_frames - 4 * frames) / frames;
        if (phase_step < 3) {
            digit[0] = phase_step + '1';
            digit[1] = 0;
            race_hud_draw_centered_announcement(text, digit, y, 0x6f6f6f);
        }
        return;
    }
    if (remaining_frames > 2 * frames) {
        race_hud_draw_centered_announcement(text, start_label, y, 0xa376e);
    } else {
        phase_step = 2 * frames - remaining_frames;
        if (phase_step >= 32)
            return;
        if (phase_step < 16) {
            r = phase_step * 34 / 16 + 110;
            g = phase_step * 89 / 16 + 55;
            b = phase_step * 134 / 16 + 10;
            color = (r | (g << 8) | (b << 16)) | 0x02000000;
        } else {
            phase_step -= 16;
            r = 144 - phase_step * 9;
            color = r | (r << 8) | (r << 16) | 0x02000000;
        }
        race_hud_draw_centered_announcement(&storage, start_label, y, color);
    }
}

/* Set the banner frame to -1 so neither image in the sequence is visible. */
static void race_hud_disable_banner(short *count)
{
    *count = -1;
}

/* Restart the results banner at frame zero. */
static void race_hud_start_banner(short *banner_frame)
{
    *banner_frame = 0;
}

/* Advance an enabled banner by one frame, stopping at frame 256. */
static void race_hud_update_banner(short *count)
{
    if (*count >= 0 && ++*count > 256)
        *count = 256;
}




unsigned char race_banner_animation_curve[17] = {
    128, 127, 126, 122, 118, 113, 106, 99, 91, 81, 71, 60, 49, 37, 25, 13, 0
};
unsigned char race_banner_hold_color[4] = { 128, 102, 0, 2 };
unsigned race_license_badge_hold_color = 0x00808080;
unsigned char race_banner_edge_color[4] = { 255, 255, 255, 2 };
unsigned char race_finish_label_fade_start_color[4] = { 110, 55, 10, 2 };
unsigned char race_finish_label_fade_end_color[4] = { 144, 144, 144, 0 };
unsigned race_series_standings_row_color = 0x02bf622c;
unsigned char race_finish_time_row_color[4] = { 191, 98, 44, 2 };
unsigned char race_results_row_initial_color[4] = { 210, 210, 210, 2 };
unsigned char race_license_result_fade_start_color[4] = { 128, 128, 128, 0 };
unsigned race_license_gold_result_color = 0x02284664;
unsigned race_license_silver_result_color = 0x02645a46;
unsigned race_license_bronze_result_color = 0x021e3264;
unsigned race_license_default_result_color = 0x02000064;

/* Sprite descriptors: packed UV and CLUT, width, height, texture page. */
short race_tachometer_dial_images[6][6] = {
    { 0x0000, 0x3920, 80, 80, 8, 0 },
    { 0x0050, 0x3920, 80, 80, 8, 0 },
    { 0x00a0, 0x3920, 80, 80, 8, 0 },
    { 0x5000, 0x3920, 80, 80, 8, 0 },
    { 0x5050, 0x3920, 80, 80, 8, 0 },
    { 0x50a0, 0x3920, 80, 80, 8, 0 }
};
short race_speed_digit_images[10 * 6] = {
    0x00f0, 0x3921, 16, 16, 8, 0,
    0x10f0, 0x3921, 16, 16, 8, 0,
    0x20f0, 0x3921, 16, 16, 8, 0,
    0x30f0, 0x3921, 16, 16, 8, 0,
    0x40f0, 0x3921, 16, 16, 8, 0,
    0x50f0, 0x3921, 16, 16, 8, 0,
    0x60f0, 0x3921, 16, 16, 8, 0,
    0x70f0, 0x3921, 16, 16, 8, 0,
    0x80f0, 0x3921, 16, 16, 8, 0,
    0x90f0, 0x3921, 16, 16, 8, 0
};
short race_speed_unit_images[2 * 6] = {
    0xa0c0, 0x3922, 40, 16, 8, 0,
    0xb0d8, 0x3923, 40, 16, 8, 0
};
#define SPEED_UNIT_IMAGE (race_speed_unit_images + GT2_SPEED_IMAGE_OFFSET)
short race_gear_images[12 * 6] = {
    0xa000, 0x3960, 16, 16, 8, 0,
    0xa010, 0x3960, 16, 16, 8, 0,
    0xa020, 0x3960, 16, 16, 8, 0,
    0xa030, 0x3960, 16, 16, 8, 0,
    0xa040, 0x3960, 16, 16, 8, 0,
    0xa050, 0x3960, 16, 16, 8, 0,
    0xa060, 0x3960, 16, 16, 8, 0,
    0xa070, 0x3960, 16, 16, 8, 0,
    0xa080, 0x3960, 16, 16, 8, 0,
    0xa090, 0x3960, 16, 16, 8, 0,
    0xa0a0, 0x3960, 16, 16, 8, 0,
    0xa0b0, 0x3960, 16, 16, 8, 0
};
short race_positions[6 * 6] = {
    0xb000, 0x3961, 36, 24, 8, 0,
    0xb024, 0x3962, 36, 24, 8, 0,
    0xb048, 0x3963, 36, 24, 8, 0,
    0xb06c, 0x39a0, 36, 24, 8, 0,
    0xb090, 0x39a1, 36, 24, 8, 0,
    0xb0b4, 0x39a2, 36, 24, 8, 0
};
short gauge_face[6] = { 0xc800, 0x39a3, 28, 28, 8, 0 };
short gauge_overlay[6] = { 0xc81c, 0x39e0, 28, 28, 8, 0 };
struct RaceBannerEntry race_banner_sequence_images[2] = {
    { 971098168, 917564, 8 },
    { 971163764, 917564, 8 },
};
short pedal_gauge[2 * 6] = {
    0xc0d8, 0x39e3, 24, 32, 8, 0,
    0xa0e8, 0x3a20, 24, 13, 8, 0
};
short race_left_tire_level_image[6] = { 0xc8b0, 0x3a21, 24, 13, 8, 0 };
short race_right_tire_images[2 * 6] = {
    0xd5b0, 0x3a22, 24, 13, 8, 0,
    0xd638, 0x3a23, 24, 13, 8, 0
};
short race_steering_indicator_images[2 * 6] = {
    0xc0f0, 0x3a60, 12, 10, 8, 0,
    0xc8c8, 0x3a61, 12, 10, 8, 0
};
unsigned char g_race_hud_time_frames = 0;
signed char race_tachometer_scale_limits[11] = { 6, 7, 8, 9, 10, 11, 12, 14, 16, 18, -1 };
signed char race_gear_image_indices[10] = { 10, 1, 2, 3, 4, 5, 6, 7, 8, 9 };
int race_tachometer_needle_layer_a[6] = { 0x4e62bc, 118, 611, -16, 8, 22 };
int race_tachometer_needle_layer_b[6] = { 0x4e62bc, 118, -16, -104, 22, 8 };
int race_boost_needle_layer_a[6] = { 0x4e62bc, 118, 195, -16, 4, 16 };
int race_boost_needle_layer_b[6] = { 0x4e62bc, 118, -16, -104, 22, 8 };
short race_hud_label_rect[8] = { 0, 0, 64, 5, 130, 0, 80, 0 };
unsigned char race_hud_notification_fade_color[4] = { 0 };
unsigned char race_pedal_bar_x_offsets[4] = { 3, 246, 246, 0 };
unsigned int race_pedal_bar_colors[3] = { 0x7a, 0x7a0000, 0x7a00 };
unsigned char race_tire_level_low_color[4] = { 0 };
unsigned char race_tire_level_high_color[4] = { 128, 0, 0, 0 };

RECT race_sprite_48_clut_rect = {368, 510, 16, 1};
RECT race_sprite_48_image_rect = {624, 0, 12, 48};
RECT race_sprite_32_clut_rect = {352, 510, 16, 1};
RECT race_sprite_32_image_rect = {608, 0, 8, 32};

/* Draw a centered textured banner with 16-frame entrance and exit transitions around a 48-frame hold. Frames outside the animation emit no primitive. */
static void race_hud_draw_animated_banner(unsigned long *draw, int x, int y, struct RaceBannerEntry *entry, int frame)
{
    struct RaceHudBannerImage *image;
    struct PairQuad *q;
    int visible = 0, skew = 0, height = 0;
    unsigned color = 0;
    int half_height = (short)((struct RaceHudBannerImage *)entry)->h / 2;
    int phase_frame = frame;
    int half_width;

    if (phase_frame < 0)
        return;
    if ((unsigned)phase_frame < 16) {
        height = race_banner_animation_curve[16 - phase_frame] * half_height >> 7;
        skew = race_banner_animation_curve[phase_frame] * half_height >> 8;
        color = menu_interpolate_color(race_banner_edge_color, race_banner_hold_color, phase_frame, 16);
        visible = 1;
    } else if (phase_frame < 64) {
        height = half_height;
        visible = 1;
        color = 0x6680;
    } else {
        phase_frame = frame - 64;
        if ((unsigned)phase_frame < 16) {
            height = race_banner_animation_curve[phase_frame] * half_height >> 7;
            skew = -(race_banner_animation_curve[16 - phase_frame] * half_height >> 8);
            visible = 1;
            color = menu_interpolate_color(race_banner_hold_color, race_banner_edge_color, phase_frame, 16);
        }
    }
    if (visible) {
        image = (struct RaceHudBannerImage *)entry;
        half_width = (short)image->w >> 1;
        q = (struct PairQuad *)allocSpritePrim(draw, color);
        q->x0 = x - half_width + skew;
        q->x2 = x - half_width - skew;
        q->x1 = x + half_width - skew;
        q->x3 = x + half_width + skew;
        q->y0 = q->y1 = y - height;
        q->y2 = q->y3 = y + height;
        q->u0 = q->u2 = image->u;
        q->u1 = q->u3 = image->u + image->w - 1;
        q->v0 = q->v1 = image->v;
        q->v2 = q->v3 = image->v + image->h - 1;
        q->clut = image->clut;
        q->tpage = image->tpage | 0x20;
    }
}

/* Play the first banner for 80 frames, then animate the second banner into its held pose. */
static void race_hud_draw_banner_sequence(short *state, unsigned long *draw, int x, int y)
{
    int frame;

    race_hud_draw_animated_banner(draw, x, y, &race_banner_sequence_images[1], *state);
    frame = *state - 80;
    if (frame >= 17) {
        frame = 16;
    }
    race_hud_draw_animated_banner(draw, x, y, &race_banner_sequence_images[0], frame);
}

/* Leave the finish sequence and its banner inactive until the race signals a finish. */
void race_hud_init_finish_display(short *state)
{
    *state = -1;
    race_hud_disable_banner(state + 1);
}

/* Begin the finish sequence at frame zero. */
void race_hud_start_finish_display(short *finish_frame)
{
    *finish_frame = 0;
}

int race_hud_update_finish_display(short *finish_frame, int *buttons)
{
    /* Advance the finish display and pause for confirmation at regional frame cues. */
    enum {
        finishWait = GT2_RESULT_FINISH_WAIT,
        finishSound = GT2_TWO_SECOND_FRAMES,
        finishEnd = GT2_RESULT_FINISH_END,
        shortWait = GT2_RESULT_SHORT_WAIT,
        shortEnd = GT2_HALF_SECOND_FRAMES,
        advanceEnd = GT2_RESULT_ADVANCE_END,
        bonusWait = GT2_RESULT_BONUS_WAIT,
        bonusEnd = GT2_RESULT_BONUS_END,
        firstWait = GT2_RESULT_FIRST_WAIT,
        secondWait = GT2_RESULT_SECOND_WAIT,
        thirdWait = GT2_RESULT_THIRD_WAIT,
        startCount = GT2_RESULT_START_COUNT,
        resultsEnd = GT2_RESULT_END,
        normalEnd = GT2_RESULT_NORMAL_END
    };
    unsigned char *base = g_race_block_base;
    int *finish_info = (int *)(base + RACE_RESULT_OFFSET);
    short *result = (short *)(base + 0xc514);
    int limit, held, extra;

    if (*finish_frame < 0) return 1;
    switch (((unsigned char *)race_active_block(base))[10]) {
    case RACE_TYPE_LICENSE_TEST:
        if (finish_info[1] == 1) {
            {
                int n = 3;
            finish:
                switch (*finish_frame) {
                case finishWait:
                    n = 0;
                    held = buttons[1];
                    if (held & 0xa00) {
                        play_menu_sfx(1);
                        ++*finish_frame;
                    }
                    break;
                case finishSound:
                    play_menu_sfx(3);
                default:
                    held = buttons[0];
                    ++*finish_frame;
                    if (held & 0xa00)
                        --n;
                    else
                        n = 0;
                }
                if (n > 0) goto finish;
            }
            if (*finish_frame > finishEnd) {
                *finish_frame = finishEnd;
                return 0;
            }
        } else {
            if (*finish_frame == shortWait) {
                held = buttons[1];
                if (held & 0xa00) {
                    play_menu_sfx(1);
                    ++*finish_frame;
                }
            } else {
                ++*finish_frame;
            }
            if (*finish_frame > shortEnd) {
                *finish_frame = shortEnd;
                return 0;
            }
        }
        break;
    case RACE_TYPE_FREE_RUN:
    case RACE_TYPE_TIME_TRIAL:
    case RACE_TYPE_MACHINE_TEST_400M:
    case RACE_TYPE_MACHINE_TEST_1000M:
    case RACE_TYPE_MACHINE_TEST_MAX_SPEED:
    case RACE_TYPE_PRACTICE:
        {
            int n = 3;
            do {
                held = buttons[0];
                ++*finish_frame;
                if (held & 0xa00)
                    --n;
                else
                    n = 0;
            } while (n > 0);
        }
        if (*finish_frame > advanceEnd) {
            *finish_frame = advanceEnd;
            return 0;
        }
        break;
    case RACE_TYPE_SPECIAL_EVENT:
        {
            int n = 3;
        bonus:
            switch (*finish_frame) {
            case bonusWait:
                n = 0;
                held = buttons[1];
                if (held & 0xa00) {
                    play_menu_sfx(1);
                    ++*finish_frame;
                }
                break;
            default:
                held = buttons[0];
                ++*finish_frame;
                if (held & 0xa00)
                    --n;
                else
                    n = 0;
            }
            if (n > 0) goto bonus;
        }
        if (*finish_frame > bonusEnd) {
            *finish_frame = bonusEnd;
            return 0;
        }
        break;
    case RACE_TYPE_EVENT_RACE:
        {
            int n = 3;
        results:
            switch (*finish_frame) {
            case firstWait:
            case secondWait:
            case thirdWait:
                n = 0;
                held = buttons[1];
                if (held & 0xa00) {
                    play_menu_sfx(1);
                    ++*finish_frame;
                }
                break;
            case startCount:
                race_hud_start_banner(finish_frame + 1);
            default:
                held = buttons[0];
                ++*finish_frame;
                if (held & 0xa00)
                    --n;
                else
                    n = 0;
            }
            race_hud_update_banner(finish_frame + 1);
            if (n > 0) goto results;
        }
        extra = result[1] > 1;
        limit = extra ? resultsEnd : firstWait;
        if (*finish_frame > limit) {
            *finish_frame = limit;
            return 0;
        }
        break;
    default:
        {
            int n = 3;
        normal:
            switch (*finish_frame) {
            case firstWait:
                n = 0;
                held = buttons[1];
                if (held & 0xa00) {
                    play_menu_sfx(1);
                    ++*finish_frame;
                }
                break;
            case startCount:
                race_hud_start_banner(finish_frame + 1);
            default:
                held = buttons[0];
                ++*finish_frame;
                if (held & 0xa00)
                    --n;
                else
                    n = 0;
            }
            race_hud_update_banner(finish_frame + 1);
            if (n > 0) goto normal;
        }
        if (*finish_frame > normalEnd) {
            *finish_frame = normalEnd;
            return 0;
        }
    }
    return 1;
}

/* Modes 1, 3, 6 and 10 always report pending; other modes clear the delay at the configured finish frame. */
int race_hud_finish_delay_pending(short *count)
{
    enum { finishDelayFrames = GT2_FINISH_DELAY_FRAMES };
    unsigned char *timing = (unsigned char *)race_active_block(g_race_block_base);
    int result = 1;

    int mode;
    switch (mode = timing[10]) {
    case RACE_TYPE_FREE_RUN:
    case RACE_TYPE_LICENSE_TEST:
    case RACE_TYPE_TIME_TRIAL:
    case RACE_TYPE_PRACTICE:
        break;
    default:
        if (*count >= finishDelayFrames) {
            result = 0;
        }
        break;
    }
    return result;
}

/* Draw the finish announcement, fading into two horizontally separating copies before the display expires. */
static void race_hud_draw_finish_label(unsigned long *draw, int frame)
{
    enum { frames = GT2_REFRESH_HZ, y = GT2_HUD_FINISH_Y };
    KeyText storage;
    KeyText *text;
    char *finish_label;
    unsigned int color;
    int fade_frame, shade, offset;

    if (frame >= frames * 5 / 2)
        return;
    finish_label = race_hud_start_finish_and_results_labels + 9;
    initKeyText(&storage, -1);
    text = &storage;
    text->orderingTable = draw;
    applyFontStyle(&text->font, &race_hud_announcement_font_style);
    text->flags = (text->flags & ~0x600000) | 0x200000;
    color = 0xa376e;
    fade_frame = frame - frames * 4 / 3;
    if (fade_frame >= 0) {
        if (fade_frame < RACE_FADE_FRAMES) {
            color = menu_interpolate_color(race_finish_label_fade_start_color, race_finish_label_fade_end_color, fade_frame, RACE_FADE_FRAMES);
        } else {
            fade_frame = frame - frames * 4 / 3 - RACE_FADE_FRAMES;
            if (fade_frame < 0)
                fade_frame = 0;
            if (fade_frame > RACE_FADE_FRAMES)
                fade_frame = RACE_FADE_FRAMES;
            shade = 144 - fade_frame * 144 / RACE_FADE_FRAMES;
            color = shade | (shade << 8) | (shade << 16) | 0x2000000;
            offset = fade_frame * 8 / RACE_FADE_FRAMES;
            text->color = color;
            drawSpacedTextCentered(text, finish_label, 160 - offset, y, 0);
            drawSpacedTextCentered(text, finish_label, 160 + offset, y, 0);
        }
    }
    race_hud_draw_centered_announcement(&storage, finish_label, y, color);
}


/* Draw a ranked car's name and winning time, elapsed-time gap or lap deficit on an animated standings row. */
static void race_hud_draw_finish_time_row(unsigned long *draw, int frame, int row, int car, int lap, int winning_time, KeyText *text, int replay)
{
    char buf[64];
    RoundedEndBox rect;
    char *state = (char *)g_race_block_base;
    char *base = state + RACE_SETUP_OFFSET;
    struct RaceHudSetupCarEntry *entry;
    int x, y;
    int time;
    struct RaceContext *ctx;
    struct RaceContextPayload *sim;
    struct RaceSimulationCarEntry *car_data;
    int limit = GT2_REPLAY_TIMER_TICKS;
    if (frame > limit) frame = limit;
    frame = limit - frame;
    x = row * 4 + 18;
    y = row * 24 + GT2_HUD_STANDING_ROW_TOP_Y;
    applyFontStyle(&text->font, &race_pause_font_style);
    buf[0] = '1' + row;
    buf[1] = 0;
    text->flags = (text->flags & ~0x600000) | 0x200000;
    text->color = 0x2004670;
    drawSpacedText(text, buf, x, y + 7, 1);
    text->color = 0x606060;
    ctx = (struct RaceContext *)&g_race_context;
    sim = &ctx->payload;
    car_data = &sim->cars[car];
    entry = (struct RaceHudSetupCarEntry *)(base + 92) + car;
    if (!replay && !car) text->color = 0x70543a;
    drawSpacedText(text, entry->name, x + 13, y + 7, -1);
    time = car_data->motion.lap_start_time;
    if (winning_time == time) {
        format_lap_record_time(buf, time);
    } else {
        int lap_gap;
        strcpy(buf, race_finish_gap_formats);
        if (car_data->motion.finished)
            format_lap_time_difference(buf, winning_time, time);
        lap_gap = lap - car_data->motion.current_lap;
        if ((unsigned)lap_gap >= 2) {
            crt_sprintf_gtos_alias(buf, race_finish_gap_formats + 19, lap_gap - 1);
            if (lap_gap == 2)
                crt_sprintf_gtos_alias(buf, race_finish_gap_formats + 10);
        }
    }
    drawNumericTextRightAligned(text, buf, row * 4 + 280, y + 7, 7, 6, 1, 0);
    rect.w = 304;
    rect.h = 22;
    rect.x = row * 4 + 172;
    rect.y = y;
    rect.color = menu_interpolate_color(race_finish_time_row_color, race_results_row_initial_color, frame, limit);
    DrawRoundedEndBox(draw, &rect, 32);
    gpu_alloc_draw_mode(draw, 0);
}

/* Draws one race or series points row, highlighting the player car and fading the rounded background into its final color. */
static void race_hud_draw_points_row(unsigned long *draw, int frame, int row, int car, int points, KeyText *text, unsigned int color)
{
    char buf[64];
    RoundedEndBox rect;
    char *state = (char *)g_race_block_base;
    char *base = state + RACE_SETUP_OFFSET;
    struct RaceHudSetupCarEntry *entry;
    int x, y;
    int limit = GT2_REPLAY_TIMER_TICKS;
    if (frame > limit) frame = limit;
    frame = limit - frame;
    x = row * 4;
    y = row * 24 + GT2_HUD_STANDING_ROW_TOP_Y;
    applyFontStyle(&text->font, &race_pause_font_style);
    buf[0] = '1' + row;
    buf[1] = 0;
    text->flags = (text->flags & ~0x600000) | 0x200000;
    text->color = 0x2004670;
    drawSpacedText(text, buf, x + 18, y + 7, 1);
    text->color = 0x606060;
    entry = (struct RaceHudSetupCarEntry *)(base + 92) + car;
    if (!car) text->color = 0x70543a;
    drawSpacedText(text, entry->name, x + 31, y + 7, -1);
    crt_sprintf_gtos_alias(buf, race_points_format, points);
    drawSpacedTextRightAligned(text, buf, x + 280, y + 7, -1);
    rect.w = 304;
    rect.h = 22;
    rect.x = x + 172;
    rect.y = y;
    rect.color = menu_interpolate_color((unsigned char *)&color, race_results_row_initial_color, frame, limit);
    DrawRoundedEndBox(draw, &rect, 32);
    gpu_alloc_draw_mode(draw, 0);
}


#if GT2_HAS_EMBEDDED_RACE_LABELS
#define RACE_HUD_KIDS_PRIZE_LABEL(title) (race_kids_prize_label)
#define RACE_HUD_SELECT_BONUS_MSG(msg, is_loss) \
    char *msg = race_win_label; \
    if (is_loss) msg = race_lose_label
#else
#define RACE_HUD_KIDS_PRIZE_LABEL(title) ((title) + GT2_TEXT_OFFSET(6120, 6161, 0))
#define RACE_HUD_SELECT_BONUS_MSG(msg, is_loss) \
    char *msg = race_bonus_win_lose_messages; \
    if (is_loss) msg += 18
#endif

/* Animates the post-finish HUD sequence: license bronze/silver/gold badges,
 * winner banners, split standings rows, and championship point totals. */
void race_hud_draw_finish_results(short *const finish_frame, unsigned long *draw)
{
    enum {
        licenseStart = GT2_TWO_SECOND_FRAMES, licenseLabelY = GT2_LICENSE_LABEL_Y, licenseTimeY = GT2_LICENSE_TIME_Y,
        licenseBadgeY = GT2_LICENSE_BADGE_Y, licenseShadeStart = GT2_LICENSE_SHADE_START, failY = GT2_RESULT_FAIL_Y,
        fadeFrames = GT2_FADE_OUT_FRAMES, screenH = GT2_SCREEN_HEIGHT, bannerY = GT2_RESULT_BANNER_Y,
        rowStart = GT2_RESULT_ROW_START, rowStep = GT2_RESULT_ROW_STEP, msgStart = GT2_RESULT_MESSAGE_START, msgFade = GT2_RESULT_MESSAGE_FADE,
        msgY = GT2_RESULT_MESSAGE_Y, standingsStart = GT2_STANDINGS_START, pointsStart = GT2_RESULT_POINTS_START,
        dimStart = GT2_RESULT_DIM_START, bodyY = GT2_RESULT_BODY_Y, headerStart = GT2_RESULT_HEADER_START, headerH = GT2_RESULT_HEADER_HEIGHT,
        failOffset = GT2_HUD_FAIL_OFFSET, loseOffset = GT2_HUD_LOSE_OFFSET
    };
    struct RaceHudBannerImage *image;
    struct PairQuad *q;
    KeyText text, *key;
    char buf[64];
    signed char ranked_car_indices[16];
    unsigned color;
    unsigned char *base = g_race_block_base;
    unsigned char *cfg = g_race_car_resource_table;
    struct RaceSeriesGrid *series = (struct RaceSeriesGrid *)(base + 0xc514);
    unsigned *result = (unsigned *)(base + RACE_RESULT_OFFSET);
    char *title = race_hud_start_finish_and_results_labels + 16;
    int i, phase_frame, car_count, leader_lap, winning_time, intensity;
    short *panel_rect;
    int win;
    struct RaceSimulationCarEntry *car_data;

    initKeyText(&text, -1);
    key = &text;
    key->orderingTable = draw;
    applyFontStyle(&key->font, &race_hud_announcement_font_style);
    key->flags = (key->flags & ~0x600000) | 0x200000;
    win = 1;
    if (*finish_frame < 0) return;
    if (cfg[10] == 3) {
        if (result[1] == win) {
            race_hud_draw_finish_label(draw, *finish_frame);
            phase_frame = *finish_frame - licenseStart;
            if (phase_frame > 0) {
                KeyText *license_text;
                char *label;
                unsigned char *record;
                unsigned time;
                record = (unsigned char *)packed_directory_find_row_by_name(g_license_test_table_directory, (char *)cfg + 16) + 68;
                label = title + failOffset;
                image = 0;
                color = race_license_default_result_color;
                time = result[2];
                if (time < race_decode_record_time_ms(record, 4)) {
                    unsigned char *entry = base + (5144 + cfg[11] * 1640) + cfg[12] * 164;
                    if (!((signed char *)entry)[1] && entry[2] + 1 == record[48]) {
                        image = (struct RaceHudBannerImage *)g_race_finish_square_banner;
                        label = RACE_HUD_KIDS_PRIZE_LABEL(title);
                        color = race_license_bronze_result_color;
                    }
                }
                if (time < race_decode_record_time_ms(record, 3)) {
                    image = (struct RaceHudBannerImage *)g_race_finish_banner_u128_v84;
                    label = race_license_bronze_result_label;
                    color = race_license_bronze_result_color;
                }
                if (time < race_decode_record_time_ms(record, 2)) {
                    image = (struct RaceHudBannerImage *)g_race_finish_banner_u0_v84;
                    label = race_license_silver_label;
                    color = race_license_silver_result_color;
                }
                if (time < race_decode_record_time_ms(record, 1)) {
                    image = (struct RaceHudBannerImage *)g_race_finish_banner_u80_v0;
                    label = race_license_gold_label;
                    color = race_license_gold_result_color;
                }
                if (phase_frame == 1) play_menu_sfx(3);
                if (phase_frame > RACE_FADE_FRAMES) phase_frame = RACE_FADE_FRAMES;
                {
                    unsigned value = menu_interpolate_color(race_license_result_fade_start_color, (unsigned char *)&color, phase_frame, RACE_FADE_FRAMES);
                    license_text = &text;
                    license_text->color = value;
                }
                drawSpacedTextCentered(license_text, label, 160, licenseLabelY, -1);
                applyFontStyle(&license_text->font, &race_pause_font_style);
                format_lap_record_time(buf, result[2]);
                drawNumericTextCentered(license_text, buf, 160, licenseTimeY, 8, 7, 1, 0);
                if (image) {
                    int width, height, skew, half;
                    unsigned tint;
                    phase_frame = phase_frame * 16 / RACE_FADE_FRAMES;
                    half = (short)image->h / 2;
                    height = race_banner_animation_curve[16 - phase_frame] * half >> 7;
                    skew = race_banner_animation_curve[phase_frame] * half >> 8;
                    tint = menu_interpolate_color(race_banner_edge_color, race_banner_hold_color, phase_frame, 16);
                    if (phase_frame == 16) tint = race_license_badge_hold_color;
                    width = (short)image->w >> 1;
                    q = (struct PairQuad *)allocSpritePrim(draw, tint);
                    {
                        int left = 160 - width;
                        int right = 160 + width;
                        q->x0 = left + skew;
                        q->x2 = left - skew;
                        q->x1 = right - skew;
                        q->x3 = right + skew;
                    }
                    q->y0 = q->y1 = licenseBadgeY - height;
                    q->y2 = q->y3 = licenseBadgeY + height;
                    q->u0 = q->u2 = image->u;
                    q->u1 = q->u3 = image->u + image->w - 1;
                    q->v0 = q->v1 = image->v;
                    q->v2 = q->v3 = image->v + image->h - 1;
                    q->clut = image->clut;
                    q->tpage = image->tpage | 0x20;
                }
            }
            phase_frame = *finish_frame - licenseShadeStart;
            if (phase_frame > 0) {
                if (phase_frame > fadeFrames) phase_frame = fadeFrames;
                intensity = phase_frame * 64 / fadeFrames;
                panel_rect = (short *)menu_alloc_clip(draw, intensity | (intensity << 8) | (intensity << 16) | 0x2000000);
                panel_rect[0]=0; panel_rect[1]=0; panel_rect[2]=320; panel_rect[3]=screenH;
                gpu_alloc_draw_mode(draw, 64);
            }
        } else {
            key->color = 110;
            drawSpacedTextCentered(key, title + failOffset, 160, failY, 0);
        }
        return;
    }
    leader_lap = 0;
    race_hud_draw_finish_label(draw, *finish_frame);
    race_hud_draw_banner_sequence(finish_frame + 1, draw, 160, bannerY);
    winning_time = -1;
    car_count = cfg[90];
    {
        signed char *p;
        int empty = winning_time;
        for (i = 5, p = ranked_car_indices + i; i >= 0; i--) *p-- = empty;
    }
    for (i = 0; ; i++) {
        int rank;
        if (i >= 6) break;
        {
            char *ranks = (char *)g_race_render_options;
            int offset = 388 + i * 2880;
            car_data = (struct RaceSimulationCarEntry *)(ranks + offset);
            rank = (signed char)car_data->motion.position - 1;
        }
        if ((unsigned)rank < 6) ranked_car_indices[rank] = i;
    }
    for (i = 0; ; i++) {
        struct RaceContext *ctx;
        struct RaceContextPayload *sim;
        if (i >= 6) break;
        if (ranked_car_indices[i] < 0) continue;
        {
            int index = ranked_car_indices[i];
            ctx = (struct RaceContext *)&g_race_context;
            sim = &ctx->payload;
            car_data = &sim->cars[index];
        }
        leader_lap = car_data->motion.current_lap;
        winning_time = car_data->motion.lap_start_time;
        phase_frame = cfg[15] + 1;
        if (leader_lap > phase_frame) leader_lap = phase_frame;
        break;
    }
    switch (cfg[10]) {
    case 0:
        for (i = 0; i < car_count; i++) {
            int start = rowStart + i * rowStep;
            phase_frame = *finish_frame - start;
            if (phase_frame < 0) break;
            race_hud_draw_finish_time_row(draw, phase_frame, i, ranked_car_indices[i], leader_lap, winning_time, &text, 1);
        }
        phase_frame = *finish_frame - msgStart;
        if (phase_frame >= 0) {
            KeyText *msg_text;
            char *msg = g_race_vs_winner_messages;
            unsigned shade = 0x144080;
            if (ranked_car_indices[0]) msg += loseOffset;
            if (phase_frame > msgFade) phase_frame = msgFade;
            {
                unsigned value = menu_interpolate_color(race_banner_edge_color, (unsigned char *)&shade, phase_frame, msgFade);
                msg_text = &text;
                msg_text->color = value;
            }
            applyFontStyle(&msg_text->font, &race_hud_announcement_font_style);
            drawSpacedTextCentered(msg_text, msg, 160, msgY, 0);
        }
        break;
    case 11:
        phase_frame = *finish_frame - rowStart;
        if (phase_frame >= 0) {
            KeyText *bonus_text;
            unsigned shade = 0x144080;
            RACE_HUD_SELECT_BONUS_MSG(msg, ranked_car_indices[0]);
            if (phase_frame > msgFade) phase_frame = msgFade;
            {
                unsigned value = menu_interpolate_color(race_banner_edge_color, (unsigned char *)&shade, phase_frame, msgFade);
                bonus_text = &text;
                bonus_text->color = value;
            }
            applyFontStyle(&bonus_text->font, &race_hud_announcement_font_style);
            drawSpacedTextCentered(bonus_text, msg, 160, 140, 0);
        }
        break;
    case 1: case 6: case 7: case 8: case 9: case 10:
        break;
    case 2: {
        int extra = series->count > 1;
        if (extra) {
            if (*finish_frame >= standingsStart) {
                title = race_series_standings_title;
                rank_record_values_descending((char *)series, (char *)ranked_car_indices);
                for (i = 0; ; i++) {
                    int start;
                    if (i >= car_count) break;
                    start = standingsStart + i * rowStep;
                    phase_frame = *finish_frame - start;
                    if (phase_frame < 0) break;
                    race_hud_draw_points_row(draw, phase_frame, i, ranked_car_indices[i], (signed char)series->round_points[ranked_car_indices[i]], &text, race_series_standings_row_color);
                }
                break;
            }
            if (*finish_frame >= pointsStart) {
                title = race_series_race_points_title;
                for (i = 0; ; i++) {
                    int start;
                    if (i >= car_count) break;
                    start = pointsStart + i * rowStep;
                    phase_frame = *finish_frame - start;
                    if (phase_frame < 0) break;
                    race_hud_draw_points_row(draw, phase_frame, i, ranked_car_indices[i], (signed char)series->points[ranked_car_indices[i]], &text, *(unsigned *)race_finish_time_row_color);
                }
                break;
            }
        }
    }
    default:
        for (i = 0; i < car_count; i++) {
            int start = rowStart + i * rowStep;
            phase_frame = *finish_frame - start;
            if (phase_frame < 0) break;
            race_hud_draw_finish_time_row(draw, phase_frame, i, ranked_car_indices[i], leader_lap, winning_time, &text, 0);
        }
    }
    switch (cfg[10]) {
    case 1: case 6: case 7: case 8: case 9: case 10: case 11:
        phase_frame = *finish_frame - dimStart;
        if (phase_frame > 0) {
            if (phase_frame > fadeFrames) phase_frame = fadeFrames;
            intensity = phase_frame * 96 / fadeFrames;
            panel_rect = (short *)menu_alloc_clip(draw, intensity | (intensity << 8) | (intensity << 16) | 0x2000000);
            panel_rect[0]=0; panel_rect[1]=0; panel_rect[2]=320; panel_rect[3]=screenH;
            gpu_alloc_draw_mode(draw, 64);
        }
        break;
    default:
        phase_frame = *finish_frame - dimStart;
        if (phase_frame > 0) {
            if (phase_frame > fadeFrames) phase_frame = fadeFrames;
            intensity = phase_frame * 64 / fadeFrames;
            panel_rect = (short *)menu_alloc_clip(draw, intensity | (intensity << 8) | (intensity << 16) | 0x2000000);
            panel_rect[0]=0; panel_rect[1]=bodyY; panel_rect[2]=320; panel_rect[3]=screenH - bodyY;
            gpu_alloc_draw_mode(draw, 64);
        }
        if (*finish_frame >= headerStart) {
            KeyText *key;
            panel_rect = (short *)menu_alloc_clip(draw, 128);
            panel_rect[0]=0; panel_rect[1]=headerH; panel_rect[2]=320; panel_rect[3]=2;
            applyFontStyle(&text.font, &race_hud_announcement_font_style);
            {
                unsigned value = 0xa376f;
                key = &text;
                key->color = value;
            }
            drawSpacedTextCentered(key, title, 160, headerH - 2, 0);
            panel_rect = (short *)menu_alloc_clip(draw, 0);
            panel_rect[0]=0; panel_rect[1]=0; panel_rect[2]=320; panel_rect[3]=headerH;
        }
    }
}

/* Rotate a point using a 4096-unit turn and convert the result to HUD pixel offsets. */
void race_hud_rotate_point(short *out, int angle, int x, int y)
{
    int cosine, sine;

    cosine = gt_sin_tbl[(angle & 0xfff) + 1024];
    sine = gt_sin_tbl[angle & 0xfff];
    out[0] = (((x * cosine) >> 12) - ((y * sine) >> 12) + 4) >> 4;
    out[1] = (((y * cosine) >> 12) + ((x * sine) >> 12) - 8) >> 4;
}

/* Build tick endpoints at 250 RPM intervals and return the dial scale index for the rounded-up RPM limit. */
int race_hud_init_tachometer(struct RaceSimulationCarEntry *meter, int dial_image_index)
{
    struct RaceCarHudState *tachometer = &meter->motion.hud;
    int rpm_thousands, ticks, i, scale_index, outer = 641, inner = 516;
    short angle;

    tachometer->redline_rpm = meter->motion.data.gears.redline_rpm;
    tachometer->rpm_limit = meter->motion.data.engine.max_rpm;
    tachometer->dial_image = dial_image_index;
    rpm_thousands = (tachometer->rpm_limit + 999) / 1000;
    ticks = rpm_thousands * 4;
    tachometer->engine_speed_limit = ticks * 250;
    tachometer->dial_segment_count = ticks;
    tachometer->redline_segment = tachometer->redline_rpm / 250;
    for (scale_index = 0; race_tachometer_scale_limits[scale_index] < rpm_thousands; scale_index++) {
        if (race_tachometer_scale_limits[scale_index] < 0)
            break;
    }
    for (i = 0; ; i++) {
        short *mark;
        if (i > ticks)
            break;
        angle = 1274 + i * 2412 / ticks;
        mark = (short *)&tachometer->dial_points[i];
        race_hud_rotate_point(mark, angle, outer, 0);
        race_hud_rotate_point(mark + 2, angle, inner, 0);
    }
    return scale_index;
}

/* Builds a two-color needle quad from the descriptor's radii and half-widths, rotating it about the packed screen origin. */
static void race_hud_draw_gauge_needle_quad(unsigned long *draw, int needle_angle, unsigned int packed_origin, const int *needle_descriptor)
{
    unsigned int *quad;
    unsigned int rotation_angle;
    unsigned int first_color_command;
    unsigned int second_color;
    unsigned int vertex1_local_xy;
    unsigned int vertex0_screen_xy;
    unsigned int vertex2_local_xy;
    unsigned int vertex3_screen_xy;

    quad = (unsigned int *)allocGradientQuad(draw);
    rotation_angle = (unsigned int)(int)(short)needle_angle;
    first_color_command = (unsigned int)needle_descriptor[0] | 0x38000000;
    quad[4] = first_color_command;
    quad[0] = first_color_command;
    second_color = (unsigned int)needle_descriptor[1];
    quad[6] = second_color;
    quad[2] = second_color;
    race_hud_rotate_point((short *)&quad[1], rotation_angle, needle_descriptor[2], -needle_descriptor[4]);
    race_hud_rotate_point((short *)&quad[3], rotation_angle, needle_descriptor[2], needle_descriptor[4]);
    race_hud_rotate_point((short *)&quad[5], rotation_angle, needle_descriptor[3], -needle_descriptor[5]);
    race_hud_rotate_point((short *)&quad[7], rotation_angle, needle_descriptor[3], needle_descriptor[5]);
    vertex1_local_xy = quad[3];
    vertex0_screen_xy = quad[1] + packed_origin;
    quad[1] = vertex0_screen_xy;
    vertex2_local_xy = quad[5];
    quad[3] = vertex1_local_xy + packed_origin;
    vertex3_screen_xy = quad[7] + packed_origin;
    quad[5] = vertex2_local_xy + packed_origin;
    quad[7] = vertex3_screen_xy;
}


/* Centers the dial image and fills adjacent arc segments, switching to red at the configured redline. */
void race_hud_draw_tachometer_dial(unsigned long *draw, struct RaceSimulationCarEntry *meter, int x, int y)
{
    struct RaceCarHudState *dial = &meter->motion.hud;
    int origin = (y << 16) | x;
    int color;
    int i, count, red;
    unsigned int *sprite = ot_alloc_sprite(draw, 0x2606060);
    x -= ((short *)&race_tachometer_dial_images[0][2])[dial->dial_image * 6] >> 1;
    y -= ((short *)&race_tachometer_dial_images[0][2])[dial->dial_image * 6 + 1] >> 1;
    sprite[0] = x + (y << 16);
    sprite[1] = ((struct RaceHudSpriteImage *)race_tachometer_dial_images)[dial->dial_image].uv;
    sprite[2] = ((struct RaceHudSpriteImage *)race_tachometer_dial_images)[dial->dial_image].size;
    gpu_alloc_draw_mode(draw, ((struct RaceHudSpriteImage *)race_tachometer_dial_images)[dial->dial_image].page | 0x20);
    count = dial->dial_segment_count;
    red = dial->redline_segment;
    color = 0x2505050;
    for (i = 0; i < count; i++) {
        int *quad;
        if (i >= red) color = 0x20000f4;
        quad = (int *)gpu_alloc_flat_quad(draw, color);
        quad[1] = dial->dial_points[i].inner + origin;
        quad[2] = dial->dial_points[i].outer + origin;
        quad[3] = dial->dial_points[i + 1].inner + origin;
        quad[4] = dial->dial_points[i + 1].outer + origin;
    }
    gpu_alloc_draw_mode(draw, 0);
}

/* Draws the layered tachometer needle, gear and speed readout, suppressing leading speed zeroes. */
int race_hud_draw_tachometer_readout(unsigned long *draw, struct RaceSimulationCarEntry *meter_car, int x, int y)
{
    unsigned int *sprite;
    short *rect;
    int angle, speed_remaining, digit, divisor, digits_started, i;
    int xy, color, visible;

    angle = meter_car->motion.rpm * 2412 / meter_car->motion.hud.engine_speed_limit;
    xy = (y << 16) | x;
    angle = (short)(angle + 1274);
    race_hud_draw_gauge_needle_quad(draw, angle, xy, race_tachometer_needle_layer_a);
    race_hud_draw_gauge_needle_quad(draw, angle, xy, race_tachometer_needle_layer_b);
    color = 0x284078;
    if (meter_car->motion.drive_active != 1)
        color = 0x1c2644;
    sprite = ot_alloc_sprite(draw, color);
    sprite[0] = x + 23 - ((race_gear_images + 2)[race_gear_image_indices[meter_car->motion.gear] * 6] >> 1)
              + ((y + 2 - ((race_gear_images + 2)[race_gear_image_indices[meter_car->motion.gear] * 6 + 1] >> 1)) << 16);
    sprite[1] = ((struct RaceHudSpriteImage *)race_gear_images)[race_gear_image_indices[meter_car->motion.gear]].uv;
    sprite[2] = ((struct RaceHudSpriteImage *)race_gear_images)[race_gear_image_indices[meter_car->motion.gear]].size;
    gpu_alloc_draw_mode(draw, ((struct RaceHudSpriteImage *)race_gear_images)->page | 32);
    rect = (short *)menu_alloc_clip(draw, 0x21e1e1e);
    rect[0] = x + 16;
    rect[1] = y - 6;
    rect[2] = 14;
    rect[3] = 16;
    gpu_alloc_draw_mode(draw, 64);
    sprite = ot_alloc_sprite(draw, 0x284078);
    sprite[0] = x + 18 - ((SPEED_UNIT_IMAGE + 2)[0] >> 1)
              + ((y + 40 - ((SPEED_UNIT_IMAGE + 2)[1] >> 1)) << 16);
    sprite[1] = ((struct RaceHudSpriteImage *)SPEED_UNIT_IMAGE)->uv;
    sprite[2] = ((struct RaceHudSpriteImage *)SPEED_UNIT_IMAGE)->size;
    gpu_alloc_draw_mode(draw, ((struct RaceHudSpriteImage *)SPEED_UNIT_IMAGE)->page | 32);

    speed_remaining = (unsigned short)((unsigned short)meter_car->motion.converted_speed / 100U);
    digits_started = 0;
    divisor = 100;
    x += 2;
    y += 24;
    for (i = 0; i < 3; i++) {
        digit = speed_remaining / divisor;
        speed_remaining -= digit * divisor;

        visible = digit != 0;
        visible |= digits_started;
        if (visible) {
            digits_started = 1;
            sprite = ot_alloc_sprite(draw, 0x284078);
            sprite[0] = x - ((race_speed_digit_images + 2)[digit * 6] >> 1)
                      + ((y - ((race_speed_digit_images + 2)[digit * 6 + 1] >> 1)) << 16);
            sprite[1] = ((struct RaceHudSpriteImage *)race_speed_digit_images)[digit].uv;
            sprite[2] = ((struct RaceHudSpriteImage *)race_speed_digit_images)[digit].size;
        }
        divisor /= 10;
        x += 12;
        if (divisor == 1)
            digits_started = 1;
    }
    return (int)gpu_alloc_draw_mode(draw, ((struct RaceHudSpriteImage *)race_speed_digit_images)->page | 32);
}

/* Draw the boost needle and gauge sprites when the car has a nonzero boost limit. Use separate pressure scales below and above the reference pressure. */
void race_hud_draw_boost_gauge(unsigned long *draw, struct RaceSimulationCarEntry *boost_car, unsigned int x, unsigned int y)
{
    struct RaceHudSpriteImage *image;
    unsigned int *sprite, *out;
    short *size;
    int boost_scale = 8192;
    int index = 0;
    int pressure_delta;
    int width;
    short angle;
    int limit = boost_car->motion.data.engine.boost_limit;

    if (limit) {
        pressure_delta = boost_car->motion.boost;
        pressure_delta -= 4096;
        if (limit > 12288) boost_scale = 16384;
        if (pressure_delta < 0)
            angle = pressure_delta * 1365 / 4096 + 1706;
        else
            angle = pressure_delta * 1365 / boost_scale + 1706;
        race_hud_draw_gauge_needle_quad(draw, angle, (y << 16) | x, race_boost_needle_layer_a);
        race_hud_draw_gauge_needle_quad(draw, angle, (y << 16) | x, race_boost_needle_layer_b);

        out = ot_alloc_sprite(draw, 0x2606060);
        size = (gauge_face + 2);
        size += index * 6;
        sprite = out + index * 3;
        sprite[0] = x - (size[0] >> 1) + ((y - (size[1] >> 1)) << 16);
        size -= 2;
        image = (struct RaceHudSpriteImage *)size;
        sprite[1] = image->uv;
        sprite[2] = image->size;
        gpu_alloc_draw_mode(draw, image->page | 0x20);

        sprite = ot_alloc_sprite(draw, 0x2282828);
        width = (gauge_overlay + 2)[0];
        size = (gauge_overlay + 2);
        sprite[0] = x - (width >> 1) + ((y - (size[1] >> 1)) << 16);
        image = (struct RaceHudSpriteImage *)(size - 2);
        sprite[1] = image->uv;
        sprite[2] = image->size;
        gpu_alloc_draw_mode(draw, image->page);
    }
}

const char race_hud_replay_time_open_bracket[] = "[";
const char race_hud_replay_time_close_bracket[] = "]";
const char race_hud_lap_number_format[] = "%d";
