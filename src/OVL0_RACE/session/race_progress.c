#include "psx_scratchpad.h"
#include "../ovl0_sim_internal.h"
#include "race/race_context.h"

enum {
    RACE_PROGRESS_FINISHED = 2,
    RACE_PROGRESS_ACTIVE = 1
};

/* Return the lap used for ranking, discounting one lap when the adjustment flag is set. */
static int race_get_adjusted_lap(const struct RaceCarMotion *car)
{
    int lap = car->current_lap;
    if (car->flags & CAR_FLAG_PRE_START_LAP)
        --lap;
    return lap;
}

/* Return car0's lead over car1 as whole laps and residual track distance, correcting for the lap boundary. */
void get_car_progress_difference(struct RaceCarMotion *car0, struct RaceCarMotion *car1, int *lap_diff, int *progress_diff)
{
    int laps;
    int progress;

    laps = race_get_adjusted_lap(car0) - race_get_adjusted_lap(car1);
    progress = car0->track_dist - car1->track_dist;
    if (laps > 0 && progress < 0) {
        RaceState *race = (RaceState *)&g_race_context;
        CourseState *course = &race->course;
        laps--;
        progress += course->track_nodes->length;
    } else if (laps < 0 && progress > 0) {
        RaceState *race = (RaceState *)&g_race_context;
        CourseState *course = &race->course;
        laps++;
        progress -= course->track_nodes->length;
    }
    *lap_diff = laps;
    *progress_diff = progress;
}

/* Return a positive value when the first car leads. Treat comparisons involving a finalized finisher as ties. */
static int race_compare_car_progress(struct RaceSimulationCarEntry *cars, int first, int second)
{
    struct RaceCarMotion *b = &cars[second].motion;
    struct RaceCarMotion *a = &cars[first].motion;
    int lap_a, lap_b;

    if (b->finished == RACE_PROGRESS_FINISHED || a->finished == RACE_PROGRESS_FINISHED)
        return 0;
    lap_a = race_get_adjusted_lap(a);
    lap_b = race_get_adjusted_lap(b);
    if (lap_a > lap_b) return 1;
    if (lap_a < lap_b) return -1;
    if (a->track_dist > b->track_dist) return 1;
    if (a->track_dist < b->track_dist) return -1;
    return 0;
}

/* Stably rank cars by adjusted lap and distance, then finalize newly finished cars at their assigned positions. */
void race_update_car_positions(struct RaceSimulationCarEntry *cars, int count)
{
    enum { RACE_PROGRESS_FINISHED = 2 };
    int i, j;

    for (i = 1; ; i++) {
        int key;
        if (i >= count)
            break;
        key = g_race_car_rank_order[i];
        for (j = i - 1; j >= 0; j--) {
            if (race_compare_car_progress(cars, g_race_car_rank_order[j], key) >= 0)
                break;
            g_race_car_rank_order[j + 1] = g_race_car_rank_order[j];
        }
        g_race_car_rank_order[j + 1] = key;
    }
    for (i = 0; ; i++) {
        struct RaceCarMotion *car;
        if (i >= count)
            break;
        car = &cars[g_race_car_rank_order[i]].motion;
        car->position = i + 1;
        if (car->finished == RACE_PROGRESS_ACTIVE)
            car->finished = RACE_PROGRESS_FINISHED;
    }
}

/* Clear the six rank slots and assign active cars their initial one-based positions in entry order. */
void race_init_car_positions(struct RaceSimulationCarEntry *cars, int count)
{
    int empty = -1;
    int i;
    signed char *p;
    for (i = 5, p = &g_race_car_rank_order[i]; i >= 0; --i, --p)
        *p = empty;
    for (i = 0; ; ++i) {
        struct RaceSimulationCarEntry *car;
        if (i >= count) return;
        car = cars;
        car += i;
        car->motion.position = i + 1;
        g_race_car_rank_order[i] = i;
    }
}

