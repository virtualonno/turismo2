#include "car_update_time_step_internal.h"

static int s_collision_corner_buffer_index;
static short s_car_pair_hit_times[6][5];
static signed char s_car_pair_hit_corners[6][5];
static signed char s_car_pair_hit_edges[6][5];

const int race_heading_spring_q12_by_mode[2] = { 122880, 409600 };
const int race_heading_damping_q12_by_mode[2] = { 40960, 81920 };

struct RaceCollisionCornerState g_race_car_collision_cache[6][5][4];

/* Reset both corner-history buffers and mark every ordered car pair as having no recorded contact. */
void race_init_car_collision_cache(void)
{
    int buffer_index, car_index, other_slot, k, n;

    buffer_index = 0;
    while (1) {
        if (buffer_index >= 2)
            break;
        car_index = 0;
        while (1) {
            if (car_index >= 6)
                break;
            other_slot = 0;
            while (1) {
                if (other_slot >= 5)
                    break;
                for (n = 0; n < 4; n++)
                    g_race_car_collision_cache[car_index][other_slot][n].code[buffer_index] = CAR_OUTCODE_INVALID;
                for (k = 0; k < 4; k++) {
                    g_race_car_collision_cache[car_index][other_slot][k].x[buffer_index] = 0;
                    g_race_car_collision_cache[car_index][other_slot][k].z[buffer_index] = 0;
                    s_car_pair_hit_times[car_index][other_slot] = 4096;
                    s_car_pair_hit_corners[car_index][other_slot] = -1;
                    s_car_pair_hit_edges[car_index][other_slot] = CAR_COLLISION_EDGE_NONE;
                }
                other_slot++;
            }
            car_index++;
        }
        buffer_index++;
    }
    s_collision_corner_buffer_index = 1;
}

/* Invalidate both corner-history buffers for every ordered vehicle pair involving the specified car. */
void race_invalidate_car_collision_corners(int car, int count)
{
    int buffer_index, other_slot, j, index;

    buffer_index = 0;
    while (1) {
        if (buffer_index >= 2)
            break;
        index = car;
        other_slot = 0;
        while (1) {
            if (other_slot >= count - 1)
                break;
            for (j = 0; j < 4; j++)
                g_race_car_collision_cache[index][other_slot][j].code[buffer_index] = CAR_OUTCODE_INVALID;
            other_slot++;
        }
        index = 0;
        while (1) {
            if (index >= count)
                break;
            if (index != car) {
                int k;
                other_slot = car - (car >= index);
                for (k = 0; k < 4; k++)
                    g_race_car_collision_cache[index][other_slot][k].code[buffer_index] = CAR_OUTCODE_INVALID;
            }
            index++;
        }
        buffer_index++;
    }
}

/* Advance the collision history buffer and classify nearby cars' corners against each eligible car's local bounding rectangle. */
void race_update_car_collision_corners(struct RaceSimulationCarEntry *cars, int count)
{
    int i, j, corner_index, m;
    int pos[3];
    int diff[2];

    s_collision_corner_buffer_index = 1 - s_collision_corner_buffer_index;
    i = 0;
    while (1) {
        struct RaceCarMotion *car_i;
        int buffer_index;

        if (i >= count)
            break;
        buffer_index = s_collision_corner_buffer_index;
        car_i = &cars[i].motion;
        if (car_i->data.car_role == CAR_SLOT_ACTIVE && car_i->course_line_index != CAR_COURSE_LINE_PIT_SERVICE) {
            int angle = (unsigned short)car_i->yaw & 0xfff;
            int sin_val = gt_sin_tbl[angle];
            int cos_val = (gt_sin_tbl + 1024)[angle];
            int other_idx = 0;

            j = 0;
            while (1) {
                if (j >= count)
                    break;
                if (i != j) {
                    struct RaceCarMotion *car_j = &cars[j].motion;

                    if (car_j->data.car_role == CAR_SLOT_ACTIVE && car_j->course_line_index != CAR_COURSE_LINE_PIT_SERVICE) {
                        int dz;

                        for (m = 0; m < 3; m++)
                            pos[m] = car_i->body_pose.pos[m];
                        dz = car_j->body_pose.pos[2] - pos[2];
                        if (((-8192 - dz) ^ (8192 - dz)) <= 0) {
                            corner_index = 0;
                            while (1) {
                                struct RaceCollisionCornerState *corner_state;

                                if (corner_index >= 4)
                                    break;
                                corner_state = &g_race_car_collision_cache[i][other_idx][corner_index];
                                for (m = 0; m < 2; m++)
                                    diff[m] = car_j->world_corners[car_j->corner_buffer_index][corner_index].coords[m] - pos[m];
                                if ((((-65536 - diff[1]) ^ (65535 - diff[1])) > 0) ||
                                    (((-65536 - diff[0]) ^ (65535 - diff[0])) > 0)) {
                                    corner_state->code[buffer_index] = CAR_OUTCODE_INVALID;
                                } else {
                                    long long sum_x, sum_z;
                                    int rx, rz;
                                    int half_width;
                                    int code;
                                    int *out = ((int *)corner_state) + buffer_index;

                                    sum_x = (long long)cos_val * diff[0] + (long long)sin_val * diff[1];
                                    if (sum_x < 0)
                                        sum_x += 4095;
                                    rx = sum_x >> 12;
                                    out[1] = rx;

                                    sum_z = (long long)(-sin_val) * diff[0] + (long long)cos_val * diff[1];
                                    if (sum_z < 0)
                                        sum_z += 4095;
                                    rz = sum_z >> 12;
                                    out[3] = rz;

                                    half_width = car_i->data.body_width / 2;
                                    code = CAR_OUTCODE_INSIDE;
                                    if (rz > car_i->data.front_extent)
                                        code |= CAR_OUTCODE_FRONT;
                                    if (rz < -car_i->data.rear_extent)
                                        code |= CAR_OUTCODE_REAR;
                                    if (rx < -half_width)
                                        code |= CAR_OUTCODE_LEFT;
                                    if (rx > half_width)
                                        code |= CAR_OUTCODE_RIGHT;
                                    corner_state->code[buffer_index] = code;
                                }
                                corner_index++;
                            }
                        }
                    }
                    other_idx++;
                }
                j++;
            }
        }
        i++;
    }
}

