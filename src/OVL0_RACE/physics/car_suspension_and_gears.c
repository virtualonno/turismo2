/*
 * Per-wheel suspension spring/damper/anti-roll integration (scratchpad SPAD),
 * pitch/roll body dynamics, and automatic transmission shift logic.
 */
#include "psx_scratchpad.h"
#include "../ovl0_sim_internal.h"

/* Updates wheel compression and nonnegative preloaded load. Returns the spring and damper contribution before preload. */
static int update_wheel_suspension_force(struct RaceCarMotion *car, struct RaceCarWheel *wheel, int comp, struct RaceCarSuspension *spec, int wheel_idx)
{
    int clamped_comp;
    int spring_force;
    int compression_velocity;
    int avg_compression_velocity;
    int damper_force;
    int spring_damper_force;
    int preloaded_force;

    if (spec->travel_limit_q12 < comp) {
        int pre;
        wheel->suspension_travel = spec->travel_limit_q12;
        wheel->contact_load = 0;
        pre = spec->unsprung_weight;
        wheel->damper_force = 0;
        wheel->spring_force = -pre;
        return -spec->unsprung_weight;
    }
    if (comp < spec->travel_reference_q12) {
        clamped_comp = spec->travel_reference_q12;
    } else {
        clamped_comp = comp;
    }
    spring_force = -fixed_mul_q12_low32_trunc(clamped_comp, spec->spring_rate_q12);
    if (clamped_comp < spec->travel_threshold_q12) {
        short bump_deflection = spec->travel_threshold_q12 - clamped_comp;
        spring_force += fixed_mul_q12_floor64((bump_deflection * bump_deflection) >> 12, spec->bump_stop_stiffness);
    }
    compression_velocity = fixed_mul_q12_trunc(car->inverse_time_step, comp - wheel->suspension_travel);
    avg_compression_velocity = (compression_velocity + wheel->compression_vel) / 2;
    wheel->compression_vel = compression_velocity;
    if (avg_compression_velocity < 0) {
        if (avg_compression_velocity < -4096) {
            avg_compression_velocity = -4096;
        }
        damper_force = spec->bound_damper[1] + fixed_mul_q12_trunc(spec->bound_damper[2], ComputeSquareRoot(-avg_compression_velocity - spec->bound_damper[0], 6));
    } else {
        if (avg_compression_velocity > 4096) {
            avg_compression_velocity = 4096;
        }
        damper_force = -spec->rebound_damper[1] - fixed_mul_q12_trunc(spec->rebound_damper[2], ComputeSquareRoot(avg_compression_velocity - spec->rebound_damper[0], 6));
    }
    wheel->spring_force = spring_force;
    wheel->suspension_travel = clamped_comp;
    wheel->damper_force = damper_force;
    spring_damper_force = wheel->spring_force + damper_force;
    preloaded_force = spring_damper_force + spec->unsprung_weight;
    wheel->contact_load = preloaded_force;
    if (preloaded_force < 0) {
        wheel->contact_load = 0;
    }
    return spring_damper_force;
}

/* Accepts a target height at or above the current height and clears vertical velocity, pitch, roll and their angular velocities. */
static unsigned int try_raise_limit_and_reset_state(struct RaceCarMotion *car, int limit_offset)
{
    int candidate_limit = car->ground_pose.pos[2] + limit_offset;

    if (candidate_limit < car->body_pose.pos[2]) {
        return 0;
    }
    car->body_pose.pos[2] = candidate_limit;
    car->roll_velocity = 0;
    car->pitch_velocity = 0;
    car->roll = 0;
    car->pitch = 0;
    car->velocity[2] = 0;
    return 1;
}