#if GT2_LOCALE_JP
#define RACE_CHECK_GHOST_MUTE(quiet) \
    if (!g_race_type_selection && !g_split_recording_disabled) quiet = 1
#else
#define RACE_CHECK_GHOST_MUTE(quiet) \
    { \
        struct RaceEntries *state = &g_race_context; \
        unsigned char *player = (unsigned char *)state + 4; \
        if (!player[24] && (!g_race_type_selection || !player[0x5d2e])) quiet = 1; \
    }
#endif

/* Combines wheel slip, damper velocity, surface roughness, and impact impulses
 * in Q12 fixed point to drive controller vibration and tire dust intensity. */
void race_update_car_feedback(struct RaceCarMotion *car)
{
    int i;
    unsigned int dust;
    int base_vib, damper_vib, surface_vib, hit_vib;
    int resist, drive, vib;
    struct RaceContext *ctx = (struct RaceContext *)&g_race_context;
    struct RaceContextPayload *entry;

    entry = &ctx->payload;
    dust = 0;
    damper_vib = 0;
    surface_vib = 0;
    hit_vib = 0;
    drive = fixed_mul_q12_floor64(car->wheels[0].drive_force + car->wheels[1].drive_force,
                          ((car->wheels[0].slip_ratio * car->wheels[0].slip_ratio >> 12) +
                           (car->wheels[1].slip_ratio * car->wheels[1].slip_ratio >> 12)) / 2 + 409);
    if (drive < 0)
        drive = -drive;
    drive = drive * 2 / 3;
    if (drive > 1365)
        drive = 1365;
    resist = car->wheels[0].brake_force + car->wheels[1].brake_force;
    resist /= 12;
    resist = fixed_mul_q12_floor64(resist, resist);
    if (resist > 1365)
        resist = 1365;
    base_vib = drive + resist;
    if (car->impact_timer == race_simulation_fps || (unsigned short)car->held_impact_strength < car->impact_strength)
        car->held_impact_strength = car->impact_strength;
    else if (car->impact_timer < race_simulation_fps * 3 / 5)
        car->held_impact_strength = 0;
    if ((unsigned short)car->held_impact_strength != 0)
        hit_vib = ((unsigned short)car->held_impact_strength << 3) + 1024;

    for (i = 0; ; i++) {
        struct RaceCarWheel *w;
        struct RaceCarWheel *sample;
        int surface, offroad;
        short slip;
        int level;
        int add;

        if (i >= 4)
            break;
        w = &car->wheels[i];
        if (!car->countdown_active) {
            if (w->damper_force > 0) {
                int v = w->damper_force / 12;
                if (v > 4096)
                    v = 4096;
                damper_vib += v;
            }
            if (i < 2 && w->surface_type == 1) {
                int v = fixed_mul_q12_trunc(w->contact_load / 8, car->longitudinal_velocity / 64);
                if (v < 0)
                    v = -v;
                if (v > 1024)
                    v = 1024;
                surface_vib += v;
            }
        }
        offroad = 0;
        if (w->contact_load == 0) {
            w->feedback_pan = 0;
            w->feedback_level = 0;
            w->surface_feedback = 0;
            w->surface_phase = 255;
            continue;
        }
        surface = w->surface_type;
        sample = &car->wheels[i];
        if (surface <= 5)
            offroad = surface >= 2;
        slip = w->slip_ratio;
        if (slip >= 0) {
            slip = slip >> 5;
            if (slip > 127)
                slip = 127;
        } else {
            slip = -slip >> 5;
            if (slip < -128)
                slip = -128;
        }
        level = fixed_mul_q12_trunc((gt_sin_tbl + 1024)[(unsigned short)sample->steer_angle & 0xfff], sample->velocity_z) +
                fixed_mul_q12_trunc(gt_sin_tbl[(unsigned short)sample->steer_angle & 0xfff], sample->velocity_x);
        if (w->surface_type != 1) {
            level = g_race_feedback_table.skid_velocity_scale * level >> 12;
            level = level * level >> 12;
            if (level > g_race_feedback_table.skid_velocity_cap)
                level = g_race_feedback_table.skid_velocity_cap;
            add = 0;
            if (slip > 0) {
                if (sample->velocity_x < -2276 || sample->velocity_x > 2276) {
                    if (slip == 127) {
                        add = g_race_feedback_table.skid_slip_cap;
                    } else {
                        add = slip * g_race_feedback_table.skid_drive_slip_slope / 100 + g_race_feedback_table.skid_slip_bias;
                        if (add > g_race_feedback_table.skid_slip_cap)
                            add = g_race_feedback_table.skid_slip_cap;
                    }
                }
            } else {
                add = -slip * g_race_feedback_table.skid_brake_slip_slope / 100 + g_race_feedback_table.skid_slip_bias;
                if (add > g_race_feedback_table.skid_slip_cap)
                    add = g_race_feedback_table.skid_slip_cap;
            }
            level += add;
            if (offroad)
                level += (w->speed_scale_q12 >> 4) * g_race_feedback_table.skid_offroad_speed_slope / 100;
            if (level > g_race_feedback_table.skid_total_cap)
                level = g_race_feedback_table.skid_total_cap;
            else if (level < g_race_feedback_table.skid_total_threshold)
                level = 0;
            w->feedback_pan = level;
            w->surface_feedback = 0;
            if (offroad) {
                int v = (w->speed_scale_q12 >> 5) + 64;
                if (v > 255)
                    v = 255;
                w->surface_feedback = v;
            }
        } else {
            int v = (w->contact_load >> 5) - 64;
            if (v < 0)
                v = 0;
            if (v > 255)
                v = 255;
            w->feedback_pan = v;
            v = w->velocity_x;
            if (v < 0)
                v = -v;
            v = (v >> 10) - 32;
            if (v < 0)
                v = 0;
            else if (v > 255)
                v = 255;
            w->surface_feedback = v;
        }

        level = w->slip_angle;
        if (level < -1024)
            level += 2048;
        else if (level < 0)
            level = -level;
        else if (level > 1024)
            level = 2048 - level;
        if (level > 682)
            level = 682;
        level = g_race_feedback_table.dust_slip_angle_scale[offroad] * level / 16;
        level = level * level >> 12;
        if (level > g_race_feedback_table.dust_slip_angle_cap[offroad])
            level = g_race_feedback_table.dust_slip_angle_cap[offroad];
        if (slip == 127) {
            add = g_race_feedback_table.dust_slip_cap[offroad];
        } else {
            if (slip > 0) {
                add = slip * g_race_feedback_table.dust_drive_slip_slope[offroad] / 100 + g_race_feedback_table.dust_slip_bias[offroad];
            } else {
                add = -slip * g_race_feedback_table.dust_brake_slip_slope[offroad] / 100 + g_race_feedback_table.dust_slip_bias[offroad];
            }
            if (add > g_race_feedback_table.dust_slip_cap[offroad])
                add = g_race_feedback_table.dust_slip_cap[offroad];
        }
        level += add;
        if (level > g_race_feedback_table.dust_total_cap[offroad])
            level = g_race_feedback_table.dust_total_cap[offroad];
        if (offroad) {
            add = (w->speed_scale_q12 >> 4) * g_race_feedback_table.dust_offroad_speed_slope / 100;
            if (add > g_race_feedback_table.dust_offroad_speed_cap)
                add = g_race_feedback_table.dust_offroad_speed_cap;
            level += add;
            if (level > 255)
                level = 255;
            dust = level;
            if (get_course_entry(entry->id)[4] & COURSE_FLAG_DIRT)
                dust >>= 1;
        }
        if (level < g_race_feedback_table.dust_total_threshold[offroad])
            level = 0;
        if (level != 0) {
            int t = w->surface_phase + (DRIVE_SCRATCH->dt * w->speed_scale_q12 >> 16);
            if (t >= g_race_feedback_table.dust_emission_interval[offroad]) {
                w->surface_phase = 0;
            } else {
                level = 0;
                w->surface_phase = t;
            }
        } else {
            w->surface_phase = 255;
        }
        w->feedback_level = level;
    }

    car->dust_accumulator += (unsigned int)(DRIVE_SCRATCH->dt * dust) >> 16;
    if (car->dust_accumulator > 0x75300)
        car->dust_accumulator = 0x75300;
    vib = damper_vib + surface_vib;
    if (vib < base_vib)
        vib = base_vib;
    if (vib < hit_vib)
        vib = hit_vib;
    vib >>= 4;
    if (vib > 255)
        vib = 255;
    car->vibration_strength = vib;
    car->impact_vibration_active = 0;
    if (car->impact_timer > race_simulation_fps * 4 / 5)
        car->impact_vibration_active = 1;

    if (car->data.gears.count != 1) {
        int rpm = car->boost_gain;
        int pitch, scale, gain;
        if (rpm > 4096)
            rpm = 4096;
        scale = rpm - 1536;
        pitch = (rpm * 3 + 4096) >> 7;
        if (scale < 0)
            scale = -scale;
        scale += 1536;
        if (car->drive_active != CAR_DRIVE_STATE_ENGAGED) {
            gain = 2048;
        } else {
            struct RaceCarTransmission *d = &car->data.gears;
            gain = (int)(((long long)d->gear_ratios[car->gear] << 12) / d->gear_ratios[1]);
            gain = gain * 7 / 8 + 512;
            if (gain > 4096)
                gain = 4096;
        }
        car->engine_feedback_pitch = (car->engine_feedback_pitch + pitch) / 2;
        car->engine_feedback_gain = (car->engine_feedback_gain + (scale * gain >> 17)) / 2;
    }

#if GT2_MUTE_GHOST_CAR
    {
        int quiet = 0;
        if (car->data.car_role == CAR_SLOT_RECORDED) {
            RACE_CHECK_GHOST_MUTE(quiet);
        }
        if (quiet) {
            int j;
            for (j = 0; ; j++) {
                struct RaceCarWheel *wheel;
                if (j >= 4)
                    break;
                wheel = &car->wheels[j];
                wheel->feedback_pan = 0;
                wheel->feedback_level = 0;
                wheel->surface_feedback = 0;
            }
            car->engine_feedback_pitch = 0;
            car->boost_level = 0;
            car->engine_feedback_gain = 0;
        }
    }
#endif
}