static int collision_in_inclusive_range(int low, int value, int high)
{
    if (low <= value && value <= high)
        return 1;
    return 0;
}

static unsigned int collision_find_first_corner_edge_hit(int car, int other, struct RaceCarMotion *car_bounds, int *corner, int *edge)
{
    int cur, prev;
    int earliest_hit_time, hit_corner, hit_edge;
    struct RaceCarData *bounds;
    int i;

    bounds = &car_bounds->data;
    cur = s_collision_corner_buffer_index;
    prev = 1 - cur;
    earliest_hit_time = 4096;
    hit_corner = -1;
    hit_edge = CAR_COLLISION_EDGE_NONE;
    i = 0;
    while (1) {
        struct RaceCollisionCornerState *p;
        int previous_outcode;

        if (i >= 4)
            break;
        p = &g_race_car_collision_cache[car][other][i];
        previous_outcode = p->code[prev];

        if (previous_outcode && previous_outcode != CAR_OUTCODE_INVALID) {
            int current_outcode = p->code[cur];
            if (current_outcode != CAR_OUTCODE_INVALID && !(previous_outcode & current_outcode)) {
                int mask, front, rear, half_width, x, y, nx, ny, crossing_time;
                front = bounds->front_extent;
                rear = bounds->rear_extent;
                half_width = bounds->body_width / 2;
                mask = previous_outcode ^ current_outcode;
                x = p->x[prev];
                y = p->z[prev];
                nx = p->x[cur];
                ny = p->z[cur];
                if (mask & CAR_OUTCODE_FRONT) {
                    crossing_time = fixed_div_shift(front - y, ny - y, 0);
                    if (crossing_time < earliest_hit_time && collision_in_inclusive_range(-half_width, x + fixed_mul_q12_low32_trunc(crossing_time, nx - x), half_width)) {
                        earliest_hit_time = crossing_time;
                        hit_corner = i;
                        hit_edge = CAR_COLLISION_EDGE_FRONT;
                    }
                }
                if (mask & CAR_OUTCODE_REAR) {
                    crossing_time = fixed_div_shift(-rear - y, ny - y, 0);
                    if (crossing_time < earliest_hit_time && collision_in_inclusive_range(-half_width, x + fixed_mul_q12_low32_trunc(crossing_time, nx - x), half_width)) {
                        earliest_hit_time = crossing_time;
                        hit_corner = i;
                        hit_edge = CAR_COLLISION_EDGE_REAR;
                    }
                }
                if (mask & CAR_OUTCODE_LEFT) {
                    crossing_time = fixed_div_shift(-half_width - x, nx - x, 0);
                    if (crossing_time < earliest_hit_time && collision_in_inclusive_range(-rear, y + fixed_mul_q12_low32_trunc(crossing_time, ny - y), front)) {
                        earliest_hit_time = crossing_time;
                        hit_corner = i;
                        hit_edge = CAR_COLLISION_EDGE_LEFT;
                    }
                }
                if (mask & CAR_OUTCODE_RIGHT) {
                    crossing_time = fixed_div_shift(half_width - x, nx - x, 0);
                    if (crossing_time < earliest_hit_time && collision_in_inclusive_range(-rear, y + fixed_mul_q12_low32_trunc(crossing_time, ny - y), front)) {
                        earliest_hit_time = crossing_time;
                        hit_corner = i;
                        hit_edge = CAR_COLLISION_EDGE_RIGHT;
                    }
                }
            }
        }
        i++;
    }
    *corner = hit_corner;
    *edge = hit_edge;
    return earliest_hit_time;
}