/* Integrates wheel and body suspension forces across the car slots, then corrects excessive compression and downward velocity. */
void update_car_suspensions(struct RaceSimulationCarEntry *cars, int count)
{
    int i;
    union {
        int lim[4];
        short d[4];
    } work;
    int mode;

    /* Loop 1 */
    for (i = 0;; i++) {
        struct RaceCarMotion *car;
        struct RaceCarData *cfg;
        if (i >= count) {
            break;
        }
        car = &cars[i].motion;
        cfg = &car->data;
        if (car->driving_mode != CAR_DRIVING_MODE_STOPPED) {
            int inv_s;
            int k, j;
            int mask;
            int bit;
            int pz;

            SUSP_SCRATCH->car[i].inv_scale = (car->ground_pose.axes[2][2] << 12) / car->body_pose.axes[2][2];
            inv_s = SUSP_SCRATCH->car[i].inv_scale;
            {
                int rh0 = cfg->gears.wheel_radius_q12[0];
                work.lim[0] = work.lim[1] = cfg->susp[0].static_position_q12 - rh0;
            }
            {
                int rh1 = cfg->gears.wheel_radius_q12[1];
                work.lim[2] = work.lim[3] = cfg->susp[1].static_position_q12 - rh1;
            }
            pz = car->body_pose.pos[2];
            for (k = 0;; k++) {
                struct RaceCarWheel *w;
                int d;
                if (k >= 4) {
                    break;
                }
                w = &car->wheels[k];
                d = pz + w->offset_y - w->ground_y - w->bump;
                SUSP_SCRATCH->car[i].susp_len[k] = fixed_mul_q12_low32_trunc(d, inv_s) + work.lim[k];
            }
            mask = 0;
            bit = 1;
            for (j = 0;; j++) {
                int len;
                if (j >= 4) {
                    break;
                }
                len = SUSP_SCRATCH->car[i].susp_len[j];
                if (len < cfg->susp[j >> 1].travel_reference_q12) {
                    mask |= bit;
                }
                bit <<= 1;
            }
            car->traction_control_state = mask;
        }
    }

    /* Loop 2 */
    for (i = 0;; i++) {
        struct RaceCarMotion *car;
        struct RaceCarData *cfg;
        if (i >= count) {
            break;
        }
        car = &cars[i].motion;
        cfg = &car->data;
        if (car->driving_mode != CAR_DRIVING_MODE_STOPPED) {
            int k;
            for (k = 0;; k++) {
                struct RaceCarWheel *w;
                int len;
                if (k >= 4) {
                    break;
                }
                w = &car->wheels[k];
                len = SUSP_SCRATCH->car[i].susp_len[k];
                update_wheel_suspension_force(car, w, len, &cfg->susp[k >> 1], k);
            }
        }
    }

    /* Loop 3 */
    for (i = 0;; i++) {
        struct RaceCarMotion *car;
        struct RaceCarData *cfg;
        if (i >= count) {
            break;
        }
        car = &cars[i].motion;
        cfg = &car->data;
        if (car->driving_mode != CAR_DRIVING_MODE_STOPPED) {
            struct RaceCarSuspension *sf = &cars[i].motion.data.susp[0];
            int diff_f = cars[i].motion.wheels[0].suspension_travel - cars[i].motion.wheels[1].suspension_travel;
            int diff_r;
            int arb_f, arb_r;
            int lat_f, lon_f;
            struct RaceCarSuspension *sr;
            int k;

            if (diff_f >= 0) {
                arb_f = fixed_mul_q12_floor64(sf->anti_roll_stiffness, (diff_f * diff_f) >> 12);
            } else {
                arb_f = -fixed_mul_q12_floor64(sf->anti_roll_stiffness, (diff_f * diff_f) >> 12);
            }
            sr = &cfg->susp[1];
            diff_r = car->wheels[2].suspension_travel - car->wheels[3].suspension_travel;
            if (diff_r >= 0) {
                arb_r = fixed_mul_q12_floor64(sr->anti_roll_stiffness, (diff_r * diff_r) >> 12);
            } else {
                arb_r = -fixed_mul_q12_floor64(sr->anti_roll_stiffness, (diff_r * diff_r) >> 12);
            }
            lat_f = fixed_mul_q12_low32_trunc(cfg->lateral_transfer, -car->lateral_accel);
            {
                int col_lon = car->longitudinal_force_adjustment;
                lon_f = fixed_mul_q12_low32_trunc(cfg->longitudinal_transfer, car->drive_force - col_lon);
            }

            SUSP_SCRATCH->car[i].spring_f[0] = car->wheels[0].spring_force - arb_f - (car->aero_downforce[0] / 2) + lon_f + lat_f;
            SUSP_SCRATCH->car[i].spring_f[1] = car->wheels[1].spring_force + arb_f - (car->aero_downforce[0] / 2) + lon_f - lat_f;
            SUSP_SCRATCH->car[i].spring_f[2] = car->wheels[2].spring_force - arb_r - (car->aero_downforce[1] / 2) - lon_f + lat_f;
            SUSP_SCRATCH->car[i].spring_f[3] = car->wheels[3].spring_force + arb_r - (car->aero_downforce[1] / 2) - lon_f - lat_f;
            for (k = 0;; k++) {
                int idx;
                if (k >= 4) {
                    break;
                }
                idx = k;
                SUSP_SCRATCH->car[i].damper_f[idx] = car->wheels[idx].damper_force;
            }
        }
    }

    /* Loop 4 */
    for (i = 0;; i++) {
        struct RaceCarMotion *car;
        struct RaceCarData *cfg;
        if (i >= count) {
            break;
        }
        car = &cars[i].motion;
        cfg = &car->data;
        if (car->driving_mode != CAR_DRIVING_MODE_STOPPED) {
            if (car->ai_delay >= 2) {
                int h = race_evaluate_car_timer_envelope(car->ai_delay, &mode);
                if (try_raise_limit_and_reset_state(car, h) != 0) {
                    if (mode == 2) {
                        int target = ((CourseLineSection *)g_race_course_lines)->lines[CAR_COURSE_LINE_PIT_SERVICE]->points[(signed char)car->reverse_index].angle;
                        int dy = angle_delta(target, car->yaw);
                        if (dy != 0) {
                            int step = (SUSP_SCRATCH->dt * 341) >> 16;
                            if (step < dy) {
                                car->yaw += step;
                            } else if (dy < -step) {
                                car->yaw -= step;
                            } else {
                                car->yaw = target;
                            }
                        }
                    }
                    build_orientation_axes_q12(car->body_pose.axes[0], car->body_pose.axes[1], car->body_pose.axes[2], car->pitch, car->roll, car->yaw);
                    continue;
                }
            }
            {
                int nv;
                int dv_s, dv_d, old_vz;
                int sum_f;

                SUSP_SCRATCH->dt = car->time_step_q16;

                car->pitch_velocity += fixed_mul_q16_low32_trunc(
                    fixed_mul_q12_low32_trunc(SUSP_SCRATCH->car[i].spring_f[0] + SUSP_SCRATCH->car[i].spring_f[1], cfg->front_pitch_gain) -
                    fixed_mul_q12_low32_trunc(SUSP_SCRATCH->car[i].spring_f[2] + SUSP_SCRATCH->car[i].spring_f[3], cfg->rear_pitch_gain),
                    SUSP_SCRATCH->dt);

                nv = car->pitch_velocity + fixed_mul_q16_low32_trunc(
                    fixed_mul_q12_low32_trunc(SUSP_SCRATCH->car[i].damper_f[0] + SUSP_SCRATCH->car[i].damper_f[1], cfg->front_pitch_gain) -
                    fixed_mul_q12_low32_trunc(SUSP_SCRATCH->car[i].damper_f[2] + SUSP_SCRATCH->car[i].damper_f[3], cfg->rear_pitch_gain),
                    SUSP_SCRATCH->dt);
                if ((car->pitch_velocity > 0 && nv < 0) || (car->pitch_velocity < 0 && nv > 0)) {
                    car->pitch_velocity = 0;
                } else {
                    if (nv > 16383) {
                        nv = 16383;
                    } else if (nv < -16384) {
                        nv = -16384;
                    }
                    car->pitch_velocity = nv;
                }
                car->pitch += fixed_mul_q16_trunc_shift(SUSP_SCRATCH->dt, car->pitch_velocity, 4);
                if (car->pitch < -512) {
                    car->pitch = -512;
                    car->pitch_velocity = 0;
                } else if (car->pitch > 512) {
                    car->pitch = 512;
                    car->pitch_velocity = 0;
                }

                car->roll_velocity += fixed_mul_q16_low32_trunc(
                    fixed_mul_q12_low32_trunc(SUSP_SCRATCH->car[i].spring_f[0] - SUSP_SCRATCH->car[i].spring_f[1], cfg->front_roll_gain) +
                    fixed_mul_q12_low32_trunc(SUSP_SCRATCH->car[i].spring_f[2] - SUSP_SCRATCH->car[i].spring_f[3], cfg->rear_roll_gain),
                    SUSP_SCRATCH->dt);

                /* Retail GT1/GT2 quirk: roll damper uses pitch_lever_inv_inertia_{f,r} instead of roll. */
                nv = car->roll_velocity + fixed_mul_q16_low32_trunc(
                    fixed_mul_q12_low32_trunc(SUSP_SCRATCH->car[i].damper_f[0] - SUSP_SCRATCH->car[i].damper_f[1], cfg->front_pitch_gain) +
                    fixed_mul_q12_low32_trunc(SUSP_SCRATCH->car[i].damper_f[2] - SUSP_SCRATCH->car[i].damper_f[3], cfg->rear_pitch_gain),
                    SUSP_SCRATCH->dt);
                if ((car->roll_velocity > 0 && nv < 0) || (car->roll_velocity < 0 && nv > 0)) {
                    car->roll_velocity = 0;
                } else {
                    if (nv > 16383) {
                        nv = 16383;
                    } else if (nv < -16384) {
                        nv = -16384;
                    }
                    car->roll_velocity = nv;
                }
                car->roll += fixed_mul_q16_trunc_shift(SUSP_SCRATCH->dt, car->roll_velocity, 4);
                if (car->roll < -512) {
                    car->roll = -512;
                    car->roll_velocity = 0;
                } else if (car->roll > 512) {
                    car->roll = 512;
                    car->roll_velocity = 0;
                }

                sum_f = car->wheels[0].contact_load + car->wheels[1].contact_load + car->wheels[2].contact_load + car->wheels[3].contact_load;
                if (car->airborne == 0) {
                    if (sum_f == 0) {
                        car->airborne = 1;
                    }
                } else {
                    if (sum_f != 0) {
                        car->airborne = 0;
                    }
                }

                build_orientation_axes_q12(car->body_pose.axes[0], car->body_pose.axes[1], car->body_pose.axes[2], car->pitch, car->roll, car->yaw);

                dv_s = fixed_mul_q16_low32_trunc(
                    fixed_mul_q12_trunc(SUSP_SCRATCH->car[i].spring_f[0] + SUSP_SCRATCH->car[i].spring_f[1] + SUSP_SCRATCH->car[i].spring_f[2] + SUSP_SCRATCH->car[i].spring_f[3], cfg->inverse_sprung_mass),
                    SUSP_SCRATCH->dt);
                {
                    int k1;
                    for (k1 = 0; k1 < 3; k1++) {
                        car->velocity[k1] += fixed_mul_q12_low32_trunc(car->body_pose.axes[2][k1], dv_s);
                    }
                }
                old_vz = (car->velocity[2] -= (SUSP_SCRATCH->dt * 40141) >> 16);

                dv_d = fixed_mul_q16_low32_trunc(
                    fixed_mul_q12_trunc(SUSP_SCRATCH->car[i].damper_f[0] + SUSP_SCRATCH->car[i].damper_f[1] + SUSP_SCRATCH->car[i].damper_f[2] + SUSP_SCRATCH->car[i].damper_f[3], cfg->inverse_sprung_mass),
                    SUSP_SCRATCH->dt);
                {
                    int k2;
                    for (k2 = 0; k2 < 3; k2++) {
                        car->velocity[k2] += fixed_mul_q12_low32_trunc(car->body_pose.axes[2][k2], dv_d);
                    }
                }
                if ((car->velocity[2] ^ old_vz) < 0) {
                    car->velocity[2] = 0;
                }
            }
        }
    }

    /* Loop 5 */
    for (i = 0;; i++) {
        struct RaceCarMotion *car;
        struct RaceCarData *cfg;
        if (i >= count) {
            break;
        }
        car = &cars[i].motion;
        cfg = &car->data;
        if (car->driving_mode != CAR_DRIVING_MODE_STOPPED && car->traction_control_state != 0) {
            int inv_s;
            unsigned char mask;
            int bit;
            int pz;
            int dot1, dot2, vz_lim;

            race_compute_wheel_vertical_offsets(car);
            inv_s = SUSP_SCRATCH->car[i].inv_scale;
            {
                int rh0 = cfg->gears.wheel_radius_q12[0];
                work.lim[0] = work.lim[1] = cfg->susp[0].static_position_q12 - rh0;
            }
            {
                int rh1 = cfg->gears.wheel_radius_q12[1];
                work.lim[2] = work.lim[3] = cfg->susp[1].static_position_q12 - rh1;
            }
            pz = car->body_pose.pos[2];
            {
                int k1;
                for (k1 = 0;; k1++) {
                    struct RaceCarWheel *w;
                    int d;
                    if (k1 >= 4) {
                        break;
                    }
                    w = &car->wheels[k1];
                    d = pz + w->offset_y - w->ground_y - w->bump;
                    SUSP_SCRATCH->car[i].susp_len[k1] = fixed_mul_q12_low32_trunc(d, inv_s) + work.lim[k1];
                }
            }
            mask = car->traction_control_state << 4;
            bit = 1;
            {
                int k2;
                for (k2 = 0;; k2++) {
                    int len;
                    if (k2 >= 4) {
                        break;
                    }
                    len = SUSP_SCRATCH->car[i].susp_len[k2];
                    if (len < cfg->susp[k2 >> 1].travel_reference_q12) {
                        mask |= bit;
                    }
                    bit <<= 1;
                }
            }
            car->traction_control_state = mask;
            if ((mask & 0xf) != 0) {
                short avg_f, avg_r;
                short side_l, side_r;
                short dz = 0;
                int k3;

                for (k3 = 0;; k3++) {
                    short diff;
                    if (k3 >= 4) {
                        break;
                    }
                    diff = cfg->susp[k3 >> 1].travel_reference_q12 - SUSP_SCRATCH->car[i].susp_len[k3];
                    work.d[k3] = diff;
                    if (diff < 0) {
                        work.d[k3] = 0;
                    }
                }
                avg_f = (work.d[0] + work.d[1]) / 2;
                avg_r = (work.d[2] + work.d[3]) / 2;
                side_l = work.d[0] + fixed_mul_q12_low32_trunc(work.d[2] - work.d[0], cfg->rear_weight_q12);
                side_r = work.d[1] + fixed_mul_q12_low32_trunc(work.d[3] - work.d[1], cfg->rear_weight_q12);

                if (side_l != 0 || side_r != 0) {
                    if (side_l > side_r) {
                        car->roll += rotation_atan2_i32(side_l - side_r, cfg->weighted_track);
                        dz = side_r / 2;
                    } else if (side_l < side_r) {
                        car->roll += rotation_atan2_i32(side_l - side_r, cfg->weighted_track);
                        dz = side_l / 2;
                    } else {
                        dz = side_l / 2;
                    }
                }
                if (avg_f != 0 || avg_r != 0) {
                    short dz2;
                    if (avg_f > avg_r) {
                        car->pitch += rotation_atan2_i32(avg_f - avg_r, cfg->wheelbase);
                        dz2 = avg_r / 2;
                    } else if (avg_f < avg_r) {
                        car->pitch += rotation_atan2_i32(avg_f - avg_r, cfg->wheelbase);
                        dz2 = avg_f / 2;
                    } else {
                        dz2 = avg_f / 2;
                    }
                    dz += dz2;
                }
                car->body_pose.pos[2] += dz;
            }
            {
                int k4;
                dot2 = 0;
                dot1 = 0;
                for (k4 = 0;; k4++) {
                    int v;
                    if (k4 >= 3) {
                        break;
                    }
                    v = car->velocity[k4];
                    dot1 += fixed_mul_q12_floor64(car->ground_pose.axes[0][k4], v);
                    dot2 += (car->ground_pose.axes[1][k4] * v) >> 12;
                }
            }
            vz_lim = fixed_mul_q12_low32_trunc(dot1, car->ground_pose.axes[0][2]) + fixed_mul_q12_low32_trunc(dot2, car->ground_pose.axes[1][2]);
            if (vz_lim > 0) {
                vz_lim = 0;
            }
            if (car->velocity[2] < vz_lim) {
                car->velocity[2] = vz_lim;
            }
        }
    }
}

