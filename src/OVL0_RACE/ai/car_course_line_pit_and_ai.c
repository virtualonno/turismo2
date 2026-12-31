/*
 * Course-line tracking, pit-lane state machine, AI racing-line lookahead,
 * corner-speed braking scale, and automated steering/throttle control.
 * Lines 0..6: racing/alt/passing/pit-exit/pit-entry/pit-lane/centerline.
 */
#include "psx_scratchpad.h"
#include "../ovl0_sim_internal.h"
#include "race/race_context.h"

enum {
    RACE_COURSE_POINT_STRAIGHT = 0,
    RACE_COURSE_POINT_LEFT = 1,
    RACE_COURSE_POINT_RIGHT = 2,
    RACE_COURSE_POINT_BRAKE_ENTRY = 3,
    RACE_COURSE_POINT_BRAKE_EXIT = 4,
    RACE_COURSE_SEGMENT_BEFORE_START = 1,
    RACE_COURSE_SEGMENT_AT_END = 2,
    RACE_COURSE_SEGMENT_INTERIOR = 3,
    RACE_AI_STATE_NORMAL = 0,
    RACE_AI_STATE_RECOVERY_REVERSE = 3,
    RACE_AI_STATE_RECOVERY_TURN = 4,
    RACE_AI_ACTION_FULL_THROTTLE = 0,
    RACE_AI_ACTION_LEFT_CORNER = 1,
    RACE_AI_ACTION_RIGHT_CORNER = 2,
    RACE_AI_ACTION_HARD_BRAKE = 3,
    RACE_AI_ACTION_SOFT_BRAKE = 4,
    RACE_AI_BLOCK_LEFT = 3,
    RACE_AI_BLOCK_RIGHT = 4,
    RACE_CAR_FINISH_NOT_YET = 0,
    RACE_CAR_FINISHED = 1,
    RACE_AI_BLOCK_THROTTLE = 5
};

int race_course_line_priority_by_mode[9] = { 0xffffffff, 0x02060100, 0x06020003, 0x03000301, 0x00020106, 0xffffff04, 0xffffff00, 0x000600ff, 0x00030201 };

/* Return the minimum for nonpositive input and the maximum when the scaled Q12 fraction reaches unity. Otherwise interpolate between the endpoints. */
static int race_interpolate_scaled_range_q12(struct RaceSlipParam *range, int input)
{
    int t;

    if (input <= 0)
        return range->min_slip_threshold_q16;
    t = fixed_mul_q12_floor64(range->inverse_speed, input);
    if (t >= 4096)
        return range->max_slip_threshold_q16;
    return range->min_slip_threshold_q16 + fixed_mul_q12_floor64(t, range->max_slip_threshold_q16 - range->min_slip_threshold_q16);
}

/* Return the first available line in the mode's five-entry priority list, or unsigned -1 if none is available. */
unsigned int race_select_available_course_line(unsigned int mode)
{
    unsigned int order;
    int i = 0, index;
    unsigned int offset;

    if (mode >= 7)
        mode = 6;
    order = (unsigned int)&race_course_line_priority_by_mode[0];
    offset = mode * 5;
    for (;; i++) {
        if (i < 5) {
            signed char *entry = (signed char *)(i + offset + order);
            index = *entry;
            if (((CourseLineSection *)g_race_course_lines)->lines[index])
                return index;
        } else {
            return -1;
        }
    }

    return -1;
}

/* Computes a corner speed from signed radius, banking and effective tire grip, then applies the car's speed bounds. */
static int car_compute_course_line_corner_speed(struct RaceCarMotion *car_motion, int idx)
{
    struct RaceCarMotion *car = car_motion;
    CourseLineSetupRecord *line = ((CourseLineSection *)g_race_course_lines)->lines[car->course_line_index];
    CourseLineSetupPoint *entries = line->points;
    int grip = car->data.reference_grip;
    int radius = entries[idx].radius;
    int bank, speed;
    struct RaceSlipParam *params;

    grip = (car->data.surface_scale_q8[(signed char)entries[idx].surface0] * grip) >> 8;
    if (g_race_tire_wear_enabled && !(car->flags & CAR_FLAG_OFF_TRACK_SURFACE)) {
        int i = 0;
        short sum = 0;
        for (; i < 4; i++)
            sum += (unsigned short)car->wheels[i].grip_factor;
        grip = ((sum >> 2) * grip) >> 12;
    }
    if (radius >= 0) {
        grip = fixed_mul_q12_floor64(radius, grip);
        bank = entries[idx].bank;
        if (bank < 0) {
            int slope = gt_sin_tbl[bank & 0xfff];
            grip = ((long long)grip << 12) / (4096 + slope);
        }
    } else {
        grip = fixed_mul_q12_floor64(-radius, grip);
        bank = entries[idx].bank;
        if (bank > 0)
            grip = ((long long)grip << 12) / (4096 - gt_sin_tbl[bank & 0xfff]);
    }
    params = &g_race_tire_slip_params[car->data.grip_group];
    speed = fixed_mul_q12_floor64(params->base_slip_scale_q12, ComputeSquareRoot(grip, 6)) + params->speed_offset;
    if (speed > car->data.top_speed_q12)
        speed = car->data.top_speed_q12;
    else if (speed < 22760)
        speed = 22760;
    return speed;
}

/* Preserves the previous point type and speed before selecting the next straight or corner speed target. */
static void car_update_course_line_point_state(struct RaceCarMotion *car)
{
    struct RaceCarData *data = &car->data;
    CourseLineSetupRecord *line = ((CourseLineSection *)g_race_course_lines)->lines[car->course_line_index];
    CourseLineSetupPoint *entries = line->points;
    int count = line->count;

    car->prev_course_point_type = car->course_point_type;
    car->ai_target_speed_q12 = car->ai_alternate_target_speed_q12;
    if (car->course_line_point_index != count) {
        car->course_point_type = *(unsigned char *)&entries[car->course_line_point_index].type;
    } else {
        car->course_point_type = *(unsigned char *)&entries[count - 1].type;
    }
    switch (car->course_point_type) {
    case RACE_COURSE_POINT_STRAIGHT:
        car->ai_alternate_target_speed_q12 = data->top_speed_q12;
        break;
    case RACE_COURSE_POINT_LEFT:
    case RACE_COURSE_POINT_RIGHT: {
        int idx = car->course_line_point_index;

        if (idx == count) {
            idx--;
        }
        car->ai_alternate_target_speed_q12 = car_compute_course_line_corner_speed(car, idx);
        break;
    }
    }
}

