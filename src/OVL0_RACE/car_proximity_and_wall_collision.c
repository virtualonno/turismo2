/*
 * Car-to-car proximity, slipstream wake accumulation, wall collision detection,
 * and impulse staging for the active race grid (uses PSX scratchpad 0x1F800000).
 */
#include "psx_scratchpad.h"
#include "ovl0_sim_internal.h"

static void race_car_reset_proximity_state(unsigned int car_address)
{
    int i = 7;
    unsigned char *slot = (unsigned char *)car_address + i;

    *(unsigned short *)(void *)(1908 + car_address) = 0;
    *(unsigned short *)(void *)(car_address + 1898) = 0;
    for (; i >= 0; i--) {
        slot[1900] = 0;
        slot--;
    }
}

/* Classify another car's longitudinal and lateral displacement into a primary proximity zone and, where applicable, a neighboring zone. */
static void race_car_mark_proximity_zones(struct RaceCarProximity *proximity_state, int x, int y, int front, int rear, int width)
{
    struct CarProxZone {
        char pad[1900];
        unsigned char prox[8];
    };
    struct CarProxZone *car = (struct CarProxZone *)proximity_state;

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
    unsigned char proximity_filter_state;
    char pad78a[3];
    unsigned char track_flags;
};

/* Filter incompatible or distant pairs, then update each car's proximity zones, closing danger and slipstream contribution. */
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
    if (car1->proximity_filter_state == 4 || car2->proximity_filter_state == 4) {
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
                int car1_velocity_component, car2_velocity_component;
                if (i >= 3)
                    break;
                car1_velocity_component = car1->vel[i];
                car2_velocity_component = car2->vel[i];
                dv[i] = car2_velocity_component - car1_velocity_component;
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

/* Project the contacted corner's displacement onto the wall tangent and clamp the signed slide speed after applying the low-speed cutoff. */
static void car_update_wall_slide_speed(void *car)
{
    struct CarWall {
        char pad0[0x63e];
        signed char wall_slide_speed;
        unsigned char wall_hit_corner;
        char pad640[0x14];
        short wall_tangent_x;
        short wall_tangent_y;
        char pad658[0x5b];
        unsigned char corner_buffer_index;
        struct {
            int x;
            int z;
        } corners[2][4];
    };
    int ny = ((struct CarWall *)car)->wall_tangent_y;
    int buf = ((struct CarWall *)car)->corner_buffer_index;
    int prev = 1 - buf;
    int corner = ((struct CarWall *)car)->wall_hit_corner;
    int nx = ((struct CarWall *)car)->wall_tangent_x;
    int dx = ((struct CarWall *)car)->corners[buf][corner].x - ((struct CarWall *)car)->corners[prev][corner].x;
    int dz = ((struct CarWall *)car)->corners[buf][corner].z - ((struct CarWall *)car)->corners[prev][corner].z;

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
            ((struct CarWall *)car)->wall_slide_speed = val;
        } else {
            ((struct CarWall *)car)->wall_slide_speed = 0;
        }
    }
}


