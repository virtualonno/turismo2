/*
 * Powertrain simulation: differential decoding, transmission shift schedules,
 * 500 RPM hysteresis rev limiter, turbo boost curve, and lap-finish checks.
 */
#include "race_block.h"
#include "psx_scratchpad.h"
#include "ovl0_sim_internal.h"

char race_differential_type_codes[8] = "frnmhvyt";

void race_decode_differential_type_codes(void *setup_data)
{
    struct S {
        char pad[0x184];
        char differential_types[2];
    };
    struct S *car = (struct S *)setup_data;
    unsigned int j;

    for (j = 0; ; j++) {
        int i;
        char val;
        char res;

        if (j >= 2)
            break;
        val = car->differential_types[j];
        res = val;
        for (i = 0; i < 8; i++) {
            if (race_differential_type_codes[i] == val) {
                res = i;
                break;
            }
        }
        car->differential_types[j] = res;
    }
}

/* Convert differential indices 0 through 7 to setup letters without changing other values. */
void race_encode_differential_type_codes(unsigned char *data)
{
    unsigned int i;
    unsigned char *p;

    for (i = 0; i < 2; i++) {
        p = data + i;
        p[0x184] = p[0x184] > 7 ? p[0x184] :
            ((unsigned char *)race_differential_type_codes)[p[0x184]];
    }
}

extern unsigned int calculateGearRatios(void *data, unsigned int target_speed, unsigned int gear_ratios_address);

static int race_try_recalculate_gear_ratios(void *setup)
{
    struct S {
        char pad0[0x18];
        short gear_ratios[8];
        char pad28[0x1aa - 0x28];
        unsigned char auto_gearing_enabled;
        unsigned char target_speed_code;
    };
    struct S *s = (struct S *)setup;
    int val;
    int i;

    if (s->auto_gearing_enabled == 0 || s->target_speed_code == 0)
        return 0;
    if (s->target_speed_code == 255)
        val = 255;
    else
        val = s->target_speed_code * 10;
    for (i = 0; i < 8; i++)
        s->gear_ratios[i] = -1;
    calculateGearRatios(s, val, s->gear_ratios);
    return 1;
}

extern int resolve_drivetrain_settings(unsigned char *, unsigned char *, unsigned char *, short *, short *);
extern short calculate_tire_dimensions_q12(unsigned char *, int, short *, short *, short *);

struct DriveSpec {
    char pad[24];
    short ratios[8];
    short final_drive;
    unsigned char count;
    unsigned char field_2b;
    char pad2[5];
    unsigned char limit;
    char pad3[2];
    unsigned char rpm[16];
    char pad4[25];
    unsigned char idle;
    char pad5[6];
    unsigned char inertia[2];
    char pad6[37];
    unsigned char torque;
    char pad7[246];
    unsigned char shaft[2];
    char differential[2];
    unsigned char preload[2];
    unsigned char accel[2];
    unsigned char decel[2];
};

struct Transmission {
    unsigned char mode, pad, count, axle;
    short amount, limit, field_8;
    unsigned char differential[2];
    int preload[2], accel[2], decel[2];
    unsigned short idle, redline;
    short shift[6];
    int ratio[8], wheel_ratio[8];
    short radius[2], inverse[2], width[2], sidewall[2];
    short torque, peak;
    int scale[2], inertia[2], inverse_total, field_9c;
    short wheel_inertia[2];
};

/* Decodes drivetrain layout and differential codes, computes per-gear wheel
 * ratios and rotational inertias, and derives automatic upshift RPM points. */