/* Write the bracketing point indices. Return 1 before the first point, 2 at or beyond the last, 3 for an interior segment, or 0 on failure. */
static int race_find_course_line_segment_at_distance(int line_idx, int start, int dist, int *out_next, int *out_prev)
{
    CourseLineSetupRecord *line = ((CourseLineSection *)g_race_course_lines)->lines[line_idx];
    CourseLineSetupPoint *entries = line->points;
    int count = line->count;
    int i;

    if (dist < entries[0].distance) {
        *out_prev = count - 1;
        *out_next = 0;
        return RACE_COURSE_SEGMENT_BEFORE_START;
    }
    if (dist >= entries[count - 1].distance) {
        *out_prev = count - 1;
        *out_next = 0;
        return RACE_COURSE_SEGMENT_AT_END;
    }
    for (i = 0; ; i++) {
        int idx, prev;

        if (i > count) {
            break;
        }
        if ((i & 1) == 0) {
            start -= i;
        } else {
            start += i;
        }
        idx = start;
        if (idx < 0) {
            idx += count;
        } else if (idx >= count) {
            idx -= count;
        }
        if (idx != 0) {
            prev = idx - 1;
            if (prev < 0) {
                prev += count;
            }
            if (dist >= entries[prev].distance && dist < entries[idx].distance) {
                *out_prev = prev;
                *out_next = idx;
                return RACE_COURSE_SEGMENT_INTERIOR;
            }
        }
    }
    return 0;
}

/* Sample a closed course line at the requested distance, following straight segments or signed-radius arcs. Return zero if no segment is found. */
int race_interpolate_course_line_position(int line_idx, int start, int dist, int *out_x, int *out_y)
{
    int next = 0;
    int prev = 0;
    int j = 1;
    int length = *((struct RaceContext *)&g_race_context)[j].payload.course_length;
    CourseLineSetupPoint *entries = ((CourseLineSection *)g_race_course_lines)->lines[line_idx]->points;
    int offset, span, t;
    int x0, y0, x1, y1;

    if (dist < 0) {
        dist += length;
    } else if (dist >= length) {
        dist -= length;
    }
    switch (race_find_course_line_segment_at_distance(line_idx, start, dist, &next, &prev)) {
    case RACE_COURSE_SEGMENT_BEFORE_START:
        offset = dist + length - entries[prev].distance;
        span = entries[next].distance + length - entries[prev].distance;
        break;
    case RACE_COURSE_SEGMENT_AT_END:
        offset = dist - entries[prev].distance;
        span = entries[next].distance + length - entries[prev].distance;
        break;
    case RACE_COURSE_SEGMENT_INTERIOR:
        offset = dist - entries[prev].distance;
        span = entries[next].distance - entries[prev].distance;
        break;
    default:
        return 0;
    }
    t = ((long long)offset << 12) / span;
    x0 = entries[prev].x;
    y0 = entries[prev].z;
    x1 = entries[next].x;
    y1 = entries[next].z;
    if (entries[prev].type == RACE_COURSE_POINT_STRAIGHT) {
        *out_x = fixed_mul_q12_trunc(t, x1 - x0) + x0;
        *out_y = fixed_mul_q12_trunc(t, y1 - y0) + y0;
    } else {
        int radius = entries[prev].radius;
        int angle = entries[prev].angle;
        int sin = -gt_sin_tbl[angle & 0xfff];
        int cos = gt_cos_tbl[angle & 0xfff];
        int cx = x0 - fixed_mul_q12_trunc(cos, radius);
        int cy = y0 + fixed_mul_q12_trunc(sin, radius);
        int start_angle = rotation_atan2_i32(cx - x0, y0 - cy);
        int end_angle = rotation_atan2_i32(cx - x1, y1 - cy);

        if (radius > 0) {
            if (end_angle < start_angle) {
                end_angle += 4096;
            }
        } else {
            radius = -radius;
            if (start_angle < end_angle) {
                start_angle += 4096;
            }
        }
        start_angle += fixed_mul_q12_low32_trunc(t, end_angle - start_angle);
        *out_x = cx - fixed_mul_q12_trunc(gt_sin_tbl[start_angle & 0xfff], radius);
        *out_y = cy + fixed_mul_q12_trunc(gt_cos_tbl[start_angle & 0xfff], radius);
    }
    return 1;
}

/* Read the passing-side flag for the segment containing the distance. Use normal ordering if the line or segment is unavailable. */
static unsigned int race_are_passing_lines_swapped(int point_index, int distance)
{
    CourseLineSetupRecord *line = ((CourseLineSection *)g_race_course_lines)->lines[CAR_COURSE_LINE_PASSING_SIDE];
    int next;
    int prev;

    if (line == 0) {
        return 0;
    }
    if (point_index > line->count) {
        point_index = 0;
    }
    if (race_find_course_line_segment_at_distance(CAR_COURSE_LINE_PASSING_SIDE, point_index, distance, &next, &prev) == 0) {
        return 0;
    }
    return ((CourseLineSection *)g_race_course_lines)->lines[CAR_COURSE_LINE_PASSING_SIDE]->points[prev].type != 0;
}

/* Sample the open pit line across the lap boundary. Reject distances before the first point or at or beyond the last point. */
static int race_interpolate_pit_line_position(int line_idx, int start, int dist, int *out_x, int *out_y)
{
    int next = 0;
    int prev = 0;
    int t = 0;
    int j = 1;
    int length = *((struct RaceContext *)&g_race_context)[j].payload.course_length;
    CourseLineSetupRecord *line = ((CourseLineSection *)g_race_course_lines)->lines[line_idx];
    CourseLineSetupPoint *entries = line->points;
    int count = line->count;
    int i, x0, y0, x1, y1;

    if (dist < 0) {
        dist += length;
    } else if (dist >= length) {
        dist -= length;
    }
    if (dist < length / 2) {
        dist += length;
    }
    if (dist < entries[0].distance || dist >= entries[count - 1].distance) {
        return 0;
    }
    for (i = 0; i < count - 1; i++) {
        prev = i;
        next = i + 1;
        if (dist >= entries[prev].distance && dist < entries[next].distance) {
            t = ((long long)(dist - entries[prev].distance) << 12) /
                (entries[next].distance - entries[prev].distance);
            break;
        }
    }
    x0 = entries[prev].x;
    y0 = entries[prev].z;
    x1 = entries[next].x;
    y1 = entries[next].z;
    *out_x = fixed_mul_q12_trunc(t, x1 - x0) + x0;
    *out_y = fixed_mul_q12_trunc(t, y1 - y0) + y0;
    return 1;
}

/* Finds the first line point beyond the current distance and initializes the preceding and upcoming speed targets. */
static void race_sync_car_course_line(struct RaceCarMotion *car)
{
    struct RaceCarData *data = &car->data;
    CourseLineSetupRecord *line = ((CourseLineSection *)g_race_course_lines)->lines[car->course_line_index];
    CourseLineSetupPoint *entries = line->points;
    int count = line->count;
    int dist = car->track_dist;
    int i, prev;

    car->course_line_point_index = count;
    for (i = 0; i < count; i++) {
        if (dist < entries[i].distance) {
            car->course_line_point_index = i;
            break;
        }
    }
    prev = car->course_line_point_index + count - 1;
    while (prev >= count)
        prev -= count;
    car->course_point_type = *(unsigned char *)&entries[prev].type;
    if (car->course_point_type == RACE_COURSE_POINT_STRAIGHT)
        car->ai_alternate_target_speed_q12 = data->top_speed_q12;
    else
        car->ai_alternate_target_speed_q12 = car_compute_course_line_corner_speed(car, prev);
    car_update_course_line_point_state(car);
}

