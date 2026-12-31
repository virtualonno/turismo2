#include "race_hud_split_internal.h"

/* Draws the live race rank emblem, lap counter, elapsed session timer, and
 * logged sector or lap-time rows at the given HUD anchor coordinates. */
static void race_hud_draw_position_and_times(unsigned long *draw, struct RaceSimulationCarEntry *timing_car, int x, int y)
{
    unsigned char *base = g_race_block_base;
    struct RaceHudLapLog *times = (struct RaceHudLapLog *)(base + RACE_LAP_LOG_OFFSET);
    int finished = timing_car->motion.finished != 0;
    unsigned char *settings = base + RACE_SETUP_OFFSET;
    int laps = settings[15];
    int mode = settings[10];
    int rows = 3;
    KeyText text, *key;
    char buf[64], number[8];
    char *p;
    int n, count, i, time, first_row_y, lap;
    unsigned int *sprite;

    if (timing_car->input_mode == CAR_INPUT_MODE_SECONDARY_PAD)
        times = (struct RaceHudLapLog *)(base + 0x10ac0);
    switch (mode) {
    case RACE_TYPE_SPLIT_SCREEN:
    case RACE_TYPE_EVENT_RACE:
    case RACE_TYPE_ARCADE_RACE:
    case RACE_TYPE_SPECIAL_EVENT:
        n = (signed char)timing_car->motion.position - 1;
        if (n < 0) n = 0;
        if (n > 5) n = 5;
        sprite = ot_alloc_sprite(draw, 0x284078);
        sprite[0] = x + 68 - ((race_positions + 2)[n * 6] >> 1)
                  + ((y + 14 - ((race_positions + 2)[n * 6 + 1] >> 1)) << 16);
        sprite[1] = ((struct RaceHudSpriteImage *)race_positions)[n].uv;
        sprite[2] = ((struct RaceHudSpriteImage *)race_positions)[n].size;
        gpu_alloc_draw_mode(draw, ((struct RaceHudSpriteImage *)race_speed_unit_images)[n].page);
        break;
    }
    initKeyText(&text, -1);
    key = &text;
    key->orderingTable = draw;
    applyFontStyle(&key->font, &race_hud_label_font_style);
    key->color = 0x284078;
    first_row_y = y + 76;
    switch (mode) {
    case RACE_TYPE_SPLIT_SCREEN:
    case RACE_TYPE_EVENT_RACE:
    case RACE_TYPE_ARCADE_RACE:
    case RACE_TYPE_SPECIAL_EVENT:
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
    case RACE_TYPE_MACHINE_TEST_400M:
    case RACE_TYPE_MACHINE_TEST_1000M:
    case RACE_TYPE_MACHINE_TEST_MAX_SPEED:
        y -= 18;
    case RACE_TYPE_FREE_RUN:
    case RACE_TYPE_TIME_TRIAL:
    case RACE_TYPE_PRACTICE:
        first_row_y = y + 50;
        rows = 6;
        i = drawSpacedText(&text, &g_lap_time_label, x + 4, y + 38, 0);
        race_hud_label_rect[0] = x + 2;
        race_hud_label_rect[2] = i + 5;
        race_hud_label_rect[1] = y + 33;
        drawOpaqueGradientRect(draw, race_hud_label_rect);
        break;
    case RACE_TYPE_LICENSE_TEST:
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
                struct RaceHudLapLogEntry *entry;
                if (i < 0) continue;
                lap_time_offset = i * 20 + 8;
                entry = (struct RaceHudLapLogEntry *)((char *)times + lap_time_offset);
                format_lap_record_time(buf, entry->time);
                drawNumericTextRightAligned(&text, buf, x + 70, first_row_y, 7, 5, 0, 2);
                first_row_y += 9;
            } else break;
        }
    } else {
        time = race_get_logged_lap_time(times, race_get_car_display_lap(&timing_car->motion) - 1);
        format_lap_record_time(buf, time);
        i = drawNumericTextRightAligned(&text, buf, x + 70, first_row_y, 7, 5, 0, 2);
        drawNumericTextRightAligned(&text, (char *)race_hud_replay_time_open_bracket, x + 70 - i, first_row_y, 7, 5, 0, 2);
        drawSpacedText(&text, (char *)race_hud_replay_time_close_bracket, x + 70, first_row_y, 0);
        first_row_y += 9;
    }
    if (!finished) {
        time = (unsigned)g_race_elapsed_time / 3 - timing_car->motion.lap_start_time;
        time += (g_race_hud_time_frames & 15) * 1000 / 900;
        format_lap_record_time(buf, time);
        drawNumericTextRightAligned(&text, buf, x + 70, first_row_y, 7, 5, 0, 2);
    }
    switch (mode) {
    case RACE_TYPE_SPLIT_SCREEN:
    case RACE_TYPE_FREE_RUN:
    case RACE_TYPE_EVENT_RACE:
    case RACE_TYPE_ARCADE_RACE:
    case RACE_TYPE_TIME_TRIAL:
    case RACE_TYPE_PRACTICE:
    case RACE_TYPE_SPECIAL_EVENT:
        drawSpacedText(&text, (char *)&g_selected_race_text_record, x + 4, y + 8, 0);
        applyFontStyle(&text.font, &race_pause_font_style);
        lap = timing_car->motion.current_lap;
        if (lap <= 0) lap = 1;
        if (laps < lap) lap = laps;
        p = buf;
        x += 12;
        switch (mode) {
        case RACE_TYPE_FREE_RUN:
        case RACE_TYPE_TIME_TRIAL:
        case RACE_TYPE_PRACTICE:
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
            sprite = ot_alloc_sprite(draw, 0x284078);
            sprite[0] = x - ((race_gear_images + 2)[n * 6] >> 1)
                      + ((y + 19 - ((race_gear_images + 2)[n * 6 + 1] >> 1)) << 16);
            sprite[1] = ((struct RaceHudSpriteImage *)race_gear_images)[n].uv;
            sprite[2] = ((struct RaceHudSpriteImage *)race_gear_images)[n].size;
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
    crt_strcat(text, (char *)&g_race_hundredths_unit_text);
    if (~stream->length)
        drawTextWithFixedWidthDigitsRightAligned(draw, text, x, y + 9, 0, 3, -1);
}

/* Draws a right-aligned license target time beside a bordered medal-color marker. */
static void race_hud_draw_license_target_time(KeyText *draw, int target_time, int x, int y, unsigned long *layer, int color)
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
        crt_strcat(text, (char *)&g_race_hundredths_unit_text);
        if (!~entry[1])
            strcpy(text, "----");
        drawTextWithFixedWidthDigitsRightAligned(draw, text, x, y, 0, 3, -1);
    } else {
        format_lap_record_time(text, entry[1]);
        drawNumericTextRightAligned(draw, text, x + 3, y, 7, 5, 0, 2);
    }
}