/* Cache the first corner-edge contact for each eligible ordered pair, omitting the car itself from its row. */
void race_detect_car_pair_collisions(struct RaceSimulationCarEntry *cars, int count)
{
    int i, j, other_slot, corner, edge;
    struct RaceCarMotion *car_motion, *other_motion;

    i = 0;
    while (1) {
        if (i >= count)
            break;
        car_motion = &cars[i].motion;
        if (car_motion->data.car_role == CAR_SLOT_ACTIVE && car_motion->course_line_index != CAR_COURSE_LINE_PIT_SERVICE) {
            j = 0;
            other_slot = 0;
            while (1) {
                if (j >= count)
                    break;
                if (i != j) {
                    other_motion = &cars[j].motion;
                    if (other_motion->data.car_role == CAR_SLOT_ACTIVE && other_motion->course_line_index != CAR_COURSE_LINE_PIT_SERVICE) {
                        s_car_pair_hit_times[i][other_slot] = collision_find_first_corner_edge_hit(i, other_slot, car_motion, &corner, &edge);
                        s_car_pair_hit_corners[i][other_slot] = corner;
                        s_car_pair_hit_edges[i][other_slot] = edge;
                    }
                    other_slot++;
                }
                j++;
            }
        }
        i++;
    }
}

/* Evaluates pairwise vehicle-to-vehicle contact tests from the pair hit-time
 * matrix and accumulates Q12 linear and yaw collision impulses. */
void race_resolve_car_collision_impulses(struct RaceSimulationCarEntry *cars, int count)
{
    struct RaceCarMotion *a, *b;
    int i, j, k;
    int impulse[4];
    short delta[4], normal[4];
    int da, db;

    for (i = 1;; i++) {
        if (i < count) {
            int row = i * 5, column = (i - 1) * 2;
            for (j = 0;; j++) {
                unsigned int timeA, timeB;
                short remaining_step_fraction, impact_time, yaw_sin, yaw_cos;
                int signedTimeA;
                short *entry;
                unsigned short *other_entry;
                int impact_edge, normal_velocity_a, opposing_normal_velocity_b, speed, hit1, hit2;
                int angle, offset, stride;
                unsigned long sideAddr;
                signed char *sides;
                if (j >= i)
                    break;
                offset = row + j;
                offset <<= 1;
                entry = (short *)((char *)&s_car_pair_hit_times + offset);
                signedTimeA = *entry;
                timeA = (unsigned short)*entry;
                stride = (j * 5) * 2;
                other_entry = (unsigned short *)((char *)&s_car_pair_hit_times + (column + stride));
                timeB = *other_entry;
                if (signedTimeA == 4096 && (short)timeB == 4096)
                    continue;
                if (signedTimeA <= (short)timeB) {
                    impact_time = timeA;
                    a = &cars[i].motion;
                    b = &cars[j].motion;
                    sides = (signed char *)&s_car_pair_hit_edges;
                    sideAddr = j + row;
                    sideAddr = (unsigned long)(sides + sideAddr);
                    impact_edge = *(signed char *)sideAddr;
                } else {
                    impact_time = timeB;
                    a = &cars[j].motion;
                    b = &cars[i].motion;
                    sideAddr = j * 5 - 1;
                    sides = (signed char *)&s_car_pair_hit_edges;
                    offset = i + sideAddr;
                    sideAddr = offset;
                    sideAddr = (unsigned long)(sides + sideAddr);
                    impact_edge = *(signed char *)sideAddr;
                }
                remaining_step_fraction = 4096 - impact_time;
                angle = (unsigned short)a->yaw;
                yaw_sin = gt_sin_tbl[angle & 4095];
                yaw_cos = gt_cos_tbl[angle & 4095];
                switch (impact_edge) {
                case CAR_COLLISION_EDGE_FRONT: normal[0] = -yaw_sin; normal[1] = yaw_cos; break;
                case CAR_COLLISION_EDGE_REAR: normal[0] = yaw_sin; normal[1] = -yaw_cos; break;
                case CAR_COLLISION_EDGE_LEFT: normal[0] = -yaw_cos; normal[1] = -yaw_sin; break;
                case CAR_COLLISION_EDGE_RIGHT: normal[0] = yaw_cos; normal[1] = yaw_sin; break;
                }
                normal[2] = 0;
                normal_velocity_a = opposing_normal_velocity_b = 0;
                for (k = 0; k < 3; k++) {
                    normal_velocity_a += fixed_mul_q12_trunc(normal[k], a->velocity[k]);
                    opposing_normal_velocity_b -= fixed_mul_q12_trunc(normal[k], b->velocity[k]);
                }
                speed = ((long long)normal_velocity_a * a->time_scale_q12 + (long long)opposing_normal_velocity_b * b->time_scale_q12) /
                        (a->time_scale_q12 + b->time_scale_q12);
                for (k = 0; k < 3; k++)
                    impulse[k] = fixed_mul_q12_trunc(normal[k], speed);
                if (speed < 0)
                    speed = -speed;
                speed = speed * 164 >> 12;
                a->impact_strength += speed;
                b->impact_strength += speed;
                a->collision_flags |= CAR_COLLISION_CAR;
                b->collision_flags |= CAR_COLLISION_CAR;
                for (k = 0;; k++) {
                    int v;
                    if (k >= 3) break;
                    v = impulse[k] + fixed_mul_q12_trunc(normal[k], 0);
                    a->velocity[k] -= v;
                    b->velocity[k] += v;
                }
                for (k = 0; k < 3; k++) {
                    delta[k] = fixed_mul_q16_low32_trunc(race_simulation_step_q16, fixed_mul_q12_trunc(remaining_step_fraction, impulse[k]));
                    delta[k] += fixed_mul_q12_trunc_shift(normal[k], 4096, 5);
                }
                for (k = 0;; k++) {
                    if (k < 3) {
                        CONTACT_SCRATCH->delta[0][k] = -delta[k];
                        CONTACT_SCRATCH->delta[1][k] = delta[k];
                    } else {
                        break;
                    }
                }
                CONTACT_SCRATCH->delta[0][3] = 0;
                CONTACT_SCRATCH->delta[1][3] = 0;
                hit1 = race_car_advance_and_test_wall_contact(a, CONTACT_SCRATCH->delta[0], &da, CAR_WALL_CONTACT_IMPULSE);
                hit2 = race_car_advance_and_test_wall_contact(b, CONTACT_SCRATCH->delta[1], &db, CAR_WALL_CONTACT_IMPULSE);
                if (hit1) {
                    if (!hit2) {
                        int scale = da;
                        for (k = 0; k < 3; k++)
                            b->body_pose.pos[k] += fixed_mul_q12_trunc(scale, delta[k]);
                    }
                } else if (hit2) {
                    int scale = db;
                    for (k = 0; k < 3; k++)
                        a->body_pose.pos[k] -= fixed_mul_q12_trunc(scale, delta[k]);
                }
            }
        } else {
            break;
        }
    }
}