/* Map a signed value to a blue-to-green-to-red gradient, returning black below -63. */
void race_value_to_rgb(char v, int *r, int *g, int *b)
{
    int t;

    if (v >= 64) {
        *r = 126;
        *g = 127 - v;
        *b = 0;
    } else if (v >= 32) {
        *r = 126;
        *g = (95 - v) * 2;
        *b = 0;
    } else if (v >= 0) {
        *r = v * 4;
        *g = 126;
        *b = 0;
    } else if (v >= -63) {
        t = -v * 2;
        *r = 0;
        *g = 126 - t;
        *b = t;
    } else {
        *r = *g = *b = 0;
    }
}

/* Project axle and lateral wheel dimensions onto the vertical axis for all four wheels. */
void race_compute_wheel_vertical_offsets(struct RaceCarMotion *car)
{
    int a, b, c, d;
    a = fixed_mul_q12_low32_trunc(car->body_pose.axes[0][2], car->data.front_axle_distance);
    b = fixed_mul_q12_low32_trunc(car->body_pose.axes[0][2], car->data.rear_axle_distance);
    c = fixed_mul_q12_low32_trunc(car->body_pose.axes[1][2], car->data.front_half_track);
    d = fixed_mul_q12_low32_trunc(car->body_pose.axes[1][2], car->data.rear_half_track);
    car->wheels[0].offset_y = a - c;
    car->wheels[1].offset_y = c + a;
    car->wheels[2].offset_y = -d - b;
    car->wheels[3].offset_y = d - b;
}