/* Advance position and yaw, then rewind to wall contact and return the unused Q12 motion fraction through the output pointer. */
unsigned int race_car_advance_and_test_wall_contact(unsigned int car_address, unsigned int delta_address, int *remaining_fraction_q12_out, int contact_mode)
{
    struct CarAdvance {
        char pad0[0x63e];
        signed char wall_slide_speed;
        unsigned char wall_hit_corner;
        char pad640[0x8];
        short yaw;
        char pad64a[0xa];
        short wall_tangent_x;
        short wall_tangent_y;
        char pad658[0x4];
        int pos[3];
        char pad668[0x4b];
        unsigned char corner_buffer_index;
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
        ((struct CarAdvance *)car_address)->pos[i] += ((struct CarDelta *)delta_address)->pos[i];
    }

    ((struct CarAdvance *)car_address)->yaw += ((struct CarDelta *)delta_address)->yaw;
    if (((struct CarAdvance *)car_address)->yaw >= 4096) {
        ((struct CarAdvance *)car_address)->yaw -= 4096;
    }
    if (((struct CarAdvance *)car_address)->yaw <= -4096) {
        ((struct CarAdvance *)car_address)->yaw += 4096;
    }

    if (contact_mode != 1) {
        ((struct CarAdvance *)car_address)->corner_buffer_index = 1 - ((struct CarAdvance *)car_address)->corner_buffer_index;
    }

    car_compute_world_corners((void *)car_address);
    *(int *)remaining_fraction_q12_out = 0;

    if (g_race_start_countdown_frames != 0) {
        return 0;
    }

    hit = car_probe_corner_wall_hits((void *)car_address, &t, &corner_idx);
    if (hit == 0) {
        return 0;
    }

    ((struct CarAdvance *)car_address)->wall_hit_corner = corner_idx;
    switch (contact_mode) {
    case 0:
        ((struct CarAdvance *)car_address)->wall_slide_speed = 0;
    case 1:
    case 2:
        car_update_wall_slide_speed((void *)car_address);
        break;
    }

    t = 4096 - t;
    *(int *)remaining_fraction_q12_out = t;

    for (i = 0; i < 3; i++) {
        ((struct CarAdvance *)car_address)->pos[i] -= fixed_mul_q12_low32_trunc(((struct CarDelta *)delta_address)->pos[i], t);
    }

    ((struct CarAdvance *)car_address)->yaw -= fixed_mul_q12_low32_trunc(((struct CarDelta *)delta_address)->yaw, t);
    if (((struct CarAdvance *)car_address)->yaw >= 4096) {
        ((struct CarAdvance *)car_address)->yaw -= 4096;
    }
    if (((struct CarAdvance *)car_address)->yaw <= -4096) {
        ((struct CarAdvance *)car_address)->yaw += 4096;
    }

    ((struct CarAdvance *)car_address)->pos[0] -= ((struct CarAdvance *)car_address)->wall_tangent_y >> 4;
    ((struct CarAdvance *)car_address)->pos[1] += ((struct CarAdvance *)car_address)->wall_tangent_x >> 4;

    if (contact_mode != 0) {
        car_compute_world_corners((void *)car_address);
    }

    return hit;
}

/* Project velocity along the wall, apply course-dependent impact attenuation and retry the unused motion fraction unless only projection was requested. */
static unsigned int car_resolve_wall_impact(struct WallCollisionMotion *car, int *delta, int remaining_fraction_q12, int mode)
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
    struct WallImpactRaceContext {
        int pad;
        struct Course course;
    } *game;
    struct Params {
        char pad[2];
        unsigned char limit, percent;
        unsigned char alt_limit, alt_percent;
    } *params;
    int dot;
    int x = ((struct Car *)car)->velocity[0];
    int y = ((struct Car *)car)->velocity[1];
    int nx = ((struct Car *)car)->nx;
    int ny = ((struct Car *)car)->ny;
    int speed, factor, percent, threshold, impact, scale, i;
    unsigned char limit;
    int result;

    dot = fixed_sum_products_q12_trunc64_shift(x, nx, y, ny, 0);
    ((struct Car *)car)->velocity[0] = fixed_mul_q12_trunc(nx, dot);
    ((struct Car *)car)->velocity[1] = fixed_mul_q12_trunc(ny, dot);
    speed = race_compute_planar_magnitude(x, y);
    if (((struct Car *)car)->velocity[2] > 4096 && speed > 0) {
        factor = fixed_div_shift(dot, speed, 0);
        ((struct Car *)car)->velocity[2] = fixed_mul_q12_trunc(((struct Car *)car)->velocity[2], factor);
    }
    if (mode == 1)
        return 1;

    dot = race_compute_planar_magnitude(x - ((struct Car *)car)->velocity[0], y - ((struct Car *)car)->velocity[1]);
    game = (struct WallImpactRaceContext *)&g_race_context;
    course = &game->course;
    ((struct Car *)car)->f740 = 0;
    factor = 41;
    if (*(unsigned short *)(get_course_entry(course->id) + 8) & 4)
        factor = 27;
    if (speed > 2276)
        ((struct Car *)car)->f740 = (dot * factor) >> 12;

    DRIVE_SCRATCH->dt = ((struct Car *)car)->f6fe;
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
    if (((struct Car *)car)->impact < impact) {
        ((struct Car *)car)->impact = impact;
        scale = 4096 - impact * (100 - percent) / 100;
        for (i = 0; i < 3; i++)
            ((struct Car *)car)->velocity[i] = fixed_mul_q12_trunc(scale, ((struct Car *)car)->velocity[i]);
    }
    car_compute_scaled_motion_delta(((struct Car *)car), delta, remaining_fraction_q12);
    return race_car_advance_and_test_wall_contact((unsigned int)((struct Car *)car), (unsigned int)delta, &result, 1);
}

