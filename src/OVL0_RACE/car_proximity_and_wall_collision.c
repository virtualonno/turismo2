/*
 * Car-to-car proximity, slipstream wake accumulation, wall collision detection,
 * and impulse staging for the active race grid (uses PSX scratchpad 0x1F800000).
 */
#include "psx_scratchpad.h"
#include "ovl0_sim_internal.h"

static void race_car_reset_proximity_state(unsigned int arg1)
{
    int i = 7;
    unsigned char *slot = (unsigned char *)arg1 + i;

    *(unsigned short *)(void *)(1908 + arg1) = 0;
    *(unsigned short *)(void *)(arg1 + 1898) = 0;
    for (; i >= 0; i--) {
        slot[1900] = 0;
        slot--;
    }
}

static void race_car_mark_proximity_zones(void *arg1, int x, int y, int front, int rear, int width)
{
    struct CarProxZone {
        char pad[1900];
        unsigned char prox[8];
    };
    struct CarProxZone *car = (struct CarProxZone *)arg1;

    if (x > front) {
        if (y < -width / 2) {
            car->prox[1] = 2;
        } else if (y > width / 2) {
            car->prox[2] = 2;
        } else {
            car->prox[0] = 2;
            if (y > 0) {
                car->prox[2] = 1;
            } else {
                car->prox[1] = 1;
            }
        }
    } else if (x < -rear) {
        if (y < -width / 2) {
            car->prox[5] = 2;
        } else if (y > width / 2) {
            car->prox[6] = 2;
        } else {
            car->prox[7] = 2;
            if (y > 0) {
                car->prox[6] = 1;
            } else {
                car->prox[5] = 1;
            }
        }
    } else {
        if (y < 0) {
            car->prox[3] = 2;
            if (x > 0) {
                car->prox[1] = 1;
            } else {
                car->prox[5] = 1;
            }
        } else {
            car->prox[4] = 2;
            if (x > 0) {
                car->prox[2] = 1;
            } else {
                car->prox[6] = 1;
            }
        }
    }
}


struct RaceCarDimensions {
    int front;
    int rear;
    short half_width;
    short height;
};
struct RaceCarProximity {
    struct RaceCarDimensions dim;
    char pad0c[0x45d - 0x0c];
    signed char flag_45d;
    unsigned char flag_45e;
    char pad45f[0x628 - 0x45f];
    int vel[3];
    char pad634[0x65c - 0x634];
    int pos[3];
    short forward[3];
    short pad66e;
    short right[3];
    char pad676[0x6a4 - 0x676];
    int speed;
    char pad6a8[0x76a - 0x6a8];
    short danger;
    unsigned char prox[8];
    short slipstream;
    char pad776[0x786 - 0x776];
    unsigned char driving_mode;
    char pad787[2];
    unsigned char field_789;
    char pad78a[3];
    unsigned char track_flags;
};