/* Recomputes world-space bounding corners for cars flagged with active contact
 * and records updated corner geometry in the double-buffered collision table. */
void race_refresh_impacted_car_corners(struct RaceSimulationCarEntry *cars, int count)
{
    int i, j, corner_index, m;
    int pos[3];
    int diff[2];

    i = 0;
    while (1) {
        struct RaceCarMotion *motion;
        int buffer_index;

        if (i >= count)
            break;
        motion = &cars[i].motion;
        if (motion->collision_flags & CAR_COLLISION_CAR) {
            struct RaceCarMotion *car_i;
            car_compute_world_corners(motion);
            buffer_index = s_collision_corner_buffer_index;
            car_i = motion;
            if (car_i->data.car_role == CAR_SLOT_ACTIVE && car_i->course_line_index != CAR_COURSE_LINE_PIT_SERVICE) {
                int angle = (unsigned short)car_i->yaw & 0xfff;
                int sin_val = gt_sin_tbl[angle];
                int cos_val = gt_cos_tbl[angle];
                int other_idx = 0;

                j = 0;
                while (1) {
                    if (j >= count)
                        break;
                    if (i != j) {
                        struct RaceCarMotion *car_j = &cars[j].motion;

                        if (car_j->data.car_role == CAR_SLOT_ACTIVE && car_j->course_line_index != CAR_COURSE_LINE_PIT_SERVICE) {
                            int dz;

                            for (m = 0; m < 3; m++)
                                pos[m] = car_i->body_pose.pos[m];
                            dz = car_j->body_pose.pos[2] - pos[2];
                            if (((-8192 - dz) ^ (8192 - dz)) <= 0) {
                                corner_index = 0;
                                while (1) {
                                    struct RaceCollisionCornerState *corner_state;

                                    if (corner_index >= 4)
                                        break;
                                    corner_state = &g_race_car_collision_cache[i][other_idx][corner_index];
                                    for (m = 0; m < 2; m++)
                                        diff[m] = car_j->world_corners[car_j->corner_buffer_index][corner_index].coords[m] - pos[m];
                                    if ((((-65536 - diff[1]) ^ (65535 - diff[1])) > 0) ||
                                        (((-65536 - diff[0]) ^ (65535 - diff[0])) > 0)) {
                                        corner_state->code[buffer_index] = CAR_OUTCODE_INVALID;
                                    } else {
                                        long long sum_x, sum_z;
                                        int rx, rz;
                                        int half_width;
                                        int code;

                                        sum_x = (long long)cos_val * diff[0] + (long long)sin_val * diff[1];
                                        {
                                            int *out = ((int *)corner_state) + buffer_index;
                                            if (sum_x < 0)
                                                sum_x += 4095;
                                            rx = out[1] = sum_x >> 12;
                                        }

                                        sum_z = (long long)(-sin_val) * diff[0] + (long long)cos_val * diff[1];
                                        if (sum_z < 0)
                                            sum_z += 4095;
                                        rz = sum_z >> 12;
                                        corner_state->z[buffer_index] = rz;

                                        half_width = car_i->data.body_width / 2;
                                        code = CAR_OUTCODE_INSIDE;
                                        if (rz > car_i->data.front_extent)
                                            code |= CAR_OUTCODE_FRONT;
                                        if (rz < -car_i->data.rear_extent)
                                            code |= CAR_OUTCODE_REAR;
                                        if (rx < -half_width)
                                            code |= CAR_OUTCODE_LEFT;
                                        if (rx > half_width)
                                            code |= CAR_OUTCODE_RIGHT;
                                        corner_state->code[buffer_index] = code;
                                    }
                                    corner_index++;
                                }
                            }
                        }
                        other_idx++;
                    }
                    j++;
                }
            }
        }
        i++;
    }
}

