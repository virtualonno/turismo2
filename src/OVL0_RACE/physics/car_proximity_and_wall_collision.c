/*
 * Car-to-car proximity, slipstream wake accumulation, wall collision detection,
 * and impulse staging for the active race grid (uses PSX scratchpad 0x1F800000).
 */
#include "psx_scratchpad.h"
#include "../ovl0_sim_internal.h"
#include "race/race_context.h"

static void race_car_reset_proximity_state(struct RaceCarMotion *car)
{
    int i = 7;
    struct RaceCarMotion *slot = (struct RaceCarMotion *)((unsigned char *)car + i);

    car->slipstream_rate = 0;
    car->ai_throttle_reduction = 0;
    for (; i >= 0; i--) {
        slot->ai_traffic_zones[0] = 0;
        slot = (struct RaceCarMotion *)((unsigned char *)slot - 1);
    }
}

/* Classify another car's longitudinal and lateral displacement into a primary proximity zone and, where applicable, a neighboring zone. */
static void race_car_mark_proximity_zones(struct RaceCarMotion *car, int x, int y, int front, int rear, int width)
{
    if (x > front) {
        if (y < -width / 2) {
            car->ai_traffic_zones[1] = 2;
        } else if (y > width / 2) {
            car->ai_traffic_zones[2] = 2;
        } else {
            car->ai_traffic_zones[0] = 2;
            if (y > 0) {
                car->ai_traffic_zones[2] = 1;
            } else {
                car->ai_traffic_zones[1] = 1;
            }
        }
    } else if (x < -rear) {
        if (y < -width / 2) {
            car->ai_traffic_zones[5] = 2;
        } else if (y > width / 2) {
            car->ai_traffic_zones[6] = 2;
        } else {
            car->ai_traffic_zones[7] = 2;
            if (y > 0) {
                car->ai_traffic_zones[6] = 1;
            } else {
                car->ai_traffic_zones[5] = 1;
            }
        }
    } else {
        if (y < 0) {
            car->ai_traffic_zones[3] = 2;
            if (x > 0) {
                car->ai_traffic_zones[1] = 1;
            } else {
                car->ai_traffic_zones[5] = 1;
            }
        } else {
            car->ai_traffic_zones[4] = 2;
            if (x > 0) {
                car->ai_traffic_zones[2] = 1;
            } else {
                car->ai_traffic_zones[6] = 1;
            }
        }
    }
}