/* Advances course-line targets and returns a Q12 throttle multiplier. The output distinguishes unrestricted driving, braking approach, and active braking. */
static int race_update_ai_braking_and_throttle_scale(struct RaceCarMotion *car, int car_index, int *out)
{
    struct RaceCarData *data;
    CourseLineSetupRecord *line;
    CourseLineSetupPoint *entries;
    struct RaceSlipParam *params;
    int count, length;
    int result = 4096;
    int j = 1;

    *out = 0;
    if (car->course_line_index == CAR_COURSE_LINE_PIT_SERVICE)
        return result;
    line = ((CourseLineSection *)g_race_course_lines)->lines[car->course_line_index];
    entries = line->points;
    count = line->count;
    length = *((struct RaceContext *)&g_race_context)[j].payload.course_length;
    data = &car->data;
    /* Retail note: course_line_point_index == count is only wrapped when track_dist < length / 2,
     * leaving entries[count] reachable in the braking lookahead below. */
    if (car->course_line_point_index == count && car->track_dist < length / 2) {
        car->course_line_point_index = 0;
        car_update_course_line_point_state(car);
    } else if (car->course_line_point_index < count && car->track_dist >= entries[car->course_line_point_index].distance) {
        car->course_line_point_index++;
        car_update_course_line_point_state(car);
    }
    params = &g_race_tire_slip_params[data->grip_group];
    if (car->prev_course_point_type == RACE_COURSE_POINT_BRAKE_ENTRY || car->prev_course_point_type == RACE_COURSE_POINT_BRAKE_EXIT) {
        goto brake;
    } else if (car->course_point_type && car->longitudinal_velocity > car->ai_alternate_target_speed_q12) {
        int delta = fixed_mul_q12_floor64(car->longitudinal_velocity + car->ai_alternate_target_speed_q12,
                                          car->longitudinal_velocity - car->ai_alternate_target_speed_q12);
        int grip, limit, braking, distance;

        if (!g_race_tire_wear_enabled || (car->flags & CAR_FLAG_OFF_TRACK_SURFACE)) {
            grip = data->inverse_grip >> 1;
        } else {
            int i = 0;
            short sum = 0;
            for (; i < 4; i++)
                sum += (unsigned short)car->wheels[i].grip_factor;
            grip = (sum * data->inverse_grip) >> 15;
        }
        grip = (grip * data->inverse_surface_scale_q8[(signed char)entries[car->course_line_point_index].surface0]) >> 8;
        limit = data->rolling_resistance_ratio;
        if (limit < grip)
            limit = grip;
        braking = fixed_mul_q12_floor64(delta, ((4096 - gt_sin_tbl[entries[car->course_line_point_index].pitch & 0xfff]) * limit) >> 12);
        if (car->ai_throttle_reduction)
            braking += (car->ai_throttle_reduction * (20 << 12)) >> 12;
        distance = race_compute_planar_magnitude(entries[car->course_line_point_index].x - car->body_pose.pos[0],
                                                 entries[car->course_line_point_index].z - car->body_pose.pos[1]);
        if (braking < distance) {
            if (params->inverse_rate_q12 > 4096) {
                int range = fixed_mul_q12_floor64(braking, params->inverse_rate_q12 - 4096);
                int remaining = distance - braking;
                if (remaining < range + (50 << 12))
                    *out = 1;
                if (remaining < range)
                    result = fixed_div_shift(remaining, range, 0);
            }
        } else {
            if (!car->prev_course_point_type)
                car->prev_course_point_type = RACE_COURSE_POINT_BRAKE_ENTRY;
            else
                car->prev_course_point_type = RACE_COURSE_POINT_BRAKE_EXIT;
brake:
            *out = 2;
        }
    }
    if (car->course_line_index != CAR_COURSE_LINE_PIT_LANE)
        result = (result * params->setup_scale) >> 12;
    return result;
}

/* Assigns the course line and immediately synchronizes its point and speed targets to the car's track distance. */
void race_set_car_course_line(struct RaceCarMotion *car, int line_index)
{
    car->course_line_index = line_index;
    race_sync_car_course_line(car);
}

/* Allow a transition to passing line 2 from line 1 or 6 only when the destination exists. */
static int race_select_passing_line_2(int mode)
{
    if ((mode == CAR_COURSE_LINE_PASSING_1 || mode == CAR_COURSE_LINE_DEFAULT) &&
        ((CourseLineSection *)g_race_course_lines)->lines[CAR_COURSE_LINE_PASSING_2])
        return CAR_COURSE_LINE_PASSING_2;
    return -1;
}

/* Allow a transition to passing line 1 from line 2 or 6 only when the destination exists. */
static int race_select_passing_line_1(unsigned int current_line)
{
    if ((current_line == CAR_COURSE_LINE_PASSING_2 || current_line == CAR_COURSE_LINE_DEFAULT) &&
        ((CourseLineSection *)g_race_course_lines)->lines[CAR_COURSE_LINE_PASSING_1]) {
        return CAR_COURSE_LINE_PASSING_1;
    }
    return -1;
}

/* Resolve the left passing line using the current segment's passing-side flag and the permitted line transitions. */
static unsigned int race_select_left_passing_line(unsigned int current_line, unsigned int point_index, unsigned int distance)
{
    unsigned int swapped;

    swapped = race_are_passing_lines_swapped(point_index, distance);
    if (swapped == 0) {
        return race_select_passing_line_2(current_line);
    } else {
        return race_select_passing_line_1(current_line);
    }
}

/* Selects the right passing line according to the passing-line ordering at the current course point and distance. */
static unsigned int race_select_right_passing_line(unsigned int current_line, unsigned int point_index, unsigned int distance)
{
    unsigned int swapped;

    swapped = race_are_passing_lines_swapped(point_index, distance);
    if (swapped == 0) {
        return race_select_passing_line_1(current_line);
    } else {
        return race_select_passing_line_2(current_line);
    }
}

/* Selects the available default course line, returning the no-change sentinel when already on line 6. */
static unsigned int race_select_return_to_default_line(unsigned int current_line)
{
    if (current_line == CAR_COURSE_LINE_DEFAULT) {
        return 0xffffffff;
    } else {
        return race_select_available_course_line(CAR_COURSE_LINE_DEFAULT);
    }
}

/* Return pit travel line 3, or -1 if it is unavailable or already selected. */
static int race_select_pit_lane_line(int index)
{
    if (!((CourseLineSection *)g_race_course_lines)->lines[CAR_COURSE_LINE_PIT_LANE]) {
        return -1;
    }
    if (index == CAR_COURSE_LINE_PIT_LANE) {
        return -1;
    }
    return CAR_COURSE_LINE_PIT_LANE;
}

/* Return pit service line 4, or -1 if it is unavailable or already selected. */
static int race_select_pit_service_line(int index)
{
    if (!((CourseLineSection *)g_race_course_lines)->lines[CAR_COURSE_LINE_PIT_SERVICE]) {
        return -1;
    }
    if (index == CAR_COURSE_LINE_PIT_SERVICE) {
        return -1;
    }
    return CAR_COURSE_LINE_PIT_SERVICE;
}