void race_build_transmission_data(struct DriveSpec *spec, struct Transmission *gears, EngineCurve *eng, int build_flags)
{
    int inertia[2], total[2];
    int i, j, peak;

    resolve_drivetrain_settings((unsigned char *)spec, &gears->mode, &gears->axle, &gears->amount, &gears->limit);
    {
        unsigned int axle;
        for (axle = 0; ; axle++) {
            int k;
            char type, value;
            if (axle >= 2)
                break;
            type = spec->differential[axle];
            value = type;
            for (k = 0; k < 8; k++) {
                if (race_differential_type_codes[k] == type) {
                    value = k;
                    break;
                }
            }
            gears->differential[axle] = value;
        }
    }

    switch (gears->mode) {
    case 0:
        if (gears->differential[0])
            gears->differential[0] = 0;
        if (!gears->differential[1])
            gears->differential[1] = 2;
        break;
    case 1:
        if (!gears->differential[0])
            gears->differential[0] = 2;
        if (gears->differential[1])
            gears->differential[1] = 0;
        break;
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
        if (!gears->differential[0])
            gears->differential[0] = 2;
        if (!gears->differential[1])
            gears->differential[1] = 2;
        break;
    }

    {
        unsigned int axle;
        for (axle = 0; ; axle++) {
            int type;
            if (axle >= 2)
                break;
            type = gears->differential[axle];
            switch (type) {
            case 0:
            case 1:
            case 2:
                gears->preload[axle] = 0;
                gears->accel[axle] = 0;
                gears->decel[axle] = 0;
                break;
            case 3:
            case 4:
                gears->preload[axle] = spec->preload[axle] * 160564 / 4096;
                gears->accel[axle] = (spec->accel[axle] << 12) / 100;
                gears->decel[axle] = (spec->decel[axle] << 12) / 100;
                break;
            case 5:
                gears->preload[axle] = fixed_mul_q12_trunc(spec->preload[axle] << 12, spec->preload[axle] << 12);
                gears->accel[axle] = spec->accel[axle] * 160564 / 40960;
                gears->decel[axle] = 0;
                break;
            case 6:
                gears->preload[axle] = spec->preload[axle] * 160564 / 4096;
                gears->accel[axle] = (spec->accel[axle] << 12) / 100;
                gears->decel[axle] = (spec->decel[axle] << 12) / 100;
                break;
            case 7:
                gears->preload[axle] = (spec->preload[axle] << 12) / 100;
                gears->accel[axle] = (spec->accel[axle] << 12) / 100;
                gears->decel[axle] = (spec->decel[axle] << 12) / 100;
                break;
            }
        }
    }

    ((int (*)(void *, int))race_try_recalculate_gear_ratios)(spec, build_flags);
    {
        int count;
        gears->count = spec->count;
        count = gears->count;
        for (i = 0; i <= count; i++)
            ;
    }
    for (i = 0; i <= gears->count; i++)
        gears->ratio[i] = (long long)spec->ratios[i] * ((long long)spec->final_drive << 12) / 1000000;
    for (i = gears->count + 1; i < 8; i++)
        ;
    calculate_tire_dimensions_q12((unsigned char *)spec, 0, &gears->radius[0], &gears->width[0], &gears->sidewall[0]);
    calculate_tire_dimensions_q12((unsigned char *)spec, 1, &gears->radius[1], &gears->width[1], &gears->sidewall[1]);
    if (gears->radius[0])
        gears->inverse[0] = 0x1000000 / gears->radius[0];
    if (gears->radius[1])
        gears->inverse[1] = 0x1000000 / gears->radius[1];

    inertia[0] = spec->inertia[0];
    inertia[1] = spec->inertia[1];
    {
        int axle;
        for (axle = 0; axle < 2; axle++) {
            if (inertia[axle]) {
                gears->scale[axle] = fixed_div_shift(gears->radius[axle], inertia[axle] << 4, 0);
                gears->wheel_inertia[axle] = fixed_mul_q12_trunc(inertia[axle], fixed_mul_q12_trunc(gears->inverse[axle], gears->inverse[axle]));
            }
        }
    }
    if (spec->field_2b) {
        gears->field_8 = (spec->field_2b << 6) / 100;
        gears->field_9c = 0xfeb0000 / (spec->field_2b << 2);
    }
    {
        unsigned int axle;
        for (axle = 0; axle < 2; axle++) {
            total[axle] = spec->shaft[axle] << 4;
            total[axle] = total[axle] * spec->final_drive / 1000;
            total[axle] += inertia[axle] << 5;
            gears->inertia[axle] = total[axle];
        }
    }
    gears->inverse_total = fixed_div_shift(4096, total[0] + total[1], 0);
    peak = 0;
    gears->idle = spec->idle * 10;
    gears->redline = spec->limit * 100;
    for (i = 0; ; i++) {
        int value;
        if (i >= eng->count)
            break;
        value = eval_engine_curve_clamped(eng, eng->xs[i]);
        if (peak < value)
            peak = value;
    }
    gears->peak = peak * 15 / 10;
    gears->torque = spec->torque * 160564 / 4096;
    for (i = 0; i <= gears->count; i++)
        gears->wheel_ratio[i] = fixed_div_shift(gears->ratio[i], gears->radius[gears->axle] * 25736 >> 12, 0);

    if (gears->count == 2)
        gears->ratio[2] = (spec->ratios[2] << 12) / spec->ratios[1];
    if (gears->count == 2)
        gears->idle = eng->min_rpm;
    else if (gears->idle - 500 < eng->min_rpm)
        gears->idle = eng->min_rpm + 500;
    if (gears->count == 2) {
        int i, peak = 0;
        j = eng->count - 1;
        for (i = 0; i < eng->count; i++) {
            if (peak < eng->ys[i]) {
                peak = eng->ys[i];
                j = i;
            }
        }
        gears->shift[0] = spec->rpm[j] * 100;
    } else {
        for (i = 1; ; i++) {
            int speed, value;
            if (i >= gears->count)
                break;
            speed = (gears->redline << 12) / 60;
            value = fixed_mul_q12_trunc(speed,
                                 fixed_div_shift(gears->ratio[i + 1], gears->ratio[i], 0));
            value = value * 60 / 4096;
            if (gears->idle + 1000 < value)
                gears->shift[i - 1] = value - 500;
            else
                gears->shift[i - 1] = gears->idle + 500;
        }
    }
}

