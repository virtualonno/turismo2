/*
 * Course-line tracking, pit-lane state machine, AI racing-line lookahead,
 * corner-speed braking scale, and automated steering/throttle control.
 * Lines 0..6: racing/alt/passing/pit-exit/pit-entry/pit-lane/centerline.
 */
#include "psx_scratchpad.h"
#include "ovl0_sim_internal.h"
#include "race_context.h"

int race_course_line_priority_by_mode[9] = { 0xffffffff, 0x02060100, 0x06020003, 0x03000301, 0x00020106, 0xffffff04, 0xffffff00, 0x000600ff, 0x00030201 };


/* Return the minimum for nonpositive input and the maximum when the scaled Q12 fraction reaches unity. Otherwise interpolate between the endpoints. */
static int race_interpolate_scaled_range_q12(void *range, int input)
{
    struct {
        char reserved_before_scale[14];
        short scale;
        int min;
        int max;
    } *s = range;
    int t;

    if (input <= 0)
        return s->min;
    t = fixed_mul_q12_floor64(s->scale, input);
    if (t >= 4096)
        return s->max;
    return s->min + fixed_mul_q12_floor64(t, s->max - s->min);
}

/* Return the first available line in the mode's five-entry priority list, or unsigned -1 if none is available. */
unsigned int race_select_available_course_line(unsigned int mode)
{
    struct CourseLineAvailability { int reserved_before_active[2]; int active[5]; };
    unsigned int order;
    int i = 0, index;
    unsigned int offset;

    if (mode >= 7)
        mode = 6;
    order = (unsigned int)&race_course_line_priority_by_mode[0];
    offset = mode * 5;
    for (;; i++) {
        if (i < 5) {
            index = *(signed char *)(i + offset + order);
        if (((struct CourseLineAvailability *)g_race_course_lines)->active[index])
            return index;
        } else { return -1; }
    }

    return -1;
}

/* Computes a corner speed from signed radius, banking and effective tire grip, then applies the car's speed bounds. */
static int car_compute_course_line_corner_speed(unsigned int car_address, int idx)
{
    struct CourseLineEntry {
        int flags;
        int x, y;
        char reserved_before_index[6];
        signed char index;
        char reserved_before_dist;
        int dist;
        int radius;
        int braking_angle;
        int bank;
        int angle;
    };
    struct CourseLine {
        int count;
        struct CourseLineEntry entries[1];
    };
    struct CourseLines {
        int reserved_before_lines[2];
        struct CourseLine *lines[6];
    };
    struct CarLineState {
        char reserved_before_index[29];
        unsigned char index;
        char reserved_before_grip[18];
        int grip;
        char reserved_before_limit[784];
        int limit;
        short factors[100];
        char reserved_before_wheels[80];
        struct Wheel {
            char reserved_before_value[56];
            unsigned short value;
            char reserved_after_value[46];
        } wheels[4];
        char reserved_before_line_idx[393];
        unsigned char line_idx;
        char reserved_before_flags[3];
        unsigned char flags;
    };
    struct CornerSpeedParams {
        short braking_range_scale_q12;
        short scale;
        int bias;
        char reserved_after_bias[32];
    };
    struct CarLineState *car = (struct CarLineState *)car_address;
    struct CourseLine *line = ((struct CourseLines *)g_race_course_lines)->lines[car->line_idx];
    struct CourseLineEntry *entries = line->entries;
    int grip = car->grip;
    int radius = entries[idx].radius;
    int bank, speed;
    struct CornerSpeedParams *params;

    grip = (car->factors[entries[idx].index] * grip) >> 8;
    if (g_race_tire_wear_enabled && !(car->flags & 16)) {
        int i = 0;
        short sum = 0;
        for (; i < 4; i++)
            sum += car->wheels[i].value;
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
    params = (struct CornerSpeedParams *)&g_race_tire_slip_params[car->index];
    speed = fixed_mul_q12_floor64(params->scale, ComputeSquareRoot(grip, 6)) + params->bias;
    if (speed > car->limit)
        speed = car->limit;
    else if (speed < 22760)
        speed = 22760;
    return speed;
}

/* Preserves the previous point type and speed before selecting the next straight or corner speed target. */
static void car_update_course_line_point_state(void *state)
{
    struct CourseLineEntry {
        unsigned char type;
        char reserved_after_type[39];
    };
    struct CourseLine {
        int count;
        struct CourseLineEntry entries[1];
    };
    struct CourseLines {
        int reserved_before_lines[2];
        struct CourseLine *lines[6];
    };
    struct CarLineState {
        struct RaceCarData data;
        char reserved_before_line_idx[1929 - sizeof(struct RaceCarData)];
        unsigned char line_idx;
        unsigned char point_idx;
        unsigned char prev_type;
        unsigned char type;
        char reserved_before_prev_val[3];
        int prev_val;
        int val;
    };
    struct CarLineState *car = state;
    struct RaceCarData *data = &car->data;
    struct CourseLine *line = ((struct CourseLines *)g_race_course_lines)->lines[car->line_idx];
    struct CourseLineEntry *entries = line->entries;
    int count = line->count;

    car->prev_type = car->type;
    car->prev_val = car->val;
    if (car->point_idx != count) {
        car->type = entries[car->point_idx].type;
    } else {
        car->type = entries[count - 1].type;
    }
    switch (car->type) {
    case 0:
        car->val = data->top_speed_q12;
        break;
    case 1:
    case 2: {
        int idx = car->point_idx;

        if (idx == count) {
            idx--;
        }
        car->val = car_compute_course_line_corner_speed((unsigned int)car, idx);
        break;
    }
    }
}

/* Write the bracketing point indices. Return 1 before the first point, 2 at or beyond the last, 3 for an interior segment, or 0 on failure. */
static int race_find_course_line_segment_at_distance(int line_idx, int start, int dist, int *out_next, int *out_prev)
{
    struct CourseLineEntry {
        int flags;
        char reserved_before_dist[16];
        int dist;
        char reserved_after_dist[16];
    };
    struct CourseLine {
        int count;
        struct CourseLineEntry entries[1];
    };
    struct CourseLines {
        int reserved_before_lines[2];
        struct CourseLine *lines[6];
    };
    struct CourseLine *line = ((struct CourseLines *)g_race_course_lines)->lines[line_idx];
    struct CourseLineEntry *entries = line->entries;
    int count = line->count;
    int i;

    if (dist < entries[0].dist) {
        *out_prev = count - 1;
        *out_next = 0;
        return 1;
    }
    if (dist >= entries[count - 1].dist) {
        *out_prev = count - 1;
        *out_next = 0;
        return 2;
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
            if (dist >= entries[prev].dist && dist < entries[idx].dist) {
                *out_prev = prev;
                *out_next = idx;
                return 3;
            }
        }
    }
    return 0;
}


