#include "race_block.h"
#include "psx_scratchpad.h"
#include "menu_draw.h"
#include "crt_string.h"
#include "gt2_config.h"
#include "gt2_units.h"
#include "gt2_volume_ids.h"
#include "gt2_text_layout.h"
#include "gt2_timing.h"
#include "gt2_hud_layout.h"
#include "car_update_time_step.h"
#include "race_car_dimensions.h"
#include "race_hud_display.h"
#include "race_car_simulation.h"
#include "race_key_text.h"
#include "race_progress.h"
#include "race_view_setup.h"
#include <sys/types.h>
#include <libgte.h>
#include <libgpu.h>
#include "race_late_hooks.h"
#include "input_stream.h"
#include "rect.h"

extern unsigned char g_split_recording_disabled;
extern unsigned char g_race_block_base;
extern char race_hud_start_finish_and_results_labels[];
#if GT2_HAS_EMBEDDED_RACE_LABELS
extern char race_replay_label[], race_kids_prize_label[];
extern char race_win_label[], race_lose_label[];
#endif
extern Vec3 race_hud_announcement_font_style;
void drawSpacedTextCentered(void *, char *, int, int, int);

/* Add four seconds of countdown frames to the configured start delay. */
static void race_hud_init_countdown(short *count, unsigned short delay)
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
static void race_hud_update_countdown_audio(short *count, unsigned char *view)
{
    enum { frames = GT2_REFRESH_HZ };
    int current_frames = *count;
    int previous_frames;

    if (current_frames <= 0)
        return;
    previous_frames = current_frames;
    current_frames -= race_active_block(&g_race_block_base)->frame_interval;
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
static void race_hud_draw_countdown(short *count, unsigned long *draw)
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
static void race_hud_start_banner(unsigned int banner_frame_address)
{
    *(unsigned short *)(void *)banner_frame_address = 0;
}

/* Advance an enabled banner by one frame, stopping at frame 256. */
static void race_hud_update_banner(short *count)
{
    if (*count >= 0 && ++*count > 256)
        *count = 256;
}


u_long *upload_tim_to_vram(void *tim, RECT *clut, RECT *image);

struct RaceBannerEntry {
    int packed_uv_clut;
    int packed_dimensions;
    int texture_page;
};

static unsigned char race_banner_animation_curve[17] = {
    128, 127, 126, 122, 118, 113, 106, 99, 91, 81, 71, 60, 49, 37, 25, 13, 0
};
static unsigned char race_banner_hold_color[4] = { 128, 102, 0, 2 };
static unsigned race_license_badge_hold_color = 0x00808080;
static unsigned char race_banner_edge_color[4] = { 255, 255, 255, 2 };
static unsigned char race_finish_label_fade_start_color[4] = { 110, 55, 10, 2 };
static unsigned char race_finish_label_fade_end_color[4] = { 144, 144, 144, 0 };
static unsigned race_series_standings_row_color = 0x02bf622c;
static unsigned char race_finish_time_row_color[4] = { 191, 98, 44, 2 };
static unsigned char race_results_row_initial_color[4] = { 210, 210, 210, 2 };
static unsigned char race_license_result_fade_start_color[4] = { 128, 128, 128, 0 };
static unsigned race_license_gold_result_color = 0x02284664;
static unsigned race_license_silver_result_color = 0x02645a46;
static unsigned race_license_bronze_result_color = 0x021e3264;
static unsigned race_license_default_result_color = 0x02000064;

/* Sprite descriptors: packed UV and CLUT, width, height, texture page. */
static short race_tachometer_dial_images[6][6] = {
    { 0x0000, 0x3920, 80, 80, 8, 0 },
    { 0x0050, 0x3920, 80, 80, 8, 0 },
    { 0x00a0, 0x3920, 80, 80, 8, 0 },
    { 0x5000, 0x3920, 80, 80, 8, 0 },
    { 0x5050, 0x3920, 80, 80, 8, 0 },
    { 0x50a0, 0x3920, 80, 80, 8, 0 }
};
static short race_speed_digit_images[10 * 6] = {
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
static short race_speed_unit_images[2 * 6] = {
    0xa0c0, 0x3922, 40, 16, 8, 0,
    0xb0d8, 0x3923, 40, 16, 8, 0
};
#define SPEED_UNIT_IMAGE (race_speed_unit_images + GT2_SPEED_IMAGE_OFFSET)
static short race_gear_images[12 * 6] = {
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
static short race_positions[6 * 6] = {
    0xb000, 0x3961, 36, 24, 8, 0,
    0xb024, 0x3962, 36, 24, 8, 0,
    0xb048, 0x3963, 36, 24, 8, 0,
    0xb06c, 0x39a0, 36, 24, 8, 0,
    0xb090, 0x39a1, 36, 24, 8, 0,
    0xb0b4, 0x39a2, 36, 24, 8, 0
};
static short gauge_face[6] = { 0xc800, 0x39a3, 28, 28, 8, 0 };
static short gauge_overlay[6] = { 0xc81c, 0x39e0, 28, 28, 8, 0 };
static struct RaceBannerEntry race_banner_sequence_images[2] = {
    { 971098168, 917564, 8 },
    { 971163764, 917564, 8 },
};
static short pedal_gauge[2 * 6] = {
    0xc0d8, 0x39e3, 24, 32, 8, 0,
    0xa0e8, 0x3a20, 24, 13, 8, 0
};
static short race_left_tire_level_image[6] = { 0xc8b0, 0x3a21, 24, 13, 8, 0 };
static short race_right_tire_images[2 * 6] = {
    0xd5b0, 0x3a22, 24, 13, 8, 0,
    0xd638, 0x3a23, 24, 13, 8, 0
};
static short race_steering_indicator_images[2 * 6] = {
    0xc0f0, 0x3a60, 12, 10, 8, 0,
    0xc8c8, 0x3a61, 12, 10, 8, 0
};
static unsigned char g_race_hud_time_frames = 0;
static signed char race_tachometer_scale_limits[11] = { 6, 7, 8, 9, 10, 11, 12, 14, 16, 18, -1 };
static signed char race_gear_image_indices[10] = { 10, 1, 2, 3, 4, 5, 6, 7, 8, 9 };
static int race_tachometer_needle_layer_a[6] = { 0x4e62bc, 118, 611, -16, 8, 22 };
static int race_tachometer_needle_layer_b[6] = { 0x4e62bc, 118, -16, -104, 22, 8 };
static int race_boost_needle_layer_a[6] = { 0x4e62bc, 118, 195, -16, 4, 16 };
static int race_boost_needle_layer_b[6] = { 0x4e62bc, 118, -16, -104, 22, 8 };
static short race_hud_label_rect[8] = { 0, 0, 64, 5, 130, 0, 80, 0 };
static unsigned char race_hud_notification_fade_color[4] = { 0 };
static unsigned char race_pedal_bar_x_offsets[4] = { 3, 246, 246, 0 };
static unsigned int race_pedal_bar_colors[3] = { 0x7a, 0x7a0000, 0x7a00 };
static unsigned char race_tire_level_low_color[4] = { 0 };
static unsigned char race_tire_level_high_color[4] = { 128, 0, 0, 0 };

static RECT race_sprite_48_clut_rect = {368, 510, 16, 1};
static RECT race_sprite_48_image_rect = {624, 0, 12, 48};
static RECT race_sprite_32_clut_rect = {352, 510, 16, 1};
static RECT race_sprite_32_image_rect = {608, 0, 8, 32};

extern unsigned long *allocSpritePrim(unsigned long *, unsigned long);

/* Draw a centered textured banner with 16-frame entrance and exit transitions around a 48-frame hold. Frames outside the animation emit no primitive. */
static void race_hud_draw_animated_banner(unsigned long *draw, int x, int y, struct RaceBannerEntry *entry, int frame)
{
    struct Banner {
        unsigned char u, v;
        unsigned short clut, w, h, tpage;
    } *image;
    struct Quad {
        unsigned color;
        short x0, y0; unsigned char u0, v0; unsigned short clut;
        short x1, y1; unsigned char u1, v1; unsigned short tpage;
        short x2, y2; unsigned char u2, v2; unsigned short pad1;
        short x3, y3; unsigned char u3, v3; unsigned short pad2;
    } *q;
    int visible = 0, skew = 0, height = 0;
    unsigned color = 0;
    int half_height = (short)((struct Banner *)entry)->h / 2;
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
        image = (struct Banner *)entry;
        half_width = (short)image->w >> 1;
        q = (struct Quad *)allocSpritePrim(draw, color);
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
static void race_hud_init_finish_display(short *state)
{
    *state = -1;
    race_hud_disable_banner(state + 1);
}

/* Begin the finish sequence at frame zero. */
void race_hud_start_finish_display(short *finish_frame)
{
    *finish_frame = 0;
}

extern void play_menu_sfx(int);

static int race_hud_update_finish_display(short *finish_frame, int *buttons)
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
    unsigned char *base = &g_race_block_base;
    int *finish_info = (int *)(base + RACE_RESULT_OFFSET);
    short *result = (short *)(base + 0xc514);
    int limit, held, extra;

    if (*finish_frame < 0) return 1;
    switch (((unsigned char *)race_active_block(base))[10]) {
    case 3:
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
    case 1:
    case 6: case 7: case 8: case 9: case 10:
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
    case 11:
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
    case 2:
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
    unsigned char *timing = (unsigned char *)race_active_block(&g_race_block_base);
    int result = 1;

    int mode;
    switch (mode = timing[10]) {
    case 1:
    case 3:
    case 6:
    case 10:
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

unsigned long *allocGradientQuad(unsigned long *ot);

extern Vec3 race_pause_font_style;
extern char race_points_format[];
extern int drawSpacedTextRightAligned(KeyText *, char *, int, int, int);
extern int crt_sprintf_gtos_alias(char *, const char *, ...);
extern void DrawRoundedEndBox(void *, void *, int);
extern unsigned long *gpu_alloc_draw_mode(unsigned long *, int);
int drawNumericTextRightAligned(void *, char *, int, int, int, int, int, int);
int format_lap_record_time(char *, unsigned int);
void format_lap_time_difference(char *, unsigned int, unsigned int);
extern char *strcpy(char *, const char *);
extern char race_finish_gap_formats[];
extern struct RaceEntries g_race_context;
/* Draw a ranked car's name and winning time, elapsed-time gap or lap deficit on an animated standings row. */
static void race_hud_draw_finish_time_row(unsigned long *draw, int frame, int row, int car, int lap, int winning_time, KeyText *text, int replay)
{
    char buf[64];
    struct { unsigned int color; short x,y,w,h; } rect;
    struct Entry { char rowMode[144]; char name[64]; };
    char *state = (char *)&g_race_block_base;
    char *base = state + RACE_SETUP_OFFSET;
    struct Entry *entry;
    int x, y;
    int time;
    struct RaceSimCar { unsigned char pad[2880]; };
    struct RaceSimView { unsigned char pad[388]; struct RaceSimCar cars[6]; };
    struct RaceHudResultsContext { int hdr; struct RaceSimView sim; };
    struct RaceHudResultsContext *ctx;
    struct RaceSimView *sim;
    unsigned char *car_data;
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
    ctx = (struct RaceHudResultsContext *)&g_race_context;
    sim = &ctx->sim;
    car_data = (unsigned char *)&sim->cars[car];
    entry = (struct Entry *)(base + 92) + car;
    if (!replay && !car) text->color = 0x70543a;
    drawSpacedText(text, entry->name, x + 13, y + 7, -1);
    time = *(int *)(car_data + 1964);
    if (winning_time == time) {
        format_lap_record_time(buf, time);
    } else {
        int lap_gap;
        strcpy(buf, race_finish_gap_formats);
        if (car_data[1832])
            format_lap_time_difference(buf, winning_time, time);
        lap_gap = lap - *(short *)(car_data + 1588);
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
    struct { unsigned int color; short x,y,w,h; } rect;
    struct Entry { char rowMode[144]; char name[64]; };
    char *state = (char *)&g_race_block_base;
    char *base = state + RACE_SETUP_OFFSET;
    struct Entry *entry;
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
    entry = (struct Entry *)(base + 92) + car;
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

extern unsigned char g_race_car_resource_table[], g_race_render_options[];
extern struct PackedTableDirectory *g_license_test_table_directory;
extern struct CarSpec *packed_directory_find_row_by_name(struct PackedTableDirectory *, const char *);
void rank_record_values_descending(void *, void *);
void drawNumericTextCentered(void *, char *, int, int, int, int, int, int);
extern struct RaceIcon g_race_finish_banner_u80_v0[], g_race_finish_banner_u0_v84[], g_race_finish_banner_u128_v84[], g_race_finish_square_banner[];
extern char race_license_bronze_result_label[], race_license_silver_label[], race_license_gold_label[], g_race_vs_winner_messages[], race_bonus_win_lose_messages[], race_series_standings_title[], race_series_race_points_title[];

/* Animates the post-finish HUD sequence: license bronze/silver/gold badges,
 * winner banners, split standings rows, and championship point totals. */
static void race_hud_draw_finish_results(short *const finish_frame, unsigned long *draw)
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
    struct Banner {
        unsigned char u, v;
        unsigned short clut, w, h, tpage;
    } *image;
    struct Quad {
        unsigned color;
        short x0, y0; unsigned char u0, v0; unsigned short clut;
        short x1, y1; unsigned char u1, v1; unsigned short tpage;
        short x2, y2; unsigned char u2, v2; unsigned short pad1;
        short x3, y3; unsigned char u3, v3; unsigned short pad2;
    } *q;
    KeyText text, *key;
    char buf[64];
    signed char ranked_car_indices[16];
    unsigned color;
    unsigned char *base = &g_race_block_base;
    unsigned char *cfg = g_race_car_resource_table;
    unsigned char *series = base + 0xc514;
    unsigned *result = (unsigned *)(base + RACE_RESULT_OFFSET);
    char *title = race_hud_start_finish_and_results_labels + 16;
    int i, phase_frame, car_count, leader_lap, winning_time, intensity;
    short *panel_rect;
    int win;
    char *car_data;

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
                        image = (struct Banner *)g_race_finish_square_banner;
#if GT2_HAS_EMBEDDED_RACE_LABELS
                        label = race_kids_prize_label;
#else
                        label = title + GT2_TEXT_OFFSET(6120, 6161, 0);
#endif
                        color = race_license_bronze_result_color;
                    }
                }
                if (time < race_decode_record_time_ms(record, 3)) {
                    image = (struct Banner *)g_race_finish_banner_u128_v84;
                    label = race_license_bronze_result_label;
                    color = race_license_bronze_result_color;
                }
                if (time < race_decode_record_time_ms(record, 2)) {
                    image = (struct Banner *)g_race_finish_banner_u0_v84;
                    label = race_license_silver_label;
                    color = race_license_silver_result_color;
                }
                if (time < race_decode_record_time_ms(record, 1)) {
                    image = (struct Banner *)g_race_finish_banner_u80_v0;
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
                    q = (struct Quad *)allocSpritePrim(draw, tint);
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
            car_data = ranks + offset;
            rank = car_data[1916] - 1;
        }
        if ((unsigned)rank < 6) ranked_car_indices[rank] = i;
    }
    for (i = 0; ; i++) {
        struct RaceSimCar { char bytes[2880]; };
        struct RaceSimView { char pad[388]; struct RaceSimCar cars[6]; };
        struct RaceHudResultsContext { int hdr; struct RaceSimView sim; };
        struct RaceHudResultsContext *ctx;
        struct RaceSimView *sim;
        if (i >= 6) break;
        if (ranked_car_indices[i] < 0) continue;
        {
            int index = ranked_car_indices[i];
            ctx = (struct RaceHudResultsContext *)&g_race_context;
            sim = &ctx->sim;
            car_data = (char *)&sim->cars[index];
        }
        leader_lap = *(short *)(car_data + 1588);
        winning_time = *(int *)(car_data + 1964);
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
#if GT2_HAS_EMBEDDED_RACE_LABELS
            char *msg = race_win_label;
            if (ranked_car_indices[0]) msg = race_lose_label;
#else
            char *msg = race_bonus_win_lose_messages;
            if (ranked_car_indices[0]) msg += 18;
#endif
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
        int extra = *(short *)(series + 2) > 1;
        if (extra) {
            if (*finish_frame >= standingsStart) {
                title = race_series_standings_title;
                rank_record_values_descending(series, ranked_car_indices);
                for (i = 0; ; i++) {
                    int start;
                    if (i >= car_count) break;
                    start = standingsStart + i * rowStep;
                    phase_frame = *finish_frame - start;
                    if (phase_frame < 0) break;
                    race_hud_draw_points_row(draw, phase_frame, i, ranked_car_indices[i], ((signed char *)series + ranked_car_indices[i])[136], &text, race_series_standings_row_color);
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
                    race_hud_draw_points_row(draw, phase_frame, i, ranked_car_indices[i], ((signed char *)series + ranked_car_indices[i])[142], &text, *(unsigned *)race_finish_time_row_color);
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

extern short gt_sin_tbl[];

/* Rotate a point using a 4096-unit turn and convert the result to HUD pixel offsets. */
static void race_hud_rotate_point(short *out, int angle, int x, int y)
{
    int cosine, sine;

    cosine = gt_sin_tbl[(angle & 0xfff) + 1024];
    sine = gt_sin_tbl[angle & 0xfff];
    out[0] = (((x * cosine) >> 12) - ((y * sine) >> 12) + 4) >> 4;
    out[1] = (((y * cosine) >> 12) + ((x * sine) >> 12) - 8) >> 4;
}

/* Build tick endpoints at 250 RPM intervals and return the dial scale index for the rounded-up RPM limit. */
static int race_hud_init_tachometer(unsigned char *meter, int dial_image_index)
{
    struct Tach {
        short mode, red, limit, max, ticks, warning;
        short marks[0][4];
    };
    struct Tach *tachometer = (struct Tach *)((char *)meter + 2176);
    int rpm_thousands, ticks, i, scale_index, outer = 641, inner = 516;
    short angle;

    tachometer->red = *(short *)((char *)meter + 962);
    tachometer->limit = *(short *)((char *)meter + 308);
    tachometer->mode = dial_image_index;
    rpm_thousands = (tachometer->limit + 999) / 1000;
    ticks = rpm_thousands * 4;
    tachometer->max = ticks * 250;
    tachometer->ticks = ticks;
    tachometer->warning = tachometer->red / 250;
    for (scale_index = 0; race_tachometer_scale_limits[scale_index] < rpm_thousands; scale_index++) {
        if (race_tachometer_scale_limits[scale_index] < 0)
            break;
    }
    for (i = 0; ; i++) {
        short *mark;
        if (i > ticks)
            break;
        angle = 1274 + i * 2412 / ticks;
        mark = tachometer->marks[i];
        race_hud_rotate_point(mark, angle, outer, 0);
        race_hud_rotate_point(mark + 2, angle, inner, 0);
    }
    return scale_index;
}

/* Builds a two-color needle quad from the descriptor's radii and half-widths, rotating it about the packed screen origin. */
static void race_hud_draw_gauge_needle_quad(unsigned int draw, int needle_angle, unsigned int packed_origin, unsigned int needle_descriptor)
{
    unsigned int quad_address;
    unsigned int vertex0_address;
    unsigned int rotation_angle;
    unsigned int first_color_command;
    unsigned int second_color;
    unsigned int first_half_width_address;
    unsigned int first_radius_address;
    unsigned int vertex0_radius;
    unsigned int vertex0_offset;
    unsigned int vertex1_address;
    unsigned int vertex1_radius;
    unsigned int vertex1_offset;
    unsigned int vertex2_address;
    unsigned int second_half_width_address;
    unsigned int second_radius_address;
    unsigned int vertex2_radius;
    unsigned int vertex2_offset;
    unsigned int vertex3_address;
    unsigned int vertex3_radius;
    unsigned int vertex3_offset;
    unsigned int vertex1_local_xy;
    unsigned int vertex0_screen_xy;
    unsigned int vertex2_local_xy;
    unsigned int vertex3_screen_xy;

    quad_address = (unsigned int)allocGradientQuad(draw);
    vertex0_address = quad_address + 4;
    rotation_angle = (unsigned int)(int)(short)needle_angle;
    first_color_command = *(unsigned int *)(void *)needle_descriptor | 0x38000000;
    *(unsigned int *)(void *)(16 + quad_address) = first_color_command;
    *(unsigned int *)(void *)quad_address = first_color_command;
    second_color = *(unsigned int *)(void *)(needle_descriptor + 4);
    *(unsigned int *)(void *)(quad_address + 24) = second_color;
    *(unsigned int *)(void *)(quad_address + 8) = second_color;
    first_half_width_address = needle_descriptor + 16;
    first_radius_address = needle_descriptor + 8;
    vertex0_radius = *(unsigned int *)(void *)first_radius_address;
    vertex0_offset = -*(unsigned int *)(void *)first_half_width_address;
    race_hud_rotate_point(vertex0_address, rotation_angle, vertex0_radius, vertex0_offset);
    vertex1_address = quad_address + 12;
    vertex1_radius = *(unsigned int *)(void *)first_radius_address;
    vertex1_offset = *(unsigned int *)(void *)first_half_width_address;
    race_hud_rotate_point(vertex1_address, rotation_angle, vertex1_radius, vertex1_offset);
    vertex2_address = quad_address + 20;
    second_half_width_address = needle_descriptor + 20;
    second_radius_address = needle_descriptor + 12;
    vertex2_radius = *(unsigned int *)(void *)second_radius_address;
    vertex2_offset = -*(unsigned int *)(void *)second_half_width_address;
    race_hud_rotate_point(vertex2_address, rotation_angle, vertex2_radius, vertex2_offset);
    vertex3_address = quad_address + 28;
    vertex3_radius = *(unsigned int *)(void *)second_radius_address;
    vertex3_offset = *(unsigned int *)(void *)second_half_width_address;
    race_hud_rotate_point(vertex3_address, rotation_angle, vertex3_radius, vertex3_offset);
    vertex1_local_xy = *(unsigned int *)(void *)vertex1_address;
    vertex0_screen_xy = *(unsigned int *)(void *)vertex0_address + packed_origin;
    *(unsigned int *)(void *)vertex0_address = vertex0_screen_xy;
    vertex2_local_xy = *(unsigned int *)(void *)vertex2_address;
    *(unsigned int *)(void *)vertex1_address = vertex1_local_xy + packed_origin;
    vertex3_screen_xy = *(unsigned int *)(void *)vertex3_address + packed_origin;
    *(unsigned int *)(void *)vertex2_address = vertex2_local_xy + packed_origin;
    *(unsigned int *)(void *)vertex3_address = vertex3_screen_xy;
}

void *ot_alloc_sprite(void *, unsigned int);
unsigned long *gpu_alloc_flat_quad(unsigned long *, unsigned long);
/* Centers the dial image and fills adjacent arc segments, switching to red at the configured redline. */
static void race_hud_draw_tachometer_dial(unsigned long *draw, RaceHudCarState *meter, int x, int y)
{
    struct Dial {
        short image, rpm_parameters[3], count, red;
        struct { int inner, outer; } point[1];
    } *dial = (struct Dial *)(2176 + (char *)meter);
    struct Image { unsigned int uv, size; unsigned short page; };
    int origin = (y << 16) | x;
    int color;
    int i, count, red;
    unsigned int *sprite = (unsigned int *)ot_alloc_sprite(draw, 0x2606060);
    x -= ((short *)&race_tachometer_dial_images[0][2])[dial->image * 6] >> 1;
    y -= ((short *)&race_tachometer_dial_images[0][2])[dial->image * 6 + 1] >> 1;
    sprite[0] = x + (y << 16);
    sprite[1] = ((struct Image *)race_tachometer_dial_images)[dial->image].uv;
    sprite[2] = ((struct Image *)race_tachometer_dial_images)[dial->image].size;
    gpu_alloc_draw_mode(draw, ((struct Image *)race_tachometer_dial_images)[dial->image].page | 0x20);
    count = dial->count;
    red = dial->red;
    color = 0x2505050;
    for (i = 0; i < count; i++) {
        int *quad;
        if (i >= red) color = 0x20000f4;
        quad = (int *)gpu_alloc_flat_quad(draw, color);
        quad[1] = dial->point[i].inner + origin;
        quad[2] = dial->point[i].outer + origin;
        quad[3] = dial->point[i + 1].inner + origin;
        quad[4] = dial->point[i + 1].outer + origin;
    }
    gpu_alloc_draw_mode(draw, 0);
}

/* Draws the layered tachometer needle, gear and speed readout, suppressing leading speed zeroes. */
static int race_hud_draw_tachometer_readout(unsigned long *draw, RaceHudCarState *meter_car, int x, int y)
{
    struct Gauge {
        unsigned char pad[1604], gear, state, gap[146];
        short speed;
        unsigned short value;
        unsigned char rest[426];
        short limit;
    } *g = meter_car;
    struct Image { unsigned int uv; unsigned int size; unsigned short page, pad; };
    unsigned int *sprite;
    short *rect;
    int angle, speed_remaining, digit, divisor, digits_started, i;
    int xy, color, visible;

    angle = g->speed * 2412 / g->limit;
    xy = (y << 16) | x;
    angle = (short)(angle + 1274);
    race_hud_draw_gauge_needle_quad((unsigned int)draw, angle, xy, (unsigned int)race_tachometer_needle_layer_a);
    race_hud_draw_gauge_needle_quad((unsigned int)draw, angle, xy, (unsigned int)race_tachometer_needle_layer_b);
    color = 0x284078;
    if (g->state != 1)
        color = 0x1c2644;
    sprite = (unsigned int *)ot_alloc_sprite(draw, color);
    sprite[0] = x + 23 - ((race_gear_images + 2)[race_gear_image_indices[g->gear] * 6] >> 1)
              + ((y + 2 - ((race_gear_images + 2)[race_gear_image_indices[g->gear] * 6 + 1] >> 1)) << 16);
    sprite[1] = ((struct Image *)race_gear_images)[race_gear_image_indices[g->gear]].uv;
    sprite[2] = ((struct Image *)race_gear_images)[race_gear_image_indices[g->gear]].size;
    gpu_alloc_draw_mode(draw, ((struct Image *)race_gear_images)->page | 32);
    rect = (short *)menu_alloc_clip(draw, 0x21e1e1e);
    rect[0] = x + 16;
    rect[1] = y - 6;
    rect[2] = 14;
    rect[3] = 16;
    gpu_alloc_draw_mode(draw, 64);
    sprite = (unsigned int *)ot_alloc_sprite(draw, 0x284078);
    sprite[0] = x + 18 - ((SPEED_UNIT_IMAGE + 2)[0] >> 1)
              + ((y + 40 - ((SPEED_UNIT_IMAGE + 2)[1] >> 1)) << 16);
    sprite[1] = ((struct Image *)SPEED_UNIT_IMAGE)->uv;
    sprite[2] = ((struct Image *)SPEED_UNIT_IMAGE)->size;
    gpu_alloc_draw_mode(draw, ((struct Image *)SPEED_UNIT_IMAGE)->page | 32);

    speed_remaining = (unsigned short)(g->value / 100U);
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
            sprite = (unsigned int *)ot_alloc_sprite(draw, 0x284078);
            sprite[0] = x - ((race_speed_digit_images + 2)[digit * 6] >> 1)
                      + ((y - ((race_speed_digit_images + 2)[digit * 6 + 1] >> 1)) << 16);
            sprite[1] = ((struct Image *)race_speed_digit_images)[digit].uv;
            sprite[2] = ((struct Image *)race_speed_digit_images)[digit].size;
        }
        divisor /= 10;
        x += 12;
        if (divisor == 1)
            digits_started = 1;
    }
    return (int)gpu_alloc_draw_mode(draw, ((struct Image *)race_speed_digit_images)->page | 32);
}

/* Draw the boost needle and gauge sprites when the car has a nonzero boost limit. Use separate pressure scales below and above the reference pressure. */
static void race_hud_draw_boost_gauge(unsigned int draw, RaceHudBoostInput *boost_car, unsigned int x, unsigned int y)
{
    struct Input {
        char pad[340];
        short limit;
        char rest[1560];
        short value;
    } *input = boost_car;
    struct Image {
        unsigned int uv, size;
        unsigned short page;
    } *image;
    unsigned int *sprite, *out;
    short *size;
    int boost_scale = 8192;
    int index = 0;
    int pressure_delta;
    int width;
    short angle;
    int limit = input->limit;

    if (limit) {
        pressure_delta = input->value;
        pressure_delta -= 4096;
        if (limit > 12288) boost_scale = 16384;
        if (pressure_delta < 0)
            angle = pressure_delta * 1365 / 4096 + 1706;
        else
            angle = pressure_delta * 1365 / boost_scale + 1706;
        race_hud_draw_gauge_needle_quad(draw, angle, (y << 16) | x, (unsigned int)race_boost_needle_layer_a);
        race_hud_draw_gauge_needle_quad(draw, angle, (y << 16) | x, (unsigned int)race_boost_needle_layer_b);

        out = (unsigned int *)ot_alloc_sprite(draw, 0x2606060);
        size = (gauge_face + 2);
        size += index * 6;
        sprite = out + index * 3;
        sprite[0] = x - (size[0] >> 1) + ((y - (size[1] >> 1)) << 16);
        size -= 2;
        image = (struct Image *)size;
        sprite[1] = image->uv;
        sprite[2] = image->size;
        gpu_alloc_draw_mode((unsigned long *)draw, image->page | 0x20);

        sprite = (unsigned int *)ot_alloc_sprite(draw, 0x2282828);
        width = (gauge_overlay + 2)[0];
        size = (gauge_overlay + 2);
        sprite[0] = x - (width >> 1) + ((y - (size[1] >> 1)) << 16);
        image = (struct Image *)(size - 2);
        sprite[1] = image->uv;
        sprite[2] = image->size;
        gpu_alloc_draw_mode((unsigned long *)draw, image->page);
    }
}

extern int g_race_hundredths_unit_text;
void drawTextWithFixedWidthDigitsRightAligned(void *, char *, int, int, int, int, int);
void format_clamped_hundredths(char *, unsigned int);
char *crt_strcat(char *, char *);

extern Vec3 race_hud_label_font_style;
extern int g_race_elapsed_time;
extern unsigned char g_race_timing_mode;
static const char race_hud_replay_time_open_bracket[] = "[";
static const char race_hud_replay_time_close_bracket[] = "]";
static const char race_hud_lap_number_format[] = "%d";
extern char race_hud_total_and_lap_time_labels[], g_lap_time_label;
extern struct RaceRecord g_selected_race_text_record;
extern void drawOpaqueGradientRect(void *, short *);
extern int race_get_logged_lap_time(void *, int);

/* Draws the live race rank emblem, lap counter, elapsed session timer, and
 * logged sector or lap-time rows at the given HUD anchor coordinates. */
static void race_hud_draw_position_and_times(unsigned long *draw, unsigned char *timing_car, int x, int y)
{
    struct Image {
        unsigned int uv, size;
        unsigned short page, pad;
    };
    unsigned char *base = &g_race_block_base;
    struct Times {
        int pad;
        short count;
        short pad2;
        struct { int time; int rest[4]; } entries[12];
        int total;
    } *times = (struct Times *)(base + RACE_LAP_LOG_OFFSET);
    int finished = ((unsigned char *)timing_car)[1832] != 0;
    unsigned char *settings = base + RACE_SETUP_OFFSET;
    int laps = settings[15];
    int mode = settings[10];
    int rows = 3;
    KeyText text, *key;
    char buf[64], number[8];
    char *p;
    int n, count, i, time, first_row_y, lap;
    unsigned int *sprite;

    if (*(short *)((char *)timing_car + 24) == 3)
        times = (struct Times *)(base + 0x10ac0);
    switch (mode) {
    case 0: case 2: case 4: case 11:
        n = ((signed char *)timing_car)[1916] - 1;
        if (n < 0) n = 0;
        if (n > 5) n = 5;
        sprite = (unsigned int *)ot_alloc_sprite(draw, 0x284078);
        sprite[0] = x + 68 - ((short)((unsigned short *)(race_positions + 2))[n * 6] >> 1)
                  + ((y + 14 - ((short)((unsigned short *)(race_positions + 2))[n * 6 + 1] >> 1)) << 16);
        sprite[1] = ((struct Image *)((race_positions + 2) - 2))[n].uv;
        sprite[2] = ((struct Image *)((race_positions + 2) - 2))[n].size;
        gpu_alloc_draw_mode(draw, ((struct Image *)race_speed_unit_images)[n].page);
        break;
    }
    initKeyText(&text, -1);
    key = &text;
    key->orderingTable = draw;
    applyFontStyle(&key->font, &race_hud_label_font_style);
    key->color = 0x284078;
    first_row_y = y + 76;
    switch (mode) {
    case 0: case 2: case 4: case 11:
        i = drawSpacedText(&text, race_hud_total_and_lap_time_labels, x + 4, y + 38, 0);
        n = drawSpacedText(&text, race_hud_total_and_lap_time_labels + 13, x + 4, y + 64, 0);
        if (i < n) i = n;
        race_hud_label_rect[0] = x + 2;
        race_hud_label_rect[2] = i + 5;
        race_hud_label_rect[1] = y + 33;
        drawOpaqueGradientRect(draw, race_hud_label_rect);
        race_hud_label_rect[1] = y + 59;
        drawOpaqueGradientRect(draw, race_hud_label_rect);
        time = (unsigned)g_race_elapsed_time / 3;
        if (finished)
            time = times->total;
        else
            time += (g_race_hud_time_frames & 15) * 1000 / 900;
        format_lap_record_time(buf, time);
        drawNumericTextRightAligned(&text, buf, x + 70, y + 49, 7, 5, 0, 2);
        break;
    case 7: case 8: case 9:
        y -= 18;
    case 1: case 6: case 10:
        first_row_y = y + 50;
        rows = 6;
        i = drawSpacedText(&text, &g_lap_time_label, x + 4, y + 38, 0);
        race_hud_label_rect[0] = x + 2;
        race_hud_label_rect[2] = i + 5;
        race_hud_label_rect[1] = y + 33;
        drawOpaqueGradientRect(draw, race_hud_label_rect);
        break;
    case 3:
    {
        int sub = g_race_timing_mode;
        first_row_y = y + 38;
        if (sub < 4) {
            if (sub >= 2)
                first_row_y = y + 20;
        }
        i = drawSpacedText(&text, &g_lap_time_label, x + 4, first_row_y, 0);
        race_hud_label_rect[0] = x + 2;
        race_hud_label_rect[2] = i + 5;
        race_hud_label_rect[1] = first_row_y - 5;
        drawOpaqueGradientRect(draw, race_hud_label_rect);
        first_row_y += 12;
        break;
    }
    }
    count = times->count;
    if (!g_split_recording_disabled) {
        int prior_lap_rows = rows - 1;
        int start;
        if (finished) {
            start = count - 1;
            start -= prior_lap_rows;
        } else {
            start = count - prior_lap_rows;
        }
        for (i = start; ; i++) {
            if (i < count) {
                int lap_time_offset;
                if (i < 0) continue;
                lap_time_offset = i * 20 + 8;
                format_lap_record_time(buf, *(int *)((char *)times + lap_time_offset));
                drawNumericTextRightAligned(&text, buf, x + 70, first_row_y, 7, 5, 0, 2);
                first_row_y += 9;
            } else break;
        }
    } else {
        time = race_get_logged_lap_time(times, race_get_car_display_lap((char *)timing_car + 44) - 1);
        format_lap_record_time(buf, time);
        i = drawNumericTextRightAligned(&text, buf, x + 70, first_row_y, 7, 5, 0, 2);
        drawNumericTextRightAligned(&text, race_hud_replay_time_open_bracket, x + 70 - i, first_row_y, 7, 5, 0, 2);
        drawSpacedText(&text, race_hud_replay_time_close_bracket, x + 70, first_row_y, 0);
        first_row_y += 9;
    }
    if (!finished) {
        time = (unsigned)g_race_elapsed_time / 3 - *(int *)((char *)timing_car + 1964);
        time += (g_race_hud_time_frames & 15) * 1000 / 900;
        format_lap_record_time(buf, time);
        drawNumericTextRightAligned(&text, buf, x + 70, first_row_y, 7, 5, 0, 2);
    }
    switch (mode) {
    case 0: case 1: case 2: case 4: case 6: case 10: case 11:
        drawSpacedText(&text, (char *)&g_selected_race_text_record, x + 4, y + 8, 0);
        applyFontStyle(&text.font, &race_pause_font_style);
        lap = *(short *)((char *)timing_car + 1588);
        if (lap <= 0) lap = 1;
        if (laps < lap) lap = laps;
        p = buf;
        x += 12;
        switch (mode) {
        case 1: case 6: case 10:
            if (lap > 999) lap = 999;
            crt_sprintf_gtos_alias(number, race_hud_lap_number_format, lap);
            n = crt_strlen(number);
            for (i = 0; i < n; i++)
                *p++ = number[i] - '0';
            x += (4 - n) * 8;
            break;
        default:
            n = lap / 10;
            if (n) *p++ = n;
            else x += 8;
            *p++ = lap - n * 10;
            *p++ = 11;
            n = laps / 10;
            if (n) *p++ = n;
            *p++ = laps - n * 10;
        }
        *p = -1;
        p = buf;
        while ((n = *p++) >= 0) {
            sprite = (unsigned int *)ot_alloc_sprite(draw, 0x284078);
            sprite[0] = x - ((short)((unsigned short *)(race_gear_images + 2))[n * 6] >> 1)
                      + ((y + 19 - ((short)((unsigned short *)(race_gear_images + 2))[n * 6 + 1] >> 1)) << 16);
            sprite[1] = ((struct Image *)((race_gear_images + 2) - 2))[n].uv;
            sprite[2] = ((struct Image *)((race_gear_images + 2) - 2))[n].size;
            x += 8;
        }
        gpu_alloc_draw_mode(draw, (unsigned short)race_gear_images[4]);
        break;
    }
}

/* Draws the record time and suppresses its secondary value when the time is unset. */
static void race_hud_draw_record_time_and_value(KeyText *draw, struct InputStream *stream, int x, int y)
{
    char text[16];

    format_lap_record_time(text, stream->length);
    drawNumericTextRightAligned(draw, text, x + 3, y, 7, 5, 0, 2);
    format_clamped_hundredths(text, stream->size);
    crt_strcat(text, &g_race_hundredths_unit_text);
    if (~stream->length)
        drawTextWithFixedWidthDigitsRightAligned(draw, text, x, y + 9, 0, 3, -1);
}

typedef struct {
    unsigned short left;
    unsigned short top;
    unsigned short width;
    unsigned short height;
} RaceHudLicenseMarkerRect;
typedef struct {
    unsigned short left;
    unsigned short top;
    unsigned short width;
    unsigned short height;
} RaceHudLicenseMarkerBorderRect;

/* Draws a right-aligned license target time beside a bordered medal-color marker. */
static void race_hud_draw_license_target_time(KeyText *draw, int target_time, int x, int y, int layer, int color)
{
    struct Rect *r;
    char text[16];

    format_lap_record_time(text, target_time);
    drawNumericTextRightAligned(draw, text, x + 3, y, 7, 5, 0, 2);
    x -= 54;
    r = (struct Rect *)menu_alloc_clip(layer, color);
    r->x = x;
    r->y = y - 6;
    r->w = 4;
    r->h = 4;
    r = (struct Rect *)menu_alloc_clip(layer, 0);
    r->x = x - 1;
    r->y = y - 7;
    r->w = 6;
    r->h = 6;
}

/* Displays the selected record as a time or a value in hundredths, substituting dashes for an unset value. */
static void race_hud_draw_special_record(KeyText *draw, const int *entry, int x, int y, int showValue)
{
    char text[64];

    if (showValue) {
        format_clamped_hundredths(text, entry[1]);
        crt_strcat(text, &g_race_hundredths_unit_text);
        if (!~entry[1])
            strcpy(text, "----");
        drawTextWithFixedWidthDigitsRightAligned(draw, text, x, y, 0, 3, -1);
    } else {
        format_lap_record_time(text, entry[1]);
        drawNumericTextRightAligned(draw, text, x + 3, y, 7, 5, 0, 2);
    }
}

typedef struct {
    unsigned char pad_0x0[1176];
    short left_wheel_angle;
    unsigned char pad_0x49a[102];
    short right_wheel_angle;
    unsigned char pad_0x502[658];
    signed char steering_direction;
} RaceHudSteeringCar;
typedef struct {
    unsigned int packed_screen_xy;
    unsigned int packed_uv_clut;
    unsigned int packed_dimensions;
} RaceHudLeftSteeringSprite;
typedef struct {
    unsigned int packed_screen_xy;
    unsigned int packed_uv_clut;
    unsigned int packed_dimensions;
} RaceHudRightSteeringSprite;

extern char race_hud_record_panel_labels[];
extern int g_race_hud_second_record_base;
extern struct TimeTable *g_best_lap_split_table;

/* Selects the record display by race type: no panel for mode 0, license targets for 3, special records for 79, and paired records otherwise. */
static void race_hud_draw_record_panel(unsigned long *draw, RaceHudCarState *unused_car, int x, int y)
{
    KeyText text;
    KeyText *label;
    unsigned char *other = (unsigned char *)&g_race_hud_second_record_base;
    int show_first_record = 1, show_second_record = 1, show_special_record = 0;
    int *entry = 0;
    int showValue = 0;
    struct RaceBlock *state = race_active_block(&g_race_block_base);
    int mode = state->race_type;
    unsigned char *license_targets;
    int width;

    initKeyText(&text, -1);
    label = &text;
    label->orderingTable = draw;
    applyFontStyle(&label->font, &race_hud_label_font_style);
    label->color = 0x284078;
    switch (mode) {
    case 0:
        return;
    case 9:
    {
        unsigned char *base = &g_race_block_base;
        showValue = 1;
        show_first_record = show_second_record = 0;
        show_special_record = 1;
        entry = (int *)(base + 0x3bd4);
        break;
    }
    case 7:
    {
        unsigned char *base = &g_race_block_base;
        show_first_record = show_second_record = 0;
        show_special_record = 1;
        entry = (int *)(base + 0x3a8c);
        break;
    }
    case 8:
    {
        unsigned char *base = &g_race_block_base;
        show_first_record = show_second_record = 0;
        show_special_record = 1;
        entry = (int *)(base + 0x3b30);
        break;
    }
    case 3:
    {
        unsigned char *base = &g_race_block_base;
        show_second_record = show_first_record = 0;
        race_hud_draw_record_time_and_value(&text, (void *)(base + (0x1418 + state->license_class_index * 1640) + state->license_test_index * 164 + 4), x, y + 32);
        license_targets = (unsigned char *)packed_directory_find_row_by_name(g_license_test_table_directory, (char *)base + 0xbf8c) + 68;
        race_hud_draw_license_target_time(&text, race_decode_record_time_ms(license_targets, 1), x, y + 58, (int)draw, 0x64c0e0);
        race_hud_draw_license_target_time(&text, race_decode_record_time_ms(license_targets, 2), x, y + 67, (int)draw, 0xe0c070);
        race_hud_draw_license_target_time(&text, race_decode_record_time_ms(license_targets, 3), x, y + 76, (int)draw, 0x1050a0);
        break;
    }
    }
    width = drawSpacedTextRightAligned(&text, race_hud_record_panel_labels, x, y + 20, 0);
    race_hud_label_rect[0] = x - width - 2;
    race_hud_label_rect[2] = width + 5;
    race_hud_label_rect[1] = y + 15;
    drawOpaqueGradientRect(draw, race_hud_label_rect);
    if (show_second_record) {
        width = drawSpacedTextRightAligned(&text, race_hud_record_panel_labels + 7, x, y + 58, 0);
        race_hud_label_rect[0] = x - width - 2;
        race_hud_label_rect[2] = width + 5;
        race_hud_label_rect[1] = y + 53;
        drawOpaqueGradientRect(draw, race_hud_label_rect);
    }
    if (show_first_record)
        race_hud_draw_record_time_and_value(&text, (void *)g_best_lap_split_table, x, y + 32);
    if (show_second_record)
        race_hud_draw_record_time_and_value(&text, (void *)(other + 208), x, y + 70);
    if (show_special_record)
        race_hud_draw_special_record(&text, entry, x, y + 32, showValue);
}

extern char race_time_warning_label[];
extern char race_time_notification_messages[];

/* Fades the time difference, recorded time and status message independently, using warning colors when requested. */
static void race_hud_draw_time_notifications(unsigned long *draw, RaceHudCarState *notification_car, int x, int y)
{
    struct Display {
        char pad[524];
        signed char warning, type;
        short timer, diffTimer, messageTimer;
        unsigned int time;
        char *label;
        unsigned int previous, current;
    } *d = (struct Display *)(2176 + (char *)notification_car);
    KeyText local, *text, *labelText, *timeText, *messageText;
    char buf[16];
    unsigned int color, labelColor;
    int warning = d->warning != 0;
    int fade, timer;
    enum { fadeFrames = GT2_HALF_SECOND_FRAMES };
    char *message;
    initKeyText(&local, -1);
    text = &local;
    text->orderingTable = draw;
    text->flags = (text->flags & ~0x600000) | 0x200000;
    timer = d->diffTimer;
    if (timer > 0) {
        color = 0x606060;
        fade = 0;
        if (d->current < d->previous)
            color = 0x2e6010;
        if (d->current > d->previous)
            color = 0x61060;
        if (warning)
            color = 0xa1e50;
        if (timer <= fadeFrames) {
            fade = (fadeFrames - timer) * 128 / fadeFrames;
            color |= 0x2000000;
        }
        if (d->previous != -1) {
            applyFontStyle(&text->font, &race_hud_label_font_style);
            text->color = menu_interpolate_color((unsigned char *)&color, race_hud_notification_fade_color, fade, 128);
            format_lap_time_difference(buf, d->previous, d->current);
            drawNumericTextCentered(text, buf, x, y - 16, 7, 5, 0, 2);
        }
    }
    timer = d->timer;
    if (timer > 0) {
        fade = 0;
        color = 0x1e5a78;
        labelColor = 0x285a78;
        if (warning)
            color = 0xa1e50;
        if (timer <= fadeFrames) {
            fade = (fadeFrames - timer) * 128 / fadeFrames;
            color |= 0x2000000;
            labelColor |= 0x2000000;
        }
        if (d->label) {
            applyFontStyle(&local.font, &race_hud_label_font_style);
            {
                unsigned int value = menu_interpolate_color((unsigned char *)&labelColor, race_hud_notification_fade_color, fade, 128);
                labelText = &local;
                labelText->color = value;
            }
            drawSpacedTextCentered(labelText, d->label, x, y - 26, 1);
        }
        applyFontStyle(&local.font, &race_pause_font_style);
        {
            unsigned int value = menu_interpolate_color((unsigned char *)&color, race_hud_notification_fade_color, fade, 128);
            timeText = &local;
            timeText->color = value;
        }
        format_lap_record_time(buf, d->time);
        drawNumericTextCentered(timeText, buf, x, y, 8, 6, 0, 0);
        if (warning) {
            drawSpacedTextCentered(timeText, race_time_warning_label, x, y + 16, 0);
        }
    }
    timer = d->messageTimer;
    if (timer > 0) {
        message = race_time_notification_messages;
        if (d->type == 2) {
            message += GT2_HUD_NEXT_MESSAGE_OFFSET;
        }
        color = 0xa1e50;
        fade = 0;
        if (timer <= fadeFrames) {
            fade = (fadeFrames - timer) * 128 / fadeFrames;
            color |= 0x2000000;
        }
        applyFontStyle(&local.font, &race_pause_font_style);
        {
            unsigned int value = menu_interpolate_color((unsigned char *)&color, race_hud_notification_fade_color, fade, 128);
            messageText = &local;
            messageText->color = value;
        }
        drawSpacedTextCentered(messageText, message, x, y + 32, 0);
    }
}


/* Scales each of the three pedal inputs from 4096 units to a 21-pixel bar and draws the gauge face. */
static void race_hud_draw_pedal_inputs(unsigned long *draw, RaceHudCarState *pedal_car, int x, int y)
{
    struct CarInput {
        char pad[0x63c];
        short values[3];
    } *input = pedal_car;
    int pedal_levels[3];
    int i;
    unsigned int *sprite;
    short *size;
    struct Image {
        unsigned int uv, size;
        unsigned short page;
    } *image;

    pedal_levels[0] = input->values[0];
    pedal_levels[1] = input->values[1];
    pedal_levels[2] = input->values[2];
    for (i = 0; i < 3; i++) {
        short *rect = (short *)menu_alloc_clip(draw, race_pedal_bar_colors[i]);
        int height = pedal_levels[i] * 21 / 4096;

        rect[0] = x + (signed char)race_pedal_bar_x_offsets[i];
        rect[1] = y - (short)(height - 6);
        rect[2] = 6;
        rect[3] = height;
    }
    sprite = (unsigned int *)ot_alloc_sprite(draw, 0x808080);
    size = (pedal_gauge + 2);
    sprite[0] = x - (size[0] >> 1) + ((y - (size[1] >> 1)) << 16);
    image = (struct Image *)(size - 2);
    sprite[1] = image->uv;
    sprite[2] = image->size;
    gpu_alloc_draw_mode(draw, image->page | 0x20);
}

/* Draws both wheel angles and highlights the indicator corresponding to the steering direction. */
static void race_hud_draw_steering_inputs(unsigned long *draw, RaceHudSteeringCar *car, int x, int y)
{
    struct Image {
        unsigned int uv;
        unsigned short w, h, page;
    } *image;
    int angles[2];
    int i, wheel_origin, steering_direction, color;
    int dx, dy, pos;
    int *quad;
    unsigned int *sprite;

    angles[0] = car->left_wheel_angle;
    angles[1] = car->right_wheel_angle;
    wheel_origin = ((y - 8) << 16) | (x - 7);
    for (i = 0; i < 2; i++) {
        int angle = -angles[i];

        quad = (int *)gpu_alloc_flat_quad(draw, 0x3c6428);
        race_hud_rotate_point((short *)&quad[1], (short)angle, -28, -76);
        race_hud_rotate_point((short *)&quad[2], (short)angle, 28, -76);
        race_hud_rotate_point((short *)&quad[3], (short)angle, -28, 76);
        race_hud_rotate_point((short *)&quad[4], (short)angle, 28, 76);
        quad[1] += wheel_origin;
        quad[2] += wheel_origin;
        quad[3] += wheel_origin;
        quad[4] += wheel_origin;

        quad = (int *)gpu_alloc_flat_quad(draw, 0);
        race_hud_rotate_point((short *)&quad[1], (short)angle, -51, -99);
        race_hud_rotate_point((short *)&quad[2], (short)angle, 51, -99);
        race_hud_rotate_point((short *)&quad[3], (short)angle, -51, 99);
        race_hud_rotate_point((short *)&quad[4], (short)angle, 51, 99);
        quad[1] += wheel_origin;
        quad[2] += wheel_origin;
        quad[3] += wheel_origin;
        quad[4] += wheel_origin;
        wheel_origin = ((y - 8) << 16) | (x + 7);
    }

    image = (struct Image *)race_steering_indicator_images;
    steering_direction = car->steering_direction;
    color = 0x303030;
    if (steering_direction > 0)
        color = 0x4080;
    sprite = (unsigned int *)ot_alloc_sprite(draw, color);
    dx = ((short)image->w >> 1) + 6;
    pos = x - dx;
    dy = ((short)image->h >> 1) - 6;
    dy = y - dy;
    pos += dy << 16;
    sprite[0] = pos;
    sprite[1] = image->uv;
    sprite[2] = *(unsigned int *)&image->w;
    gpu_alloc_draw_mode(draw, image->page);

    image++;
    color = 0x303030;
    if (steering_direction < 0)
        color = 0x4080;
    sprite = (unsigned int *)ot_alloc_sprite(draw, color);
    dx = ((short)image->w >> 1) - 10;
    pos = x - dx;
    dy = ((short)image->h >> 1) - 6;
    dy = y - dy;
    pos += dy << 16;
    sprite[0] = pos;
    sprite[1] = image->uv;
    sprite[2] = *(unsigned int *)&image->w;
    gpu_alloc_draw_mode(draw, image->page);
}

extern int g_race_tire_wear_enabled;
extern unsigned int race_get_mode_rule_class(void);

/* Draw each tire's level and separately colored status layer when tire wear or the race rule class enables them. */
static void race_hud_draw_tire_status(unsigned long *draw, unsigned char *car, int x, int y)
{
    struct Image {
        unsigned int uv;
        unsigned short w, h, page;
    } *image, *right;
    typedef struct { int v[4]; } WheelValues;
    WheelValues wheels[4];
    WheelValues *wheel_red, *wheel_green, *wheel_blue, *level;
    unsigned int base;
    int i, axle_index, row, pos;
    unsigned int color;
    unsigned int *sprite;
    unsigned char *wheel;

    if (!g_race_tire_wear_enabled && race_get_mode_rule_class() != 2)
        return;
    wheels[0].v[0] = car[1198];
    wheels[0].v[1] = car[1302];
    wheels[0].v[2] = car[1406];
    wheels[0].v[3] = car[1510];
    i = 0;
    base = (unsigned int)&wheels;
    wheel = car + 44;
    for (;;) {
        unsigned int green, blue;
        int value;

        if (i >= 4)
            break;
        do {
            value = i * sizeof(int);
            color = value + base;
            green = color;
            value = color;
        } while (0);
        color += sizeof(WheelValues);
        green += 2 * sizeof(WheelValues);
        blue = value;
        value = (char)wheel[1183];
        blue += 3 * sizeof(WheelValues);
        race_value_to_rgb(value, (int *)color, (int *)green, (int *)blue);
        wheel += 104;
        i++;
    }

    wheel_red = wheels + 1;
    wheel_green = wheels + 2;
    wheel_blue = wheels + 3;
    level = wheels;
    row = y - 8;
    for (axle_index = 0; ; axle_index++) {
        if (axle_index >= 2)
            return;
        image = (struct Image *)race_left_tire_level_image;
        color = menu_interpolate_color(race_tire_level_low_color, race_tire_level_high_color, level->v[axle_index * 2], 256);
        sprite = (unsigned int *)ot_alloc_sprite(draw, color);
        pos = x - ((short)image->w >> 1);
        pos += (row - ((short)image->h >> 1)) << 16;
        sprite[0] = pos;
        sprite[1] = image->uv;
        sprite[2] = *(unsigned int *)&image->w;
        gpu_alloc_draw_mode(draw, image->page);

        image--;
        color = wheel_red->v[axle_index * 2] | (wheel_green->v[axle_index * 2] << 8) | (wheel_blue->v[axle_index * 2] << 16);
        sprite = (unsigned int *)ot_alloc_sprite(draw, color);
        pos = x - ((short)image->w >> 1);
        pos += (row - ((short)image->h >> 1)) << 16;
        sprite[0] = pos;
        sprite[1] = image->uv;
        sprite[2] = *(unsigned int *)&image->w;
        gpu_alloc_draw_mode(draw, image->page);

        right = (struct Image *)race_right_tire_images;
        image += 2;
        color = menu_interpolate_color(race_tire_level_low_color, race_tire_level_high_color, level->v[axle_index * 2 + 1], 256);
        sprite = (unsigned int *)ot_alloc_sprite(draw, color);
        pos = x - ((short)image->w >> 1);
        pos += (row - ((short)image->h >> 1)) << 16;
        sprite[0] = pos;
        sprite[1] = right->uv;
        sprite[2] = *(unsigned int *)&image->w;
        gpu_alloc_draw_mode(draw, image->page);

        image++;
        color = wheel_red->v[axle_index * 2 + 1] | (wheel_green->v[axle_index * 2 + 1] << 8) | (wheel_blue->v[axle_index * 2 + 1] << 16);
        sprite = (unsigned int *)ot_alloc_sprite(draw, color);
        pos = x - ((short)image->w >> 1);
        pos += (row - ((short)image->h >> 1)) << 16;
        sprite[0] = pos;
        sprite[1] = image->uv;
        sprite[2] = *(unsigned int *)&image->w;
        gpu_alloc_draw_mode(draw, image->page);

        row = y + 8;
    }
}

static const char race_hud_default_car_message[] = "";
extern char race_hud_car_message_1[];
extern char race_hud_car_message_7[];
extern char race_hud_car_message_8[];
extern char race_hud_car_message_9[];
extern char race_hud_car_message_10[];
extern char race_hud_car_message_11[];
extern char race_hud_car_message_4[];
extern char race_hud_car_message_5[];
extern char race_hud_car_message_6[];
extern char race_hud_car_message_2[];
extern char race_hud_car_message_3[];
extern char race_hud_car_message_12[];
extern int measureSpacedText(void *font, char *s, int spacing);

/* Center the car's selected HUD message at the supplied position. Message codes 1 through 12 select individual labels; other codes use the default label. */
static void race_hud_draw_car_message(unsigned long *draw, RaceHudMessageInput *message_car, int x, int y)
{
    KeyText local;
    KeyText *text;
    char *label = (char *)race_hud_default_car_message;
    int width;

    initKeyText(&local, -1);
    text = &local;
    text->orderingTable = draw;
    applyFontStyle(&text->font, &race_pause_font_style);
    text->flags &= ~0x600000;
    text->color = 0x020c1879;
    switch (((unsigned char *)message_car)[0x790]) {
    case 1: label = race_hud_car_message_1; break;
    case 7: label = race_hud_car_message_7; break;
    case 8: label = race_hud_car_message_8; break;
    case 9: label = race_hud_car_message_9; break;
    case 10: label = race_hud_car_message_10; break;
    case 11: label = race_hud_car_message_11; break;
    case 4: label = race_hud_car_message_4; break;
    case 5: label = race_hud_car_message_5; break;
    case 6: label = race_hud_car_message_6; break;
    case 2: label = race_hud_car_message_2; break;
    case 3: label = race_hud_car_message_3; break;
    case 12: label = race_hud_car_message_12; break;
    }
    width = measureSpacedText(&local, label, 0);
    drawSpacedText(&local, label, x - (width >> 1), y, 0);
}

extern char g_car_resource_workspace[];
extern unsigned char g_race_render_options[];
extern void volume_read_file_alt(unsigned int, void *);
extern void *gpu_upload_tim_block_to_rect(void *, void *);

/* Upload HUD textures once per view and reset the per-car meters, countdown and finish display for each race. */
void race_hud_init(unsigned char *view)
{
    unsigned char *dial_u, *dial_v, *cars, *config, *images;
    struct Block { unsigned size; short x, y, w, h; } *block;
    struct { short x, y, w, h; } rect;
    unsigned char *hud = view;
    unsigned int *pack = (unsigned int *)g_car_resource_workspace;
    unsigned char *race;
    int i, offset;

    g_race_hud_time_frames = 0;
    if (!hud[743]) {
        volume_read_file_alt(GT2_VOL_HUD_PACK, pack);
        block = (struct Block *)((char *)pack + pack[1] + 8);
        rect.x = 512;
        rect.y = 0;
        rect.w = block->w;
        rect.h = block->h;
        gpu_upload_tim_block_to_rect(block, &rect);
    }
    i = 0;
    config = g_race_car_resource_table;
    cars = g_race_render_options;
    images = (unsigned char *)race_tachometer_dial_images;
    dial_v = images + 1;
    dial_u = images;
    for (offset = 388; ; dial_v += 12, dial_u += 12, offset += 2880, i++) {
        unsigned char *meter;
        int dial_pack_index;
        if (i >= config[90])
            break;
        meter = (unsigned char *)(offset + (unsigned int)cars);
        *(short *)(meter + 2702) = *(short *)(meter + 2704) = *(short *)(meter + 2706) = 0;
        dial_pack_index = race_hud_init_tachometer(meter, i) + 1;
        if (!hud[743]) {
            unsigned int *entry = pack;
            unsigned int *tim;
            entry += dial_pack_index;
            tim = (unsigned int *)((char *)pack + entry[1]);
            block = (struct Block *)(tim + 2);
            if ((tim[1] >> 3) & 1)
                block = (struct Block *)((char *)block + tim[2]);
            rect.x = 512 + (*dial_u >> 2);
            rect.y = *dial_v;
            rect.w = block->w;
            rect.h = block->h;
            gpu_upload_tim_block_to_rect(block, &rect);
        }
    }
    hud[743] = 1;
    race = (unsigned char *)&g_race_context;
    race_hud_init_countdown((short *)(race + 23844), *(unsigned short *)(race + 32));
    race_hud_init_finish_display((short *)(race + 23846));
}

static inline void *race_hud_get_simulation(void *ctx) { return (char *)ctx + 4; }
/* Tick each car's notification timers and advance the shared countdown and finish sequence. Return zero when the finish sequence completes. */
int race_hud_update(unsigned char *view, int *input)
{
    struct CarMeter {
        char pad[526];
        short time_display_timer;
        short time_difference_timer;
        short message_display_timer;
    };
    struct RaceCar {
        char pad[2880];
    };
    struct RaceHudUpdateSimulation {
        char pad[388];
        struct RaceCar cars[6];
        char pad2[23840 - 388 - 6 * 2880];
        short countdown;
        short finish;
    };
    struct RaceHudUpdateContext {
        int hdr;
        struct RaceHudUpdateSimulation sim;
    };
    struct RaceHudUpdateContext *ctx = (struct RaceHudUpdateContext *)&g_race_context;
    struct RaceHudUpdateSimulation *sim = &ctx->sim;
    int i;

    for (i = 0; i < race_active_block(&g_race_block_base)->car_count; i++) {
        struct CarMeter *car_meter;
        struct CarMeter *message_meter;
        int offset = 388 + i * sizeof(struct RaceCar);
        struct RaceHudUpdateSimulation *state = race_hud_get_simulation(ctx);
        car_meter = (struct CarMeter *)(offset + (unsigned int)state + 2176);
        message_meter = car_meter;
        if (car_meter->time_display_timer > 0)
            car_meter->time_display_timer--;
        if (car_meter->time_difference_timer > 0)
            car_meter->time_difference_timer--;
        if (message_meter->message_display_timer > 0)
            message_meter->message_display_timer--;
    }
    if (g_race_elapsed_time)
        g_race_hud_time_frames++;
    race_hud_update_countdown_audio(&sim->countdown, view);
    return race_hud_update_finish_display(&sim->finish, input);
}

/* Draw the single-view race HUD, selecting gauges and input indicators according to the camera HUD mode. */
void race_hud_draw_single_view(void *view, void *car, void *camera)
{
    enum { topOffset = GT2_HUD_TOP_OFFSET, lowerOffset = GT2_HUD_LOWER_OFFSET, messageY = GT2_HUD_MESSAGE_Y, mapY = GT2_HUD_MAP_Y };
    struct RaceView { char pad[140]; void *draw; };
    char *race = (char *)&g_race_context;
    char *sim = race + 4;
    unsigned char *settings;
    int hud_mode;
    void *draw = ((struct RaceView *)view)->draw;
    if (race_active_block(&g_race_block_base)->race_type == 12)
        return;
    race_hud_draw_countdown((short *)(race + 23844), draw);
    race_hud_draw_finish_results(race + 23846, draw);
    race_hud_draw_car_message(draw, car, 160, messageY);
    race_hud_draw_time_notifications(draw, car, 160, 96 + topOffset);
    if (!((unsigned char *)sim)[24])
        goto normal;
    switch (hud_mode = ((unsigned char *)camera)[263]) {
    case 2:
        race_hud_draw_pedal_inputs(draw, car, 192, 208 + lowerOffset);
        race_hud_draw_steering_inputs(draw, car, 150, 204 + lowerOffset);
    case 1:
    normal:
        race_hud_draw_record_panel(draw, car, 308, 16 + topOffset);
        race_hud_draw_tachometer_readout(draw, car, 276, 180 + lowerOffset);
        race_hud_draw_tachometer_dial(draw, car, 276, 180 + lowerOffset);
        race_hud_draw_boost_gauge((unsigned int)draw, car, 224, 204 + lowerOffset);
        race_hud_draw_tire_status(draw, car, 296, 124 + lowerOffset);
        settings = (unsigned char *)race_active_block(&g_race_block_base);
        if (settings[10] != 3 || !settings[11])
            race_draw_minimap(sim, draw, 16, mapY, 0);
    case 0:
        race_hud_draw_position_and_times(draw, car, 12, 16 + topOffset);
    }
}

extern char race_hud_replay_car_heading[];

/* Draw the replay heading and selected car's setup name when split recording is disabled. */
void race_hud_draw_replay_car_name(void *view, int car_index)
{
    struct RaceView { char pad[140]; void *draw; };
    struct Entry { char rowMode[144]; char text[64]; };
    KeyText local;
    KeyText *text;

    if (g_split_recording_disabled) {
        unsigned char *base = &g_race_block_base;
        int offset = RACE_SETUP_OFFSET;
        unsigned char *block = base + offset;
        struct Entry *entry = (struct Entry *)(block + (92 + car_index * sizeof(struct Entry)));
        void *draw = ((struct RaceView *)view)->draw;

        initKeyText(&local, -1);
        text = &local;
        text->orderingTable = draw;
        applyFontStyle(&text->font, &race_hud_label_font_style);
        text->flags = (text->flags & ~0x600000) | 0x200000;
        text->color = 0x606060;
        drawSpacedText(text, race_hud_replay_car_heading, 16, GT2_HUD_REPLAY_HEADING_Y, 0);
        drawSpacedText(text, entry->text, 16, GT2_HUD_REPLAY_ENTRY_Y, 0);
    }
}

struct ViewCam;

/* Draw the selected player's split-screen HUD and divider. Only the upper view submits the shared countdown and finish results. */
void race_hud_draw_split_view(void *view, void *car, struct ViewCam *cam)
{
    struct RaceView { char pad[140]; void *draw; };
    char *race = (char *)&g_race_context;
    char *sim = race + 4;
    int bottom_view = ((short *)car)[6];
    void *draw = ((struct RaceView *)view)->draw;
    short *rect;
    int y;
    enum { hudOffset = GT2_HUD_TOP_OFFSET, lowerOffset = GT2_HUD_LOWER_OFFSET };

    if (!bottom_view) {
        race_hud_draw_countdown((short *)(race + 23844), draw);
        race_hud_draw_finish_results(race + 23846, draw);
    }
    rect = (short *)menu_alloc_clip(draw, 0xc6c6c6);
    rect[0] = 0;
    rect[1] = 119 + hudOffset;
    rect[2] = 320;
    rect[3] = 2;
    race_hud_draw_car_message(draw, car, 160, !bottom_view ? 80 + hudOffset : 192 + hudOffset);
    race_hud_draw_time_notifications(draw, car, 160, !bottom_view ? 48 + hudOffset : 156 + hudOffset);
    if (!((unsigned char *)sim)[24])
        goto normal;
    switch (((unsigned char *)cam)[263]) {
    case 2:
        race_hud_draw_pedal_inputs(draw, car, 192, !bottom_view ? 96 + lowerOffset : 208 + lowerOffset);
        race_hud_draw_steering_inputs(draw, car, 150, !bottom_view ? 98 + lowerOffset : 210 + lowerOffset);
    case 1:
    normal:
        race_hud_draw_record_panel(draw, car, 308, !bottom_view ? 16 + hudOffset : 124 + hudOffset);
        y = !bottom_view ? 68 + lowerOffset : 180 + lowerOffset;
        race_hud_draw_tachometer_readout(draw, car, 276, y);
        race_hud_draw_tachometer_dial(draw, car, 276, y);
        race_hud_draw_boost_gauge((unsigned int)draw, car, 224, !bottom_view ? 92 + lowerOffset : 204 + lowerOffset);
        race_hud_draw_tire_status(draw, car, 296, !bottom_view ? 28 + lowerOffset : 140 + lowerOffset);
    case 0:
        race_hud_draw_position_and_times(draw, car, 12, !bottom_view ? 16 + hudOffset : 124 + hudOffset);
    }
}

/* Upload both sprite images and their palettes from entries 7 and 10 of the texture pack. */
void race_load_sprite_texture_pair(unsigned char *draw, unsigned int *pack)
{
    upload_tim_to_vram((char *)pack + pack[7], &race_sprite_48_clut_rect, &race_sprite_48_image_rect);
    upload_tim_to_vram((char *)pack + pack[10], &race_sprite_32_clut_rect, &race_sprite_32_image_rect);
}

struct SpriteEntry {
    short kind, next, size, brightness, angle;
    int x, y, z;
};
struct SpriteList {
    short reserved[9], first, reserved2[2];
};
struct SpriteView {
    int reserved[8], x, y, z, reserved2[14];
    unsigned int *ot;
};
struct SpriteScratch {
    struct SpriteView view;
    int reserved[13];
    union { short xy[2]; int word; } screen;
};
struct SpritePacket {
    unsigned int tag;
    unsigned char r, g, b, code;
    short x0, y0;
    unsigned int uv0;
    short x1, y1;
    unsigned int uv1;
    short x2, y2;
    unsigned int uv2;
    short x3, y3;
    unsigned int uv3;
};
extern unsigned long *g_prim_buf_ptr;
extern unsigned int *g_prim_buf_end;
void matrix_set_translation_xyz(void *, int, int, int);
struct SpriteViewInput { int reserved[2]; struct SpriteView view; };
/* Project sprite centers and build depth-ordered textured quads using each sprite's rotation, size and brightness. */
void race_draw_projected_sprites(struct SpriteList *list, const struct SpriteViewInput *input)
{
    struct SpriteScratch *scratch = PSX_SCRATCH(struct SpriteScratch);
    struct SpritePacket *packet, *packet_end;
    int dx, dy, dz, index, zero = 0;
    scratch->view = input->view;
    matrix_set_translation_xyz(scratch, 0, 0, 0);
    /* Project sprite centers with zero GTE translation and z-cue offset. */
    __asm__ volatile("ctc2 $0, $5");
    __asm__ volatile("ctc2 $0, $6");
    __asm__ volatile("ctc2 $0, $7");
    __asm__ volatile("ctc2 %0, $28" ::"r"(zero));
    dx = scratch->view.x;
    dy = scratch->view.y;
    dz = scratch->view.z;
    packet = (struct SpritePacket *)g_prim_buf_ptr;
    packet_end = (struct SpritePacket *)g_prim_buf_end;
    for (index = list->first;;) {
        struct SpriteEntry *sprite_entry;
        int x, y, z, ax, ay, az, scaled_sine, scaled_cosine, angle, kind, shade, gte_flags, scale;
        unsigned long tag;
        unsigned int *ordering_table_slot, link, uv0, uv1, uv2, uv3;
        int size, brightness_shift;
        if (index < 0)
            break;
        sprite_entry = (struct SpriteEntry *)(list + 1) + index;
        size = sprite_entry->size;
        x = sprite_entry->x;
        y = sprite_entry->y;
        z = sprite_entry->z;
        if (size) {
            x = (x + dx) >> 10;
            y = (y + dy) >> 10;
            z = (z + dz) >> 10;
            ax = x < 0 ? -x : x;
            ay = y < 0 ? -y : y;
            az = z < 0 ? -z : z;
            if ((ax | ay | az) <= 32767) {
                scratch->screen.xy[0] = x;
                scratch->screen.xy[1] = y;
                __asm__ volatile (".set noreorder\n\t"
                                  "lwc2 $0, %0\n\t"
                                  "mtc2 %1, $1\n\t"
                                  ".set reorder"
                                  : : "m"(scratch->screen.word), "r"(z));
                __asm__ volatile("ctc2 %0, $27" ::"r"(size));
                __asm__ volatile("cop2 0x180001");
                angle = sprite_entry->angle;
                angle &= 4095;
                scaled_sine = gt_sin_tbl[angle];
                scaled_cosine = gt_sin_tbl[angle + 1024];
                kind = sprite_entry->kind;
                brightness_shift = kind ? 3 : 5;
                shade = sprite_entry->brightness >> brightness_shift;
                ordering_table_slot = scratch->view.ot;
                __asm__ volatile("cfc2 %0, $31" : "=r"(gte_flags));
                __asm__ volatile("swc2 $14, %0" : "=m"(scratch->screen.word));
                if (gte_flags >= 0) {
                    __asm__ volatile("mfc2 %0, $24" : "=r"(scale));
                    __asm__ volatile("mfc2 %0, $19" : "=r"(z));
                    scale >>= 16;
                    if (scale < 256) {
                        scaled_sine = (scale * scaled_sine) >> 12;
                        scaled_cosine = (scale * scaled_cosine) >> 12;
                        x = scratch->screen.xy[0];
                        y = scratch->screen.xy[1];
                        z >>= 3;
                        if (z >= 4096)
                            z = 4095;
                        ordering_table_slot += z;
                        packet->tag = 0x09000000;
                        packet->code = 0x2e;
                        packet->r = shade;
                        packet->g = shade;
                        packet->b = shade;
                        if (!kind) {
                            uv0 = 0x7f960080;
                            uv1 = 0x29009f;
                            uv2 = 8064;
                            uv3 = 8095;
                        } else {
                            uv0 = 0x7f9700c0;
                            uv1 = 0x2900ef;
                            uv2 = 12224;
                            uv3 = 12271;
                        }
                        packet->uv0 = uv0;
                        packet->uv1 = uv1;
                        packet->uv2 = uv2;
                        packet->uv3 = uv3;
                        tag = (unsigned long)packet << 8;
                        packet->x0 = x - scaled_cosine + scaled_sine;
                        packet->y0 = y - scaled_sine - scaled_cosine;
                        packet->x1 = x + scaled_cosine + scaled_sine;
                        packet->y1 = y + scaled_sine - scaled_cosine;
                        packet->x2 = x - scaled_cosine - scaled_sine;
                        packet->y2 = y - scaled_sine + scaled_cosine;
                        packet->x3 = x + scaled_cosine - scaled_sine;
                        packet->y3 = y + scaled_sine + scaled_cosine;
                        /* Splice the packet into the low 24 bits of the ordering-table tag. */
                        __asm__("lwl %0, 2+%1" : "=r"(link) : "o"(*ordering_table_slot));
                        __asm__("swl %1, 2+%0"
                                : "=o"(*(unsigned char (*)[3])ordering_table_slot)
                                : "r"(tag));
                        __asm__("swl %1, 2+%0" : "=o"(*(unsigned char (*)[3])packet) : "r"(link));
                        if (++packet >= packet_end)
                            break;
                    }
                }
            }
        }
        index = sprite_entry->next;
    }
    g_prim_buf_ptr = (unsigned long *)packet;
}