void race_store_car_motion_record(void *snapshot, void *car)
{
    struct WheelSnapshot {
        int raw[7];
    };
    struct BodySnapshot {
        int raw[26];
    };
    struct CarSnapshot {
        struct BodySnapshot body;
        struct WheelSnapshot wheels[4];
    };
    struct CarWheel {
        struct WheelSnapshot snap;
        char pad[76];
    };
    struct CarState {
        char data[1120];
        struct CarWheel wheels[4];
        struct BodySnapshot body;
    };
    struct CarSnapshot *dst = (struct CarSnapshot *)snapshot;
    struct CarState *src = (struct CarState *)car;
    int i;

    for (i = 0; i < 4; i++) {
        dst->wheels[i] = src->wheels[i].snap;
    }
    dst->body = src->body;
}

void race_restore_car_motion_record(void *car, void *snap)
{
    struct WheelSnapshot {
        int f00, f04, f08, f0c, f10, f14, f18;
    };
    struct BodySnapshot {
        int pad00[17];
        short rot_x, rot_z, rot_y;
        char pad4a[30];
    };
    struct CarSnapshot {
        struct BodySnapshot body;
        struct WheelSnapshot wheels[4];
    };
    struct CarWheel {
        struct WheelSnapshot snap;
        char pad[76];
    };
    struct CarState {
        char pad000[1116];
        char clear_start[4];
        struct CarWheel wheels[4];
        struct BodySnapshot body;
        short basis0[4];
        short basis1[4];
        short basis2[4];
        char pad680[49];
        unsigned char f6b1, f6b2, f6b3;
        char pad6b4[178];
        short f766;
        char pad768[2];
        short f76a;
        unsigned char f76c[8];
        char pad774[25];
        unsigned char f78d;
    };
    int i;
    unsigned char *slot;

    memset(((struct CarState *)car)->clear_start, 0, 828);
    for (i = 0; i < 4; i++) {
        ((struct CarState *)car)->wheels[i].snap = ((struct CarSnapshot *)snap)->wheels[i];
    }
    ((struct CarState *)car)->body = ((struct CarSnapshot *)snap)->body;
    ((struct CarState *)car)->f766 = 0x1000;
    ((struct CarState *)car)->f6b1 = 0;
    if (((struct CarState *)car)->wheels[0].snap.f08 +
        ((struct CarState *)car)->wheels[1].snap.f08 +
        ((struct CarState *)car)->wheels[2].snap.f08 +
        ((struct CarState *)car)->wheels[3].snap.f08 == 0) {
        ((struct CarState *)car)->f6b1 = 1;
    }
    ((struct CarState *)car)->f6b2 = race_initial_car_reverse_index(0);
    ((struct CarState *)car)->f78d = 0;
    build_orientation_axes_q12(((struct CarState *)car)->basis0,
                  ((struct CarState *)car)->basis1,
                  ((struct CarState *)car)->basis2,
                  ((struct CarState *)car)->body.rot_x,
                  ((struct CarState *)car)->body.rot_z,
                  ((struct CarState *)car)->body.rot_y);
    car_update_ground_pose_from_wheels(car);
    race_compute_wheel_offsets(car);
    car_update_local_and_wheel_velocities(car);
    race_update_engine_rpm_clamped((struct RaceCarMotion *)car);
    race_car_reset_rotation_history((struct RaceCarMotion *)car);
    ((struct CarState *)car)->f6b3 = 0;
    car_compute_world_corners(car);
    car_copy_current_corners_to_previous(car);
    i = 7;
    slot = (unsigned char *)car + i;
    for (; i >= 0; i--) {
        slot[1900] = 0;
        slot--;
    }
    ((struct CarState *)car)->f76a = 0;
}