/* Sample a closed course line at the requested distance, following straight segments or signed-radius arcs. Return zero if no segment is found. */
int race_interpolate_course_line_position(int line_idx, int start, int dist, int *out_x, int *out_y)
{
    struct CourseLineEntry {
        int flags;
        int x, y;
        int reserved_before_dist[2];
        int dist;
        int radius;
        int reserved_before_angle[2];
        int angle;
    };
    struct CourseLine {
        int count;
        struct CourseLineEntry entries[1];
    };
    struct CourseLines {
        int reserved_before_lines[2];
        struct CourseLine *lines[6];
    };
    int next = 0;
    int prev = 0;
    int j = 1;
    int length = *((struct RaceContext *)&g_race_context)[j].course_length;
    struct CourseLineEntry *entries = ((struct CourseLines *)g_race_course_lines)->lines[line_idx]->entries;
    int offset, span, t;
    int x0, y0, x1, y1;

    if (dist < 0) {
        dist += length;
    } else if (dist >= length) {
        dist -= length;
    }
    switch (race_find_course_line_segment_at_distance(line_idx, start, dist, &next, &prev)) {
    case 1:
        offset = dist + length - entries[prev].dist;
        span = entries[next].dist + length - entries[prev].dist;
        break;
    case 2:
        offset = dist - entries[prev].dist;
        span = entries[next].dist + length - entries[prev].dist;
        break;
    case 3:
        offset = dist - entries[prev].dist;
        span = entries[next].dist - entries[prev].dist;
        break;
    default:
        return 0;
    }
    t = ((long long)offset << 12) / span;
    x0 = entries[prev].x;
    y0 = entries[prev].y;
    x1 = entries[next].x;
    y1 = entries[next].y;
    if (entries[prev].flags == 0) {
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
    struct CourseLineEntry {
        int flags;
        char reserved_before_dist[16];
        int dist;
        char reserved_after_dist[16];
    };
    struct CourseLine {
        int count;
        struct CourseLineEntry entries[1];
    };
    struct CourseLines {
        int reserved_before_lines[2];
        struct CourseLine *lines[6];
    };
    struct CourseLine *line = ((struct CourseLines *)g_race_course_lines)->lines[5];
    int next;
    int prev;

    if (line == 0) {
        return 0;
    }
    if (point_index > line->count) {
        point_index = 0;
    }
    if (race_find_course_line_segment_at_distance(5, point_index, distance, &next, &prev) == 0) {
        return 0;
    }
    return ((struct CourseLines *)g_race_course_lines)->lines[5]->entries[prev].flags != 0;
}

/* Sample the open pit line across the lap boundary. Reject distances before the first point or at or beyond the last point. */
static int race_interpolate_pit_line_position(int line_idx, int start, int dist, int *out_x, int *out_y)
{
    struct CourseLineEntry {
        int flags;
        int x, y;
        int reserved_before_dist[2];
        int dist;
        int radius;
        int reserved_before_angle[2];
        int angle;
    };
    struct CourseLine {
        int count;
        struct CourseLineEntry entries[1];
    };
    struct CourseLines {
        int reserved_before_lines[2];
        struct CourseLine *lines[6];
    };
    int next = 0;
    int prev = 0;
    int t = 0;
    int j = 1;
    int length = *((struct RaceContext *)&g_race_context)[j].course_length;
    struct CourseLine *line = ((struct CourseLines *)g_race_course_lines)->lines[line_idx];
    struct CourseLineEntry *entries = line->entries;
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
    if (dist < entries[0].dist || dist >= entries[count - 1].dist) {
        return 0;
    }
    for (i = 0; i < count - 1; i++) {
        prev = i;
        next = i + 1;
        if (dist >= entries[prev].dist && dist < entries[next].dist) {
            t = ((long long)(dist - entries[prev].dist) << 12) /
                (entries[next].dist - entries[prev].dist);
            break;
        }
    }
    x0 = entries[prev].x;
    y0 = entries[prev].y;
    x1 = entries[next].x;
    y1 = entries[next].y;
    *out_x = fixed_mul_q12_trunc(t, x1 - x0) + x0;
    *out_y = fixed_mul_q12_trunc(t, y1 - y0) + y0;
    return 1;
}

/* Finds the first line point beyond the current distance and initializes the preceding and upcoming speed targets. */
static void race_sync_car_course_line(void *state)
{
    struct CourseLineEntry {
        unsigned char type;
        char reserved_before_dist[19];
        int dist;
        char reserved_after_dist[16];
    };
    struct CourseLine {
        int count;
        struct CourseLineEntry entries[1];
    };
    struct CourseLines {
        int reserved_before_lines[2];
        struct CourseLine *lines[6];
    };
    struct CarLineState {
        struct RaceCarData data;
        char reserved_before_track_dist[1540 - sizeof(struct RaceCarData)];
        int track_dist;
        char reserved_before_line_idx[1929 - 1544];
        unsigned char line_idx;
        unsigned char point_idx;
        unsigned char prev_type;
        unsigned char type;
        char reserved_before_prev_val[3];
        int prev_val;
        int val;
    };
    struct CarLineState *car = state;
    struct RaceCarData *data = &car->data;
    struct CourseLine *line = ((struct CourseLines *)g_race_course_lines)->lines[car->line_idx];
    struct CourseLineEntry *entries = line->entries;
    int count = line->count;
    int dist = car->track_dist;
    int i, prev;

    car->point_idx = count;
    for (i = 0; i < count; i++) {
        if (dist < entries[i].dist) {
            car->point_idx = i;
            break;
        }
    }
    prev = car->point_idx + count - 1;
    while (prev >= count)
        prev -= count;
    car->type = entries[prev].type;
    if (car->type == 0)
        car->val = data->top_speed_q12;
    else
        car->val = car_compute_course_line_corner_speed((unsigned int)car, prev);
    car_update_course_line_point_state(car);
}

struct LineCarData {
    char reserved_before_index[29];
    unsigned char index;
    char reserved_before_grip[24];
    short grip;
    char reserved_before_factors[800];
    short factors[100];
    int limit;
    char reserved_after_limit[60];
};
struct BrakeLineState {
    struct LineCarData data;
    struct LineWheel {
        char reserved_before_value[56];
        unsigned short value;
        char reserved_after_value[46];
    } wheels[4];
    int sector;
    int track_dist;
    char reserved_before_x[84];
    int x, y;
    char reserved_before_speed[64];
    int speed;
    char reserved_before_adjustment[194];
    short adjustment;
    char reserved_before_line_idx[29];
    unsigned char line_idx;
    unsigned char point_idx;
    unsigned char prev_type;
    unsigned char type;
    unsigned char flags;
    char reserved_before_prev_val[2];
    int prev_val;
    int val;
};

/* Advances course-line targets and returns a Q12 throttle multiplier. The output distinguishes unrestricted driving, braking approach, and active braking. */
static int race_update_ai_braking_and_throttle_scale(struct BrakeLineState *car, int car_index, int *out)
{
    struct CourseLineEntry {
        int flags;
        int x, y;
        char reserved_before_index[6];
        signed char index;
        char reserved_before_dist;
        int dist;
        int radius;
        int angle;
        int reserved_after_angle[2];
    };
    struct CourseLine {
        int count;
        struct CourseLineEntry entries[1];
    };
    struct CourseLines {
        int reserved_before_lines[2];
        struct CourseLine *lines[6];
    };
    struct LineCarData *data;
    struct CourseLine *line;
    struct CourseLineEntry *entries;
    short *params;
    int count, length;
    int result = 4096;
    int j = 1;

    *out = 0;
    if (car->line_idx == 4)
        return result;
    line = ((struct CourseLines *)g_race_course_lines)->lines[car->line_idx];
    entries = line->entries;
    count = line->count;
    length = *((struct RaceContext *)&g_race_context)[j].course_length;
    data = &car->data;
    /* Retail note: point_idx == count is only wrapped when track_dist < length / 2,
     * leaving entries[count] reachable in the braking lookahead below. */
    if (car->point_idx == count && car->track_dist < length / 2) {
        car->point_idx = 0;
        car_update_course_line_point_state(car);
    } else if (car->point_idx < count && car->track_dist >= entries[car->point_idx].dist) {
        car->point_idx++;
        car_update_course_line_point_state(car);
    }
    params = (short *)&g_race_tire_slip_params[data->index];
    if (car->prev_type == 3 || car->prev_type == 4) {
        goto brake;
    } else if (car->type && car->speed > car->val) {
        int delta = fixed_mul_q12_floor64(car->speed + car->val, car->speed - car->val);
        int grip, limit, braking, distance;

        if (!g_race_tire_wear_enabled || (car->flags & 16)) {
            grip = data->grip >> 1;
        } else {
            int i = 0;
            short sum = 0;
            for (; i < 4; i++)
                sum += car->wheels[i].value;
            grip = (sum * data->grip) >> 15;
        }
        grip = (grip * data->factors[entries[car->point_idx].index]) >> 8;
        limit = data->limit;
        if (limit < grip)
            limit = grip;
        braking = fixed_mul_q12_floor64(delta, ((4096 - gt_sin_tbl[entries[car->point_idx].angle & 0xfff]) * limit) >> 12);
        if (car->adjustment)
            braking += (car->adjustment * (20 << 12)) >> 12;
        distance = race_compute_planar_magnitude(entries[car->point_idx].x - car->x, entries[car->point_idx].y - car->y);
        if (braking < distance) {
            if (params[0] > 4096) {
                int range = fixed_mul_q12_floor64(braking, params[0] - 4096);
                int remaining = distance - braking;
                if (remaining < range + (50 << 12))
                    *out = 1;
                if (remaining < range)
                    result = fixed_div_shift(remaining, range, 0);
            }
        } else {
            if (!car->prev_type)
                car->prev_type = 3;
            else
                car->prev_type = 4;
brake:
            *out = 2;
        }
    }
    if (car->line_idx != 3)
        result = (result * params[19]) >> 12;
    return result;
}

/* Assigns the course line and immediately synchronizes its point and speed targets to the car's track distance. */
void race_set_car_course_line(void *car, int line_index)
{
    *(unsigned char *)(1929 + (char *)car) = line_index;
    race_sync_car_course_line(car);
}

/* Allow a transition to passing line 2 from line 1 or 6 only when the destination exists. */
static int race_select_passing_line_2(int mode)
{
    if ((mode == 1 || mode == 6) && g_race_course_lines[4])
        return 2;
    return -1;
}

/* Allow a transition to passing line 1 from line 2 or 6 only when the destination exists. */
static int race_select_passing_line_1(unsigned int current_line)
{
    if ((current_line == 2 || current_line == 6) && g_race_course_lines[3]) {
        return 1;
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
    if (current_line == 6) {
        return 0xffffffff;
    } else {
        return race_select_available_course_line(6);
    }
}

/* Return pit travel line 3, or -1 if it is unavailable or already selected. */
static int race_select_pit_lane_line(int index)
{
    if (!g_race_course_lines[5]) {
        return -1;
    }
    if (index == 3) {
        return -1;
    }
    return 3;
}

/* Return pit service line 4, or -1 if it is unavailable or already selected. */
static int race_select_pit_service_line(int index)
{
    if (!g_race_course_lines[6]) {
        return -1;
    }
    if (index == 4) {
        return -1;
    }
    return 4;
}

unsigned int race_get_mode_rule_class(void);

extern int g_race_car_count;

/* Applies course-line changes for normal driving (0), pit entry (2), service (3), exit (4), and guided stopping (5). Straight stopping (6) and rest (7) retain the line; unavailable pit lines return failure. */
int race_set_car_driving_mode(unsigned char *car, int mode)
{
    int count = *(unsigned char *)&g_race_car_count;
    int index;

    switch (mode) {
    case 2:
        car[1933] |= 8;
    case 4:
        if (car[1929] != 3) {
            index = race_select_pit_lane_line(car[1929]);
            if (index == -1)
                return 0;
            race_set_car_course_line(car, index);
        }
        break;
    case 3:
        index = race_select_pit_service_line(car[1929]);
        if (index == -1)
            return 0;
        race_set_car_course_line(car, index);
        race_invalidate_car_collision_corners(car[1116], count);
        break;
    case 0:
        car[1928] = 0;
    default:
        if (car[1926] == 2 || car[1926] == 4 || car[1926] == 3) {
    case 5:
            race_set_car_course_line(car, race_select_available_course_line(6));
        } else if (!((signed char *)car)[1117] && !car[1926]) {
            race_sync_car_course_line(car);
        }
        break;
    case 6:
    case 7:
        break;
    }
    car[1926] = mode;
    return 1;
}

/* Mark the car finished without interrupting an active pit sequence. Course flag 0x20 or race settings 3, 7, 8 and 11 select stopping mode 5; otherwise select mode 1. */
void race_apply_post_finish_driving_mode(unsigned char *vehicle)
{
    unsigned char *car;
    unsigned char *settings;

    car = (unsigned char *)vehicle;
    if (car[1788] == 0) {
        car[1788] = 1;
        if ((unsigned int)(car[1926] - 2) < 3)
            return;
    }
    if (((unsigned short *)get_course_entry(*(unsigned char *)&g_race_course_id))[4] & 0x20) {
        race_set_car_driving_mode(car, 5);
    } else {
        settings = &g_race_block_base;
        settings += 0xbf7c;
        switch (settings[10]) {
        case 3:
        case 7:
        case 8:
        case 11:
            race_set_car_driving_mode(car, 5);
            break;
        default:
            race_set_car_driving_mode(car, 1);
            break;
        }
    }
}

/* Test whether tire wear is enabled or the current race uses rule class 2. */
static int race_is_rule_class_2_or_tire_wear_enabled(unsigned int unused)
{
    if (g_race_tire_wear_enabled != 0 || race_get_mode_rule_class() == 2) {
        return 1;
    } else {
        return 0;
    }
}

/* Test whether the lap distance lies strictly between the pit sync boundaries, moving each boundary inward by the requested number of points. */
int race_is_distance_in_pit_lane(int distance, int margin_points)
{
    struct CourseSyncEntry {
        int reserved_before_distance[5];
        int distance;
        int reserved_after_distance[4];
    };
    struct CourseSyncTable {
        int count;
        struct CourseSyncEntry entries[1];
    };
    struct CourseSyncTable *table;
    int count;
    int course_length;
    struct CourseSyncEntry *entries;
    int j = 1;

    table = (struct CourseSyncTable *)g_race_course_lines[6];
    if (table == 0) {
        return 0;
    }
    count = table->count;
    if (count < 6) {
        return 0;
    }
    course_length = *((struct RaceContext *)&g_race_context)[j].course_length;
    entries = table->entries;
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

/* Tracks pit-lane entry, service stop, and exit thresholds against the
 * wrap-around course sync table, resetting tires and motion state on exit. */
void race_update_pit_stop_state(unsigned char *car, int dist, int old)
{
    struct CourseSyncEntry {
        int reserved_before_distance[5];
        int distance;
        int reserved_after_distance[4];
    };
    struct CourseSyncTable {
        int count;
        struct CourseSyncEntry entries[1];
    };
    struct CourseSyncTable *table;
    struct CourseSyncEntry *points;
    int flags, count, length, mark, start, i, service, blocked;
    int j = 1;
    table = (struct CourseSyncTable *)g_race_course_lines[6];
    if (!table)
        return;
    length = *((struct RaceContext *)&g_race_context)[j].course_length;
    count = table->count;
    points = table->entries;
    if (dist < length / 2)
        dist += length;
    if (old < length / 2)
        old += length;
    if (*(unsigned short *)(car + 1934))
        car_set_timed_notice(car, 11, 0);
    flags = car[1933];
    if (flags & 1) {
        if (((char *)car)[1117] != 2 && !car[1926] && (flags & 16) &&
            points[3].distance < dist && dist < points[count-2].distance) {
            mark = points[count-3].distance;
            if (mark < old && dist <= mark) {
                race_set_car_driving_mode(car, 4);
                car_set_timed_notice(car, 12, race_simulation_fps * 2);
            } else if ((*(int *)(car + 1700) > 5690 || *(int *)(car + 1700) < -5690 ||
                        *(int *)(car + 1704) > 5690 || *(int *)(car + 1704) < -5690) && !car[1597]) {
                car_set_timed_notice(car, 2, 0);
            }
        }
        return;
    }
#if GT2_LOCALE_JP
    if (((char *)car)[1117] && !(flags & 8))
        return;
#endif
    service = 0;
    race_is_rule_class_2_or_tire_wear_enabled(flags);
    for (i = 0; i < 4; i++) {
        if (*(int *)(car + i * 104 + 1220) != race_initial_tire_condition)
            service |= 1;
        if (car[i * 104 + 1154])
            service |= 2;
    }
    blocked = race_car_check_finish_condition((RaceCarStateView *)car);
    switch (car[1926]) {
    case 2:
        if (blocked) {
            race_set_car_driving_mode(car, 4);
            car_set_timed_notice(car, 8, race_simulation_fps * 2);
        } else if (!service) {
            race_set_car_driving_mode(car, 4);
            car_set_timed_notice(car, 9, race_simulation_fps * 2);
        } else {
            mark = points[((char *)car)[1714]].distance - 0x190000;
            if (old < mark && dist >= mark) {
                if (*(int *)(car + 1700) > 0x1bc87) {
                    race_set_car_driving_mode(car, 4);
                    car_set_timed_notice(car, 7, race_simulation_fps * 2);
                } else {
                    race_set_car_driving_mode(car, 3);
                }
            } else {
                car_set_timed_notice(car, 10, 0);
                if (!((char *)car)[1117] && !(car[1933] & 16)) {
                    race_set_car_driving_mode(car, 0);
                    car_set_timed_notice(car, 0, 0);
                }
            }
        }
        break;
    case 3:
        if (!*(unsigned short *)(car + 1934)) {
            mark = points[((char *)car)[1714]].distance;
            if (service && old < mark && dist >= mark) {
                race_car_reset_motion_state(car);
                *(unsigned short *)(car + 1934) = race_simulation_fps * 5;
                car_set_timed_notice(car, 11, 0);
            } else if (dist >= mark + 0x8000) {
                race_set_car_driving_mode(car, 4);
                car[1933] &= ~4;
            }
        } else if (*(unsigned short *)(car + 1934) == race_simulation_fps) {
            race_car_reset_tire_state(car);
        }
        break;
    case 4:
        if (!((char *)car)[1117] && !(car[1933] & 16) && dist < length) {
            race_set_car_driving_mode(car, 0);
            car_set_timed_notice(car, 0, 0);
        }
        if (((char *)car)[1117] || car[1788]) {
            mark = points[count-1].distance;
            start = points[count-2].distance;
        } else {
            mark = points[count-2].distance;
            start = points[count-3].distance;
        }
        if (old < mark && dist >= mark) {
            if (!car[1788]) {
                race_set_car_driving_mode(car, 0);
                if (!blocked)
                    car_set_timed_notice(car, 6, race_simulation_fps * 2);
            } else {
                race_apply_post_finish_driving_mode(car);
            }
            car[1933] &= ~8;
        } else if (dist >= start) {
            if (!blocked) {
                if (car[1789])
                    car_set_timed_notice(car, 5, 0);
                else
                    car_set_timed_notice(car, 4, 0);
            }
        } else if (!car[1788]) {
            car_set_timed_notice(car, 10, 0);
        }
        break;
    default:
#if GT2_LOCALE_JP
        if (!((char *)car)[1117]) {
            if (car[1933] & 16)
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
            race_set_car_driving_mode(car, 2);
        else if ((car[1933] & 16) && ((char *)car)[1117]) {
            mark = points[1].distance;
            if (old < mark && dist >= mark)
                race_set_car_driving_mode(car, 2);
        }
#else
        if (!((char *)car)[1117]) {
            if (car[1933] & 16) {
                mark = points[1].distance;
                if (old < mark && dist >= mark)
                    race_set_car_driving_mode(car, 2);
            }
        } else if ((car[1933] & 16) && car[1925] && dist < length) {
            race_set_car_driving_mode(car, 2);
            car[1928] = 4;
        } else if ((car[1933] & 8) && !blocked) {
            mark = points[0].distance;
            if (old < mark && dist >= mark)
                race_set_car_driving_mode(car, 2);
        }
#endif
        break;
    }
}

/* Regulates launch RPM during the countdown while disengaging drive and clearing steering and wheel brakes. */
static void race_ai_update_launch_controls(struct RaceLaunchCarState *state, int car_index, int countdown)
{
    struct RaceLaunchWheelState {
        char reserved_before_brake[0x60];
        short brake;
        char reserved_after_brake[6];
    };
    struct RaceLaunchCarState {
        char reserved_before_rpm_limit[0x108];
        unsigned short rpm_limit;
        char reserved_before_launch_rpm[0x28c];
        unsigned short launch_rpm;
        char reserved_before_wheels[0xc8];
        struct RaceLaunchWheelState wheels[4];
        char reserved_before_engagement[10];
        short engagement;
        short steering_angle;
        char reserved_before_throttle[2];
        short throttle;
        short brake_pressure;
        char reserved_before_rpm[0x98];
        short rpm;
        char reserved_before_throttle_demand[0x5a];
        short throttle_demand;
        char reserved_before_launch_throttle_active[0x5f];
        unsigned char launch_throttle_active;
    };
    unsigned int i;

    ((struct RaceLaunchCarState *)state)->engagement = 0;
    if ((race_simulation_fps * 2) / 5 < countdown) {
        if (((struct RaceLaunchCarState *)state)->launch_throttle_active == 0) {
            if (((struct RaceLaunchCarState *)state)->rpm < (((struct RaceLaunchCarState *)state)->launch_rpm * 2) - ((struct RaceLaunchCarState *)state)->rpm_limit) {
                ((struct RaceLaunchCarState *)state)->launch_throttle_active = 1;
            }
        } else {
            if (((struct RaceLaunchCarState *)state)->rpm >= (((struct RaceLaunchCarState *)state)->rpm_limit + ((struct RaceLaunchCarState *)state)->launch_rpm) >> 1) {
                ((struct RaceLaunchCarState *)state)->launch_throttle_active = 0;
            }
        }
        if (((struct RaceLaunchCarState *)state)->launch_throttle_active != 0) {
            ((struct RaceLaunchCarState *)state)->throttle = 4096;
        } else {
            ((struct RaceLaunchCarState *)state)->throttle = 0;
        }
    } else {
        ((struct RaceLaunchCarState *)state)->throttle = 2560 - (((((struct RaceLaunchCarState *)state)->rpm - ((struct RaceLaunchCarState *)state)->launch_rpm) << 13) / (int)((struct RaceLaunchCarState *)state)->rpm_limit);
        if (((struct RaceLaunchCarState *)state)->throttle > 4096) {
            ((struct RaceLaunchCarState *)state)->throttle = 4096;
        } else if (((struct RaceLaunchCarState *)state)->throttle < 0) {
            ((struct RaceLaunchCarState *)state)->throttle = 0;
        }
    }
    ((struct RaceLaunchCarState *)state)->brake_pressure = 0;
    ((struct RaceLaunchCarState *)state)->throttle_demand = ((struct RaceLaunchCarState *)state)->throttle;
    for (i = 0; i < 4; i++) {
        ((struct RaceLaunchCarState *)state)->wheels[i].brake = 0;
    }
    ((struct RaceLaunchCarState *)state)->steering_angle = 0;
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
static void race_ai_apply_target_speed(unsigned char *car, int target_speed, unsigned int gain)
{
    unsigned int val;
    unsigned int i;

    val = race_ai_compute_speed_error_throttle(*(int *)(1700 + car), target_speed - 2276, 3072, gain);
    *(short *)(car + 1800) = val;
    if (val == 0 && target_speed < *(int *)(car + 1700)) {
        for (i = 0; i < 4; i++) {
            *(short *)(car + i * 104 + 1216) = 4096;
        }
    }
    if (val != 4096 && val != 0) {
        car[1564]++;
    }
}

/* Write the displacement to an interpolated line point, extending the lookahead up to nine times if necessary. Return the final lookahead distance. */
static int race_ai_compute_lookahead_vector(struct CarLookahead *car, int lookahead, int *out_x, int *out_y)
{
    struct CarLookahead {
        char reserved_before_distance[0x604];
        int distance;
        char reserved_before_pos_x[0x54];
        int pos_x;
        int pos_y;
        char reserved_before_line_id[0x125];
        unsigned char line_id;
        unsigned char sub_id;
    };
    int x;
    int y;
    int dy = 0;
    int dx = 0;
    int i = 0;
    int line_id = ((struct CarLookahead *)car)->line_id;
    int sub_id = ((struct CarLookahead *)car)->sub_id;

    for (;;) {
        int target;
        if (i >= 10) {
            break;
        }
        target = ((struct CarLookahead *)car)->distance + lookahead;
        if (line_id != 4) {
            race_interpolate_course_line_position(line_id, sub_id, target, &x, &y);
        } else {
            race_interpolate_pit_line_position(4, sub_id, target, &x, &y);
        }
        dx = x - ((struct CarLookahead *)car)->pos_x;
        dy = y - ((struct CarLookahead *)car)->pos_y;
        if (race_compute_planar_magnitude(dx, dy) >= 20480) {
            break;
        }
        if (i < 9) {
            lookahead += 0x10000;
        }
        i++;
    }
    *(int *)out_x = dx;
    *(int *)out_y = dy;
    return lookahead;
}

/* Advance steering by at most the configured rate times the simulation step, clamping at the target angle. */
static void race_ai_step_steering_toward_target(unsigned int state, int target)
{
    struct {
        char reserved_before_rate[98];
        short rate;
        char reserved_before_value[1448];
        short value;
    } *car = (void *)state;
    int step;

    step = (car->rate * DRIVE_SCRATCH->dt) >> 16;
    if (car->value < target) {
        car->value += step;
        if (car->value > target) {
            car->value = target;
        }
    } else if (car->value > target) {
        car->value -= step;
        if (car->value < target) {
            car->value = target;
        }
    }
}

/* Cut throttle and brake while tracking the requested steering angle. Release the brakes and enter mode 7 once both motion tests indicate rest. */
static void race_ai_brake_to_stop(unsigned char *car, int target_steer)
{
    int x, y, z;
    int a, b;
    int stopped;

    race_ai_step_steering_toward_target((unsigned int)car, target_steer);
    *(short *)(1552 + car) = 0;
    *(short *)(car + 1800) = 0;
    x = *(int *)(car + 1612) / 128;
    y = *(short *)(car + 1618) / 16;
    z = *(short *)(car + 1616) / 16;
    a = race_compute_speed_from_velocity(*(int *)(car + 1576), *(int *)(car + 1580), *(int *)(car + 1584));
    b = race_compute_speed_from_velocity(x, y, z);
    stopped = (a < 284 && b < 34);
    if (stopped) {
        unsigned int i;
        *(short *)(car + 1554) = 0;
        for (i = 0; i < 4; i++) {
            *(short *)(car + i * 104 + 1216) = 0;
        }
        race_set_car_driving_mode(car, 7);
    } else {
        unsigned int j;
        *(short *)(car + 1554) = 4096;
        for (j = 0; j < 4; j++) {
            *(short *)(car + j * 104 + 1216) = 4096;
        }
    }
}

/* Move steering toward center and clear throttle, brake pressure and all four wheel brake commands. */
static void race_ai_release_controls_at_rest(unsigned int car_address)
{
    unsigned int wheel_index;

    race_ai_step_steering_toward_target(car_address, 0);
    *(unsigned short *)(void *)(1552 + car_address) = 0;
    *(unsigned short *)(void *)(car_address + 1554) = 0;
    *(unsigned short *)(void *)(car_address + 1800) = 0;
    wheel_index = 0;
    do {
        *(unsigned short *)(void *)(car_address + 1216) = 0;
        wheel_index += 1;
        car_address += 104;
    } while (wheel_index < 4);
}

/* Computes AI steering, target speed, and left/right overtaking lane changes
 * from Q12 lookahead geometry, tire-slip parameters, and nearby traffic slots. */
static void race_ai_update_driving_controls(struct RaceAiDriverState *state, int car_index)
{
    struct RaceAiDriverState {
        char reserved_before_index[29];
        unsigned char index;
        char reserved_before_limit[66];
        short limit;
        char reserved_before_control[1019];
        signed char control;
        char reserved_before_front[82];
        short front;
        char reserved_before_brake[14];
        short brake;
        char reserved_before_rear[86];
        short rear;
        char reserved_before_dist[234];
        int dist;
        char reserved_before_throttle_out[8];
        short throttle_out, brake_out;
        char reserved_before_gear[4];
        unsigned char gear;
        char reserved_before_vx[15];
        int vx, vy;
        char reserved_before_heading[24];
        short heading;
        char reserved_before_yaw[2];
        int yaw;
        char reserved_before_speed[84];
        int speed;
        char reserved_before_throttle[96];
        short throttle;
        char reserved_before_reduction[96];
        short reduction;
        signed char traffic[5];
        char reserved_before_slow[19];
        unsigned char slow, flags, mode, unused, state, line, point, action,
            preferred;
        char reserved_before_target[3];
        int target, alt;
    } *car = state;
    struct Entry {
        char reserved_before_dist[20];
        int dist;
        char rest[16];
    };
    struct Line {
        int count;
        struct Entry entries[1];
    };
    struct RaceAiDriverState *data = car;
    short *params;
    int block, x, y, scale, dx, dy;
    int direction, drive, stop, excess, steer;
    int distance, angle, absAngle, threshold;
    unsigned i;
    if (car->mode == 6) {
        race_ai_brake_to_stop((void *)car, 0);
        return;
    }
    direction = 0;
    drive = 0;
    stop = 0;
    excess = 0;
    params = (short *)&g_race_tire_slip_params[car->index];
    scale = race_update_ai_braking_and_throttle_scale((void *)car, car_index, &block);
    if (!car->action && (unsigned)g_race_elapsed_time < 9000) {
        steer = 0;
        drive = 1;
    } else {
        dx = -gt_sin_tbl[car->heading & 4095];
        dy = gt_cos_tbl[car->heading & 4095];
        if (car->mode == 3)
            distance = 5 << 16;
        else if (car->mode == 4 && car->slow)
            distance = 20 << 16;
        else if (car->state >= 3)
#if GT2_LOCALE_JP
            distance = 40 << 16;
#else
            distance = car->state == 3 ? 10 << 16 : 40 << 16;
#endif
        else
            distance = race_interpolate_scaled_range_q12(params, car->speed);
        race_ai_compute_lookahead_vector(car, distance, &x, &y);
        angle = angle_delta(rotation_atan2_i32(-x, y), car->heading);
        absAngle = angle < 0 ? -angle : angle;
        switch (car->state) {
        case 3:
            if (absAngle < (GT2_LOCALE_JP ? 455 : 113)) {
                if (car->speed > 34140)
                    car->state = 0;
                else
                    car->state = 4;
            } else if (car->flags & 12)
                car->state = 4;
            break;
        case 4:
#if GT2_LOCALE_JP
            if (absAngle < 455 && car->speed > 34140)
                car->state = 0;
            else if (absAngle >= 683 && (car->flags & 3))
                car->state = 3;
#else
            if (absAngle < 455 && car->speed > 34140)
                car->state = 0;
            else if ((car->flags & 3) && (car->flags == 3 || absAngle >= 683))
                car->state = 3;
#endif
            break;
        default:
            if (absAngle >= 911)
                car->state = 4;
#if GT2_LOCALE_WEST
            else if (car->flags == 3)
                car->state = 3;
#endif
            break;
        }
        if (car->speed > 2276)
            direction = 1;
        else if (car->speed < -2276)
            direction = -1;
#if GT2_LOCALE_JP
        if (car->state != 3 || absAngle < 682) {
            if (car->speed <= -2276)
                stop = 1;
            else
                drive = 1;
        } else if (car->speed > 2276)
            stop = 1;
        else
            drive = -1;
#else
        threshold = 682;
        if (car->state == 3) {
            if (car->speed >= 0)
                threshold = 113;
            else if (car->speed > -34140)
                threshold = 113 - car->speed * 568 / 34140;
        }
#if GT2_VIDEO_PAL
        if (absAngle < threshold || car->state == 4) {
            if (car->speed <= -2276)
                stop = 1;
            else
                drive = 1;
        } else if (car->speed > 2276)
            stop = 1;
        else
            drive = -1;
#else
        if (absAngle < threshold) {
            if (car->speed <= -2276)
                stop = 1;
            else
                drive = 1;
        } else if (car->speed > 2276)
            stop = 1;
        else
            drive = -1;
#endif
#endif
        if (!direction)
            steer = 0;
        else {
            if (drive == 1) {
                int len = ((long long)x * x + (long long)y * y) >> 12;
                int speed = ComputeSquareRoot(((long long)car->vx * car->vx +
                                           (long long)car->vy * car->vy) >>
                                              12,
                                          6);
                int sx, sy, cross, turn, desired, rate;
                if (speed < 5690) {
                    sx = dx;
                    sy = dy;
                } else {
                    int a = rotation_atan2_i32(-car->vx, car->vy);
                    sx = -gt_sin_tbl[a & 4095];
                    sy = gt_cos_tbl[a & 4095];
                }
                cross = (sy * x + -sx * y) / 4096;
                turn = fixed_mul_q12_trunc((long long)speed * cross / len, 1304);
                desired = -turn;
                if (car->speed < 0)
                    desired = turn;
                rate = car->yaw;
                if (rate < 0)
                    rate = -(-rate >> 7);
                else
                    rate >>= 7;
                steer = 0;
                if (desired > 0) {
                    if (desired > rate) {
                        steer = fixed_mul_q12_low32_trunc(desired - rate, params[4]);
                        if (steer > data->limit) {
                            excess = (steer << 12) / data->limit;
                            if (!(((unsigned short *)get_course_entry(
                                      *(unsigned char *)&g_race_course_id))[4] &
                                  4))
                                steer = data->limit;
                        }
                    }
                } else if (desired < 0 && desired < rate) {
                    steer = -(((rate - desired) * params[4]) >> 12);
                    if (steer < -data->limit) {
                        excess = (-steer << 12) / data->limit;
                        if (!(((unsigned short *)get_course_entry(*(unsigned char *)&g_race_course_id))[4] &
                              4))
                            steer = -data->limit;
                    }
                }
                steer += (car->front + car->rear) / 2;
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
    if (car->mode == 5) {
        race_ai_brake_to_stop((void *)car, steer);
        return;
    }
    if (car->control == 2 || car->mode)
        race_ai_step_steering_toward_target((unsigned)car, steer);
    car->throttle = 0;
    for (i = 0; i < 4; i++)
        *(short *)((char *)car + i * 104 + 1216) = 0;
    car->throttle_out = 0;
    car->brake_out = 0;
    if (drive == 1) {
        int change = 0, target, alt, action;
        car->slow = 0;
        if (car->line == 4) {
            alt = target = 22760;
            action = 3;
            car->slow = 1;
        } else if (car->line != 3) {
            change = 1;
            goto normal;
        } else {
            int j = 1;
            int length = *((struct RaceContext *)&g_race_context)[j].course_length;
            struct Line *line = (struct Line *)g_race_course_lines[6];
            struct Entry *entries = line->entries;
            int count = line->count;
            int pos = car->dist;
            if (pos < length / 2)
                pos += length;
            if (pos < entries[1].dist) {
                target = 116076;
                if (car->target < target)
                    target = car->target;
                alt = 116076;
                if (car->alt < alt)
                    alt = car->alt;
                action = car->action;
            } else if (pos < entries[2].dist) {
                alt = target = 89902;
                action = 3;
            } else if (pos < entries[count - 3].dist) {
                alt = target = 89902;
                action = 1;
                car->slow = 1;
            } else {
            normal:
                target = car->target;
                alt = car->alt;
                action = car->action;
            }
        }
        switch (action) {
        case 3:
            race_ai_apply_target_speed((void *)car, alt, -8192);
            break;
        case 4:
            race_ai_apply_target_speed((void *)car, alt, -4096);
            break;
        case 1:
        case 2:
            race_ai_apply_target_speed((void *)car, target, -2048);
            if (!block) {
                if (car->throttle == 4096)
                    block = action == 1 ? 4 : 3;
                else
                    block = 5;
            }
            break;
        case 0:
            car->throttle = 4096;
            break;
        }
        car->throttle = scale * car->throttle >> 12;
        if (car->line != 3) {
            if (block > 0 && (block < 3 || block == 5))
                change = 0;
            if (change) {
                if (car->reduction) {
                    int right = -1, left = -1, line = car->line;
                    if (!car->traffic[1])
                        left = race_select_left_passing_line(line, car->point, car->dist);
                    if (!car->traffic[2])
                        right = race_select_right_passing_line(line, car->point, car->dist);
                    if (car->preferred == 1) {
                        if (left >= 0)
                            race_set_car_course_line(car, left);
                        else
                            goto try_right;
                    } else if (car->preferred == 2 && right >= 0)
                        race_set_car_course_line(car, right);
                    else if (left >= 0 && block != 3)
                        race_set_car_course_line(car, left);
                    else {
                    try_right:
                        if (right >= 0 && block != 4)
                            race_set_car_course_line(car, right);
                        else
                            goto reduce;
                    }
                } else {
                    int next;
                reduce:
                    car->throttle =
                        (4096 - car->reduction) * car->throttle >> 12;
                    if (!(car->traffic[0] + car->traffic[1] + car->traffic[2] +
                          car->traffic[3] + car->traffic[4])) {
                        next = race_select_return_to_default_line(car->line);
                        if (next != -1)
                            race_set_car_course_line(car, next);
                    } else {
                        int a = car->traffic[3], b = car->traffic[4];
                        int both = a && b, either = a || b;
                        if (either && !both) {
                            int line = car->line;
                            if (a && block != 4 &&
                                (next = race_select_right_passing_line(line, car->point,
                                                      car->dist)) != -1)
                                race_set_car_course_line(car, next);
                            else if (b && block != 3 &&
                                     (next = race_select_left_passing_line(line, car->point,
                                                           car->dist)) != -1)
                                race_set_car_course_line(car, next);
                        }
                    }
                }
            }
        } else if ((car->traffic[3] && car->traffic[1]) ||
                   (car->traffic[4] && car->traffic[2]))
            car->throttle /= 2;
        car->throttle_out = car->throttle;
        car->brake_out = car->brake;
        if (car->control == 2 || car->mode)
            DRIVE_SCRATCH->flags[car_index][0] = 0;
    } else {
        unsigned i;
        int brake;
        if (drive == -1) {
            DRIVE_SCRATCH->flags[car_index][0] = 1;
            car->throttle = 4096;
        } else {
            DRIVE_SCRATCH->flags[car_index][0] = 0;
            car->throttle = 0;
        }
        brake = stop << 12;
        for (i = 0; i < 4; i++)
            *(short *)((char *)car + i * 104 + 1216) = brake;
        car->throttle_out = car->throttle;
        car->brake_out = car->brake;
    }
    if (excess && car->gear >= 2) {
        unsigned wheel;
        short brake;
        int factor, delta = excess - 4096;
        factor = 4096 - (params[5] * delta >> 12);
        if (factor < 0)
            factor = 0;
        car->throttle_out = car->throttle = factor * car->throttle >> 12;
        delta = params[6] * delta >> 12;
        brake = car->brake + delta;
        if (brake > 4096)
            brake = 4096;
        for (wheel = 0; wheel < 4; wheel++)
            *(short *)((char *)car + wheel * 104 + 1216) = brake;
        car->brake_out = brake;
    }
}

/* Resets per-car drive flags and dispatches launch, driving, or stopped controls according to engagement, countdowns, and driving mode. */
void race_update_ai_driver_controls(unsigned char *car, int input, int car_index)
{
    signed char *slot = DRIVE_SCRATCH->flags[car_index];

    *(short *)(car + 1556) = 0;
    slot[0] = 0;
    slot[1] = 0;
    if (car[882] == 1) {
        car_update_speed_based_engagement(car);
        if (*(short *)(car + 1546) != 0)
            race_ai_update_driving_controls(car, car_index);
        else if (car[1926] == 7)
            race_ai_release_controls_at_rest((unsigned int)car);
    } else if (car[1816]) {
        race_ai_update_launch_controls(car, car_index, g_race_start_countdown_frames - race_simulation_fps);
    } else if (*(unsigned short *)(car + 1934)) {
        race_ai_update_launch_controls(car, car_index, *(unsigned short *)(car + 1934));
    } else if (car[1926] == 7) {
        *(short *)(car + 1546) = 0;
        race_ai_release_controls_at_rest((unsigned int)car);
    } else {
        if (!car[1561]) {
            *(short *)(car + 1546) = 0;
            if (*(short *)(car + 1708) > *(unsigned short *)(car + 918) * 3 / 4)
                *(short *)(car + 1546) = 4096;
        } else {
            *(short *)(car + 1546) = 4096;
            if (*(short *)(car + 1708) < *(unsigned short *)(car + 266))
                *(short *)(car + 1546) = 0;
        }
        race_ai_update_driving_controls(car, car_index);
    }
}
