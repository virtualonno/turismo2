#include "psx_scratchpad.h"
#include "../ovl0_sim_internal.h"
#include "car/car_wheel_update.h"

enum {
    DIFFERENTIAL_MODE_OPEN = 0,
    DIFFERENTIAL_MODE_LOCKED = 1,
    DIFFERENTIAL_STATE_SPLIT = 2,
    DIFFERENTIAL_MODE_ACTIVE = 3,
    DIFFERENTIAL_MODE_ALTERNATE = 4
};

static __inline__ unsigned short car_gear_and_drive_word(struct RaceCarMotion *car)
{
    return *(unsigned short *)&car->gear;
}

/* Adjusts the Q12 drive ratio toward the speed-limited target, stores it in drive scratch state and scales throttle output. */
static int race_compute_variable_ratio_engine_output(struct RaceCarMotion *car)
{
    struct RaceCarTransmission *settings = &car->data.gears;
    int ratio = 4096;
    int input, output;
    if (car_gear_and_drive_word(car) == 257) {
        int target;
        int limit, speed;
        ratio = ((long long)car->engine_speed << 12) / DRIVE_SCRATCH->cars[car->data.car_index].target_speed;
        if (ratio > 4096) ratio = 4096;
        else if (ratio < settings->gear_ratios[2]) ratio = settings->gear_ratios[2];
        limit = ((unsigned short)settings->shift_rpm[0] << 12) / 60;
        speed = DRIVE_SCRATCH->cars[car->data.car_index].target_speed;
        target = 4096;
        if (limit < speed) {
            target = ((long long)limit << 12) / speed;
            if (target < settings->gear_ratios[2]) target = settings->gear_ratios[2];
        }
        if (target != ratio) {
            int step = (short)(DRIVE_SCRATCH->dt >> 7);
            step = (step * car->throttle_demand) >> 12;
            if (ratio < target) {
                ratio += step;
                if (ratio > target) ratio = target;
            } else {
                ratio -= step;
                if (ratio < target) ratio = target;
            }
        }
    }
    DRIVE_SCRATCH->cars[car->data.car_index].scale = ratio;
    input = car->throttle_demand;
    output = race_compute_throttle_output(car, input);
    car->boost_gain = input;
    return fixed_mul_q12_trunc(ratio, output);
}

/* Regulates throttle against a speed-dependent target, advances engine state and returns drive torque after rotational losses. */
static int race_compute_speed_regulated_drive_torque(struct RaceCarMotion *car)
{
    const struct RaceCarTransmission *settings = &car->data.gears;
    int drive, torque, loss, load, power, throttle, output;
    int level, pitch;
    drive = fixed_mul_q12_trunc(car->axle_speed[settings->driven_axle_mode], (settings->gear_ratios[car->gear] * 652) >> 12);
    if (car->gear == 0) drive = -drive;
    torque = fixed_mul_q12_floor64(car->throttle_demand, 1176);
    loss = drive * 784 / 341333;
    load = 0;
    if (car->gear == 1) load = car->throttle_demand;
    power = 0;
    if (car->longitudinal_velocity >= 3414) {
        if (car->longitudinal_velocity < 11380) power = 0x10aaa;
        else if (car->longitudinal_velocity > 147940) power = (settings->redline_rpm << 12) / 60;
        else power = (long long)(car->longitudinal_velocity - 11380) * (((settings->redline_rpm - 1000) << 12) / 60) / 0x21570 + 0x10aaa;
    }
    power = (load * power) >> 12;
    if (power <= 0x10a66) power = 0;
    throttle = fixed_mul_q12_floor64(power - car->engine_speed, 245);
    if (throttle > 4096) throttle = 4096;
    else if (throttle < 0) throttle = 0;
    output = race_compute_throttle_output(car, throttle);
    car->boost_gain = throttle;
    car->engine_speed += fixed_mul_q16_trunc(DRIVE_SCRATCH->dt,
        fixed_mul_q12_trunc(output, settings->flywheel_inertia));
    if (power == 0 && car->engine_speed <= 0x8554) car->engine_speed /= 2;
    if (car->engine_speed > 0x10aaa && drive > 0x8555) {
        output = car->engine_power - output;
        torque += fixed_mul_q12_floor64(load, output) * car->engine_speed / drive;
    }
    pitch = 0;
    level = 0;
    if (car->engine_speed >= 6827) {
        level = (car->boost_gain * 3 + 4096) >> 7;
        pitch = (car->engine_speed << 6) / 273066;
    }
    car->engine_feedback_pitch = level;
    car->engine_feedback_gain = pitch;
    car->boost_level = 0;
    car->previous_rpm = 0;
    if (car->clutch_engagement && car->brake_input) {
        car->boost_level = 64;
        if (drive < 0) drive = -drive;
        car->previous_rpm = fixed_mul_q12_floor64(drive, 60);
    }
    return torque - loss;
}