static int race_update_car_pair_proximity(struct RaceCarProximity *car1, struct RaceCarProximity *car2)
{
    struct RaceCarDimensions *dim1 = &car1->dim;
    struct RaceCarDimensions *dim2 = &car2->dim;
    int dp[3];
    int dv[3];
    int fwd1, lat1, fwd2, lat2;
    int front1, rear1, width1;
    int front2, rear2, width2;
    int h1, h2;
    int dist;

    if (car1->flag_45e != 0 || car2->flag_45e != 0) {
        return 0;
    }
    if (car1->field_789 == 4 || car2->field_789 == 4) {
        return 0;
    }
    if ((car1->track_flags & 0x10) != (car2->track_flags & 0x10)) {
        return 0;
    }

    dist = race_compute_speed_from_velocity(car1->pos[0] - car2->pos[0],
                         car1->pos[1] - car2->pos[1],
                         car1->pos[2] - car2->pos[2]);
    if (dist > 0x64000) {
        return 0;
    }

    h1 = car1->dim.height;
    h2 = car2->dim.height;
    {
        int i;
        for (i = 0; i < 3; i++) {
            dp[i] = car2->pos[i] - car1->pos[i];
        }
    }
    if (dp[2] < -(h2 + 0x5000) || dp[2] > h1 + 0x5000) {
        return 0;
    }

    fwd1 = lat1 = fwd2 = lat2 = 0;
    {
        int i;
        for (i = 0; i < 3; i++) {
            fwd1 += fixed_mul_q12_low32_trunc(car1->forward[i], dp[i]);
            lat1 += fixed_mul_q12_low32_trunc(car1->right[i], dp[i]);
            fwd2 -= fixed_mul_q12_low32_trunc(car2->forward[i], dp[i]);
            lat2 -= fixed_mul_q12_low32_trunc(car2->right[i], dp[i]);
        }
    }

    front1 = dim1->front;
    rear1 = dim1->rear;
    width1 = dim1->half_width;
    front2 = dim2->front;
    rear2 = dim2->rear;
    width2 = dim2->half_width;

    if (dist <= 0x14000) {
        int front_span = front1 + rear2;
        int rear_span = rear1 + front2;
        int total_width = width1 + width2;

        race_car_mark_proximity_zones(car1, fwd1, lat1, front_span, rear_span, total_width);
        race_car_mark_proximity_zones(car2, fwd2, lat2, rear_span, front_span, total_width);

        {
            int i;
            for (i = 0; ; i++) {
                int car1_velocity_component, v2;
                if (i >= 3)
                    break;
                car1_velocity_component = car1->vel[i];
                v2 = car2->vel[i];
                dv[i] = v2 - car1_velocity_component;
            }
        }

        if (car1->flag_45d != 0 || car1->driving_mode != 0) {
            int gap = fwd1 - rear2 - front1;
            if (gap > 0) {
                int w = width1 + width2;
                if (-w < lat1 && lat1 < w) {
                    int rel_v = 0;
                    int i;
                    for (i = 0; i < 3; i++) {
                        rel_v += fixed_mul_q12_trunc(car1->forward[i], dv[i]);
                    }
                    if (rel_v < -40968) {
                        car1->danger = 4096;
                    } else if (rel_v < -1138) {
                        if ((gap << 12) / -rel_v < 12288) {
                            car1->danger = 2048;
                        }
                    }
                    if (car1->danger == 0 && gap < 8192) {
                        car1->danger = 1024;
                    }
                }
            }
        }

        if (car2->flag_45d != 0 || car2->driving_mode != 0) {
            int gap = fwd2 - rear1 - front2;
            if (gap > 0) {
                int w = width1 + width2;
                if (-w < lat2 && lat2 < w) {
                    int rel_v = 0;
                    int i;
                    for (i = 0; i < 3; i++) {
                        rel_v -= fixed_mul_q12_trunc(car2->forward[i], dv[i]);
                    }
                    if (rel_v < -40968) {
                        car2->danger = 4096;
                    } else if (rel_v < -1138) {
                        if (-((gap << 12) / rel_v) < 12288) {
                            car2->danger = 2048;
                        }
                    }
                    if (car2->danger == 0 && gap < 8192) {
                        car2->danger = 1024;
                    }
                }
            }
        }
    }

    /* Slipstream wake (113800 = 100 km/h in Q12 m/s, 1.0 s wake length).
     * Retail checks only the lead car's speed and relative wake cone, not the
     * trailing car's heading, and sums multiple lead cars additively up to Q12 1.0. */
    if (car1->slipstream != 4096) {
        int speed = car2->speed;
        if (speed > 113800 && fwd2 < 0 && fwd2 > -speed && lat2 > -width2 && lat2 < width2) {
            car1->slipstream += ((long long)(speed + fwd2) << 12) / speed;
            if (car1->slipstream > 4096) {
                car1->slipstream = 4096;
            }
        }
    }

    if (car2->slipstream != 4096) {
        int speed = car1->speed;
        if (speed > 113800 && fwd1 < 0 && fwd1 > -speed && lat1 > -width1 && lat1 < width1) {
            car2->slipstream += ((long long)(speed + fwd1) << 12) / speed;
            if (car2->slipstream > 4096) {
                car2->slipstream = 4096;
            }
        }
    }

    return 0;
}