/* Filter incompatible or distant pairs, then update each car's proximity zones, closing danger and slipstream contribution. */
static int race_update_car_pair_proximity(struct RaceCarMotion *car1, struct RaceCarMotion *car2)
{
    struct RaceCarData *dim1 = &car1->data;
    struct RaceCarData *dim2 = &car2->data;
    int dp[3];
    int dv[3];
    int fwd1, lat1, fwd2, lat2;
    int front1, rear1, width1;
    int front2, rear2, width2;
    int h1, h2;
    int dist;

    if (car1->data.car_role != CAR_SLOT_ACTIVE || car2->data.car_role != CAR_SLOT_ACTIVE) {
        return 0;
    }
    if (car1->course_line_index == CAR_COURSE_LINE_PIT_SERVICE || car2->course_line_index == CAR_COURSE_LINE_PIT_SERVICE) {
        return 0;
    }
    if ((car1->flags & CAR_FLAG_OFF_TRACK_SURFACE) != (car2->flags & CAR_FLAG_OFF_TRACK_SURFACE)) {
        return 0;
    }

    dist = race_compute_speed_from_velocity(car1->body_pose.pos[0] - car2->body_pose.pos[0],
                         car1->body_pose.pos[1] - car2->body_pose.pos[1],
                         car1->body_pose.pos[2] - car2->body_pose.pos[2]);
    if (dist > 0x64000) {
        return 0;
    }

    h1 = car1->data.body_height;
    h2 = car2->data.body_height;
    {
        int i;
        for (i = 0; i < 3; i++) {
            dp[i] = car2->body_pose.pos[i] - car1->body_pose.pos[i];
        }
    }
    if (dp[2] < -(h2 + 0x5000) || dp[2] > h1 + 0x5000) {
        return 0;
    }

    fwd1 = lat1 = fwd2 = lat2 = 0;
    {
        int i;
        for (i = 0; i < 3; i++) {
            fwd1 += fixed_mul_q12_low32_trunc(car1->body_pose.axes[0][i], dp[i]);
            lat1 += fixed_mul_q12_low32_trunc(car1->body_pose.axes[1][i], dp[i]);
            fwd2 -= fixed_mul_q12_low32_trunc(car2->body_pose.axes[0][i], dp[i]);
            lat2 -= fixed_mul_q12_low32_trunc(car2->body_pose.axes[1][i], dp[i]);
        }
    }

    front1 = dim1->front_extent;
    rear1 = dim1->rear_extent;
    width1 = dim1->body_width;
    front2 = dim2->front_extent;
    rear2 = dim2->rear_extent;
    width2 = dim2->body_width;

    if (dist <= 0x14000) {
        int front_span = front1 + rear2;
        int rear_span = rear1 + front2;
        int total_width = width1 + width2;

        race_car_mark_proximity_zones(car1, fwd1, lat1, front_span, rear_span, total_width);
        race_car_mark_proximity_zones(car2, fwd2, lat2, rear_span, front_span, total_width);

        {
            int i;
            for (i = 0; ; i++) {
                int car1_velocity_component, car2_velocity_component;
                if (i >= 3)
                    break;
                car1_velocity_component = car1->velocity[i];
                car2_velocity_component = car2->velocity[i];
                dv[i] = car2_velocity_component - car1_velocity_component;
            }
        }

        if (car1->data.control_mode != CAR_CONTROL_PLAYER || car1->driving_mode != CAR_DRIVING_MODE_NORMAL) {
            int gap = fwd1 - rear2 - front1;
            if (gap > 0) {
                int w = width1 + width2;
                if (-w < lat1 && lat1 < w) {
                    int rel_v = 0;
                    int i;
                    for (i = 0; i < 3; i++) {
                        rel_v += fixed_mul_q12_trunc(car1->body_pose.axes[0][i], dv[i]);
                    }
                    if (rel_v < -40968) {
                        car1->ai_throttle_reduction = 4096;
                    } else if (rel_v < -1138) {
                        if ((gap << 12) / -rel_v < 12288) {
                            car1->ai_throttle_reduction = 2048;
                        }
                    }
                    if (car1->ai_throttle_reduction == 0 && gap < 8192) {
                        car1->ai_throttle_reduction = 1024;
                    }
                }
            }
        }

        if (car2->data.control_mode != CAR_CONTROL_PLAYER || car2->driving_mode != CAR_DRIVING_MODE_NORMAL) {
            int gap = fwd2 - rear1 - front2;
            if (gap > 0) {
                int w = width1 + width2;
                if (-w < lat2 && lat2 < w) {
                    int rel_v = 0;
                    int i;
                    for (i = 0; i < 3; i++) {
                        rel_v -= fixed_mul_q12_trunc(car2->body_pose.axes[0][i], dv[i]);
                    }
                    if (rel_v < -40968) {
                        car2->ai_throttle_reduction = 4096;
                    } else if (rel_v < -1138) {
                        if (-((gap << 12) / rel_v) < 12288) {
                            car2->ai_throttle_reduction = 2048;
                        }
                    }
                    if (car2->ai_throttle_reduction == 0 && gap < 8192) {
                        car2->ai_throttle_reduction = 1024;
                    }
                }
            }
        }
    }

    /* Slipstream wake (113800 = 100 km/h in Q12 m/s, 1.0 s wake length).
     * Retail checks only the lead car's speed and relative wake cone, not the
     * trailing car's heading, and sums multiple lead cars additively up to Q12 1.0. */
    if (car1->slipstream_rate != 4096) {
        int speed = car2->longitudinal_velocity;
        if (speed > 113800 && fwd2 < 0 && fwd2 > -speed && lat2 > -width2 && lat2 < width2) {
            car1->slipstream_rate += ((long long)(speed + fwd2) << 12) / speed;
            if (car1->slipstream_rate > 4096) {
                car1->slipstream_rate = 4096;
            }
        }
    }

    if (car2->slipstream_rate != 4096) {
        int speed = car1->longitudinal_velocity;
        if (speed > 113800 && fwd1 < 0 && fwd1 > -speed && lat1 > -width1 && lat1 < width1) {
            car2->slipstream_rate += ((long long)(speed + fwd1) << 12) / speed;
            if (car2->slipstream_rate > 4096) {
                car2->slipstream_rate = 4096;
            }
        }
    }

    return 0;
}