/* Computes each wheel's reaction torque from axle-scaled drive and brake terms, opposing wheel rotation with the input torque. */
void race_compute_wheel_reaction_torques(struct RaceSimulationCarEntry *cars, int count)
{
    int i = 0, j;
    unsigned long base = PSX_SCRATCHPAD_BASE;
    unsigned offset = sizeof(DRIVE_SCRATCH->dt);
    for (; ; offset += sizeof(struct DriveScratchCar), i++) {
        struct DriveSlip *first;
        struct RaceCarMotion *body;
        struct RaceCarTransmission *settings;
        if (i >= count) break;
        body = &cars[i].motion;
        settings = &body->data.gears;
        DRIVE_SCRATCH->dt = body->time_step_q16;
        first = (struct DriveSlip *)(offset + base);
        for (j = 0; ; j++) {
            struct DriveSlip *w;
            struct RaceCarWheel *state;
            int sign;
            if (j >= 4) break;
            w = &first[j];
            w->result = -fixed_mul_q12_trunc(settings->wheel_radius_q12[j >> 1], w->drive + w->brake);
            state = &body->wheels[j];
            sign = state->speed;
            if (sign) {
                if (sign > 0) w->result -= w->input;
                else w->result += w->input;
            }
        }
    }
}

/* For differential modes 6 and 7, redistributes wheel torque from yaw deficit using a steering-biased mean wheel speed. */
void race_apply_steering_biased_lsd_torque(struct RaceSimulationCarEntry *cars, int count)
{
    int i = 0, j;
    unsigned long base = PSX_SCRATCHPAD_BASE;
    unsigned offset = sizeof(DRIVE_SCRATCH->dt);
    for (; ; offset += sizeof(struct DriveScratchCar), i++) {
        struct DriveSlip *first;
        struct RaceCarMotion *body;
        struct RaceCarTransmission *settings;
        if (i >= count) break;
        body = &cars[i].motion;
        settings = &body->data.gears;
        ((struct DriveScratch *)base)->dt = body->time_step_q16;
        first = (struct DriveSlip *)(offset + base);
        for (j = 0; ; j++) {
            struct DriveSlip *a, *b;
            struct RaceCarWheel *left, *right;
            int steer, amount, average, shift, small, large, speed;
            if (j >= 2) break;
            switch (settings->differential[j]) {
            case 0:
            case 1:
            case 2:
            case 3:
            case 4:
            case 5:
                continue;
            case 6:
            case 7:
                break;
            default:
                continue;
            }
            if (body->longitudinal_velocity < 11380) continue;
            amount = (((struct DriveScratch *)base)->cars[i].yaw_deficit * settings->preload[j]) >> 12;
            if (amount == 0) continue;
            left = &body->wheels[j * 2];
            right = &body->wheels[j * 2 + 1];
            a = first + j * 2;
            b = first + (j * 2 + 1);
            average = (left->speed + right->speed) / 2;
            steer = body->steer_angle;
            shift = average / 8;
            if (steer > 0) average += shift;
            else if (steer < 0) average -= shift;
            small = amount * 7 / 16;
            large = amount * 9 / 16;
            speed = right->speed;
            if (speed < average) {
                b->result += small;
                a->result -= large;
            } else if (average < speed) {
                b->result -= large;
                a->result += small;
            }
        }
    }
}