/* Applies course-line changes for normal driving (0), pit entry (2), service (3), exit (4), and guided stopping (5). Straight stopping (6) and rest (7) retain the line; unavailable pit lines return failure. */
int race_set_car_driving_mode(struct RaceCarMotion *car, int mode)
{
    int count = *(unsigned char *)&g_race_car_count;
    int index;

    switch (mode) {
    case CAR_DRIVING_MODE_PIT_ENTRY:
        car->flags |= CAR_FLAG_PIT_REQUESTED;
    case CAR_DRIVING_MODE_PIT_EXIT:
        if (car->course_line_index != CAR_COURSE_LINE_PIT_LANE) {
            index = race_select_pit_lane_line(car->course_line_index);
            if (index == -1)
                return 0;
            race_set_car_course_line(car, index);
        }
        break;
    case CAR_DRIVING_MODE_PIT_SERVICE:
        index = race_select_pit_service_line(car->course_line_index);
        if (index == -1)
            return 0;
        race_set_car_course_line(car, index);
        race_invalidate_car_collision_corners(car->data.car_index, count);
        break;
    case CAR_DRIVING_MODE_NORMAL:
        car->ai_driving_state = RACE_AI_STATE_NORMAL;
    default:
        if (car->driving_mode == CAR_DRIVING_MODE_PIT_ENTRY ||
            car->driving_mode == CAR_DRIVING_MODE_PIT_EXIT ||
            car->driving_mode == CAR_DRIVING_MODE_PIT_SERVICE) {
    case CAR_DRIVING_MODE_GUIDED_STOP:
            race_set_car_course_line(car, race_select_available_course_line(CAR_COURSE_LINE_DEFAULT));
        } else if (!car->data.control_mode && !car->driving_mode) {
            race_sync_car_course_line(car);
        }
        break;
    case CAR_DRIVING_MODE_STRAIGHT_STOP:
    case CAR_DRIVING_MODE_STOPPED:
        break;
    }
    car->driving_mode = mode;
    return 1;
}

/* Mark the car finished without interrupting an active pit sequence. Course flag 0x20 or race settings 3, 7, 8 and 11 select stopping mode 5; otherwise select mode 1. */
void race_apply_post_finish_driving_mode(struct RaceCarMotion *car)
{
    if (car->finished == RACE_CAR_FINISH_NOT_YET) {
        car->finished = RACE_CAR_FINISHED;
        if ((unsigned int)(car->driving_mode - CAR_DRIVING_MODE_PIT_ENTRY) < 3)
            return;
    }
    if (get_course_entry(g_race_course_id)[4] & COURSE_FLAG_POINT_TO_POINT) {
        race_set_car_driving_mode(car, CAR_DRIVING_MODE_GUIDED_STOP);
    } else {
        switch (race_active_block(g_race_block_base)->race_type) {
        case RACE_TYPE_LICENSE_TEST:
        case RACE_TYPE_MACHINE_TEST_400M:
        case RACE_TYPE_MACHINE_TEST_1000M:
        case RACE_TYPE_SPECIAL_EVENT:
            race_set_car_driving_mode(car, CAR_DRIVING_MODE_GUIDED_STOP);
            break;
        default:
            race_set_car_driving_mode(car, CAR_DRIVING_MODE_CRUISE);
            break;
        }
    }
}

/* Test whether tire wear is enabled or the current race uses rule class 2. */
static int race_is_rule_class_2_or_tire_wear_enabled(unsigned int unused)
{
    if (g_race_tire_wear_enabled != 0 || race_get_mode_rule_class() == RACE_RULE_CLASS_EVENT_PENALTY) {
        return 1;
    } else {
        return 0;
    }
}

/* Test whether the lap distance lies strictly between the pit sync boundaries, moving each boundary inward by the requested number of points. */
int race_is_distance_in_pit_lane(int distance, int margin_points)
{
    CourseLineSetupRecord *table;
    int count;
    int course_length;
    CourseLineSetupPoint *entries;
    int j = 1;

    table = ((CourseLineSection *)g_race_course_lines)->lines[CAR_COURSE_LINE_PIT_SERVICE];
    if (table == 0) {
        return 0;
    }
    count = table->count;
    if (count < 6) {
        return 0;
    }
    course_length = *((struct RaceContext *)&g_race_context)[j].payload.course_length;
    entries = table->points;
    if (distance < course_length / 2) {
        distance += course_length;
    }
    if (distance > entries[margin_points + 1].distance) {
        int last = count - 2;
        if (distance < entries[last - margin_points].distance) {
            return 1;
        }
    }
    return 0;
}

#if GT2_LOCALE_JP
#define RACE_PIT_SKIP_UNREQUESTED_AI(car, flags) \
    if ((car)->data.control_mode && !((flags) & CAR_FLAG_PIT_REQUESTED)) return
#define RACE_AI_RECOVERY_LOOKAHEAD_DISTANCE(st) (40 << 16)
#define RACE_AI_RECOVERY_TURN_TO_REVERSE(flags, abs_angle) ((abs_angle) >= 683 && ((flags) & 3))
#define RACE_AI_DEFAULT_ENTER_RECOVERY_REVERSE(car)
#else
#define RACE_PIT_SKIP_UNREQUESTED_AI(car, flags)
#define RACE_AI_RECOVERY_LOOKAHEAD_DISTANCE(st) ((st) == RACE_AI_STATE_RECOVERY_REVERSE ? 10 << 16 : 40 << 16)
#define RACE_AI_RECOVERY_TURN_TO_REVERSE(flags, abs_angle) (((flags) & 3) && ((flags) == 3 || (abs_angle) >= 683))
#define RACE_AI_DEFAULT_ENTER_RECOVERY_REVERSE(car) \
    else if ((car)->ai_recovery_flags == 3) (car)->ai_driving_state = RACE_AI_STATE_RECOVERY_REVERSE
#endif

/* Tracks pit-lane entry, service stop, and exit thresholds against the
 * wrap-around course sync table, resetting tires and motion state on exit. */