static void race_compute_wheel_planar_offsets(struct RaceCarMotion *car)
{
    int a, b, c, d, e, f, g, h;
    a = fixed_mul_q12_low32_trunc(car->body_pose.axes[0][0], car->data.front_axle_distance);
    b = fixed_mul_q12_low32_trunc(car->body_pose.axes[0][1], car->data.front_axle_distance);
    c = fixed_mul_q12_low32_trunc(car->body_pose.axes[0][0], car->data.rear_axle_distance);
    d = fixed_mul_q12_low32_trunc(car->body_pose.axes[0][1], car->data.rear_axle_distance);
    e = fixed_mul_q12_low32_trunc(car->body_pose.axes[1][0], car->data.front_half_track);
    f = fixed_mul_q12_low32_trunc(car->body_pose.axes[1][1], car->data.front_half_track);
    g = fixed_mul_q12_low32_trunc(car->body_pose.axes[1][0], car->data.rear_half_track);
    h = fixed_mul_q12_low32_trunc(car->body_pose.axes[1][1], car->data.rear_half_track);
    car->wheels[0].offset_x = a - e;
    car->wheels[0].offset_z = b - f;
    car->wheels[1].offset_x = e + a;
    car->wheels[1].offset_z = f + b;
    car->wheels[2].offset_x = -g - c;
    car->wheels[2].offset_z = -h - d;
    car->wheels[3].offset_x = g - c;
    car->wheels[3].offset_z = h - d;
}