/* Return net drive torque after engine drag. Cut drive at maximum RPM and resume below maximum RPM minus 500. */
int race_compute_throttle_output(struct RaceCarMotion *car, int effective_throttle_q12)
{
    EngineCurve *engine = &((struct RaceCarMotion *)car)->data.engine;
    int drive = 0;

    if (!((unsigned char *)car)[1565]) {
        if (((struct RaceCarMotion *)car)->rpm >= engine->max_rpm) {
            ((unsigned char *)car)[1565] = 1;
        }
    } else {
        if (((struct RaceCarMotion *)car)->rpm < engine->max_rpm - 500) {
            ((unsigned char *)car)[1565] = 0;
        }
    }
    if (!((unsigned char *)car)[1565]) {
        drive = fixed_mul_q12_floor64(effective_throttle_q12, *(int *)(1808 + (char *)car) + *(int *)((char *)car + 1812));
    }
    return drive - *(int *)((char *)car + 1812);
}

/* Advance turbo spool and boost state, apply the effective throttle, and return net engine torque. */
int race_compute_engine_output(struct RaceCarMotion *car, int throttle_q12)
{
    EngineCurve *engine = &car->data.engine;
    int eff_throttle = throttle_q12;
    int torque;

    if (engine->boost_limit == 0) {
        car->boost_gain = eff_throttle;
        car->boost_level = 0;
    } else {
        int max_boost;
        int target_rpm;
        int cur_boost;
        int boost_throttle;
        int vac;
        int i;

        max_boost = eval_turbo_boost_clamped(engine, car->rpm, car->rpm);
        target_rpm = (car->boost_gain * car->rpm) >> 12;
        target_rpm = ((long long)target_rpm << 12) / max_boost;
        i = 0;
        for (;;) {
            int diff;
            if (i >= 2)
                break;
            if (engine->boost_peak[i] != 0) {
                diff = target_rpm - car->boost_rpm[i];
                car->boost_rpm[i] += fixed_mul_q16_floor64(
                    fixed_mul_q12_floor64(diff, engine->boost_spool_rate[i]),
                    DRIVE_SCRATCH->dt);
                if (car->boost_rpm[i] < 0)
                    car->boost_rpm[i] = 0;
            }
            i++;
        }
        cur_boost = eval_turbo_boost_clamped(engine, car->boost_rpm[0], car->boost_rpm[1]);
        boost_throttle = (eff_throttle * cur_boost) >> 12;
        vac = 2048 - car->rpm / 4;
        if (vac < 256)
            vac = 256;
        car->boost = (car->boost + (boost_throttle + (((4096 - eff_throttle) * vac) >> 12))) / 2;
        if (car->boost_delta == 0) {
            if (throttle_q12 < 3584) {
                car->boost_delta = (car->boost_gain - 6144) / 2;
                if (car->boost_delta > 4096) {
                    car->boost_delta = 4096;
                } else if (car->boost_delta <= 0) {
                    car->boost_delta = 1;
                }
            }
        } else if (car->boost_delta == -1) {
            if (throttle_q12 > 3840) {
                car->boost_delta = 0;
            }
        } else {
            car->boost_delta = -1;
        }
        car->boost_gain = boost_throttle;
        if (boost_throttle >= max_boost) {
            eff_throttle = 4096;
        } else {
            eff_throttle = (boost_throttle << 12) / max_boost;
        }
        car->previous_rpm = car->boost_rpm[0];
        if (car->previous_rpm < car->boost_rpm[1]) {
            car->previous_rpm = car->boost_rpm[1];
        }
    }
    torque = race_compute_throttle_output(car, eff_throttle);
    if (engine->boost_limit != 0) {
        int val = car->boost_gain - GT2_BOOST_GAIN_BIAS;
        if (val <= 0 || torque <= 0) {
            car->boost_level = 0;
        } else {
            int level;
            /* SCPS-10116 normalized torque < 2352 by * 2352 >> 12 instead of the
             * Q12 reciprocal * 7133 >> 12 (4096^2 / 2352); fixed on all later builds. */
            if (torque >= 2352) {
                level = val;
            } else {
                level = (torque * GT2_BOOST_TORQUE_FACTOR) >> 12;
                level = (val * level) >> 12;
            }
            level = (level * level) >> GT2_BOOST_SQUARE_SHIFT;
            if (level > 255) {
                level = 255;
            }
            car->boost_level = level;
        }
    }
    return torque;
}