int fixed_mul_q16_low32_trunc(int, int);

/* Advance each car using its scratchpad motion delta, resolve wall contacts and apply corner damage when the mode permits it. */
static void race_update_car_wall_collisions(struct CarSlot *grid, int count)
{
    struct WheelSlot {
        char pad0[0x22];
        unsigned char impact_damage;
        char pad1[0x68 - 0x23];
    };
    struct WallCollisionMotion {
        char pad0[0x460];
        struct WheelSlot wheels[4];
        char pad600[0x3d];
        unsigned char collision_flags;
        char wall_slide_speed;
        unsigned char wall_hit_corner;
        short wall_impact_q12;
        char pad642[0xfe];
        short impact_strength_q12;
        char pad742[0x43];
        unsigned char wall_contact_result;
    };
    struct CarEntry {
        char pad0[0x2c];
        struct WallCollisionMotion motion;
        char pad_end[2880 - 0x2c - sizeof(struct WallCollisionMotion)];
    };
    struct CarEntry *cars = (struct CarEntry *)grid;
    int i;
    struct Scratch {
        char pad[180];
        char slots[6][16];
    };
    unsigned int remaining_fraction_q12;

    for (i = 0; ; i++) {
        struct Scratch *scratch = PSX_SCRATCH(struct Scratch);
        struct WallCollisionMotion *m;
        void *s;
        unsigned char res;

        if (i >= count)
            break;
        m = &cars[i].motion;
        s = scratch->slots[i];
        res = race_car_advance_and_test_wall_contact(m, s, &remaining_fraction_q12, 0);
        m->wall_contact_result = res;
        if (res == 0) {
            m->wall_impact_q12 -= fixed_mul_q16_low32_trunc(race_simulation_step_q16, 1365);
            if (m->wall_impact_q12 < 0)
                m->wall_impact_q12 = 0;
            m->impact_strength_q12 = 0;
        } else {
            m->collision_flags |= 1;
            car_resolve_wall_impact(m, s, remaining_fraction_q12, 0);
            if (car_get_mode_rule_class(m) == 2) {
                int diff = m->impact_strength_q12;
                diff -= 341;
                if (diff >= 0) {
                    int idx = m->wall_hit_corner;
                    diff = (diff >> 3) + m->wheels[idx].impact_damage;
                    if (diff > 255)
                        diff = 255;
                    m->wheels[idx].impact_damage = diff;
                }
            }
        }
    }
}

/* Reset per-frame collision state, resolve wall and car contacts, update pair proximity and refresh impact-triggered state. */
void race_update_car_collisions(void *grid, int count)
{
    struct CollisionBody {
        char pad[0x45c];
        unsigned char index;
        char pad45d[0x63d - 0x45d];
        unsigned char collision_flags;
        char pad63e[0x6fa - 0x63e];
        unsigned char impact_state_latched;
        char pad6fb[0x73e - 0x6fb];
        short impact_timer_frames;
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
        body = &((struct CarSlot *)grid)[i].body;
        body->collision_flags = 0;
        race_car_reset_proximity_state((unsigned int)body);
    }
    race_update_car_wall_collisions(grid, count);
    race_update_car_collision_corners(grid, count);
    race_detect_car_pair_collisions((unsigned int)grid, count);
    race_resolve_car_collision_impulses(grid, count);
    race_refresh_impacted_car_corners(grid, count);
    race_compute_car_overlap_corrections((unsigned int)grid, count);

    for (i = 0; ; i++) {
        int j;
        if (i >= count)
            break;
        for (j = i + 1; j < count; j++)
            race_update_car_pair_proximity(&((struct CarSlot *)grid)[i].body, &((struct CarSlot *)grid)[j].body);
    }
    for (i = 0; ; i++) {
        struct CollisionBody *body;
        if (i >= count)
            break;
        body = &((struct CarSlot *)grid)[i].body;
        if (body->impact_strength_q12) {
            if (body->impact_strength_q12 > 4096)
                body->impact_strength_q12 = 4096;
            if (car_get_mode_rule_class(body) == 1 && !body->impact_state_latched && body->impact_strength_q12 > 682) {
                race_set_timed_car_state(body->index, 1);
                body->impact_state_latched = 1;
            }
            if (body->impact_timer_frames < race_simulation_fps * 3 / 5)
                body->impact_timer_frames = race_simulation_fps;
        }
    }
}