/* Project the contacted corner's displacement onto the wall tangent and clamp the signed slide speed after applying the low-speed cutoff. */
static void car_update_wall_slide_speed(struct RaceCarMotion *car)
{
    int ny = car->wall_normal[1];
    int buf = car->corner_buffer_index;
    int prev = 1 - buf;
    int corner = car->car_contact_state;
    int nx = car->wall_normal[0];
    int dx = car->world_corners[buf][corner].pt.x - car->world_corners[prev][corner].pt.x;
    int dz = car->world_corners[buf][corner].pt.z - car->world_corners[prev][corner].pt.z;

    if (fixed_sum_products_q12_trunc64_shift(-ny, dx, nx, dz, 0) <= 0) {
        int v = fixed_sum_products_q12_trunc64_shift(nx, dx, ny, dz, 0);
        int prod = v * race_simulation_fps;
        int thresh = 4096 / race_simulation_fps;
        int val = prod / 2048;

        if (val > 64) {
            val = 64;
        } else if (val < -64) {
            val = -64;
        }

        if (v > thresh || v < -thresh) {
            car->wall_contact_state = val;
        } else {
            car->wall_contact_state = 0;
        }
    }
}

/* Advance position and yaw, then rewind to wall contact and return the unused Q12 motion fraction through the output pointer. */
unsigned int race_car_advance_and_test_wall_contact(struct RaceCarMotion *car, int *delta, int *remaining_fraction_q12_out, int contact_mode)
{
    int i;
    int t;
    int corner_idx = 0;
    int hit;

    for (i = 0; i < 3; i++) {
        car->body_pose.pos[i] += delta[i];
    }

    car->yaw += delta[3];
    if (car->yaw >= 4096) {
        car->yaw -= 4096;
    }
    if (car->yaw <= -4096) {
        car->yaw += 4096;
    }

    if (contact_mode != CAR_WALL_CONTACT_RETEST) {
        car->corner_buffer_index = 1 - car->corner_buffer_index;
    }

    car_compute_world_corners(car);
    *remaining_fraction_q12_out = 0;

    if (g_race_start_countdown_frames != 0) {
        return 0;
    }

    hit = car_probe_corner_wall_hits(car, &t, &corner_idx);
    if (hit == 0) {
        return 0;
    }

    car->car_contact_state = corner_idx;
    switch (contact_mode) {
    case CAR_WALL_CONTACT_STEP:
        car->wall_contact_state = 0;
    case CAR_WALL_CONTACT_RETEST:
    case CAR_WALL_CONTACT_IMPULSE:
        car_update_wall_slide_speed(car);
        break;
    }

    t = 4096 - t;
    *remaining_fraction_q12_out = t;

    for (i = 0; i < 3; i++) {
        car->body_pose.pos[i] -= fixed_mul_q12_low32_trunc(delta[i], t);
    }

    car->yaw -= fixed_mul_q12_low32_trunc(delta[3], t);
    if (car->yaw >= 4096) {
        car->yaw -= 4096;
    }
    if (car->yaw <= -4096) {
        car->yaw += 4096;
    }

    car->body_pose.pos[0] -= car->wall_normal[1] >> 4;
    car->body_pose.pos[1] += car->wall_normal[0] >> 4;

    if (contact_mode != CAR_WALL_CONTACT_STEP) {
        car_compute_world_corners(car);
    }

    return hit;
}

/* Project velocity along the wall, apply course-dependent impact attenuation and retry the unused motion fraction unless only projection was requested. */
static unsigned int car_resolve_wall_impact(struct RaceCarMotion *car, int *delta, int remaining_fraction_q12, int mode)
{
    struct RaceContext *game;
    struct RaceContextPayload *course;
    struct FeedbackTable *params;
    int dot;
    int x = car->velocity[0];
    int y = car->velocity[1];
    int nx = car->wall_normal[0];
    int ny = car->wall_normal[1];
    int speed, factor, percent, threshold, impact, scale, i;
    unsigned char limit;
    int result;

    dot = fixed_sum_products_q12_trunc64_shift(x, nx, y, ny, 0);
    car->velocity[0] = fixed_mul_q12_trunc(nx, dot);
    car->velocity[1] = fixed_mul_q12_trunc(ny, dot);
    speed = race_compute_planar_magnitude(x, y);
    if (car->velocity[2] > 4096 && speed > 0) {
        factor = fixed_div_shift(dot, speed, 0);
        car->velocity[2] = fixed_mul_q12_trunc(car->velocity[2], factor);
    }
    if (mode == 1)
        return 1;

    dot = race_compute_planar_magnitude(x - car->velocity[0], y - car->velocity[1]);
    game = (struct RaceContext *)&g_race_context;
    course = &game->payload;
    car->impact_strength = 0;
    factor = 41;
    if (get_course_entry(course->id)[4] & COURSE_FLAG_DIRT)
        factor = 27;
    if (speed > 2276)
        car->impact_strength = (dot * factor) >> 12;

    DRIVE_SCRATCH->dt = car->time_step_q16;
    params = &g_race_feedback_table;
    limit = params->limit;
    percent = params->percent;
    if (get_course_entry(course->id)[4] & COURSE_FLAG_DIRT) {
        limit = params->alt_limit;
        percent = params->alt_percent;
    }
    threshold = limit * 1138;
    impact = 4096;
    if (dot <= threshold)
        impact = fixed_div_shift(dot, threshold, 0);
    if (car->contact_timer < impact) {
        car->contact_timer = impact;
        scale = 4096 - impact * (100 - percent) / 100;
        for (i = 0; i < 3; i++)
            car->velocity[i] = fixed_mul_q12_trunc(scale, car->velocity[i]);
    }
    car_compute_scaled_motion_delta(car, delta, remaining_fraction_q12);
    return race_car_advance_and_test_wall_contact(car, delta, &result, CAR_WALL_CONTACT_RETEST);
}