void race_update_pit_stop_state(struct RaceCarMotion *car, int dist, int old)
{
    CourseLineSetupRecord *table;
    CourseLineSetupPoint *points;
    int flags, count, length, mark, start, i, service, blocked;
    int j = 1;
    table = ((CourseLineSection *)g_race_course_lines)->lines[CAR_COURSE_LINE_PIT_SERVICE];
    if (!table)
        return;
    length = *((struct RaceContext *)&g_race_context)[j].payload.course_length;
    count = table->count;
    points = table->points;
    if (dist < length / 2)
        dist += length;
    if (old < length / 2)
        old += length;
    if (car->ai_delay)
        car_set_timed_notice(car, 11, 0);
    flags = car->flags;
    if (flags & CAR_FLAG_REVERSE_PROGRESS) {
        if (car->data.control_mode != CAR_CONTROL_AI && !car->driving_mode && (flags & CAR_FLAG_OFF_TRACK_SURFACE) &&
            points[3].distance < dist && dist < points[count - 2].distance) {
            mark = points[count - 3].distance;
            if (mark < old && dist <= mark) {
                race_set_car_driving_mode(car, CAR_DRIVING_MODE_PIT_EXIT);
                car_set_timed_notice(car, 12, race_simulation_fps * 2);
            } else if ((car->longitudinal_velocity > 5690 || car->longitudinal_velocity < -5690 ||
                        car->lateral_velocity > 5690 || car->lateral_velocity < -5690) && !car->collision_flags) {
                car_set_timed_notice(car, 2, 0);
            }
        }
        return;
    }
    RACE_PIT_SKIP_UNREQUESTED_AI(car, flags);
    service = 0;
    race_is_rule_class_2_or_tire_wear_enabled(flags);
    for (i = 0; i < 4; i++) {
        if (car->wheels[i].tire_wear != race_initial_tire_condition)
            service |= 1;
        if (car->wheels[i].toe_correction)
            service |= 2;
    }
    blocked = race_car_check_finish_condition(car);
    switch (car->driving_mode) {
    case CAR_DRIVING_MODE_PIT_ENTRY:
        if (blocked) {
            race_set_car_driving_mode(car, CAR_DRIVING_MODE_PIT_EXIT);
            car_set_timed_notice(car, 8, race_simulation_fps * 2);
        } else if (!service) {
            race_set_car_driving_mode(car, CAR_DRIVING_MODE_PIT_EXIT);
            car_set_timed_notice(car, 9, race_simulation_fps * 2);
        } else {
            mark = points[(signed char)car->reverse_index].distance - 0x190000;
            if (old < mark && dist >= mark) {
                if (car->longitudinal_velocity > 0x1bc87) {
                    race_set_car_driving_mode(car, CAR_DRIVING_MODE_PIT_EXIT);
                    car_set_timed_notice(car, 7, race_simulation_fps * 2);
                } else {
                    race_set_car_driving_mode(car, CAR_DRIVING_MODE_PIT_SERVICE);
                }
            } else {
                car_set_timed_notice(car, 10, 0);
                if (!car->data.control_mode && !(car->flags & CAR_FLAG_OFF_TRACK_SURFACE)) {
                    race_set_car_driving_mode(car, CAR_DRIVING_MODE_NORMAL);
                    car_set_timed_notice(car, 0, 0);
                }
            }
        }
        break;
    case CAR_DRIVING_MODE_PIT_SERVICE:
        if (!car->ai_delay) {
            mark = points[(signed char)car->reverse_index].distance;
            if (service && old < mark && dist >= mark) {
                race_car_reset_motion_state(car);
                car->ai_delay = race_simulation_fps * 5;
                car_set_timed_notice(car, 11, 0);
            } else if (dist >= mark + 0x8000) {
                race_set_car_driving_mode(car, CAR_DRIVING_MODE_PIT_EXIT);
                car->flags &= ~CAR_FLAG_PIT_NEEDED;
            }
        } else if (car->ai_delay == race_simulation_fps) {
            race_car_reset_tire_state(car);
        }
        break;
    case CAR_DRIVING_MODE_PIT_EXIT:
        if (!car->data.control_mode && !(car->flags & CAR_FLAG_OFF_TRACK_SURFACE) && dist < length) {
            race_set_car_driving_mode(car, CAR_DRIVING_MODE_NORMAL);
            car_set_timed_notice(car, 0, 0);
        }
        if (car->data.control_mode || car->finished) {
            mark = points[count - 1].distance;
            start = points[count - 2].distance;
        } else {
            mark = points[count - 2].distance;
            start = points[count - 3].distance;
        }
        if (old < mark && dist >= mark) {
            if (!car->finished) {
                race_set_car_driving_mode(car, CAR_DRIVING_MODE_NORMAL);
                if (!blocked)
                    car_set_timed_notice(car, 6, race_simulation_fps * 2);
            } else {
                race_apply_post_finish_driving_mode(car);
            }
            car->flags &= ~CAR_FLAG_PIT_REQUESTED;
        } else if (dist >= start) {
            if (!blocked) {
                if (car->full_throttle_latch)
                    car_set_timed_notice(car, 5, 0);
                else
                    car_set_timed_notice(car, 4, 0);
            }
        } else if (!car->finished) {
            car_set_timed_notice(car, 10, 0);
        }
        break;
    default:
#if GT2_LOCALE_JP
        if (!car->data.control_mode) {
            if (car->flags & CAR_FLAG_OFF_TRACK_SURFACE)
                goto second;
            break;
        }
        if (blocked)
            break;
        mark = points[0].distance;
        goto check;
second:
        mark = points[1].distance;
check:
        if (old < mark && dist >= mark)
            race_set_car_driving_mode(car, CAR_DRIVING_MODE_PIT_ENTRY);
        else if ((car->flags & CAR_FLAG_OFF_TRACK_SURFACE) && car->data.control_mode) {
            mark = points[1].distance;
            if (old < mark && dist >= mark)
                race_set_car_driving_mode(car, CAR_DRIVING_MODE_PIT_ENTRY);
        }
#else
        if (!car->data.control_mode) {
            if (car->flags & CAR_FLAG_OFF_TRACK_SURFACE) {
                mark = points[1].distance;
                if (old < mark && dist >= mark)
                    race_set_car_driving_mode(car, CAR_DRIVING_MODE_PIT_ENTRY);
            }
        } else if ((car->flags & CAR_FLAG_OFF_TRACK_SURFACE) && car->ai_recovery_flags && dist < length) {
            race_set_car_driving_mode(car, CAR_DRIVING_MODE_PIT_ENTRY);
            car->ai_driving_state = RACE_AI_STATE_RECOVERY_TURN;
        } else if ((car->flags & CAR_FLAG_PIT_REQUESTED) && !blocked) {
            mark = points[0].distance;
            if (old < mark && dist >= mark)
                race_set_car_driving_mode(car, CAR_DRIVING_MODE_PIT_ENTRY);
        }
#endif
        break;
    }
}

/* Regulates launch RPM during the countdown while disengaging drive and clearing steering and wheel brakes. */
static void race_ai_update_launch_controls(struct RaceCarMotion *car, int car_index, int countdown)
{
    unsigned int i;

    car->clutch_engagement = 0;
    if ((race_simulation_fps * 2) / 5 < countdown) {
        if (car->launch_throttle_active == 0) {
            if (car->rpm < (car->data.gears.redline_rpm * 2) - car->data.engine.max_rpm) {
                car->launch_throttle_active = 1;
            }
        } else {
            if (car->rpm >= (car->data.engine.max_rpm + car->data.gears.redline_rpm) >> 1) {
                car->launch_throttle_active = 0;
            }
        }
        if (car->launch_throttle_active != 0) {
            car->throttle_input = 4096;
        } else {
            car->throttle_input = 0;
        }
    } else {
        car->throttle_input = 2560 - (((car->rpm - car->data.gears.redline_rpm) << 13) / (int)car->data.engine.max_rpm);
        if (car->throttle_input > 4096) {
            car->throttle_input = 4096;
        } else if (car->throttle_input < 0) {
            car->throttle_input = 0;
        }
    }
    car->brake_input = 0;
    car->throttle_demand = car->throttle_input;
    for (i = 0; i < 4; i++) {
        car->wheels[i].brake_input = 0;
    }
    car->steer_angle = 0;
}