/* Refresh all three components of each wheel's offset from the car position. */
void race_compute_wheel_offsets(struct RaceCarMotion *car)
{
    race_compute_wheel_vertical_offsets(car);
    race_compute_wheel_planar_offsets(car);
}

/* Refresh planar wheel offsets and stage four contact positions and track-node hints per car in scratchpad memory. */
void race_prepare_wheel_surface_queries(struct RaceSimulationCarEntry *cars, int count)
{
    int i, j;
    unsigned long scratch = PSX_SCRATCHPAD_BASE;

    for (i = 0; ; i++) {
        struct RaceCarMotion *car;
        if (i >= count)
            break;
        car = &cars[i].motion;
        race_compute_wheel_planar_offsets(car);
    }
    for (i = 0; ; i++) {
        struct RaceCarMotion *car;
        if (i >= count)
            break;
        car = &cars[i].motion;
        for (j = 0; ; j++) {
            struct RaceCarWheel *w;
            struct WheelSurfaceScratch *contact;
            int off;
            int v;
            if (j >= 4)
                break;
            w = &car->wheels[j];
            v = fixed_mul_q12_floor64(race_compute_planar_magnitude(w->velocity_x, w->velocity_z), 82);
            if (v > 4096)
                v = 4096;
            off = i * 96 + j * 24;
            contact = (struct WheelSurfaceScratch *)(off + scratch);
            w->speed_scale_q12 = v;
            contact->queries[0][0].pos[0] = (car->body_pose.pos[0] + w->offset_x) << 4;
            contact->queries[0][0].pos[1] = (car->body_pose.pos[2] + w->offset_y) << 4;
            contact->queries[0][0].pos[2] = (car->body_pose.pos[1] + w->offset_z) << 4;
            contact->queries[0][0].track_node = car->sector;
        }
    }
}

/* Query the current course for each staged wheel contact, storing results in the scratchpad records. */
void race_query_wheel_surfaces(struct RaceSimulationCarEntry *cars, int count)
{
    int i, j;
    for (i = 0; ; ++i) {
        struct WheelSurfaceQuery *wheel;
        int row;
        if (i >= count)
            break;
        row = i * 96 + 4;
        for (j = 0, wheel = (struct WheelSurfaceQuery *)(row + PSX_SCRATCHPAD_BASE); ; ++j) {
            if (j < 4) {
                race_query_track_surface(&g_race_context, wheel);
                ++wheel;
            } else {
                break;
            }
        }
    }
}