static void car_update_wall_slide_speed(void *arg1)
{
    struct CarWall {
        char pad0[0x63e];
        signed char f63e;
        unsigned char f63f;
        char pad640[0x14];
        short f654;
        short f656;
        char pad658[0x5b];
        unsigned char f6b3;
        struct {
            int x;
            int z;
        } corners[2][4];
    };
    int ny = ((struct CarWall *)arg1)->f656;
    int buf = ((struct CarWall *)arg1)->f6b3;
    int prev = 1 - buf;
    int corner = ((struct CarWall *)arg1)->f63f;
    int nx = ((struct CarWall *)arg1)->f654;
    int dx = ((struct CarWall *)arg1)->corners[buf][corner].x - ((struct CarWall *)arg1)->corners[prev][corner].x;
    int dz = ((struct CarWall *)arg1)->corners[buf][corner].z - ((struct CarWall *)arg1)->corners[prev][corner].z;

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
            ((struct CarWall *)arg1)->f63e = val;
        } else {
            ((struct CarWall *)arg1)->f63e = 0;
        }
    }
}


unsigned int race_car_test_contact(unsigned int arg1, unsigned int arg2, void *arg3, int arg4)
{
    struct CarAdvance {
        char pad0[0x63e];
        signed char f63e;
        unsigned char f63f;
        char pad640[0x8];
        short yaw;
        char pad64a[0xa];
        short f654;
        short f656;
        char pad658[0x4];
        int pos[3];
        char pad668[0x4b];
        unsigned char f6b3;
    };
    struct CarDelta {
        int pos[3];
        int yaw;
    };
    int i;
    int t;
    int corner_idx = 0;
    int hit;

    for (i = 0; i < 3; i++) {
        ((struct CarAdvance *)arg1)->pos[i] += ((struct CarDelta *)arg2)->pos[i];
    }

    ((struct CarAdvance *)arg1)->yaw += ((struct CarDelta *)arg2)->yaw;
    if (((struct CarAdvance *)arg1)->yaw >= 4096) {
        ((struct CarAdvance *)arg1)->yaw -= 4096;
    }
    if (((struct CarAdvance *)arg1)->yaw <= -4096) {
        ((struct CarAdvance *)arg1)->yaw += 4096;
    }

    if (arg4 != 1) {
        ((struct CarAdvance *)arg1)->f6b3 = 1 - ((struct CarAdvance *)arg1)->f6b3;
    }

    car_compute_world_corners((void *)arg1);
    *(int *)arg3 = 0;

    if (g_race_start_countdown_frames != 0) {
        return 0;
    }

    hit = car_probe_corner_wall_hits((void *)arg1, &t, &corner_idx);
    if (hit == 0) {
        return 0;
    }

    ((struct CarAdvance *)arg1)->f63f = corner_idx;
    switch (arg4) {
    case 0:
        ((struct CarAdvance *)arg1)->f63e = 0;
    case 1:
    case 2:
        car_update_wall_slide_speed((void *)arg1);
        break;
    }

    t = 4096 - t;
    *(int *)arg3 = t;

    for (i = 0; i < 3; i++) {
        ((struct CarAdvance *)arg1)->pos[i] -= fixed_mul_q12_low32_trunc(((struct CarDelta *)arg2)->pos[i], t);
    }

    ((struct CarAdvance *)arg1)->yaw -= fixed_mul_q12_low32_trunc(((struct CarDelta *)arg2)->yaw, t);
    if (((struct CarAdvance *)arg1)->yaw >= 4096) {
        ((struct CarAdvance *)arg1)->yaw -= 4096;
    }
    if (((struct CarAdvance *)arg1)->yaw <= -4096) {
        ((struct CarAdvance *)arg1)->yaw += 4096;
    }

    ((struct CarAdvance *)arg1)->pos[0] -= ((struct CarAdvance *)arg1)->f656 >> 4;
    ((struct CarAdvance *)arg1)->pos[1] += ((struct CarAdvance *)arg1)->f654 >> 4;

    if (arg4 != 0) {
        car_compute_world_corners((void *)arg1);
    }

    return hit;
}