/* Apply the Q12 gain to speed error limited to +/-11380 and clamp the resulting throttle to 0 through 4096. */
static unsigned int race_ai_compute_speed_error_throttle(unsigned int speed, int target_speed, int base_throttle, unsigned int gain)
{
    int diff;
    int result;

    diff = speed - target_speed;
    if (diff < -11380) {
        diff = -11380;
    } else if (diff > 11380) {
        diff = 11380;
    }
    result = base_throttle + fixed_mul_q12_low32_trunc(gain, diff);
    if (result > 4096) {
        result = 4096;
    } else if (result < 0) {
        result = 0;
    }
    return result;
}

/* Set throttle demand from the biased speed target and apply full wheel braking if the car remains above target with no throttle. */
static void race_ai_apply_target_speed(struct RaceCarMotion *car, int target_speed, unsigned int gain)
{
    unsigned int val;
    unsigned int i;

    val = race_ai_compute_speed_error_throttle(car->longitudinal_velocity, target_speed - 2276, 3072, gain);
    car->throttle_demand = val;
    if (val == 0 && target_speed < car->longitudinal_velocity) {
        for (i = 0; i < 4; i++) {
            car->wheels[i].brake_input = 4096;
        }
    }
    if (val != 4096 && val != 0) {
        car->shift_timer++;
    }
}

/* Write the displacement to an interpolated line point, extending the lookahead up to nine times if necessary. Return the final lookahead distance. */
static int race_ai_compute_lookahead_vector(struct RaceCarMotion *car, int lookahead, int *out_x, int *out_y)
{
    int x;
    int y;
    int dy = 0;
    int dx = 0;
    int i = 0;
    int line_id = car->course_line_index;
    int sub_id = car->course_line_point_index;

    for (;;) {
        int target;
        if (i >= 10) {
            break;
        }
        target = car->track_dist + lookahead;
        if (line_id != CAR_COURSE_LINE_PIT_SERVICE) {
            race_interpolate_course_line_position(line_id, sub_id, target, &x, &y);
        } else {
            race_interpolate_pit_line_position(CAR_COURSE_LINE_PIT_SERVICE, sub_id, target, &x, &y);
        }
        dx = x - car->body_pose.pos[0];
        dy = y - car->body_pose.pos[1];
        if (race_compute_planar_magnitude(dx, dy) >= 20480) {
            break;
        }
        if (i < 9) {
            lookahead += 0x10000;
        }
        i++;
    }
    *out_x = dx;
    *out_y = dy;
    return lookahead;
}

/* Advance steering by at most the configured rate times the simulation step, clamping at the target angle. */
static void race_ai_step_steering_toward_target(struct RaceCarMotion *car, int target)
{
    int step;

    step = (car->data.steering_rate * DRIVE_SCRATCH->dt) >> 16;
    if (car->steer_angle < target) {
        car->steer_angle += step;
        if (car->steer_angle > target) {
            car->steer_angle = target;
        }
    } else if (car->steer_angle > target) {
        car->steer_angle -= step;
        if (car->steer_angle < target) {
            car->steer_angle = target;
        }
    }
}

/* Cut throttle and brake while tracking the requested steering angle. Release the brakes and enter mode 7 once both motion tests indicate rest. */
static void race_ai_brake_to_stop(struct RaceCarMotion *car, int target_steer)
{
    int x, y, z;
    int a, b;
    int stopped;

    race_ai_step_steering_toward_target(car, target_steer);
    car->throttle_input = 0;
    car->throttle_demand = 0;
    x = car->yaw_velocity / 128;
    y = car->roll_velocity / 16;
    z = car->pitch_velocity / 16;
    a = race_compute_speed_from_velocity(car->velocity[0], car->velocity[1], car->velocity[2]);
    b = race_compute_speed_from_velocity(x, y, z);
    stopped = (a < 284 && b < 34);
    if (stopped) {
        unsigned int i;
        car->brake_input = 0;
        for (i = 0; i < 4; i++) {
            car->wheels[i].brake_input = 0;
        }
        race_set_car_driving_mode(car, CAR_DRIVING_MODE_STOPPED);
    } else {
        unsigned int j;
        car->brake_input = 4096;
        for (j = 0; j < 4; j++) {
            car->wheels[j].brake_input = 4096;
        }
    }
}

/* Move steering toward center and clear throttle, brake pressure and all four wheel brake commands. */
static void race_ai_release_controls_at_rest(struct RaceCarMotion *car)
{
    unsigned int wheel_index;

    race_ai_step_steering_toward_target(car, 0);
    car->throttle_input = 0;
    car->brake_input = 0;
    car->throttle_demand = 0;
    wheel_index = 0;
    do {
        car->wheels[wheel_index].brake_input = 0;
        wheel_index += 1;
    } while (wheel_index < 4);
}

/* Computes AI steering, target speed, and left/right overtaking lane changes
 * from Q12 lookahead geometry, tire-slip parameters, and nearby traffic slots. */
