/*
 * Powertrain simulation: differential decoding, transmission shift schedules,
 * 500 RPM hysteresis rev limiter, turbo boost curve, and lap-finish checks.
 */
#include "race/race_block.h"
#include "psx_scratchpad.h"
#include "../ovl0_sim_internal.h"
#include "race/race_context.h"

char race_differential_type_codes[8] = "frnmhvyt";

void race_decode_differential_type_codes(struct RaceCarSpec *spec)
{
    unsigned int j;

    for (j = 0; ; j++) {
        int i;
        char val;
        char res;

        if (j >= 2)
            break;
        val = spec->differential[j];
        res = val;
        for (i = 0; i < 8; i++) {
            if (race_differential_type_codes[i] == val) {
                res = i;
                break;
            }
        }
        spec->differential[j] = res;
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

static int race_try_recalculate_gear_ratios(struct RaceCarSpec *spec, int unused_build_flags)
{
    int val;
    int i;

    if (spec->auto_gearing_enabled == 0 || spec->target_speed_code == 0)
        return 0;
    if (spec->target_speed_code == 255)
        val = 255;
    else
        val = spec->target_speed_code * 10;
    for (i = 0; i < 8; i++)
        spec->gear_ratios[i] = -1;
    calculateGearRatios(spec, val, spec->gear_ratios);
    return 1;
}

/* Decodes drivetrain layout and differential codes, computes per-gear wheel
 * ratios and rotational inertias, and derives automatic upshift RPM points. */
void race_build_transmission_data(struct RaceCarSpec *spec, struct RaceCarTransmission *gears, EngineCurve *eng, int build_flags)
{
    enum {
        DIFFERENTIAL_TYPE_OPEN = 0,
        DIFFERENTIAL_TYPE_LSD_1 = 1,
        DIFFERENTIAL_TYPE_LSD_2 = 2,
        DIFFERENTIAL_TYPE_LSD_3 = 3,
        DIFFERENTIAL_TYPE_LSD_4 = 4,
        DIFFERENTIAL_TYPE_LSD_5 = 5,
        DIFFERENTIAL_TYPE_LSD_6 = 6,
        DIFFERENTIAL_TYPE_LSD_7 = 7
    };
    int inertia[2], total[2];
    int i, j, peak;

    resolve_drivetrain_settings((unsigned char *)spec, &gears->drivetrain_type, &gears->driven_axle_mode, &gears->torque_split, &gears->differential_slip_limit);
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

    switch (gears->drivetrain_type) {
    case CAR_DRIVE_RWD:
        if (gears->differential[0])
            gears->differential[0] = 0;
        if (!gears->differential[1])
            gears->differential[1] = 2;
        break;
    case CAR_DRIVE_FWD:
        if (!gears->differential[0])
            gears->differential[0] = 2;
        if (gears->differential[1])
            gears->differential[1] = 0;
        break;
    case CAR_DRIVE_AWD_FRONT_PRIMARY:
    case CAR_DRIVE_AWD_CENTER_DIFF:
    case CAR_DRIVE_AWD_VARIABLE:
    case CAR_DRIVE_AWD_REAR_VARIABLE:
    case CAR_DRIVE_AWD_TORQUE_SPLIT:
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
            case DIFFERENTIAL_TYPE_OPEN:
            case DIFFERENTIAL_TYPE_LSD_1:
            case DIFFERENTIAL_TYPE_LSD_2:
                gears->preload[axle] = 0;
                gears->accel[axle] = 0;
                gears->decel[axle] = 0;
                break;
            case DIFFERENTIAL_TYPE_LSD_3:
            case DIFFERENTIAL_TYPE_LSD_4:
                gears->preload[axle] = spec->lsd_preload[axle] * 160564 / 4096;
                gears->accel[axle] = (spec->lsd_accel[axle] << 12) / 100;
                gears->decel[axle] = (spec->lsd_decel[axle] << 12) / 100;
                break;
            case DIFFERENTIAL_TYPE_LSD_5:
                gears->preload[axle] = fixed_mul_q12_trunc(spec->lsd_preload[axle] << 12, spec->lsd_preload[axle] << 12);
                gears->accel[axle] = spec->lsd_accel[axle] * 160564 / 40960;
                gears->decel[axle] = 0;
                break;
            case DIFFERENTIAL_TYPE_LSD_6:
                gears->preload[axle] = spec->lsd_preload[axle] * 160564 / 4096;
                gears->accel[axle] = (spec->lsd_accel[axle] << 12) / 100;
                gears->decel[axle] = (spec->lsd_decel[axle] << 12) / 100;
                break;
            case DIFFERENTIAL_TYPE_LSD_7:
                gears->preload[axle] = (spec->lsd_preload[axle] << 12) / 100;
                gears->accel[axle] = (spec->lsd_accel[axle] << 12) / 100;
                gears->decel[axle] = (spec->lsd_decel[axle] << 12) / 100;
                break;
            }
        }
    }

    race_try_recalculate_gear_ratios(spec, build_flags);
    {
        int count;
        gears->count = spec->gear_count;
        count = gears->count;
        for (i = 0; i <= count; i++)
            ;
    }
    for (i = 0; i <= gears->count; i++)
        gears->gear_ratios[i] = (long long)spec->gear_ratios[i] * ((long long)spec->final_drive << 12) / 1000000;
    for (i = gears->count + 1; i < 8; i++)
        ;
    calculate_tire_dimensions_q12((unsigned char *)spec, 0, &gears->wheel_radius_q12[0], &gears->tire_width[0], &gears->tire_sidewall[0]);
    calculate_tire_dimensions_q12((unsigned char *)spec, 1, &gears->wheel_radius_q12[1], &gears->tire_width[1], &gears->tire_sidewall[1]);
    if (gears->wheel_radius_q12[0])
        gears->inv_wheel_radius_q12[0] = 0x1000000 / gears->wheel_radius_q12[0];
    if (gears->wheel_radius_q12[1])
        gears->inv_wheel_radius_q12[1] = 0x1000000 / gears->wheel_radius_q12[1];

    inertia[0] = spec->wheel_inertia[0];
    inertia[1] = spec->wheel_inertia[1];
    {
        int axle;
        for (axle = 0; axle < 2; axle++) {
            if (inertia[axle]) {
                gears->axle_drive_scale[axle] = fixed_div_shift(gears->wheel_radius_q12[axle], inertia[axle] << 4, 0);
                gears->wheel_inertia[axle] = fixed_mul_q12_trunc(inertia[axle], fixed_mul_q12_trunc(gears->inv_wheel_radius_q12[axle], gears->inv_wheel_radius_q12[axle]));
            }
        }
    }
    if (spec->flywheel_mass_percent) {
        gears->flywheel_mass_q6 = (spec->flywheel_mass_percent << 6) / 100;
        gears->flywheel_inertia = 0xfeb0000 / (spec->flywheel_mass_percent << 2);
    }
    {
        unsigned int axle;
        for (axle = 0; axle < 2; axle++) {
            total[axle] = spec->driveshaft_inertia[axle] << 4;
            total[axle] = total[axle] * spec->final_drive / 1000;
            total[axle] += inertia[axle] << 5;
            gears->drivetrain_inertia[axle] = total[axle];
        }
    }
    gears->inverse_total_inertia = fixed_div_shift(4096, total[0] + total[1], 0);
    peak = 0;
    gears->idle_rpm = spec->idle_rpm_tens * 10;
    gears->redline_rpm = spec->redline_rpm_hundreds * 100;
    for (i = 0; ; i++) {
        int value;
        if (i >= eng->count)
            break;
        value = eval_engine_curve_clamped(eng, eng->xs[i]);
        if (peak < value)
            peak = value;
    }
    gears->peak_torque_rpm = peak * 15 / 10;
    gears->torque_scale = spec->torque_scale * 160564 / 4096;
    for (i = 0; i <= gears->count; i++)
        gears->wheel_ratios[i] = fixed_div_shift(gears->gear_ratios[i], gears->wheel_radius_q12[gears->driven_axle_mode] * 25736 >> 12, 0);

    if (gears->count == 2)
        gears->gear_ratios[2] = (spec->gear_ratios[2] << 12) / spec->gear_ratios[1];
    if (gears->count == 2)
        gears->idle_rpm = eng->min_rpm;
    else if (gears->idle_rpm - 500 < eng->min_rpm)
        gears->idle_rpm = eng->min_rpm + 500;
    if (gears->count == 2) {
        int i, peak = 0;
        j = eng->count - 1;
        for (i = 0; i < eng->count; i++) {
            if (peak < eng->ys[i]) {
                peak = eng->ys[i];
                j = i;
            }
        }
        gears->shift_rpm[0] = spec->engine_rpm_hundreds[j] * 100;
    } else {
        for (i = 1; ; i++) {
            int speed, value;
            if (i >= gears->count)
                break;
            speed = (gears->redline_rpm << 12) / 60;
            value = fixed_mul_q12_trunc(speed,
                                 fixed_div_shift(gears->gear_ratios[i + 1], gears->gear_ratios[i], 0));
            value = value * 60 / 4096;
            if (gears->idle_rpm + 1000 < value)
                gears->shift_rpm[i - 1] = value - 500;
            else
                gears->shift_rpm[i - 1] = gears->idle_rpm + 500;
        }
    }
}