static unsigned int car_resolve_wall_impact(void *arg1, int *delta, int arg3, int mode)
{
    struct Car {
        char pad[0x628];
        int velocity[3];
        char pad634[0xc];
        short impact;
        char pad642[0x12];
        short nx, ny;
        char pad658[0xa6];
        short f6fe;
        char pad700[0x40];
        short f740;
    };
    struct Course {
        char pad[0x5d2c];
        unsigned char id;
    } *course;
    struct Game {
        int pad;
        struct Course course;
    } *game;
    struct Params {
        char pad[2];
        unsigned char limit, percent;
        unsigned char alt_limit, alt_percent;
    } *params;
    int dot;
    int x = ((struct Car *)arg1)->velocity[0];
    int y = ((struct Car *)arg1)->velocity[1];
    int nx = ((struct Car *)arg1)->nx;
    int ny = ((struct Car *)arg1)->ny;
    int speed, factor, percent, threshold, impact, scale, i;
    unsigned char limit;
    int result;

    dot = fixed_sum_products_q12_trunc64_shift(x, nx, y, ny, 0);
    ((struct Car *)arg1)->velocity[0] = fixed_mul_q12_trunc(nx, dot);
    ((struct Car *)arg1)->velocity[1] = fixed_mul_q12_trunc(ny, dot);
    speed = race_compute_planar_magnitude(x, y);
    if (((struct Car *)arg1)->velocity[2] > 4096 && speed > 0) {
        factor = fixed_div_shift(dot, speed, 0);
        ((struct Car *)arg1)->velocity[2] = fixed_mul_q12_trunc(((struct Car *)arg1)->velocity[2], factor);
    }
    if (mode == 1)
        return 1;

    dot = race_compute_planar_magnitude(x - ((struct Car *)arg1)->velocity[0], y - ((struct Car *)arg1)->velocity[1]);
    game = (struct Game *)&g_race_context;
    course = &game->course;
    ((struct Car *)arg1)->f740 = 0;
    factor = 41;
    if (*(unsigned short *)(get_course_entry(course->id) + 8) & 4)
        factor = 27;
    if (speed > 2276)
        ((struct Car *)arg1)->f740 = (dot * factor) >> 12;

    DRIVE_SCRATCH->dt = ((struct Car *)arg1)->f6fe;
    params = (struct Params *)&g_race_feedback_table;
    limit = params->limit;
    percent = params->percent;
    if (*(unsigned short *)(get_course_entry(course->id) + 8) & 4) {
        limit = params->alt_limit;
        percent = params->alt_percent;
    }
    threshold = limit * 1138;
    impact = 4096;
    if (dot <= threshold)
        impact = fixed_div_shift(dot, threshold, 0);
    if (((struct Car *)arg1)->impact < impact) {
        ((struct Car *)arg1)->impact = impact;
        scale = 4096 - impact * (100 - percent) / 100;
        for (i = 0; i < 3; i++)
            ((struct Car *)arg1)->velocity[i] = fixed_mul_q12_trunc(scale, ((struct Car *)arg1)->velocity[i]);
    }
    car_compute_scaled_motion_delta(((struct Car *)arg1), delta, arg3);
    return race_car_test_contact((unsigned int)((struct Car *)arg1), (unsigned int)delta, &result, 1);
}

int fixed_mul_q16_low32_trunc(int, int);