/* Solves pairwise planar penetration depths between non-ghost vehicles and
 * accumulates inverse-mass-weighted Q12 positional separation vectors. */
void race_compute_car_overlap_corrections(struct RaceSimulationCarEntry *cars, int count)
{
    int i, j, k, m, n, corner, l;
    int x[4], z[4], inside[4], normal[2];
    i = 0;
    while (1) {
        if (i >= count)
            break;
        {
            struct RaceCarMotion *car = &cars[i].motion;
            for (m = 1; m >= 0; m--)
                car->overlap_correction[m] = 0;
        }
        i++;
    }
    i = 0;
    while (1) {
        if (i >= count)
            break;
        {
            struct RaceCarMotion *a = &cars[i].motion;
            int front = a->data.front_extent * 15 / 16;
            int rear = a->data.rear_extent * 15 / 16;
            int reduced_half_width = a->data.body_width * 15 / 32;
            int other_slot = 0;
            if (a->data.car_role == CAR_SLOT_ACTIVE && a->course_line_index != CAR_COURSE_LINE_PIT_SERVICE) {
                j = 0;
                while (1) {
                    struct RaceCarMotion *b;
                    int side, has_inside_corner, dx, dz, other_car_lateral_offset, other_car_longitudinal_offset, rx, rz, depth, dir;
                    short s, c;
                    if (j >= count)
                        break;
                    if (i != j) {
                        b = &cars[j].motion;
                        if (b->data.car_role == CAR_SLOT_ACTIVE && b->course_line_index != CAR_COURSE_LINE_PIT_SERVICE) {
                            has_inside_corner = 0;
                            side = s_collision_corner_buffer_index;
                            corner = 0;
                            while (1) {
                                if (corner >= 4)
                                    break;
                                inside[corner] = 0;
                                if (g_race_car_collision_cache[i][other_slot][corner].code[side] != CAR_OUTCODE_INVALID) {
                                    int px = g_race_car_collision_cache[i][other_slot][corner].x[side];
                                    if (px < reduced_half_width && px > -reduced_half_width) {
                                        int pz = g_race_car_collision_cache[i][other_slot][corner].z[side];
                                        if (pz < front && pz > -rear) {
                                            x[corner] = px;
                                            z[corner] = pz;
                                            inside[corner] = has_inside_corner = 1;
                                        }
                                    }
                                }
                                corner++;
                            }
                            if (has_inside_corner) {
                                short *sin_table = gt_sin_tbl;
                                int angle;
                                angle = (unsigned short)a->yaw & 4095;
                                s = sin_table[angle];
                                c = gt_cos_tbl[angle];
                                dx = b->body_pose.pos[0] - a->body_pose.pos[0];
                                dz = b->body_pose.pos[1] - a->body_pose.pos[1];
                                other_car_lateral_offset = fixed_sum_products_q12_trunc64_shift(c, dx, s, dz, 0);
                                other_car_longitudinal_offset = fixed_sum_products_q12_trunc64_shift(-s, dx, c, dz, 0);
                                rx = other_car_lateral_offset;
                                if (rx < 0)
                                    rx = -other_car_lateral_offset;
                                rx = (rx << 12) / reduced_half_width;
                                rz = other_car_longitudinal_offset >= 0 ? (other_car_longitudinal_offset << 12) / front : (-other_car_longitudinal_offset << 12) / rear;
                                depth = 0;
                                dir = CAR_COLLISION_EDGE_NONE;
                                if (rx > rz) {
                                    int *xp;
                                    k = 0;
                                    xp = x;
                                    while (1) {
                                        if (k >= 4)
                                            break;
                                        if (inside[k]) {
                                            int d;
                                            if (other_car_lateral_offset > 0)
                                                d = fixed_div_shift(reduced_half_width - *xp, reduced_half_width * 2, 0);
                                            else
                                                d = fixed_div_shift(reduced_half_width + *xp, reduced_half_width * 2, 0);
                                            if (d > depth) {
                                                depth = d;
                                                dir = other_car_lateral_offset > 0 ? CAR_COLLISION_EDGE_RIGHT : CAR_COLLISION_EDGE_LEFT;
                                            }
                                        }
                                        xp++;
                                        k++;
                                    }
                                } else {
                                    int *zp;
                                    l = 0;
                                    zp = z;
                                    while (1) {
                                        if (l >= 4)
                                            break;
                                        if (inside[l]) {
                                            int d;
                                            if (other_car_longitudinal_offset > 0)
                                                d = fixed_div_shift(front - *zp, front + rear, 0);
                                            else
                                                d = fixed_div_shift(rear + *zp, front + rear, 0);
                                            if (d > depth) {
                                                depth = d;
                                                dir = other_car_longitudinal_offset > 0 ? CAR_COLLISION_EDGE_FRONT : CAR_COLLISION_EDGE_REAR;
                                            }
                                        }
                                        zp++;
                                        l++;
                                    }
                                }
                                if (depth) {
                                    switch (dir) {
                                    case CAR_COLLISION_EDGE_FRONT:
                                        normal[0] = -s;
                                        normal[1] = c;
                                        break;
                                    case CAR_COLLISION_EDGE_REAR:
                                        normal[0] = s;
                                        normal[1] = -c;
                                        break;
                                    case CAR_COLLISION_EDGE_RIGHT:
                                        normal[0] = c;
                                        normal[1] = s;
                                        break;
                                    case CAR_COLLISION_EDGE_LEFT:
                                        normal[0] = -c;
                                        normal[1] = -s;
                                        break;
                                    }
                                    depth += 2048;
                                    if (depth > 4096)
                                        depth = 4096;
                                    depth = fixed_mul_q12_floor64(depth, 0x4c901);
                                    n = 0;
                                    while (1) {
                                        if (n >= 2)
                                            break;
                                        {
                                            int delta;
                                            delta = fixed_mul_q12_trunc(normal[n], depth);
                                            b->overlap_correction[n] += delta;
                                            a->overlap_correction[n] -= delta;
                                        }
                                        n++;
                                    }
                                }
                            }
                        }
                        other_slot++;
                    }
                    j++;
                }
            }
        }
        i++;
    }
}