/* Returns an angle-scaled Q12 axle transfer limit from the speed difference, or INT_MAX for unrestricted coupling. */
static int race_compute_axle_torque_transfer_limit_q12(struct RaceCarMotion *state, int speed, int unused, int delta)
{
    int angle = state->lateral_load;
    int scale;
    int value, left, right;
    if (angle < 0) angle = -angle;
    if (angle <= 1024) scale = 4096;
    else if (angle > 4095) scale = 1024;
    else scale = 1024 + (4096 - angle);
    if (state->data.gears.differential_slip_limit) {
        if (car_gear_and_drive_word(state) == 256 || !state->drive_active) return 0x7fffffff;
        if (scale == 4096 && (state->drive_active == CAR_DRIVE_STATE_ENGAGING || state->brake_input > 3072 ||
            (speed > 0 && speed + delta > 0) || (speed < 0 && speed + delta < 0))) return 0x7fffffff;
    }
    left = state->axle_speed[0];
    right = state->axle_speed[1];
    value = right - left;
    if (value < 0) value = -value;
    value = fixed_mul_q12_floor64(scale, fixed_mul_q12_floor64(state->data.gears.torque_split, value));
    if (value >= 4096) value = state->data.gears.differential_slip_limit ? 0x7fffffff : 4096;
    return value;
}

/* Distributes engine torque across front and rear axles by drivetrain layout,
 * applying center-differential transfer limits and updating wheel angular speeds. */