void race_store_car_motion_record(struct RaceCarMotionRecord *record, struct RaceCarMotion *car)
{
    int i;

    for (i = 0; i < 4; i++) {
        record->wheels[i] = *(struct RaceCarWheelRecord *)&car->wheels[i];
    }
    record->body = *(struct RaceCarBodyRecord *)&car->sector;
}

void race_restore_car_motion_record(struct RaceCarMotion *car, struct RaceCarMotionRecord *record)
{
    int i;
    unsigned char *slot;

    memset(&car->data.car_index, 0, sizeof(struct RaceCarDynamicRecord));
    for (i = 0; i < 4; i++) {
        *(struct RaceCarWheelRecord *)&car->wheels[i] = record->wheels[i];
    }
    *(struct RaceCarBodyRecord *)&car->sector = record->body;
    car->time_scale_q12 = 0x1000;
    car->airborne = 0;
    if (car->wheels[0].contact_load +
        car->wheels[1].contact_load +
        car->wheels[2].contact_load +
        car->wheels[3].contact_load == 0) {
        car->airborne = 1;
    }
    car->reverse_index = race_initial_car_reverse_index(0);
    car->flags = 0;
    build_orientation_axes_q12(car->body_pose.axes[0],
                  car->body_pose.axes[1],
                  car->body_pose.axes[2],
                  car->pitch,
                  car->roll,
                  car->yaw);
    car_update_ground_pose_from_wheels(car);
    race_compute_wheel_offsets(car);
    car_update_local_and_wheel_velocities(car);
    race_update_engine_rpm_clamped(car);
    race_car_reset_rotation_history(car);
    car->corner_buffer_index = 0;
    car_compute_world_corners(car);
    car_copy_current_corners_to_previous(car);
    i = 7;
    slot = (unsigned char *)car + i;
    for (; i >= 0; i--) {
        slot[1900] = 0;
        slot--;
    }
    car->ai_throttle_reduction = 0;
}