/* Smooth sampled wheel heights, synthesize surface bumps and evaluate four-wheel conditions for timed car states. */
void race_apply_wheel_surface_results(struct RaceSimulationCarEntry *cars, int count)
{
    int i, j;
    unsigned long scratch = PSX_SCRATCHPAD_BASE;
    for (i = 0; ; ++i) {
        struct RaceCarMotion *car;
        int missing, rough, flagged;
        struct WheelSurfaceScratch *row;
        if (i >= count) break;
        missing = 0;
        rough = 0;
        flagged = 0;
        car = &cars[i].motion;
        row = (struct WheelSurfaceScratch *)(i * 96 + scratch);
        car->sector = row->queries[0][0].track_node;
        for (j = 0; ; ++j) {
            struct WheelSurfaceScratch *hit;
            struct RaceCarWheel *w;
            int height, amp, freq, x, z, a, b, wave;
            if (j >= 4) break;
            w = &car->wheels[j];
            hit = (struct WheelSurfaceScratch *)((i * 96 + j * 24) + scratch);
            height = hit->queries[0][0].height;
            if (height != 0x7fffffff) {
#if GT2_VIDEO_PAL
                w->ground_y = ((height >> 4) + w->ground_y) >> 1;
#else
                w->ground_y = (height + w->ground_y_hi) >> 5;
#endif
                w->ground_y_hi = height;
                w->surface_type = hit->queries[0][0].surface;
                w->surface_detail = hit->queries[0][0].detail;
                if (hit->queries[0][0].flags & 2) ++flagged;
                if (w->surface_type >= 2) ++rough;
                if (w->surface_type == 6) {
                    w->surface_type = 5;
                    ++missing;
                }
                amp = race_surface_wave_amplitude[w->surface_type];
                if (amp) {
                    freq = race_surface_wave_frequency[w->surface_type];
                    x = hit->queries[0][0].pos[0];
                    z = hit->queries[0][0].pos[2];
                    a = fixed_mul_q12_floor64(freq, x);
                    b = fixed_mul_q12_floor64(freq, z);
                    wave = gt_sin_tbl[a & 4095] + (gt_sin_tbl + 1024)[b & 4095];
                    if (race_surface_wave_scale_flags[w->surface_type]) wave = fixed_mul_q12_low32_trunc(wave, w->speed_scale_q12);
                    w->bump = (wave * amp) >> 12;
                } else w->bump = 0;
            } else {
                ++missing;
                w->bump = 0;
            }
        }
        if (flagged && race_is_outside_modes_3_and_6()) car->flags |= CAR_FLAG_OFF_TRACK_SURFACE;
        else car->flags &= ~CAR_FLAG_OFF_TRACK_SURFACE;
        if (car_is_eligible_for_mode_3_or_6(car) == 1 && !car->penalty_flags) {
            int trigger = 0;

            if (missing == 4) {
                car->offroad_frames = 255;
                trigger = 1;
            } else if (flagged == 4 && race_is_distance_in_pit_lane(car->track_dist, 0)) {
                ++car->offroad_frames;
                trigger = 1;
            } else {
                unsigned char *base = g_race_block_base;
                struct RaceBlock *settings = (struct RaceBlock *)(base + RACE_SETUP_OFFSET);
                if (settings->race_type == RACE_TYPE_LICENSE_TEST && rough == 4) {
                    ++car->offroad_frames;
                    trigger = 1;
                }
            }
            if (!trigger) car->offroad_frames = 0;
            else if (car->offroad_frames) {
                race_set_timed_car_state(car->data.car_index, 2);
                car->penalty_flags = CAR_PENALTY_OFF_COURSE;
            }
        }
    }
}

short race_surface_wave_amplitude[8] = { 0, 0, 253, 512, 40, 20, 0, 0 };
short race_surface_wave_frequency[8] = { 512, 512, 2048, 2048, 2048, 2048, 1024, 512 };
unsigned char race_surface_wave_scale_flags[8] = { 0, 0, 1, 1, 1, 1, 1, 1 };