static void race_update_car_wall_collisions(void *arg1, int count)
{
    struct WheelSlot {
        char pad0[0x22];
        unsigned char impact_damage;
        char pad1[0x68 - 0x23];
    };
    struct MotionSub {
        char pad0[0x460];
        struct WheelSlot wheels[4];
        char pad600[0x3d];
        unsigned char f63d;
        char pad63e;
        unsigned char f63f;
        short f640;
        char pad642[0xfe];
        short impact_strength_q12;
        char pad742[0x43];
        unsigned char wall_contact_result;
    };
    struct CarEntry {
        char pad0[0x2c];
        struct MotionSub motion;
        char pad_end[2880 - 0x2c - sizeof(struct MotionSub)];
    };
    struct CarEntry *cars = (struct CarEntry *)arg1;
    int i;
    struct Scratch {
        char pad[180];
        char slots[6][16];
    };
    unsigned int local_28;

    for (i = 0; ; i++) {
        struct Scratch *scratch = PSX_SCRATCH(struct Scratch);
        struct MotionSub *m;
        void *s;
        unsigned char res;

        if (i >= count)
            break;
        m = &cars[i].motion;
        s = scratch->slots[i];
        res = race_car_test_contact(m, s, &local_28, 0);
        m->wall_contact_result = res;
        if (res == 0) {
            m->f640 -= fixed_mul_q16_low32_trunc(race_simulation_step_q16, 1365);
            if (m->f640 < 0)
                m->f640 = 0;
            m->impact_strength_q12 = 0;
        } else {
            m->f63d |= 1;
            car_resolve_wall_impact(m, s, local_28, 0);
            if (car_get_mode_rule_class(m) == 2) {
                int diff = m->impact_strength_q12;
                diff -= 341;
                if (diff >= 0) {
                    int idx = m->f63f;
                    diff = (diff >> 3) + m->wheels[idx].impact_damage;
                    if (diff > 255)
                        diff = 255;
                    m->wheels[idx].impact_damage = diff;
                }
            }
        }
    }
}

void race_update_car_collisions(void *arg1, int count)
{
    struct CollisionBody {
        char pad[0x45c];
        unsigned char index;
        char pad45d[0x63d - 0x45d];
        unsigned char f63d;
        char pad63e[0x6fa - 0x63e];
        unsigned char f6fa;
        char pad6fb[0x73e - 0x6fb];
        short f73e;
        short impact_strength_q12;
    };
    struct CarSlot {
        char pad[0x2c];
        struct CollisionBody body;
        char rest[2880 - 0x2c - sizeof(struct CollisionBody)];
    };
    int i;

    for (i = 0; ; i++) {
        struct CollisionBody *body;
        if (i >= count)
            break;
        body = &((struct CarSlot *)arg1)[i].body;
        body->f63d = 0;
        race_car_reset_proximity_state((unsigned int)body);
    }
    race_update_car_wall_collisions(arg1, count);
    race_update_car_collision_corners(arg1, count);
    race_detect_car_pair_collisions((unsigned int)arg1, count);
    race_resolve_car_collision_impulses(arg1, count);
    race_refresh_impacted_car_corners(arg1, count);
    race_compute_car_overlap_corrections((unsigned int)arg1, count);

    for (i = 0; ; i++) {
        int j;
        if (i >= count)
            break;
        for (j = i + 1; j < count; j++)
            race_update_car_pair_proximity(&((struct CarSlot *)arg1)[i].body, &((struct CarSlot *)arg1)[j].body);
    }
    for (i = 0; ; i++) {
        struct CollisionBody *body;
        if (i >= count)
            break;
        body = &((struct CarSlot *)arg1)[i].body;
        if (body->impact_strength_q12) {
            if (body->impact_strength_q12 > 4096)
                body->impact_strength_q12 = 4096;
            if (car_get_mode_rule_class(body) == 1 && !body->f6fa && body->impact_strength_q12 > 682) {
                race_set_timed_car_state(body->index, 1);
                body->f6fa = 1;
            }
            if (body->f73e < race_simulation_fps * 3 / 5)
                body->f73e = race_simulation_fps;
        }
    }
}