/* Return net drive torque after engine drag. Cut drive at maximum RPM and resume below maximum RPM minus 500. */
int race_compute_throttle_output(struct RaceCarMotion *car, int effective_throttle_q12)
{
    EngineCurve *engine = &car->data.engine;
    int drive = 0;

    if (!car->rev_limiter_active) {
        if (car->rpm >= engine->max_rpm) {
            car->rev_limiter_active = 1;
        }
    } else {
        if (car->rpm < engine->max_rpm - 500) {
            car->rev_limiter_active = 0;
        }
    }
    if (!car->rev_limiter_active) {
        drive = fixed_mul_q12_floor64(effective_throttle_q12, car->engine_power + car->engine_torque);
    }
    return drive - car->engine_torque;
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
unsigned int race_car_check_finish_condition(struct RaceCarMotion *car)
{
    int j = 1;
    int laps;

    if (race_active_block(g_race_block_base)->lap_limit == 0 || (car->flags & CAR_FLAG_PRE_START_LAP) != 0)
        return 0;
    if (race_check_finish_condition() != 0)
        return 1;
    laps = race_active_block(g_race_block_base)->lap_limit;
    if ((unsigned int)car->track_dist < ((unsigned int)*((struct RaceContext *)&g_race_context)[j].payload.course_length >> 1))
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