static void race_ai_update_driving_controls(struct RaceCarMotion *car, int car_index)
{
    struct RaceCarData *data = &car->data;
    struct RaceSlipParam *params;
    int block, x, y, scale, dx, dy;
    int direction, drive, stop, excess, steer;
    int distance, angle, absAngle, threshold;
    unsigned i;
    if (car->driving_mode == CAR_DRIVING_MODE_STRAIGHT_STOP) {
        race_ai_brake_to_stop(car, 0);
        return;
    }
    direction = 0;
    drive = 0;
    stop = 0;
    excess = 0;
    params = &g_race_tire_slip_params[data->grip_group];
    scale = race_update_ai_braking_and_throttle_scale(car, car_index, &block);
    if (!car->prev_course_point_type && (unsigned)g_race_elapsed_time < 9000) {
        steer = 0;
        drive = 1;
    } else {
        dx = -gt_sin_tbl[car->yaw & 4095];
        dy = gt_cos_tbl[car->yaw & 4095];
        if (car->driving_mode == CAR_DRIVING_MODE_PIT_SERVICE)
            distance = 5 << 16;
        else if (car->driving_mode == CAR_DRIVING_MODE_PIT_EXIT && car->pit_slow_zone)
            distance = 20 << 16;
        else if (car->ai_driving_state >= RACE_AI_STATE_RECOVERY_REVERSE)
            distance = RACE_AI_RECOVERY_LOOKAHEAD_DISTANCE(car->ai_driving_state);
        else
            distance = race_interpolate_scaled_range_q12(params, car->longitudinal_velocity);
        race_ai_compute_lookahead_vector(car, distance, &x, &y);
        angle = angle_delta(rotation_atan2_i32(-x, y), car->yaw);
        absAngle = angle < 0 ? -angle : angle;
        switch (car->ai_driving_state) {
        case RACE_AI_STATE_RECOVERY_REVERSE:
            if (absAngle < (GT2_LOCALE_JP ? 455 : 113)) {
                if (car->longitudinal_velocity > 34140)
                    car->ai_driving_state = RACE_AI_STATE_NORMAL;
                else
                    car->ai_driving_state = RACE_AI_STATE_RECOVERY_TURN;
            } else if (car->ai_recovery_flags & 12)
                car->ai_driving_state = RACE_AI_STATE_RECOVERY_TURN;
            break;
        case RACE_AI_STATE_RECOVERY_TURN:
            if (absAngle < 455 && car->longitudinal_velocity > 34140)
                car->ai_driving_state = RACE_AI_STATE_NORMAL;
            else if (RACE_AI_RECOVERY_TURN_TO_REVERSE(car->ai_recovery_flags, absAngle))
                car->ai_driving_state = RACE_AI_STATE_RECOVERY_REVERSE;
            break;
        default:
            if (absAngle >= 911)
                car->ai_driving_state = RACE_AI_STATE_RECOVERY_TURN;
            RACE_AI_DEFAULT_ENTER_RECOVERY_REVERSE(car);
            break;
        }
        if (car->longitudinal_velocity > 2276)
            direction = 1;
        else if (car->longitudinal_velocity < -2276)
            direction = -1;
#if GT2_LOCALE_JP
        if (car->ai_driving_state != RACE_AI_STATE_RECOVERY_REVERSE || absAngle < 682) {
            if (car->longitudinal_velocity <= -2276)
                stop = 1;
            else
                drive = 1;
        } else if (car->longitudinal_velocity > 2276)
            stop = 1;
        else
            drive = -1;
#elif GT2_VIDEO_PAL
        threshold = 682;
        if (car->ai_driving_state == RACE_AI_STATE_RECOVERY_REVERSE) {
            if (car->longitudinal_velocity >= 0)
                threshold = 113;
            else if (car->longitudinal_velocity > -34140)
                threshold = 113 - car->longitudinal_velocity * 568 / 34140;
        }
        if (absAngle < threshold || car->ai_driving_state == RACE_AI_STATE_RECOVERY_TURN) {
            if (car->longitudinal_velocity <= -2276)
                stop = 1;
            else
                drive = 1;
        } else if (car->longitudinal_velocity > 2276)
            stop = 1;
        else
            drive = -1;
#else
        threshold = 682;
        if (car->ai_driving_state == RACE_AI_STATE_RECOVERY_REVERSE) {
            if (car->longitudinal_velocity >= 0)
                threshold = 113;
            else if (car->longitudinal_velocity > -34140)
                threshold = 113 - car->longitudinal_velocity * 568 / 34140;
        }
        if (absAngle < threshold) {
            if (car->longitudinal_velocity <= -2276)
                stop = 1;
            else
                drive = 1;
        } else if (car->longitudinal_velocity > 2276)
            stop = 1;
        else
            drive = -1;
#endif
        if (!direction)
            steer = 0;
        else {
            if (drive == 1) {
                int len = ((long long)x * x + (long long)y * y) >> 12;
                int speed = ComputeSquareRoot(((long long)car->velocity[0] * car->velocity[0] +
                                           (long long)car->velocity[1] * car->velocity[1]) >>
                                              12,
                                          6);
                int sx, sy, cross, turn, desired, rate;
                if (speed < 5690) {
                    sx = dx;
                    sy = dy;
                } else {
                    int a = rotation_atan2_i32(-car->velocity[0], car->velocity[1]);
                    sx = -gt_sin_tbl[a & 4095];
                    sy = gt_cos_tbl[a & 4095];
                }
                cross = (sy * x + -sx * y) / 4096;
                turn = fixed_mul_q12_trunc((long long)speed * cross / len, 1304);
                desired = -turn;
                if (car->longitudinal_velocity < 0)
                    desired = turn;
                rate = car->yaw_velocity;
                if (rate < 0)
                    rate = -(-rate >> 7);
                else
                    rate >>= 7;
                steer = 0;
                if (desired > 0) {
                    if (desired > rate) {
                        steer = fixed_mul_q12_low32_trunc(desired - rate, params->low_slip_gain_q12);
                        if (steer > data->peak_slip_angle) {
                            excess = (steer << 12) / data->peak_slip_angle;
                            if (!(get_course_entry(g_race_course_id)[4] & COURSE_FLAG_DIRT))
                                steer = data->peak_slip_angle;
                        }
                    }
                } else if (desired < 0 && desired < rate) {
                    steer = -(((rate - desired) * params->low_slip_gain_q12) >> 12);
                    if (steer < -data->peak_slip_angle) {
                        excess = (-steer << 12) / data->peak_slip_angle;
                        if (!(get_course_entry(g_race_course_id)[4] & COURSE_FLAG_DIRT))
                            steer = -data->peak_slip_angle;
                    }
                }
                steer += (car->wheels[0].slip_angle + car->wheels[1].slip_angle) / 2;
                if (steer > 512)
                    steer = 512;
                else if (steer < -512)
                    steer = -512;
                if (direction == -1)
                    steer = -steer;
            } else {
                if (angle < -227)
                    steer = -341;
                else if (angle > 227)
                    steer = 341;
                else
                    steer = fixed_mul_q12_low32_trunc(angle, 6153);
                if (direction == -1)
                    steer = -steer;
            }
        }
    }
    if (car->driving_mode == CAR_DRIVING_MODE_GUIDED_STOP) {
        race_ai_brake_to_stop(car, steer);
        return;
    }
    if (car->data.control_mode == CAR_CONTROL_AI || car->driving_mode)
        race_ai_step_steering_toward_target(car, steer);
    car->throttle_demand = 0;
    for (i = 0; i < 4; i++)
        car->wheels[i].brake_input = 0;
    car->throttle_input = 0;
    car->brake_input = 0;
    if (drive == 1) {
        int change = 0, target, alt, action;
        car->pit_slow_zone = 0;
        if (car->course_line_index == CAR_COURSE_LINE_PIT_SERVICE) {
            alt = target = 22760;
            action = RACE_AI_ACTION_HARD_BRAKE;
            car->pit_slow_zone = 1;
        } else if (car->course_line_index != CAR_COURSE_LINE_PIT_LANE) {
            change = 1;
            goto normal;
        } else {
            int j = 1;
            int length = *((struct RaceContext *)&g_race_context)[j].payload.course_length;
            CourseLineSetupRecord *line = ((CourseLineSection *)g_race_course_lines)->lines[CAR_COURSE_LINE_PIT_SERVICE];
            CourseLineSetupPoint *entries = line->points;
            int count = line->count;
            int pos = car->track_dist;
            if (pos < length / 2)
                pos += length;
            if (pos < entries[1].distance) {
                target = 116076;
                if (car->ai_target_speed_q12 < target)
                    target = car->ai_target_speed_q12;
                alt = 116076;
                if (car->ai_alternate_target_speed_q12 < alt)
                    alt = car->ai_alternate_target_speed_q12;
                action = car->prev_course_point_type;
            } else if (pos < entries[2].distance) {
                alt = target = 89902;
                action = RACE_AI_ACTION_HARD_BRAKE;
            } else if (pos < entries[count - 3].distance) {
                alt = target = 89902;
                action = RACE_AI_ACTION_LEFT_CORNER;
                car->pit_slow_zone = 1;
            } else {
            normal:
                target = car->ai_target_speed_q12;
                alt = car->ai_alternate_target_speed_q12;
                action = car->prev_course_point_type;
            }
        }
        switch (action) {
        case RACE_AI_ACTION_HARD_BRAKE:
            race_ai_apply_target_speed(car, alt, -8192);
            break;
        case RACE_AI_ACTION_SOFT_BRAKE:
            race_ai_apply_target_speed(car, alt, -4096);
            break;
        case RACE_AI_ACTION_LEFT_CORNER:
        case RACE_AI_ACTION_RIGHT_CORNER:
            race_ai_apply_target_speed(car, target, -2048);
            if (!block) {
                if (car->throttle_demand == 4096)
                    block = action == RACE_AI_ACTION_LEFT_CORNER ? RACE_AI_BLOCK_RIGHT : RACE_AI_BLOCK_LEFT;
                else
                    block = 5;
            }
            break;
        case RACE_AI_ACTION_FULL_THROTTLE:
            car->throttle_demand = 4096;
            break;
        }
        car->throttle_demand = scale * car->throttle_demand >> 12;
        if (car->course_line_index != CAR_COURSE_LINE_PIT_LANE) {
            if (block > 0 && (block < RACE_AI_BLOCK_LEFT || block == RACE_AI_BLOCK_THROTTLE))
                change = 0;
            if (change) {
                if (car->ai_throttle_reduction) {
                    int right = -1, left = -1, line = car->course_line_index;
                    if (!car->ai_traffic_zones[1])
                        left = race_select_left_passing_line(line, car->course_line_point_index, car->track_dist);
                    if (!car->ai_traffic_zones[2])
                        right = race_select_right_passing_line(line, car->course_line_point_index, car->track_dist);
                    if (car->course_point_type == RACE_COURSE_POINT_LEFT) {
                        if (left >= 0)
                            race_set_car_course_line(car, left);
                        else
                            goto try_right;
                    } else if (car->course_point_type == RACE_COURSE_POINT_RIGHT && right >= 0)
                        race_set_car_course_line(car, right);
                    else if (left >= 0 && block != RACE_AI_BLOCK_LEFT)
                        race_set_car_course_line(car, left);
                    else {
                    try_right:
                        if (right >= 0 && block != RACE_AI_BLOCK_RIGHT)
                            race_set_car_course_line(car, right);
                        else
                            goto reduce;
                    }
                } else {
                    int next;
                reduce:
                    car->throttle_demand =
                        (4096 - car->ai_throttle_reduction) * car->throttle_demand >> 12;
                    if (!(car->ai_traffic_zones[0] + car->ai_traffic_zones[1] + car->ai_traffic_zones[2] +
                          car->ai_traffic_zones[3] + car->ai_traffic_zones[4])) {
                        next = race_select_return_to_default_line(car->course_line_index);
                        if (next != -1)
                            race_set_car_course_line(car, next);
                    } else {
                        int a = car->ai_traffic_zones[3], b = car->ai_traffic_zones[4];
                        int both = a && b, either = a || b;
                        if (either && !both) {
                            int line = car->course_line_index;
                            if (a && block != 4 &&
                                (next = race_select_right_passing_line(line, car->course_line_point_index,
                                                      car->track_dist)) != -1)
                                race_set_car_course_line(car, next);
                            else if (b && block != 3 &&
                                     (next = race_select_left_passing_line(line, car->course_line_point_index,
                                                           car->track_dist)) != -1)
                                race_set_car_course_line(car, next);
                        }
                    }
                }
            }
        } else if ((car->ai_traffic_zones[3] && car->ai_traffic_zones[1]) ||
                   (car->ai_traffic_zones[4] && car->ai_traffic_zones[2]))
            car->throttle_demand /= 2;
        car->throttle_input = car->throttle_demand;
        car->brake_input = car->wheels[0].brake_input;
        if (car->data.control_mode == CAR_CONTROL_AI || car->driving_mode)
            DRIVE_SCRATCH->flags[car_index][0] = 0;
    } else {
        unsigned i;
        int brake;
        if (drive == -1) {
            DRIVE_SCRATCH->flags[car_index][0] = 1;
            car->throttle_demand = 4096;
        } else {
            DRIVE_SCRATCH->flags[car_index][0] = 0;
            car->throttle_demand = 0;
        }
        brake = stop << 12;
        for (i = 0; i < 4; i++)
            car->wheels[i].brake_input = brake;
        car->throttle_input = car->throttle_demand;
        car->brake_input = car->wheels[0].brake_input;
    }
    if (excess && car->gear >= 2) {
        unsigned wheel;
        short brake;
        int factor, delta = excess - 4096;
        factor = 4096 - (params->mid_slip_gain_q12 * delta >> 12);
        if (factor < 0)
            factor = 0;
        car->throttle_input = car->throttle_demand = factor * car->throttle_demand >> 12;
        delta = params->high_slip_gain_q12 * delta >> 12;
        brake = car->wheels[0].brake_input + delta;
        if (brake > 4096)
            brake = 4096;
        for (wheel = 0; wheel < 4; wheel++)
            car->wheels[wheel].brake_input = brake;
        car->brake_input = brake;
    }
}