/* Check the global finish condition or the car's lap threshold, requiring one additional lap count in the first half of the course. */
unsigned int race_car_check_finish_condition(RaceCarStateView *car)
{
    struct RaceEntriesBlock {
        char pad[16];
        unsigned int *course_length;
        char rest[0xb534 - 20];
    };
    int j = 1;
    int laps;

    if (race_active_block(&g_race_block_base)->lap_limit == 0 || (car->finish_flags & 2) != 0)
        return 0;
    if (race_check_finish_condition() != 0)
        return 1;
    laps = race_active_block(&g_race_block_base)->lap_limit;
    if (car->track_dist < (*((struct RaceEntriesBlock *)&g_race_context)[j].course_length >> 1))
        laps++;
    return car->current_lap >= laps;
}

/* Select the inactive, constant or ramp phase from the frame timer and return its envelope value. */
int race_evaluate_car_timer_envelope(int timer_frames, int *out_mode)
{
    if (timer_frames >= race_simulation_fps * 5 - race_simulation_fps / 2) {
        *out_mode = 1;
        return (race_simulation_fps * 5 - timer_frames) * 1228 / (race_simulation_fps / 2);
    }
    if (timer_frames >= race_simulation_fps / 2) {
        *out_mode = 2;
        return 1228;
    }
    *out_mode = 0;
    return 0;
}