/* Returns reverse for negative speed or selects a forward gear using the shift RPM plus a 500 RPM margin. */
int select_gear_for_speed(struct RaceCarMotion *car, int speed)
{
    struct RaceCarTransmission *trans = &car->data.gears;
    int gear;

    if (speed < 0) {
        return 0;
    }
    if (trans->count < 3) {
        return 1;
    }
    for (gear = 1;; gear++) {
        long long shift_revs_per_second_q24;
        int gear_speed_threshold;
        if (gear >= trans->count) {
            break;
        }
        shift_revs_per_second_q24 = (long long)(((trans->redline_rpm + 500) << 12) / 60) << 12;
        gear_speed_threshold = shift_revs_per_second_q24 / (long long)trans->wheel_ratios[gear];
        if (speed < gear_speed_threshold) {
            return gear;
        }
    }
    return trans->count;
}

/* Applies reverse and signed manual shift requests, returning -1 when no gear change is requested or permitted. */
static __inline__ int manual_shift(struct RaceCarMotion *car, signed char *ctrl)
{
    int gear = car->gear;
    struct RaceCarData *cfg = &car->data;

    if (ctrl[0] != 0) {
        return -(gear == 0);
    }
    if (gear == 0 && car->throttle_input != 0) {
        int g = select_gear_for_speed(car, car->longitudinal_velocity);
        if (g == 0) {
            return 1;
        }
        return g;
    }
    if (car->shift_timer != 0) {
        car->shift_timer--;
        if (car->shift_timer != 0) {
            return -1;
        }
        if (ctrl[1] != 0) {
            car->shift_timer = 1;
        }
        return -1;
    }
    if (ctrl[1] > 0 && gear < cfg->gears.count) {
        car->shift_timer = 1;
        return car->gear + 1;
    }
    if (ctrl[1] < 0 && gear >= 2) {
        car->shift_timer = 1;
        return car->gear - 1;
    }
    return -1;
}