/* Return class 1 for test mode 3, or class 2 for eligible split-screen mode 0 and event modes 2, 4 and 12. Otherwise return 0. */
unsigned int race_get_mode_rule_class(void)
{
    unsigned int result = RACE_RULE_CLASS_NONE;
    unsigned char mode;

    {
        struct RaceBlock *blocks = (struct RaceBlock *)g_race_block_base;
        int i = 1;
        mode = blocks[i].race_type;
    }
    switch (mode) {
    case RACE_TYPE_LICENSE_TEST:
        result = RACE_RULE_CLASS_LICENSE_TEST;
        break;
    case RACE_TYPE_SPLIT_SCREEN:
        if (!(get_course_entry(*(unsigned char *)&g_race_course_id)[4] & COURSE_FLAG_DIRT)) {
            struct RaceBlock *blocks = (struct RaceBlock *)g_race_block_base;
            int i = 1;
            if (blocks[i].split_screen_rule == 1)
                result = RACE_RULE_CLASS_EVENT_PENALTY;
        }
        break;
    case RACE_TYPE_EVENT_RACE:
    case RACE_TYPE_ARCADE_RACE:
    case RACE_TYPE_DEMO:
        if (!(get_course_entry(*(unsigned char *)&g_race_course_id)[4] & COURSE_FLAG_DIRT)) {
            struct RaceBlock *blocks = (struct RaceBlock *)g_race_block_base;
            int i = 1;
            if (blocks[i].mode_dispatch != 1 && blocks[i].event_rule == 1)
                result = RACE_RULE_CLASS_EVENT_PENALTY;
        }
        break;
    }
    return result;
}

unsigned int car_get_mode_rule_class(struct RaceCarMotion *motion)
{
    if (motion->data.control_mode != CAR_CONTROL_PLAYER)
        return RACE_RULE_CLASS_NONE;
    if (motion->driving_mode != CAR_DRIVING_MODE_NORMAL)
        return RACE_RULE_CLASS_NONE;
    return race_get_mode_rule_class();
}

int car_is_eligible_for_mode_3_or_6(struct RaceCarMotion *motion)
{
    int result = 0;

    if (motion->data.control_mode == CAR_CONTROL_PLAYER && motion->driving_mode == CAR_DRIVING_MODE_NORMAL) {
        struct RaceBlock *blocks = (struct RaceBlock *)g_race_block_base;
        int i = 1;
        unsigned char mode = blocks[i].race_type;

        if (mode == RACE_TYPE_LICENSE_TEST || mode == RACE_TYPE_TIME_TRIAL) {
            if (!(get_course_entry(*(unsigned char *)&g_race_course_id)[4] & COURSE_FLAG_DIRT))
                result = 1;
        }
    }
    return result;
}

/* Return nonzero unless the active race type is 3 or 6. */
int race_is_outside_modes_3_and_6(void)
{
    struct RaceBlock *blocks = (struct RaceBlock *)g_race_block_base;
    int i = 1;
    unsigned char mode = blocks[i].race_type;

    if (mode == RACE_TYPE_TIME_TRIAL)
        return 0;
    return mode != RACE_TYPE_LICENSE_TEST;
}