/* Resets per-car drive flags and dispatches launch, driving, or stopped controls according to engagement, countdowns, and driving mode. */
void race_update_ai_driver_controls(struct RaceCarMotion *car, int input, int car_index)
{
    signed char *slot = DRIVE_SCRATCH->flags[car_index];

    car->handbrake_input = 0;
    slot[0] = 0;
    slot[1] = 0;
    if (car->data.gears.count == 1) {
        car_update_speed_based_engagement(car);
        if (car->clutch_engagement != 0)
            race_ai_update_driving_controls(car, car_index);
        else if (car->driving_mode == CAR_DRIVING_MODE_STOPPED)
            race_ai_release_controls_at_rest(car);
    } else if (car->countdown_active) {
        race_ai_update_launch_controls(car, car_index, g_race_start_countdown_frames - race_simulation_fps);
    } else if (car->ai_delay) {
        race_ai_update_launch_controls(car, car_index, car->ai_delay);
    } else if (car->driving_mode == CAR_DRIVING_MODE_STOPPED) {
        car->clutch_engagement = 0;
        race_ai_release_controls_at_rest(car);
    } else {
        if (!car->drive_active) {
            car->clutch_engagement = 0;
            if (car->rpm > car->data.gears.redline_rpm * 3 / 4)
                car->clutch_engagement = 4096;
        } else {
            car->clutch_engagement = 4096;
            if (car->rpm < car->data.engine.min_rpm)
                car->clutch_engagement = 0;
        }
        race_ai_update_driving_controls(car, car_index);
    }
}