/* Selects the next transmission gear for automatic and manual shift modes,
 * enforcing shift-lock timers, reverse transitions, and redline thresholds. */
int determine_next_gear(struct RaceCarMotion *car, signed char *control_flags_arg)
{
    signed char *control_flags = control_flags_arg;
    int transmission_mode;

    if (car->ai_delay != 0) {
        if (car->gear == 1) {
            return -1;
        }
        return 1;
    }
    if (car->driving_mode != CAR_DRIVING_MODE_NORMAL) {
        transmission_mode = 0;
    } else {
        transmission_mode = car->control_parameter;
    }
    switch (transmission_mode) {
    case 0: {
        int gear = car->gear;
        struct RaceCarData *cfg = &car->data;
        struct RaceCarTransmission *trans = &car->data.gears;
        int front_axle_driven;
        int rear_axle_driven;
        int downshift_rpm;
        int upshift_rpm;

        if (car->shift_timer != 0) {
            car->shift_timer--;
            return -1;
        }
        if (control_flags[0] != 0) {
            return -(gear == 0);
        }
        if (car->longitudinal_velocity >= 1139 && gear == 0) {
            return 1;
        }
        if (car->throttle_demand != 0) {
            if (car->longitudinal_velocity < 1138) {
                return (gear == 1) ? -1 : 1;
            }
        } else if (car->longitudinal_velocity < -1138) {
            if (gear != 0) {
                return 0;
            }
            goto check_clutch;
        }
        if (gear > 0 && gear < trans->count) {
            long long limit_revs_per_second_q24 = (long long)(((cfg->engine.max_rpm + 500) << 12) / 60) << 12;
            int gear_speed_limit = limit_revs_per_second_q24 / (long long)trans->wheel_ratios[gear];
            if (gear_speed_limit < car->longitudinal_velocity) {
                return gear + 1;
            }
        }
    check_clutch:
        if (car->drive_active != CAR_DRIVE_STATE_ENGAGED) {
            return -1;
        }
        if (gear == 0) {
            return -1;
        }
        if (gear == 1) {
            downshift_rpm = -20000;
            upshift_rpm = trans->redline_rpm;
        } else {
            upshift_rpm = (gear < trans->count) ? trans->redline_rpm : 20000;
            downshift_rpm = (unsigned short)trans->shift_rpm[gear - 2];
            if (car->throttle_demand > 3072) {
                int min_downshift_rpm = (unsigned short)(trans->idle_rpm + 500);
                downshift_rpm -= 500;
                if (downshift_rpm < min_downshift_rpm) {
                    downshift_rpm = min_downshift_rpm;
                }
            }
        }
        front_axle_driven = 0;
        rear_axle_driven = 0;
        switch (trans->drivetrain_type) {
        case CAR_DRIVE_FWD:
        case CAR_DRIVE_AWD_FRONT_PRIMARY:
            front_axle_driven = 1;
            rear_axle_driven = 0;
            break;
        case CAR_DRIVE_RWD:
        case CAR_DRIVE_AWD_VARIABLE:
        case CAR_DRIVE_AWD_REAR_VARIABLE:
            front_axle_driven = 0;
            rear_axle_driven = 1;
            break;
        case CAR_DRIVE_AWD_CENTER_DIFF:
        case CAR_DRIVE_AWD_TORQUE_SPLIT:
            front_axle_driven = 1;
            rear_axle_driven = 1;
            break;
        }
        if (car->rpm < downshift_rpm) {
            int next_gear = car->gear - 1;
            int w;
            for (w = 0;; w++) {
                int peak;
                if (w >= 4) {
                    break;
                }
                if (!front_axle_driven && w < 2) {
                    continue;
                }
                if (!rear_axle_driven && w >= 2) {
                    break;
                }
                if (car->wheels[w].contact_load == 0) {
                    return -1;
                }
                peak = cfg->tire[w >> 1].peak_slip_pos;
                if (peak < car->wheels[w].slip_ratio) {
                    return -1;
                }
            }
            return next_gear;
        }
        if (upshift_rpm < car->rpm) {
            int next_gear = car->gear + 1;
            int w;
            for (w = 0;; w++) {
                short limit;
                if (w >= 4) {
                    break;
                }
                if (!front_axle_driven && w < 2) {
                    continue;
                }
                if (!rear_axle_driven && w >= 2) {
                    break;
                }
                if (car->wheels[w].contact_load == 0) {
                    return -1;
                }
                limit = -((car->wheels[w].speed_factor * (-cfg->tire[w >> 1].peak_slip_neg)) >> 12);
                if (car->wheels[w].slip_ratio < limit) {
                    return -1;
                }
            }
            return next_gear;
        }
        return -1;
    }
    case 1:
        return manual_shift(car, control_flags);
    }
    return -1;
}
