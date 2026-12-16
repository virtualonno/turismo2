#include "psx_scratchpad.h"
#include "gt2_config.h"
#include "race_entries.h"
#include "camera_path.h"
#include "car_update_time_step.h"
#include "race_track_nodes.h"
#include "race_car_simulation.h"
#include "race_hooks.h"
#include "race_progress.h"
struct RaceWheel {
    int height;
    int last_height;
    int load;
    unsigned short angle;
    char pad0e[6];
    unsigned char surface;
    unsigned char surface_detail;
    char pad16[6];
    unsigned char f1c;
    unsigned char f1d;
    unsigned char f1e;
    unsigned char f1f;
    char pad20[4];
    short offset[3];
    char pad2a[2];
    int f2c;
    int planar_velocity_y;
    char pad34[12];
    short speed_scale_q12;
    short bump;
    short slip;
    char pad46[6];
    int f4c;
    short slip_angle;
    char pad52[6];
    int drive_feedback_input;
    int f5c;
    char pad60[8];
};
struct RaceDrive {
    char pad00[2];
    unsigned char f02;
    char pad03[49];
    int ratio[8];
};
struct RaceProgress {
    char pad[0x370];
    struct RaceDrive drive;
    char pad_after_drive[0x45c - 0x370 - sizeof(struct RaceDrive)];
    unsigned char id;
    char pad45d;
    unsigned char f45e;
    char pad45f;
    struct RaceWheel wheel[4];
    int track_node;
    int distance;
    short lap;
    char before_gear[0x618 - 0x60a];
    unsigned char gear;
    unsigned char f619;
    char pad61a[4];
    short f61e;
    char pad_before_dust[0x658 - 0x620];
    unsigned int dust_accumulator;
    int pos[3];
    char before_surface_speed[0x6a4 - 0x668];
    int f6a4;
    char pad_before_finish[0x6fa - 0x6a8];
    unsigned char f6fa;
    unsigned char f6fb;
    unsigned char finished;
    char before_road_feedback[0x718 - 0x6fd];
    unsigned char suppress_road_feedback;
    char pad_before_impact[0x738 - 0x719];
    unsigned short held_impact_strength;
    char pad73a[4];
    short f73e;
    short impact_strength;
    char before_position[0x750 - 0x742];
    unsigned char position;
    char pad_before_feedback[0x757 - 0x751];
    unsigned char engine_feedback_gain;
    unsigned char engine_feedback_pitch;
    unsigned char f759;
    char pad_before_vibration[0x762 - 0x75a];
    unsigned char vibration_strength;
    unsigned char impact_vibration_active;
    char before_flags[0x78d - 0x764];
    unsigned char flags;
};
/* Return the lap used for ranking, discounting one lap when the adjustment flag is set. */
static int race_get_adjusted_lap(const struct RaceProgress *car)
{
    int lap = car->lap;
    if (car->flags & 2)
        --lap;
    return lap;
}

struct RacePosition {
    char header[0x2c];
    struct RaceProgress progress;
    char tail[0xb40 - 0x2c - sizeof(struct RaceProgress)];
};
extern signed char g_race_car_rank_order[];

/* Return car0's lead over car1 as whole laps and residual track distance, correcting for the lap boundary. */
void get_car_progress_difference(struct CarStep *car0, struct CarStep *car1, int *lap_diff, int *progress_diff)
{
    const struct RaceProgress *a = (const struct RaceProgress *)car0;
    const struct RaceProgress *b = (const struct RaceProgress *)car1;
    int laps;
    int progress;

    laps = race_get_adjusted_lap(a) - race_get_adjusted_lap(b);
    progress = a->distance - b->distance;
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
static int race_compare_car_progress(struct RacePosition *cars, int first, int second)
{
    struct RaceProgress *b = &cars[second].progress;
    struct RaceProgress *a = &cars[first].progress;
    int lap_a, lap_b;

    if (b->finished == 2 || a->finished == 2)
        return 0;
    lap_a = race_get_adjusted_lap(a);
    lap_b = race_get_adjusted_lap(b);
    if (lap_a > lap_b) return 1;
    if (lap_a < lap_b) return -1;
    if (a->distance > b->distance) return 1;
    if (a->distance < b->distance) return -1;
    return 0;
}

/* Stably rank cars by adjusted lap and distance, then finalize newly finished cars at their assigned positions. */
void race_update_car_positions(struct RacePosition *cars, int count)
{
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
        struct RaceProgress *car;
        if (i >= count)
            break;
        car = &cars[g_race_car_rank_order[i]].progress;
        car->position = i + 1;
        if (car->finished == 1)
            car->finished = 2;
    }
}