void car_compute_world_corners(struct RaceCarMotion *car)
{
    int index = car->corner_buffer_index;
    int angle = (unsigned short)car->yaw & 0xfff;
    int yaw_sin = gt_sin_tbl[angle];
    int yaw_cos = gt_cos_tbl[angle];
    int front_offset_x = -fixed_mul_q12_low32_trunc(car->data.front_extent, yaw_sin);
    int front_offset_y = fixed_mul_q12_low32_trunc(car->data.front_extent, yaw_cos);
    int rear_offset_x = -fixed_mul_q12_low32_trunc(car->data.rear_extent, yaw_sin);
    int rear_offset_y = fixed_mul_q12_low32_trunc(car->data.rear_extent, yaw_cos);
    int half_width_x = fixed_mul_q12_low32_trunc_shift(car->data.body_width, yaw_cos, 1);
    int half_width_y = fixed_mul_q12_low32_trunc_shift(car->data.body_width, yaw_sin, 1);

    car->world_corners[index][0].pt.x = car->body_pose.pos[0] - half_width_x + front_offset_x;
    car->world_corners[index][0].pt.z = car->body_pose.pos[1] - half_width_y + front_offset_y;
    car->world_corners[index][1].pt.x = car->body_pose.pos[0] + half_width_x + front_offset_x;
    car->world_corners[index][1].pt.z = car->body_pose.pos[1] + half_width_y + front_offset_y;
    car->world_corners[index][2].pt.x = car->body_pose.pos[0] - half_width_x - rear_offset_x;
    car->world_corners[index][2].pt.z = car->body_pose.pos[1] - half_width_y - rear_offset_y;
    car->world_corners[index][3].pt.x = car->body_pose.pos[0] + half_width_x - rear_offset_x;
    car->world_corners[index][3].pt.z = car->body_pose.pos[1] + half_width_y - rear_offset_y;
}

void car_copy_current_corners_to_previous(struct RaceCarMotion *car)
{
    int src = car->corner_buffer_index;
    int previous_buffer = 1 - src;
    int corner_index;

    for (corner_index = 0; corner_index < 4; corner_index++) {
        car->world_corners[previous_buffer][corner_index].pt.x = car->world_corners[src][corner_index].pt.x;
        car->world_corners[previous_buffer][corner_index].pt.z = car->world_corners[src][corner_index].pt.z;
    }
}

int car_probe_corner_wall_hits(struct RaceCarMotion *car, int *out_hit_time, int *out_hit_corner)
{
    unsigned i;
    int hit_corner_mask, corner_bit, first_hit_corner;
    short first_hit_time;
    int cur = car->corner_buffer_index;
    int prev = 1 - cur;
    i = 0;
    do {
        if (i < 4) {
            struct ContactScratch *scratch = CONTACT_SCRATCH;
            struct WallProbe *p = &scratch->probes[i];
            p->x0 = car->world_corners[prev][i].pt.x << 4;
            p->z0 = car->world_corners[prev][i].pt.z << 4;
            p->y0 = 0;
            p->x1 = car->world_corners[cur][i].pt.x << 4;
            p->z1 = car->world_corners[cur][i].pt.z << 4;
            p->y1 = 0;
            i++;
        } else
            break;
    } while (1);
    race_find_nearest_track_wall_hits((RaceState *)&g_race_context, car->sector, WALL_PROBES);
    hit_corner_mask = 0;
    first_hit_time = 4096;
    first_hit_corner = 0;
    corner_bit = 1;
    i = 0;
    do {
        if (i < 4) {
            short t = WALL_PROBES[i].hit.time;
            if (t != 4096) {
                hit_corner_mask |= corner_bit;
                if (t < first_hit_time) {
                    first_hit_corner = i;
                    first_hit_time = t;
                }
            }
            corner_bit <<= 1;
            i++;
        } else
            break;
    } while (1);
    *out_hit_corner = first_hit_corner;
    *out_hit_time = first_hit_time;
    if (!hit_corner_mask)
        return 0;
    else {
        car->wall_normal[0] = WALL_PROBES[first_hit_corner].hit_normal_x;
        car->wall_normal[1] = WALL_PROBES[first_hit_corner].hit_normal_z;
        return hit_corner_mask;
    }
}

#if GT2_HAS_RACE_TIME_SCALE
#define RACE_TIME_SCALE_UNIT_Q12 g_race_scale_q12
#else
#define RACE_TIME_SCALE_UNIT_Q12 4096
#endif

/* Convert race-option percentages and gap thresholds to fixed-point time scales, or disable gap adjustments. */
void race_configure_gap_time_scaling(int enable)
{
    if (enable) {
        struct RaceOptions *setup = (struct RaceOptions *)&g_race_options;
        int base_scale_percent = setup->base_time_scale_percent;

        g_race_leader_slowdown_start_gap = setup->leader_slowdown_start_gap << 16;
        g_race_leader_slowdown_full_gap = (setup->leader_slowdown_full_gap_tens * 10) << 16;
        g_race_max_leader_slowdown_q12 = (setup->max_leader_slowdown_percent << 12) / 100;
        g_race_catchup_start_gap = setup->catchup_start_gap << 16;
        g_race_catchup_full_gap = (setup->catchup_full_gap_tens * 10) << 16;
        g_race_max_catchup_boost_q12 = (setup->max_catchup_percent << 12) / 100;
        if (base_scale_percent == 0)
            base_scale_percent = 100;
        g_race_base_time_scale_q12 = (base_scale_percent * RACE_TIME_SCALE_UNIT_Q12) / 100;
    } else {
        g_race_leader_slowdown_start_gap = 0;
        g_race_leader_slowdown_full_gap = 0;
        g_race_max_leader_slowdown_q12 = 0;
        g_race_catchup_start_gap = 0;
        g_race_catchup_full_gap = 0;
        g_race_max_catchup_boost_q12 = 0;
        g_race_base_time_scale_q12 = RACE_TIME_SCALE_UNIT_Q12;
    }
}