/* Advance each car using its scratchpad motion delta, resolve wall contacts and apply corner damage when the mode permits it. */
static void race_update_car_wall_collisions(struct RaceSimulationCarEntry *cars, int count)
{
    int i;
    int remaining_fraction_q12;

    for (i = 0; ; i++) {
        struct ContactScratch *scratch = CONTACT_SCRATCH;
        struct RaceCarMotion *m;
        int *s;
        unsigned char res;

        if (i >= count)
            break;
        m = &cars[i].motion;
        s = scratch->delta[i];
        res = race_car_advance_and_test_wall_contact(m, s, &remaining_fraction_q12, CAR_WALL_CONTACT_STEP);
        m->ai_recovery_flags = res;
        if (res == 0) {
            m->contact_timer -= fixed_mul_q16_low32_trunc(race_simulation_step_q16, 1365);
            if (m->contact_timer < 0)
                m->contact_timer = 0;
            m->impact_strength = 0;
        } else {
            m->collision_flags |= CAR_COLLISION_WALL;
            car_resolve_wall_impact(m, s, remaining_fraction_q12, 0);
            if (car_get_mode_rule_class(m) == RACE_RULE_CLASS_EVENT_PENALTY) {
                int diff = m->impact_strength;
                diff -= 341;
                if (diff >= 0) {
                    int idx = m->car_contact_state;
                    diff = (diff >> 3) + m->wheels[idx].toe_correction;
                    if (diff > 255)
                        diff = 255;
                    m->wheels[idx].toe_correction = diff;
                }
            }
        }
    }
}

/* Reset per-frame collision state, resolve wall and car contacts, update pair proximity and refresh impact-triggered state. */
void race_update_car_collisions(struct RaceSimulationCarEntry *grid, int count)
{
    int i;

    for (i = 0; ; i++) {
        struct RaceCarMotion *body;
        if (i >= count)
            break;
        body = &grid[i].motion;
        body->collision_flags = 0;
        race_car_reset_proximity_state(body);
    }
    race_update_car_wall_collisions(grid, count);
    race_update_car_collision_corners(grid, count);
    race_detect_car_pair_collisions(grid, count);
    race_resolve_car_collision_impulses(grid, count);
    race_refresh_impacted_car_corners(grid, count);
    race_compute_car_overlap_corrections(grid, count);

    for (i = 0; ; i++) {
        int j;
        if (i >= count)
            break;
        for (j = i + 1; j < count; j++)
            race_update_car_pair_proximity(&grid[i].motion, &grid[j].motion);
    }
    for (i = 0; ; i++) {
        struct RaceCarMotion *body;
        if (i >= count)
            break;
        body = &grid[i].motion;
        if (body->impact_strength) {
            if (body->impact_strength > 4096)
                body->impact_strength = 4096;
            if (car_get_mode_rule_class(body) == RACE_RULE_CLASS_LICENSE_TEST && !body->penalty_flags && body->impact_strength > 682) {
                race_set_timed_car_state(body->data.car_index, 1);
                body->penalty_flags = CAR_PENALTY_HARD_IMPACT;
            }
            if (body->impact_timer < race_simulation_fps * 3 / 5)
                body->impact_timer = race_simulation_fps;
        }
    }
}