/* Clear the six rank slots and assign active cars their initial one-based positions in entry order. */
void race_init_car_positions(struct RacePosition *cars, int count)
{
    int empty = -1;
    int i;
    signed char *p;
    for (i = 5, p = &g_race_car_rank_order[i]; i >= 0; --i, --p)
        *p = empty;
    for (i = 0; ; ++i) {
        struct RacePosition *car;
        if (i >= count) return;
        car = cars;
        car += i;
        car->progress.position = i + 1;
        g_race_car_rank_order[i] = i;
    }
}

extern int race_simulation_fps;
extern unsigned char g_race_type_selection;
extern short gt_sin_tbl[];
extern int fixed_mul_q12_trunc(int a, int b);
extern int fixed_mul_q12_floor64(int, int);
extern unsigned int *get_course_entry(int);

/* Combines wheel slip, damper velocity, surface roughness, and impact impulses
 * in Q12 fixed point to drive controller vibration and tire dust intensity. */
void race_update_car_feedback(struct RaceProgress *car)
{
    int i;
    unsigned int dust;
    int base_vib, damper_vib, surface_vib, hit_vib;
    int resist, drive, vib;
    struct RaceEntries *ctx = &g_race_context;
    struct RaceEntry *entry;

    entry = ctx->entries;
    dust = 0;
    damper_vib = 0;
    surface_vib = 0;
    hit_vib = 0;
    drive = fixed_mul_q12_floor64(car->wheel[0].drive_feedback_input + car->wheel[1].drive_feedback_input,
                          ((car->wheel[0].slip * car->wheel[0].slip >> 12) +
                           (car->wheel[1].slip * car->wheel[1].slip >> 12)) / 2 + 409);
    if (drive < 0)
        drive = -drive;
    drive = drive * 2 / 3;
    if (drive > 1365)
        drive = 1365;
    resist = car->wheel[0].f5c + car->wheel[1].f5c;
    resist /= 12;
    resist = fixed_mul_q12_floor64(resist, resist);
    if (resist > 1365)
        resist = 1365;
    base_vib = drive + resist;
    if (car->f73e == race_simulation_fps || car->held_impact_strength < car->impact_strength)
        car->held_impact_strength = car->impact_strength;
    else if (car->f73e < race_simulation_fps * 3 / 5)
        car->held_impact_strength = 0;
    if (car->held_impact_strength != 0)
        hit_vib = (car->held_impact_strength << 3) + 1024;

    for (i = 0; ; i++) {
        struct RaceWheel *w;
        struct RaceWheel *sample;
        int surface, offroad;
        short slip;
        int level;
        int add;

        if (i >= 4)
            break;
        w = &car->wheel[i];
        if (!car->suppress_road_feedback) {
            if (w->f4c > 0) {
                int v = w->f4c / 12;
                if (v > 4096)
                    v = 4096;
                damper_vib += v;
            }
            if (i < 2 && w->surface == 1) {
                int v = fixed_mul_q12_trunc(w->load / 8, car->f6a4 / 64);
                if (v < 0)
                    v = -v;
                if (v > 1024)
                    v = 1024;
                surface_vib += v;
            }
        }
        offroad = 0;
        if (w->load == 0) {
            w->f1d = 0;
            w->f1c = 0;
            w->f1f = 0;
            w->f1e = 255;
            continue;
        }
        surface = w->surface;
        sample = &car->wheel[i];
        if (surface <= 5)
            offroad = surface >= 2;
        slip = w->slip;
        if (slip >= 0) {
            slip = slip >> 5;
            if (slip > 127)
                slip = 127;
        } else {
            slip = -slip >> 5;
            if (slip < -128)
                slip = -128;
        }
        level = fixed_mul_q12_trunc((gt_sin_tbl + 1024)[sample->angle & 0xfff], sample->planar_velocity_y) +
                fixed_mul_q12_trunc(gt_sin_tbl[sample->angle & 0xfff], sample->f2c);
        if (w->surface != 1) {
            level = g_race_feedback_table.skid_velocity_scale * level >> 12;
            level = level * level >> 12;
            if (level > g_race_feedback_table.skid_velocity_cap)
                level = g_race_feedback_table.skid_velocity_cap;
            add = 0;
            if (slip > 0) {
                if (sample->f2c < -2276 || sample->f2c > 2276) {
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
            w->f1d = level;
            w->f1f = 0;
            if (offroad) {
                int v = (w->speed_scale_q12 >> 5) + 64;
                if (v > 255)
                    v = 255;
                w->f1f = v;
            }
        } else {
            int v = (w->load >> 5) - 64;
            if (v < 0)
                v = 0;
            if (v > 255)
                v = 255;
            w->f1d = v;
            v = w->f2c;
            if (v < 0)
                v = -v;
            v = (v >> 10) - 32;
            if (v < 0)
                v = 0;
            else if (v > 255)
                v = 255;
            w->f1f = v;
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
            if (*(unsigned short *)(get_course_entry(((unsigned char *)entry)[0x5d2c]) + 2) & 4)
                dust >>= 1;
        }
        if (level < g_race_feedback_table.dust_total_threshold[offroad])
            level = 0;
        if (level != 0) {
            int t = w->f1e + (DRIVE_SCRATCH->dt * w->speed_scale_q12 >> 16);
            if (t >= g_race_feedback_table.dust_emission_interval[offroad]) {
                w->f1e = 0;
            } else {
                level = 0;
                w->f1e = t;
            }
        } else {
            w->f1e = 255;
        }
        w->f1c = level;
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
    if (car->f73e > race_simulation_fps * 4 / 5)
        car->impact_vibration_active = 1;

    if (car->drive.f02 != 1) {
        int rpm = car->f61e;
        int pitch, scale, gain;
        if (rpm > 4096)
            rpm = 4096;
        scale = rpm - 1536;
        pitch = (rpm * 3 + 4096) >> 7;
        if (scale < 0)
            scale = -scale;
        scale += 1536;
        if (car->f619 != 1) {
            gain = 2048;
        } else {
            struct RaceDrive *d = &car->drive;
            gain = (int)(((long long)d->ratio[car->gear] << 12) / d->ratio[1]);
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
        if (car->f45e == 2) {
#if GT2_LOCALE_JP
            extern unsigned char g_split_recording_disabled;
            if (!g_race_type_selection && !g_split_recording_disabled)
                quiet = 1;
#else
            struct RaceEntries *state = &g_race_context;
            struct RaceEntry *player = state->entries;
            
            if (!player->flag && (!g_race_type_selection || !((unsigned char *)player)[0x5d2e]))
                quiet = 1;
#endif
        }
        if (quiet) {
            int j;
            for (j = 0; ; j++) {
                struct RaceWheel *wheel;
                if (j >= 4)
                    break;
                wheel = &car->wheel[j];
                wheel->f1d = 0;
                wheel->f1c = 0;
                wheel->f1f = 0;
            }
            car->engine_feedback_pitch = 0;
            car->f759 = 0;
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

extern int fixed_mul_q12_low32_trunc(int a, int b);
/* Project axle and lateral wheel dimensions onto the vertical axis for all four wheels. */
void race_compute_wheel_vertical_offsets(short *p)
{
    int a, b, c, d;
    a = fixed_mul_q12_low32_trunc(p[822], p[6]);
    b = fixed_mul_q12_low32_trunc(p[822], p[7]);
    c = fixed_mul_q12_low32_trunc(p[826], p[12]);
    d = fixed_mul_q12_low32_trunc(p[826], p[13]);
    p[580] = a - c;
    p[632] = c + a;
    p[684] = -d - b;
    p[736] = d - b;
}

static void race_compute_wheel_planar_offsets(short *);
/* Project axle and lateral wheel dimensions onto both planar axes for all four wheels. */
static void race_compute_wheel_planar_offsets(short *p)
{
    int a, b, c, d, e, f, g, h;
    a = fixed_mul_q12_low32_trunc(p[820], p[6]);
    b = fixed_mul_q12_low32_trunc(p[821], p[6]);
    c = fixed_mul_q12_low32_trunc(p[820], p[7]);
    d = fixed_mul_q12_low32_trunc(p[821], p[7]);
    e = fixed_mul_q12_low32_trunc(p[824], p[12]);
    f = fixed_mul_q12_low32_trunc(p[825], p[12]);
    g = fixed_mul_q12_low32_trunc(p[824], p[13]);
    h = fixed_mul_q12_low32_trunc(p[825], p[13]);
    p[578] = a - e;
    p[579] = b - f;
    p[630] = e + a;
    p[631] = f + b;
    p[682] = -g - c;
    p[683] = -h - d;
    p[734] = g - c;
    p[735] = h - d;
}

/* Refresh all three components of each wheel's offset from the car position. */
void race_compute_wheel_offsets(short *p)
{
    race_compute_wheel_vertical_offsets(p);
    race_compute_wheel_planar_offsets(p);
}

struct WheelContact {
    int f00;
    int surface_result_word;
    unsigned short track_node;
    char pad0a[2];
    int pos[3];
};

/* Refresh planar wheel offsets and stage four contact positions and track-node hints per car in scratchpad memory. */
void race_prepare_wheel_surface_queries(struct RacePosition *cars, int count)
{
    int i, j;
    unsigned long scratch = PSX_SCRATCHPAD_BASE;

    for (i = 0; ; i++) {
        struct RaceProgress *car;
        if (i >= count)
            break;
        car = &cars[i].progress;
        race_compute_wheel_planar_offsets((short *)car);
    }
    for (i = 0; ; i++) {
        struct RaceProgress *car;
        if (i >= count)
            break;
        car = &cars[i].progress;
        for (j = 0; ; j++) {
            struct RaceWheel *w;
            struct WheelContact *contact;
            int off;
            int v;
            if (j >= 4)
                break;
            w = &car->wheel[j];
            v = fixed_mul_q12_floor64(race_compute_planar_magnitude(w->f2c, w->planar_velocity_y), 82);
            if (v > 4096)
                v = 4096;
            off = i * 96 + j * 24;
            contact = (struct WheelContact *)(off + scratch);
            w->speed_scale_q12 = v;
            contact->pos[0] = (car->pos[0] + w->offset[0]) << 4;
            contact->pos[1] = (car->pos[2] + w->offset[2]) << 4;
            contact->pos[2] = (car->pos[1] + w->offset[1]) << 4;
            contact->track_node = car->track_node;
        }
    }
}

/* Query the current course for each staged wheel contact, storing results in the scratchpad records. */
void race_query_wheel_surfaces(void *state, int count)
{
    int i, j;
    for (i = 0; ; ++i) {
        struct WheelContact *wheel;
        int row;
        if (i >= count)
            break;
        row = i * 96 + 4;
        for (j = 0, wheel = (struct WheelContact *)(row + PSX_SCRATCHPAD_BASE); ; ++j) {
            if (j < 4) {
                race_query_track_surface(&g_race_context, wheel);
                ++wheel;
            } else {
                break;
            }
        }
    }
}

extern unsigned char g_race_block_base;

struct SurfaceHit {
    int header;
    unsigned char surface, detail, flags, pad;
    unsigned short node;
    short pad6;
    int x, y, z, height;
};
struct SurfaceSettings {
    char pad[10];
    unsigned char mode;
};

/* Smooth sampled wheel heights, synthesize surface bumps and evaluate four-wheel conditions for timed car states. */
void race_apply_wheel_surface_results(struct RacePosition *cars, int count)
{
    int i, j;
    unsigned long scratch = PSX_SCRATCHPAD_BASE;
    for (i = 0; ; ++i) {
        struct RaceProgress *car;
        int missing, rough, flagged;
        struct SurfaceHit *row;
        if (i >= count) break;
        missing = 0;
        rough = 0;
        flagged = 0;
        car = &cars[i].progress;
        row = (struct SurfaceHit *)(i * 96 + scratch);
        car->track_node = row->node;
        for (j = 0; ; ++j) {
            struct SurfaceHit *hit;
            struct RaceWheel *w;
            int height, amp, freq, x, z, a, b, wave;
            if (j >= 4) break;
            w = &car->wheel[j];
            hit = (struct SurfaceHit *)((i * 96 + j * 24) + scratch);
            height = hit->height;
            if (height != 0x7fffffff) {
#if GT2_VIDEO_PAL
                w->height = ((height >> 4) + w->height) >> 1;
#else
                w->height = (height + w->last_height) >> 5;
#endif
                w->last_height = height;
                w->surface = hit->surface;
                w->surface_detail = hit->detail;
                if (hit->flags & 2) ++flagged;
                if (w->surface >= 2) ++rough;
                if (w->surface == 6) {
                    w->surface = 5;
                    ++missing;
                }
                amp = race_surface_wave_amplitude[w->surface];
                if (amp) {
                    freq = race_surface_wave_frequency[w->surface];
                    x = hit->x;
                    z = hit->z;
                    a = fixed_mul_q12_floor64(freq, x);
                    b = fixed_mul_q12_floor64(freq, z);
                    wave = gt_sin_tbl[a & 4095] + (gt_sin_tbl + 1024)[b & 4095];
                    if (race_surface_wave_scale_flags[w->surface]) wave = fixed_mul_q12_low32_trunc(wave, w->speed_scale_q12);
                    w->bump = (wave * amp) >> 12;
                } else w->bump = 0;
            } else {
                ++missing;
                w->bump = 0;
            }
        }
        if (flagged && race_is_outside_modes_3_and_6()) car->flags |= 16;
        else car->flags &= ~16;
        if (car_is_eligible_for_mode_3_or_6(car) == 1 && !car->f6fa) {
            int trigger = 0;

            if (missing == 4) {
                car->f6fb = 255;
                trigger = 1;
            } else if (flagged == 4 && race_is_distance_in_pit_lane(car->distance, 0)) {
                ++car->f6fb;
                trigger = 1;
            } else {
                unsigned char *base = &g_race_block_base;
                struct SurfaceSettings *settings = (struct SurfaceSettings *)(base + 0xbf7c);
                if (settings->mode == 3 && rough == 4) {
                    ++car->f6fb;
                    trigger = 1;
                }
            }
            if (!trigger) car->f6fb = 0;
            else if (car->f6fb) {
                race_set_timed_car_state(car->id, 2);
                car->f6fa = 2;
            }
        }
    }
}
short race_surface_wave_amplitude[8] = { 0, 0, 253, 512, 40, 20, 0, 0 };
short race_surface_wave_frequency[8] = { 512, 512, 2048, 2048, 2048, 2048, 1024, 512 };
unsigned char race_surface_wave_scale_flags[8] = { 0, 0, 1, 1, 1, 1, 1, 1 };