void car_set_pair_catchup_scale(struct RaceCarMotion *other, struct RaceCarMotion *car, int lap_gap, int distance_gap)
{
    int scale;
    if ((car->flags & CAR_FLAG_OFF_TRACK_SURFACE) || lap_gap < 0)
        scale = 4096;
    else if (lap_gap > 0 || distance_gap >= g_race_catchup_full_gap)
        scale = g_race_max_catchup_boost_q12 + 4096;
    else if (distance_gap > g_race_catchup_start_gap) {
        int fraction = ((long long)(distance_gap - g_race_catchup_start_gap) << 12) / (g_race_catchup_full_gap - g_race_catchup_start_gap);
        scale = ((fraction * g_race_max_catchup_boost_q12) >> 12) + 4096;
    } else
        scale = 4096;
#if GT2_HAS_RACE_TIME_SCALE
    car->time_scale_q12 = (g_race_scale_q12 * scale) >> 12;
#else
    car->time_scale_q12 = scale;
#endif
}

/* Apply catch-up scaling to both cars using opposite signed lap and distance differences when boost is enabled. */
void race_apply_pair_catchup_scales(struct RaceCarMotion *car0, struct RaceCarMotion *car1)
{
    int lap_diff, distance_diff;

    if (g_race_max_catchup_boost_q12 == 0)
        return;
    get_car_progress_difference(car0, car1, &lap_diff, &distance_diff);
    car_set_pair_catchup_scale(car0, car1, lap_diff, distance_diff);
    car_set_pair_catchup_scale(car1, car0, -lap_diff, -distance_diff);
}

void car_set_trailing_time_scale(struct RaceCarMotion *car, int lap_gap, int distance_gap)
{
    int scale;
    if (car->flags & CAR_FLAG_OFF_TRACK_SURFACE)
        scale = 4096;
    else if (lap_gap > 0 || distance_gap >= g_race_catchup_full_gap)
        scale = g_race_max_catchup_boost_q12 + 4096;
    else if (distance_gap > g_race_catchup_start_gap) {
        int fraction = ((long long)(distance_gap - g_race_catchup_start_gap) << 12) / (g_race_catchup_full_gap - g_race_catchup_start_gap);
        scale = ((fraction * g_race_max_catchup_boost_q12) >> 12) + 4096;
    } else
        scale = 4096;
    car->time_scale_q12 = scale;
}

void car_set_leading_time_scale(struct RaceCarMotion *car, int lap_lead, int distance_lead)
{
    int scale;
    if (lap_lead > 0 || distance_lead >= g_race_leader_slowdown_full_gap)
        scale = 4096 - g_race_max_leader_slowdown_q12;
    else if (distance_lead > g_race_leader_slowdown_start_gap) {
        int fraction = ((long long)(distance_lead - g_race_leader_slowdown_start_gap) << 12) / (g_race_leader_slowdown_full_gap - g_race_leader_slowdown_start_gap);
        scale = 4096 - ((fraction * g_race_max_leader_slowdown_q12) >> 12);
    } else
        scale = 4096;
    car->time_scale_q12 = scale;
}

void car_adjust_time_scale_for_gap(struct RaceCarMotion *neighbour, struct RaceCarMotion *car)
{
    int lap_diff, distance_diff;
    int trailing;

    if (car->finished)
        return;

    get_car_progress_difference(neighbour, car, &lap_diff, &distance_diff);
    if (lap_diff > 0)
        trailing = 1;
    else if (lap_diff < 0)
        trailing = 0;
    else
        trailing = distance_diff > 0;
    if (trailing) {
        if (g_race_max_catchup_boost_q12 == 0) {
            car->time_scale_q12 = g_race_base_time_scale_q12;
            return;
        }
        car_set_trailing_time_scale(car, lap_diff, distance_diff);
    } else {
        if (g_race_max_leader_slowdown_q12 == 0) {
            car->time_scale_q12 = g_race_base_time_scale_q12;
            return;
        }
        car_set_leading_time_scale(car, -lap_diff, -distance_diff);
    }
    car->time_scale_q12 = (g_race_base_time_scale_q12 * car->time_scale_q12) >> 12;
}

void car_update_time_step(struct RaceCarMotion *car)
{
    int scale = car->time_scale_q12;
    if (scale == 4096) {
        car->time_step_q16 = race_simulation_step_q16;
        car->inverse_time_step = race_simulation_fps << 12;
    } else {
        car->time_step_q16 = (race_simulation_step_q16 * scale) >> 12;
        car->inverse_time_step = (race_simulation_fps << 24) / car->time_scale_q12;
    }
}

int g_race_max_leader_slowdown_q12 = 409;
int g_race_leader_slowdown_start_gap = 655360;
int g_race_leader_slowdown_full_gap = 3276800;
int g_race_max_catchup_boost_q12 = 409;
int g_race_catchup_start_gap = 3276800;
int g_race_catchup_full_gap = 6553600;
int g_race_base_time_scale_q12 = 4096;