void race_update_axle_drive_torques_and_speeds(struct RaceSimulationCarEntry *cars, int count)
{
    enum {
        AXLE_DRIVE_STATE_INITIAL = 0,
        AXLE_DRIVE_STATE_FRONT = 1,
        AXLE_DRIVE_STATE_CENTER = 2,
        AXLE_DRIVE_STATE_VARIABLE = 3
    };
    int i;
    unsigned char *cfg = (unsigned char *)g_race_car_resource_table;
    for (i = 0; ; i++) {
        struct RaceCarMotion *body;
        struct RaceCarTransmission *settings;
        int drive, force, limit, extra, state, crossing, j;
        int sum[2], inertia[2];
        if (i >= count) break;
        drive = 0;
        body = &cars[i].motion;
        settings = &body->data.gears;
        DRIVE_SCRATCH->dt = body->time_step_q16;
        if (body->drive_active) {
            switch (settings->drivetrain_type) {
            case CAR_DRIVE_RWD:
            case CAR_DRIVE_AWD_VARIABLE:
            case CAR_DRIVE_AWD_REAR_VARIABLE:
                body->wheels[2].flags |= 8;
                body->wheels[3].flags |= 8;
                break;
            case CAR_DRIVE_FWD:
                body->wheels[0].flags |= 8;
                body->wheels[1].flags |= 8;
                break;
            case CAR_DRIVE_AWD_FRONT_PRIMARY:
                body->wheels[0].flags |= 8;
                body->wheels[1].flags |= 8;
                body->wheels[2].flags |= 4;
                body->wheels[3].flags |= 4;
                break;
            case CAR_DRIVE_AWD_CENTER_DIFF:
                body->wheels[0].flags |= 4;
                body->wheels[1].flags |= 4;
                body->wheels[2].flags |= 8;
                body->wheels[3].flags |= 8;
                break;
            case CAR_DRIVE_AWD_TORQUE_SPLIT:
                body->wheels[0].flags |= 4;
                body->wheels[1].flags |= 4;
                body->wheels[2].flags |= 8;
                body->wheels[3].flags |= 8;
                break;
            }
        }
        if (settings->count == 1) {
            drive = race_compute_speed_regulated_drive_torque(body);
            if (!body->drive_active) drive = 0;
        } else if (body->drive_active) {
            int engine;
            if (settings->count == 2) engine = race_compute_variable_ratio_engine_output(body);
            else engine = race_compute_engine_output(body, body->throttle_demand);
            if (body->drive_active == CAR_DRIVE_STATE_ENGAGED) drive = engine;
            else {
                if (body->drive_active == CAR_DRIVE_STATE_SHIFTING) drive = settings->torque_scale;
                else if (engine > 0) drive = fixed_mul_q12_floor64(race_drive_speed_difference_gain_q12(DRIVE_SCRATCH->cars[i].previous_speed - DRIVE_SCRATCH->cars[i].target_speed), engine);
                else drive = settings->peak_torque_rpm;
                if (DRIVE_SCRATCH->cars[i].previous_speed < DRIVE_SCRATCH->cars[i].target_speed) drive = -drive;
                body->engine_speed += fixed_mul_q16_trunc(DRIVE_SCRATCH->dt, fixed_mul_q12_trunc(engine - drive, settings->flywheel_inertia));
            }
        }
        if (body->gear == 0) drive = -drive;
        drive = fixed_mul_q12_trunc(drive, settings->gear_ratios[body->gear]);
        sum[0] = DRIVE_SCRATCH->cars[i].wheels[0].result + DRIVE_SCRATCH->cars[i].wheels[1].result;
        sum[1] = DRIVE_SCRATCH->cars[i].wheels[2].result + DRIVE_SCRATCH->cars[i].wheels[3].result;
        force = 0;
        state = AXLE_DRIVE_STATE_INITIAL;
        switch (settings->drivetrain_type) {
        case CAR_DRIVE_RWD:
        case CAR_DRIVE_FWD:
            break;
        case CAR_DRIVE_AWD_FRONT_PRIMARY:
            state = AXLE_DRIVE_STATE_FRONT;
            break;
        case CAR_DRIVE_AWD_CENTER_DIFF:
            state = AXLE_DRIVE_STATE_CENTER;
            break;
        case CAR_DRIVE_AWD_VARIABLE:
        case CAR_DRIVE_AWD_REAR_VARIABLE:
        case CAR_DRIVE_AWD_TORQUE_SPLIT:
            force = 0;
            if (settings->drivetrain_type == CAR_DRIVE_AWD_TORQUE_SPLIT) limit = fixed_mul_q12_trunc(settings->torque_split, drive);
            else if (settings->drivetrain_type == CAR_DRIVE_AWD_VARIABLE) {
                if (settings->torque_split == 4096 || drive <= 0 || car_gear_and_drive_word(body) == 256) limit = 0x7fffffff;
                else limit = fixed_mul_q12_floor64(settings->torque_split, drive);
            } else {
                limit = race_compute_axle_torque_transfer_limit_q12(body, drive, sum[0], sum[1]);
                if (limit != 0x7fffffff) limit = (int)fixed_mul_q12_floor64(limit, drive) / 2;
            }
            if (body->variable_transmission) {
                if (limit == 0x7fffffff) state = AXLE_DRIVE_STATE_VARIABLE;
                else {
                    int slip = sum[0] - sum[1] - drive;
                    if (slip < 0) slip = -slip;
                    if (slip > settings->differential_slip_limit) body->variable_transmission = 0;
                    else state = AXLE_DRIVE_STATE_VARIABLE;
                }
            }
            if (!body->variable_transmission) {
                if (limit == 0x7fffffff) {
                    limit = settings->differential_slip_limit;
                    if (body->axle_speed[1] - body->axle_speed[0] < 0) limit = -limit;
                }
                force = limit;
                if (force) state = AXLE_DRIVE_STATE_FRONT;
            }
            if (state) {
                body->wheels[0].flags |= 4;
                body->wheels[1].flags |= 4;
            }
            break;
        }
        extra = 0;
        if (settings->count != 1 && body->drive_active == CAR_DRIVE_STATE_ENGAGED) {
            extra = (settings->flywheel_mass_q6 * settings->gear_ratios[body->gear]) >> 12;
            if (settings->count == 2) extra = (DRIVE_SCRATCH->cars[i].scale * extra) >> 12;
        }
        if (state == AXLE_DRIVE_STATE_VARIABLE) {
            int previous, accel;
            accel = fixed_mul_q16_trunc(DRIVE_SCRATCH->dt,
                ((long long)(drive + sum[0] + sum[1]) << 16) / (settings->drivetrain_inertia[0] + settings->drivetrain_inertia[1] + extra));
            previous = body->axle_speed[0];
            if (cfg[10] == state && settings->drivetrain_type == CAR_DRIVE_AWD_REAR_VARIABLE && body->brake_input > 3072)
                body->axle_speed[0] = previous + accel;
            else
                body->axle_speed[0] += (body->wheels[1].angular_velocity + accel) / 2;
            if (DRIVE_SCRATCH->cars[i].wheels[0].input + DRIVE_SCRATCH->cars[i].wheels[1].input + DRIVE_SCRATCH->cars[i].wheels[2].input + DRIVE_SCRATCH->cars[i].wheels[3].input) {
                if ((int)fixed_mul_q12_floor64(body->axle_speed[0], previous) < 0 || previous == 0) {
                    body->axle_speed[0] = 0;
                    accel = 0;
                }
            }
            body->wheels[3].angular_velocity = accel;
            body->wheels[1].angular_velocity = accel;
            body->axle_speed[1] = body->axle_speed[0];
            DRIVE_SCRATCH->cars[i].torque[0] = drive / 2;
            DRIVE_SCRATCH->cars[i].torque[1] = drive / 2;
        } else if (state == DIFFERENTIAL_STATE_SPLIT) {
            int mean, previous, accel, split, half, spin;
            mean = (body->axle_speed[0] + body->axle_speed[1]) / 2;
            accel = fixed_mul_q16_trunc(((long long)(drive + sum[0] + sum[1]) << 16) / (settings->drivetrain_inertia[0] + settings->drivetrain_inertia[1] + extra),
                DRIVE_SCRATCH->dt);
            previous = mean;
            mean += (body->wheels[1].angular_velocity + accel) / 2;
            if (DRIVE_SCRATCH->cars[i].wheels[0].input + DRIVE_SCRATCH->cars[i].wheels[1].input + DRIVE_SCRATCH->cars[i].wheels[2].input + DRIVE_SCRATCH->cars[i].wheels[3].input) {
                if (fixed_mul_q12_floor64(mean, previous) < 0 || !previous) {
                    mean = 0;
                    accel = mean;
                }
            }
            body->wheels[1].angular_velocity = accel;
            split = body->axle_speed[0] - body->axle_speed[1];
            spin = fixed_mul_q16_trunc(fixed_mul_q12_trunc_shift(sum[0] - sum[1] - fixed_mul_q12_trunc(body->data.gears.torque_split, split), settings->inverse_total_inertia, -4),
                DRIVE_SCRATCH->dt);
            split /= 2;
            half = split;
            split += (body->wheels[3].angular_velocity + spin) / 2;
            if (half * split < 0) {
                split = 0;
                spin = -half;
            }
            body->axle_speed[0] = mean + split;
            body->axle_speed[1] = mean - split;
            body->wheels[3].angular_velocity = spin;
            DRIVE_SCRATCH->cars[i].torque[0] = drive / 2;
            DRIVE_SCRATCH->cars[i].torque[1] = drive / 2;
        } else {
            crossing = 0;
            switch (settings->drivetrain_type) {
            case CAR_DRIVE_FWD:
                inertia[0] = settings->drivetrain_inertia[0] + extra;
                inertia[1] = 0;
                DRIVE_SCRATCH->cars[i].torque[0] = drive;
                DRIVE_SCRATCH->cars[i].torque[1] = 0;
                break;
            case CAR_DRIVE_AWD_FRONT_PRIMARY: {
                int transfer;
                inertia[0] = settings->drivetrain_inertia[0] + extra;
                inertia[1] = settings->drivetrain_inertia[1];
                transfer = fixed_mul_q12_trunc(body->data.gears.torque_split, body->axle_speed[0] - body->axle_speed[1]);
                DRIVE_SCRATCH->cars[i].torque[0] = drive - transfer;
                DRIVE_SCRATCH->cars[i].torque[1] = transfer;
                break;
            }
            case CAR_DRIVE_AWD_CENTER_DIFF:
                break;
            case CAR_DRIVE_RWD:
                inertia[0] = 0;
                inertia[1] = settings->drivetrain_inertia[1] + extra;
                DRIVE_SCRATCH->cars[i].torque[0] = 0;
                DRIVE_SCRATCH->cars[i].torque[1] = drive;
                break;
            case CAR_DRIVE_AWD_VARIABLE:
            case CAR_DRIVE_AWD_REAR_VARIABLE:
            case CAR_DRIVE_AWD_TORQUE_SPLIT:
                inertia[0] = settings->drivetrain_inertia[0];
                inertia[1] = settings->drivetrain_inertia[1] + extra;
                DRIVE_SCRATCH->cars[i].torque[0] = force;
                DRIVE_SCRATCH->cars[i].torque[1] = drive - force;
                break;
            }
            if (state == AXLE_DRIVE_STATE_FRONT) crossing = body->axle_speed[0] - body->axle_speed[1];
            for (j = 0; ; j++) {
                int accel, previous, axle;
                if (j >= 2) break;
                if (settings->differential[j]) {
                    accel = 0;
                    previous = body->axle_speed[j];
                    axle = j * 2;
                    if (inertia[j])
                        accel = fixed_mul_q16_trunc(((long long)(DRIVE_SCRATCH->cars[i].torque[j] + sum[j]) << 16) / inertia[j], DRIVE_SCRATCH->dt);
                    body->axle_speed[j] += (body->wheels[axle + 1].angular_velocity + accel) / 2;
                    if (DRIVE_SCRATCH->cars[i].wheels[axle].input + DRIVE_SCRATCH->cars[i].wheels[axle + 1].input) {
                        if ((int)fixed_mul_q12_floor64(body->axle_speed[j], previous) < 0) {
                            body->axle_speed[j] = 0;
                            accel = 0;
                        } else if (previous == 0) {
                            body->axle_speed[j] = previous;
                            accel = 0;
                        }
                    }
                    body->wheels[axle + 1].angular_velocity = accel;
                }
            }
            if (state == AXLE_DRIVE_STATE_FRONT) {
                int split = body->axle_speed[0] - body->axle_speed[1];
                if ((crossing > 0 && split <= 0) || (crossing < 0 && split >= 0)) {
                    body->axle_speed[1 - settings->driven_axle_mode] = body->axle_speed[settings->driven_axle_mode];
                    if ((unsigned)(settings->drivetrain_type - 4) < 2) body->variable_transmission = 1;
                }
            }
        }
    }
}