/* Selects the record display by race type: no panel for mode 0, license targets for 3, special records for 79, and paired records otherwise. */
static void race_hud_draw_record_panel(unsigned long *draw, struct RaceSimulationCarEntry *unused_car, int x, int y)
{
    KeyText text;
    KeyText *label;
    unsigned char *other = (unsigned char *)&g_race_hud_second_record_base;
    int show_first_record = 1, show_second_record = 1, show_special_record = 0;
    int *entry = 0;
    int showValue = 0;
    struct RaceBlock *state = race_active_block(g_race_block_base);
    int mode = state->race_type;
    unsigned char *license_targets;
    int width;

    initKeyText(&text, -1);
    label = &text;
    label->orderingTable = draw;
    applyFontStyle(&label->font, &race_hud_label_font_style);
    label->color = 0x284078;
    switch (mode) {
    case RACE_TYPE_SPLIT_SCREEN:
        return;
    case RACE_TYPE_MACHINE_TEST_MAX_SPEED:
    {
        unsigned char *base = g_race_block_base;
        showValue = 1;
        show_first_record = show_second_record = 0;
        show_special_record = 1;
        entry = (int *)(base + 0x3bd4);
        break;
    }
    case RACE_TYPE_MACHINE_TEST_400M:
    {
        unsigned char *base = g_race_block_base;
        show_first_record = show_second_record = 0;
        show_special_record = 1;
        entry = (int *)(base + 0x3a8c);
        break;
    }
    case RACE_TYPE_MACHINE_TEST_1000M:
    {
        unsigned char *base = g_race_block_base;
        show_first_record = show_second_record = 0;
        show_special_record = 1;
        entry = (int *)(base + 0x3b30);
        break;
    }
    case RACE_TYPE_LICENSE_TEST:
    {
        unsigned char *base = g_race_block_base;
        show_second_record = show_first_record = 0;
        race_hud_draw_record_time_and_value(&text, (struct InputStream *)(base + (0x1418 + state->license_class_index * 1640) + state->license_test_index * 164 + 4), x, y + 32);
        license_targets = (unsigned char *)packed_directory_find_row_by_name(g_license_test_table_directory, (char *)base + 0xbf8c) + 68;
        race_hud_draw_license_target_time(&text, race_decode_record_time_ms(license_targets, 1), x, y + 58, draw, 0x64c0e0);
        race_hud_draw_license_target_time(&text, race_decode_record_time_ms(license_targets, 2), x, y + 67, draw, 0xe0c070);
        race_hud_draw_license_target_time(&text, race_decode_record_time_ms(license_targets, 3), x, y + 76, draw, 0x1050a0);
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
        race_hud_draw_record_time_and_value(&text, (struct InputStream *)g_best_lap_split_table, x, y + 32);
    if (show_second_record)
        race_hud_draw_record_time_and_value(&text, (struct InputStream *)(other + 208), x, y + 70);
    if (show_special_record)
        race_hud_draw_special_record(&text, entry, x, y + 32, showValue);
}

/* Fades the time difference, recorded time and status message independently, using warning colors when requested. */
static void race_hud_draw_time_notifications(unsigned long *draw, struct RaceSimulationCarEntry *notification_car, int x, int y)
{
    struct RaceCarHudState *d = &notification_car->motion.hud;
    KeyText local, *text, *labelText, *timeText, *messageText;
    char buf[16];
    unsigned int color, labelColor;
    int warning = d->warning != 0;
    int fade, timer;
    enum { noticeFadeFrames = GT2_HALF_SECOND_FRAMES };
    char *message;
    initKeyText(&local, -1);
    text = &local;
    text->orderingTable = draw;
    text->flags = (text->flags & ~0x600000) | 0x200000;
    timer = d->comparison_frames;
    if (timer > 0) {
        color = 0x606060;
        fade = 0;
        if (d->comparison_time < d->reference_time)
            color = 0x2e6010;
        if (d->comparison_time > d->reference_time)
            color = 0x61060;
        if (warning)
            color = 0xa1e50;
        if (timer <= noticeFadeFrames) {
            fade = (noticeFadeFrames - timer) * 128 / noticeFadeFrames;
            color |= 0x2000000;
        }
        if (d->reference_time != (unsigned int)-1) {
            applyFontStyle(&text->font, &race_hud_label_font_style);
            text->color = menu_interpolate_color((unsigned char *)&color, race_hud_notification_fade_color, fade, 128);
            format_lap_time_difference(buf, d->reference_time, d->comparison_time);
            drawNumericTextCentered(text, buf, x, y - 16, 7, 5, 0, 2);
        }
    }
    timer = d->display_frames;
    if (timer > 0) {
        fade = 0;
        color = 0x1e5a78;
        labelColor = 0x285a78;
        if (warning)
            color = 0xa1e50;
        if (timer <= noticeFadeFrames) {
            fade = (noticeFadeFrames - timer) * 128 / noticeFadeFrames;
            color |= 0x2000000;
            labelColor |= 0x2000000;
        }
        if (d->label_address) {
            applyFontStyle(&local.font, &race_hud_label_font_style);
            {
                unsigned int value = menu_interpolate_color((unsigned char *)&labelColor, race_hud_notification_fade_color, fade, 128);
                labelText = &local;
                labelText->color = value;
            }
            drawSpacedTextCentered(labelText, d->label_address, x, y - 26, 1);
        }
        applyFontStyle(&local.font, &race_pause_font_style);
        {
            unsigned int value = menu_interpolate_color((unsigned char *)&color, race_hud_notification_fade_color, fade, 128);
            timeText = &local;
            timeText->color = value;
        }
        format_lap_record_time(buf, d->display_time);
        drawNumericTextCentered(timeText, buf, x, y, 8, 6, 0, 0);
        if (warning) {
            drawSpacedTextCentered(timeText, race_time_warning_label, x, y + 16, 0);
        }
    }
    timer = d->message_timer;
    if (timer > 0) {
        message = race_time_notification_messages;
        if (d->message_type == 2) {
            message += GT2_HUD_NEXT_MESSAGE_OFFSET;
        }
        color = 0xa1e50;
        fade = 0;
        if (timer <= noticeFadeFrames) {
            fade = (noticeFadeFrames - timer) * 128 / noticeFadeFrames;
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
static void race_hud_draw_pedal_inputs(unsigned long *draw, struct RaceSimulationCarEntry *pedal_car, int x, int y)
{
    int pedal_levels[3];
    int i;
    unsigned int *sprite;
    short *size;
    struct RaceHudSpriteImage *image;

    pedal_levels[0] = pedal_car->motion.throttle_input;
    pedal_levels[1] = pedal_car->motion.brake_input;
    pedal_levels[2] = pedal_car->motion.handbrake_input;
    for (i = 0; i < 3; i++) {
        short *rect = (short *)menu_alloc_clip(draw, race_pedal_bar_colors[i]);
        int height = pedal_levels[i] * 21 / 4096;

        rect[0] = x + (signed char)race_pedal_bar_x_offsets[i];
        rect[1] = y - (short)(height - 6);
        rect[2] = 6;
        rect[3] = height;
    }
    sprite = ot_alloc_sprite(draw, 0x808080);
    size = (pedal_gauge + 2);
    sprite[0] = x - (size[0] >> 1) + ((y - (size[1] >> 1)) << 16);
    image = (struct RaceHudSpriteImage *)(size - 2);
    sprite[1] = image->uv;
    sprite[2] = image->size;
    gpu_alloc_draw_mode(draw, image->page | 0x20);
}

/* Draws both wheel angles and highlights the indicator corresponding to the steering direction. */
static void race_hud_draw_steering_inputs(unsigned long *draw, struct RaceSimulationCarEntry *car, int x, int y)
{
    struct RaceHudSpriteDimImage *image;
    int angles[2];
    int i, wheel_origin, steering_direction, color;
    int dx, dy, pos;
    int *quad;
    unsigned int *sprite;

    angles[0] = car->motion.wheels[0].steer_angle;
    angles[1] = car->motion.wheels[1].steer_angle;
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

    image = (struct RaceHudSpriteDimImage *)race_steering_indicator_images;
    steering_direction = car->motion.steering_percent;
    color = 0x303030;
    if (steering_direction > 0)
        color = 0x4080;
    sprite = ot_alloc_sprite(draw, color);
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
    sprite = ot_alloc_sprite(draw, color);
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

/* Draw each tire's level and separately colored status layer when tire wear or the race rule class enables them. */
static void race_hud_draw_tire_status(unsigned long *draw, struct RaceSimulationCarEntry *car, int x, int y)
{
    struct RaceHudSpriteDimImage *image, *right;
    struct RaceHudWheelValues wheels[4];
    struct RaceHudWheelValues *wheel_red, *wheel_green, *wheel_blue, *level;
    unsigned int base;
    int i, axle_index, row, pos;
    unsigned int color;
    unsigned int *sprite;
    struct RaceCarMotion *wheel_motion;

    if (!g_race_tire_wear_enabled && race_get_mode_rule_class() != 2)
        return;
    wheels[0].v[0] = car->motion.wheels[0].toe_correction;
    wheels[0].v[1] = car->motion.wheels[1].toe_correction;
    wheels[0].v[2] = car->motion.wheels[2].toe_correction;
    wheels[0].v[3] = car->motion.wheels[3].toe_correction;
    i = 0;
    base = (unsigned int)&wheels;
    wheel_motion = &car->motion;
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
        color += sizeof(struct RaceHudWheelValues);
        green += 2 * sizeof(struct RaceHudWheelValues);
        blue = value;
        value = wheel_motion->wheels[0].wear_indicator;
        blue += 3 * sizeof(struct RaceHudWheelValues);
        race_value_to_rgb(value, (int *)color, (int *)green, (int *)blue);
        wheel_motion = (struct RaceCarMotion *)((unsigned char *)wheel_motion + sizeof(struct RaceCarWheel));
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
        image = (struct RaceHudSpriteDimImage *)race_left_tire_level_image;
        color = menu_interpolate_color(race_tire_level_low_color, race_tire_level_high_color, level->v[axle_index * 2], 256);
        sprite = ot_alloc_sprite(draw, color);
        pos = x - ((short)image->w >> 1);
        pos += (row - ((short)image->h >> 1)) << 16;
        sprite[0] = pos;
        sprite[1] = image->uv;
        sprite[2] = *(unsigned int *)&image->w;
        gpu_alloc_draw_mode(draw, image->page);

        image--;
        color = wheel_red->v[axle_index * 2] | (wheel_green->v[axle_index * 2] << 8) | (wheel_blue->v[axle_index * 2] << 16);
        sprite = ot_alloc_sprite(draw, color);
        pos = x - ((short)image->w >> 1);
        pos += (row - ((short)image->h >> 1)) << 16;
        sprite[0] = pos;
        sprite[1] = image->uv;
        sprite[2] = *(unsigned int *)&image->w;
        gpu_alloc_draw_mode(draw, image->page);

        right = (struct RaceHudSpriteDimImage *)race_right_tire_images;
        image += 2;
        color = menu_interpolate_color(race_tire_level_low_color, race_tire_level_high_color, level->v[axle_index * 2 + 1], 256);
        sprite = ot_alloc_sprite(draw, color);
        pos = x - ((short)image->w >> 1);
        pos += (row - ((short)image->h >> 1)) << 16;
        sprite[0] = pos;
        sprite[1] = right->uv;
        sprite[2] = *(unsigned int *)&image->w;
        gpu_alloc_draw_mode(draw, image->page);

        image++;
        color = wheel_red->v[axle_index * 2 + 1] | (wheel_green->v[axle_index * 2 + 1] << 8) | (wheel_blue->v[axle_index * 2 + 1] << 16);
        sprite = ot_alloc_sprite(draw, color);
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

/* Center the car's selected HUD message at the supplied position. Message codes 1 through 12 select individual labels; other codes use the default label. */
static void race_hud_draw_car_message(unsigned long *draw, struct RaceSimulationCarEntry *message_car, int x, int y)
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
    switch (message_car->motion.notice) {
    case RACE_HUD_NOTICE_WRONG_WAY: label = race_hud_car_message_1; break;
    case RACE_HUD_NOTICE_PIT_BRAKE: label = race_hud_car_message_7; break;
    case RACE_HUD_NOTICE_PIT_BLOCKED: label = race_hud_car_message_8; break;
    case RACE_HUD_NOTICE_PIT_EMPTY: label = race_hud_car_message_9; break;
    case RACE_HUD_NOTICE_PIT_WAIT: label = race_hud_car_message_10; break;
    case RACE_HUD_NOTICE_PIT_COMPLETE: label = race_hud_car_message_11; break;
    case RACE_HUD_NOTICE_PIT_EXIT: label = race_hud_car_message_4; break;
    case RACE_HUD_NOTICE_PIT_SPEED: label = race_hud_car_message_5; break;
    case RACE_HUD_NOTICE_PIT_CLEAR: label = race_hud_car_message_6; break;
    case RACE_HUD_NOTICE_PIT_ENTRY: label = race_hud_car_message_2; break;
    case RACE_HUD_NOTICE_PIT_SERVICE: label = race_hud_car_message_3; break;
    case RACE_HUD_NOTICE_PIT_RESUME: label = race_hud_car_message_12; break;
    }
    width = measureSpacedText(&local, label, 0);
    drawSpacedText(&local, label, x - (width >> 1), y, 0);
}

/* Upload HUD textures once per view and reset the per-car meters, countdown and finish display for each race. */
void race_hud_init(unsigned char *view)
{
    unsigned char *dial_u, *dial_v, *cars, *config, *images;
    struct RaceHudTimBlock *block;
    struct Rect rect;
    unsigned char *hud = view;
    unsigned int *pack = (unsigned int *)g_car_resource_workspace;
    struct RaceContext *race;
    int i, offset;

    g_race_hud_time_frames = 0;
    if (!hud[743]) {
        volume_inflate_file(GT2_VOL_HUD_PACK, pack);
        block = (struct RaceHudTimBlock *)((char *)pack + pack[1] + 8);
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
        struct RaceSimulationCarEntry *meter;
        int dial_pack_index;
        if (i >= config[90])
            break;
        meter = (struct RaceSimulationCarEntry *)(offset + (unsigned int)cars);
        meter->motion.hud.display_frames = meter->motion.hud.comparison_frames = meter->motion.hud.message_timer = 0;
        dial_pack_index = race_hud_init_tachometer(meter, i) + 1;
        if (!hud[743]) {
            unsigned int *entry = pack;
            unsigned int *tim;
            entry += dial_pack_index;
            tim = (unsigned int *)((char *)pack + entry[1]);
            block = (struct RaceHudTimBlock *)(tim + 2);
            if ((tim[1] >> 3) & 1)
                block = (struct RaceHudTimBlock *)((char *)block + tim[2]);
            rect.x = 512 + (*dial_u >> 2);
            rect.y = *dial_v;
            rect.w = block->w;
            rect.h = block->h;
            gpu_upload_tim_block_to_rect(block, &rect);
        }
    }
    hud[743] = 1;
    race = (struct RaceContext *)&g_race_context;
    race_hud_init_countdown(&race->payload.countdown_frames, race->payload.paused);
    race_hud_init_finish_display(&race->payload.finish_frames);
}

/* Tick each car's notification timers and advance the shared countdown and finish sequence. Return zero when the finish sequence completes. */
int race_hud_update(unsigned char *view, int *input)
{
    struct RaceContext *ctx = (struct RaceContext *)&g_race_context;
    struct RaceContextPayload *sim = &ctx->payload;
    int i;

    for (i = 0; i < race_active_block(g_race_block_base)->car_count; i++) {
        struct RaceCarHudState *car_meter;
        struct RaceCarHudState *message_meter;
        int offset = 388 + i * sizeof(struct RaceSimulationCarEntry);
        struct RaceContextPayload *state = &ctx->payload;
        car_meter = &((struct RaceSimulationCarEntry *)(offset + (unsigned int)state))->motion.hud;
        message_meter = car_meter;
        if (car_meter->display_frames > 0)
            car_meter->display_frames--;
        if (car_meter->comparison_frames > 0)
            car_meter->comparison_frames--;
        if (message_meter->message_timer > 0)
            message_meter->message_timer--;
    }
    if (g_race_elapsed_time)
        g_race_hud_time_frames++;
    race_hud_update_countdown_audio(&sim->countdown_frames, view);
    return race_hud_update_finish_display(&sim->finish_frames, input);
}

/* Draw the single-view race HUD, selecting gauges and input indicators according to the camera HUD mode. */
void race_hud_draw_single_view(struct RaceHudView *view, struct RaceSimulationCarEntry *car, struct RaceHudCamera *camera)
{
    enum { topOffset = GT2_HUD_TOP_OFFSET, lowerOffset = GT2_HUD_LOWER_OFFSET, messageY = GT2_HUD_MESSAGE_Y, mapY = GT2_HUD_MAP_Y };
    struct RaceContext *race = (struct RaceContext *)&g_race_context;
    struct RaceContextPayload *sim = &race->payload;
    unsigned char *settings;
    int hud_mode;
    unsigned long *draw = view->draw;
    if (race_active_block(g_race_block_base)->race_type == RACE_TYPE_DEMO)
        return;
    race_hud_draw_countdown(&race->payload.countdown_frames, draw);
    race_hud_draw_finish_results(&race->payload.finish_frames, draw);
    race_hud_draw_car_message(draw, car, 160, messageY);
    race_hud_draw_time_notifications(draw, car, 160, 96 + topOffset);
    if (!sim->replay_flag)
        goto normal;
    switch (hud_mode = camera->hud_mode) {
    case RACE_HUD_MODE_INPUTS:
        race_hud_draw_pedal_inputs(draw, car, 192, 208 + lowerOffset);
        race_hud_draw_steering_inputs(draw, car, 150, 204 + lowerOffset);
    case RACE_HUD_MODE_FULL:
    normal:
        race_hud_draw_record_panel(draw, car, 308, 16 + topOffset);
        race_hud_draw_tachometer_readout(draw, car, 276, 180 + lowerOffset);
        race_hud_draw_tachometer_dial(draw, car, 276, 180 + lowerOffset);
        race_hud_draw_boost_gauge(draw, car, 224, 204 + lowerOffset);
        race_hud_draw_tire_status(draw, car, 296, 124 + lowerOffset);
        settings = (unsigned char *)race_active_block(g_race_block_base);
        if (settings[10] != 3 || !settings[11])
            race_draw_minimap((char *)sim, (unsigned int *)draw, 16, mapY, 0);
    case RACE_HUD_MODE_POSITION_ONLY:
        race_hud_draw_position_and_times(draw, car, 12, 16 + topOffset);
    }
}

/* Draw the replay heading and selected car's setup name when split recording is disabled. */
void race_hud_draw_replay_car_name(struct RaceHudView *view, int car_index)
{
    KeyText local;
    KeyText *text;

    if (g_split_recording_disabled) {
        unsigned char *base = g_race_block_base;
        int offset = RACE_SETUP_OFFSET;
        unsigned char *block = base + offset;
        struct RaceHudSetupCarEntry *entry = (struct RaceHudSetupCarEntry *)(block + (92 + car_index * sizeof(struct RaceHudSetupCarEntry)));
        unsigned long *draw = view->draw;

        initKeyText(&local, -1);
        text = &local;
        text->orderingTable = draw;
        applyFontStyle(&text->font, &race_hud_label_font_style);
        text->flags = (text->flags & ~0x600000) | 0x200000;
        text->color = 0x606060;
        drawSpacedText(text, race_hud_replay_car_heading, 16, GT2_HUD_REPLAY_HEADING_Y, 0);
        drawSpacedText(text, entry->name, 16, GT2_HUD_REPLAY_ENTRY_Y, 0);
    }
}

/* Draw the selected player's split-screen HUD and divider. Only the upper view submits the shared countdown and finish results. */
void race_hud_draw_split_view(struct RaceHudView *view, struct RaceSimulationCarEntry *car, struct RaceHudCamera *cam)
{
    struct RaceContext *race = (struct RaceContext *)&g_race_context;
    struct RaceContextPayload *sim = &race->payload;
    int bottom_view = car->car_slot_index;
    unsigned long *draw = view->draw;
    short *rect;
    int y;
    enum { hudOffset = GT2_HUD_TOP_OFFSET, lowerOffset = GT2_HUD_LOWER_OFFSET };

    if (!bottom_view) {
        race_hud_draw_countdown(&race->payload.countdown_frames, draw);
        race_hud_draw_finish_results(&race->payload.finish_frames, draw);
    }
    rect = (short *)menu_alloc_clip(draw, 0xc6c6c6);
    rect[0] = 0;
    rect[1] = 119 + hudOffset;
    rect[2] = 320;
    rect[3] = 2;
    race_hud_draw_car_message(draw, car, 160, !bottom_view ? 80 + hudOffset : 192 + hudOffset);
    race_hud_draw_time_notifications(draw, car, 160, !bottom_view ? 48 + hudOffset : 156 + hudOffset);
    if (!sim->replay_flag)
        goto normal;
    switch (cam->hud_mode) {
    case RACE_HUD_MODE_INPUTS:
        race_hud_draw_pedal_inputs(draw, car, 192, !bottom_view ? 96 + lowerOffset : 208 + lowerOffset);
        race_hud_draw_steering_inputs(draw, car, 150, !bottom_view ? 98 + lowerOffset : 210 + lowerOffset);
    case RACE_HUD_MODE_FULL:
    normal:
        race_hud_draw_record_panel(draw, car, 308, !bottom_view ? 16 + hudOffset : 124 + hudOffset);
        y = !bottom_view ? 68 + lowerOffset : 180 + lowerOffset;
        race_hud_draw_tachometer_readout(draw, car, 276, y);
        race_hud_draw_tachometer_dial(draw, car, 276, y);
        race_hud_draw_boost_gauge(draw, car, 224, !bottom_view ? 92 + lowerOffset : 204 + lowerOffset);
        race_hud_draw_tire_status(draw, car, 296, !bottom_view ? 28 + lowerOffset : 140 + lowerOffset);
    case RACE_HUD_MODE_POSITION_ONLY:
        race_hud_draw_position_and_times(draw, car, 12, !bottom_view ? 16 + hudOffset : 124 + hudOffset);
    }
}

void race_load_sprite_texture_pair(unsigned char *draw, unsigned int *pack)
{
    upload_tim_to_vram((char *)pack + pack[7], &race_sprite_48_clut_rect, &race_sprite_48_image_rect);
    upload_tim_to_vram((char *)pack + pack[10], &race_sprite_32_clut_rect, &race_sprite_32_image_rect);
}

union RaceSpriteScreenCoord {
    short xy[2];
    int word;
};

struct SpriteScratch {
    struct SpriteView view;
    unsigned char sprite_view_tail[52];
    union RaceSpriteScreenCoord screen;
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

/* Project sprite centers and build depth-ordered textured quads using each sprite's rotation, size and brightness. */
void race_draw_projected_sprites(struct SpriteList *list, const struct SpriteViewInput *input)
{
    struct SpriteScratch *scratch = PSX_SCRATCH(struct SpriteScratch);
    struct SpritePacket *packet, *packet_end;
    int dx, dy, dz, index, zero = 0;
    scratch->view = input->view;
    matrix_set_translation_xyz(scratch, 0, 0, 0);
    /* Project sprite centers with zero GTE translation and z-cue offset. */
    GTE_ZERO_TRX();
    GTE_ZERO_TRY();
    GTE_ZERO_TRZ();
    GTE_SET_DQB(zero);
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
                GTE_LOAD_VXY0_SET_VZ0_NR(scratch->screen.word, z);
                GTE_SET_DQA(size);
                GTE_RTPS_B();
                angle = sprite_entry->angle;
                angle &= 4095;
                scaled_sine = gt_sin_tbl[angle];
                scaled_cosine = gt_sin_tbl[angle + 1024];
                kind = sprite_entry->kind;
                brightness_shift = kind ? 3 : 5;
                shade = sprite_entry->brightness >> brightness_shift;
                ordering_table_slot = scratch->view.ot;
                GTE_GET_FLAG(gte_flags);
                GTE_STORE_SXY2(scratch->screen.word);
                if (gte_flags >= 0) {
                    GTE_GET_MAC0(scale);
                    GTE_GET_SZ3(z);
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
                        PSX_OT_GET_TAG_O(link, ordering_table_slot);
                        PSX_OT_SET_TAG_O(ordering_table_slot, tag);
                        PSX_OT_SET_TAG_O(packet, link);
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