/* Integrates independent, locked or differential wheel speeds and applies torque-sensitive or speed-sensitive coupling according to axle mode. */
void race_update_differential_wheel_speeds(struct RaceSimulationCarEntry *cars, int count)
{
    int i, k;
    struct DriveScratch *work;
    for (i = 0; ; i++) {
        struct RaceCarMotion *body;
        struct RaceCarTransmission *settings;
        int j;
        struct DriveSlip *first;
        unsigned long base, offset;
        if (i >= count) break;
        body = &cars[i].motion;
        DRIVE_SCRATCH->dt = body->time_step_q16;
        base = i * sizeof(struct DriveScratchCar);
        for (j = 0; ; j++) {
            struct DriveSlip *pair[2];
            struct DriveSlip *left, *right;
            int difference, amount, lock, mode;
            int axle;
            settings = &body->data.gears;
            work = DRIVE_SCRATCH;
            offset = base + sizeof(int);
            first = (struct DriveSlip *)(offset + (unsigned char *)work);
            if (j >= 2) break;
            axle = j * 2;
            left = pair[0] = first + j * 2;
            right = pair[1] = first + (j * 2 + 1);
            difference = body->wheels[j * 2].speed - body->wheels[j * 2 + 1].speed;
            lock = 0;
            switch (settings->differential[j]) {
            case 1:
                lock = 1;
                break;
            case 3:
            case 4: {
                int torque = *(int *)((base + j * sizeof(int)) + (unsigned char *)work->cars[0].torque);
                int force;
                if (torque >= 0) force = fixed_mul_q12_floor64(settings->accel[j], torque);
                else force = fixed_mul_q12_floor64(settings->decel[j], -torque);
                amount = settings->preload[j];
                if (force < amount) force = amount;
                if (body->differential_locked[j]) {
                    int delta = left->result - right->result;
                    int limit = force * 2;
                    if (delta > limit || delta < -limit) body->differential_locked[j] = 0;
                    else { lock = 1; break; }
                }
                if (difference > 0) { left->result -= force; right->result += force; }
                else if (difference < 0) { left->result += force; right->result -= force; }
                break;
            }
            case 5: {
                int drag;
                amount = fixed_mul_q12_floor64(difference, difference);
                if (amount > settings->preload[j]) amount = settings->preload[j];
                drag = fixed_mul_q12_floor64(settings->accel[j], amount);
                if (difference > 0) { left->result -= drag; right->result += drag; }
                else if (difference < 0) { left->result += drag; right->result -= drag; }
                break;
            }
            case 0: case 2: case 6: case 7: break;
            }
            mode = settings->differential[j];
            if (lock) mode = DIFFERENTIAL_MODE_LOCKED;
            switch (mode) {
            case DIFFERENTIAL_MODE_OPEN:
                k = 0;
                for (;;) {
                    struct RaceCarWheel *wheel;
                    int a, b, v;
                    if (k >= 2) break;
                    wheel = &body->wheels[axle + k];
                    a = fixed_mul_q12_trunc_shift(pair[k]->result, settings->axle_drive_scale[j], -4);
                    b = fixed_mul_q16_trunc(DRIVE_SCRATCH->dt, a);
                    v = wheel->speed + (b + wheel->angular_velocity) / 2;
                    if (pair[k]->input) {
                        if (wheel->speed > 0) { if (v < 0) b = v = 0; }
                        else if (wheel->speed < 0) { if (v > 0) b = v = 0; }
                        else b = v = 0;
                    }
                    wheel->angular_velocity = b;
                    wheel->speed = v;
                    k++;
                }
                break;
            case DIFFERENTIAL_MODE_LOCKED:
                body->wheels[j * 2].speed = body->wheels[j * 2 + 1].speed = fixed_mul_q12_trunc(settings->wheel_radius_q12[j], body->axle_speed[j]);
                body->wheels[j * 2].angular_velocity = 0;
                break;
            default: {
                int a = fixed_mul_q12_trunc_shift(pair[0]->result - pair[1]->result, settings->axle_drive_scale[j], -3);
                int b = fixed_mul_q16_trunc(a, DRIVE_SCRATCH->dt);
                int v = difference / 2;
                v += (body->wheels[j * 2].angular_velocity + b) / 2;
                if (difference * v < 0) {
                    b = v = 0;
                    if (mode == DIFFERENTIAL_MODE_ACTIVE || mode == DIFFERENTIAL_MODE_ALTERNATE) body->differential_locked[j] = 1;
                }
                body->wheels[j * 2].angular_velocity = b;
                {
                    int mean = fixed_mul_q12_trunc(settings->wheel_radius_q12[j], body->axle_speed[j]);
                    body->wheels[j * 2].speed = mean + v;
                    body->wheels[j * 2 + 1].speed = mean - v;
                }
            }
            }
        }
    }
}
