/*
 * Tire grip, longitudinal/lateral force integration, drivetrain/engine RPM step,
 * tire wear, and per-tick simulation parameter setup.
 */
#include "race/race_block.h"
#include "psx_scratchpad.h"
#include "../ovl0_sim_internal.h"
#include "race_ui/race_options.h"
#include "race/race_context.h"

enum {
    RACE_SETUP_PRESET_DEFAULT = 0,
    RACE_SETUP_PRESET_GRIP = 1,
    RACE_SETUP_PRESET_WEAR = 2
};

int race_surface_resistance_scale_q12[8] = { 409, 4096, 2730, 6144, 6144, 6144, 2730, 4096 };
struct FeedbackTable g_race_feedback_table = {
    8, 2, 120, 60, 60, 30, { 0 }, 8,
    { 0, 2, 10, 29, 58, 100, 154, 200 },
    { 0, 0, 10, 15, 32, 72, 144, 255 },
    { 0, 0, 62, 50, 50, 5, 0, 0 },
    { 1, 2, 128, 255, 15, 10, 128, 1 },
    { 20, 20, 80, 200, 200, 80, 40, 20 },
    { 0, 0, 1, 1, 1, 1, 1, 1 },
    {
        { 100, 105, 100, 130, 100, 0, 90, 10, 48, 20, 10, 20, 75, 40, 100, 0 },
        { 100, 105, 100, 170, 50, 0, 90, 17, 45, 20, 10, 20, 75, 40, 100, 0 },
        { 100, 105, 100, 120, 100, 0, 90, 17, 45, 20, 10, 20, 75, 40, 70, 0 },
        { 100, 105, 100, 120, 50, 0, 90, 17, 45, 20, 10, 20, 75, 40, 70, 0 },
        { 100, 100, 105, 100, 50, 0, 90, 20, 40, 20, 30, 20, 50, 40, 50, 0 },
    },
    50, 255, 80, 255, 255, 55, 255, 60, 50, { 0 },
    { 20, 10 }, { 50, 255 }, { 35, 80 }, { 100, 255 }, { 255, 140 },
    { 120, 120 }, { 130, 140 }, { 1, 0 }, { 10, 1 }, 10, 255,
    { 0 }
};
unsigned char race_input_response_params[20] = { 10, 10, 10, 10, 1, 1, 0, 0, 0, 1, 2, 0, 0, 0, 0, 0, 0, 100, 50, 50 };
unsigned char race_wheel_limit_percent[8] = { 100 };
int race_aero_area_scale_q12 = 3277;
int race_aero_force_base = 1024;
int race_feedback_speed_breakpoints[8] = { 0, 4552, 22760, 66004, 132008, 227600, 350504, 455200 };
int race_feedback_response_q12[8] = { 0, 0, 41, 61, 131, 295, 590, 1044 };
int race_feedback_curve_point_count = 8;
int race_steer_error_gain = 409600;
int race_steer_velocity_damping = 20480;
int race_steer_centering_gain = 204800;
int g_race_tire_wear_enabled = 0;
int race_tire_max_wear_grip_reduction_q12 = 0;
int race_drivetrain_tire_force_scale_q12 = 4096;
int race_initial_tire_condition = 0;
unsigned short race_tire_reset_reduction_q12[2] = { 0, 0 };
int race_tire_wear_breakpoint = 0;
int race_tire_breakpoint_grip_reduction_q12 = 0;

int race_drive_speed_difference_gain_q12(int difference)
{
    if (difference < 0)
        difference = -difference;
    difference -= 34133;
    if (difference < 0)
        difference = 0;
    difference = fixed_mul_q12_floor64(difference, 30) + 4096;
    if (difference >= 4608)
        difference = 4608;
    return difference;
}

/* Select or blend driven-axle speeds, account for reverse, and apply the current gear ratio to obtain nonnegative engine speed. */
static int race_engine_speed_from_driven_axles(struct RaceCarMotion *car)
{
    int speed = 0;

    switch (car->data.gears.drivetrain_type) {
    case CAR_DRIVE_RWD:
    case CAR_DRIVE_AWD_VARIABLE:
    case CAR_DRIVE_AWD_REAR_VARIABLE:
        speed = car->axle_speed[1];
        break;
    case CAR_DRIVE_FWD:
    case CAR_DRIVE_AWD_FRONT_PRIMARY:
        speed = car->axle_speed[0];
        break;
    case CAR_DRIVE_AWD_CENTER_DIFF:
        speed = (car->axle_speed[0] + car->axle_speed[1]) / 2;
        break;
    case CAR_DRIVE_AWD_TORQUE_SPLIT:
        speed = car->axle_speed[1] + fixed_mul_q12_trunc(car->data.gears.torque_split, car->axle_speed[0] - car->axle_speed[1]);
        break;
    }

    if (car->gear == 0)
        speed = -speed;
    if (speed <= 0)
        return 0;
    return fixed_mul_q12_floor64(652, fixed_mul_q12_floor64(car->data.gears.gear_ratios[car->gear], speed));
}

void race_update_engine_rpm_clamped(struct RaceCarMotion *car)
{
    int minimum = car->data.engine.min_rpm - 1;
    int rpm = fixed_mul_q12_floor64(car->engine_speed, 60);

    if (rpm < minimum)
        rpm = minimum;
    car->rpm = rpm;
}

static void race_update_single_gear_drive_state(struct RaceCarMotion *state, int index)
{
    if (state->clutch_engagement == 0)
        state->drive_active = CAR_DRIVE_STATE_DISENGAGED;
    else
        state->drive_active = CAR_DRIVE_STATE_ENGAGED;
}

/* Compute each wheel's signed Q12 longitudinal slip ratio, clamp it to unit magnitude and attenuate it at low reference speeds. */
static void race_car_compute_longitudinal_slip_ratios(struct RaceCarMotion *car, int car_index)
{
    enum { slip_threshold = GT2_SLIP_THRESHOLD };
    unsigned int i;
    struct DriveSlip *slip, *base;

    i = 0;
    base = DRIVE_SCRATCH->cars[car_index].wheels;
    for (;;) {
        struct RaceCarWheel *wheel;
        int velocity, speed;
        if (i >= 4)
            break;
        wheel = &car->wheels[i];
        slip = base + i;
        velocity = fixed_mul_q12_trunc(slip->z, wheel->velocity_x) -
                   fixed_mul_q12_trunc(slip->x, wheel->velocity_z);
        speed = wheel->speed;
        slip->reference = 0;
        if ((unsigned int)(speed + slip_threshold) <= 2 * slip_threshold) {
            if (velocity > speed) {
                slip->ratio = 4096;
                slip->direction = -1;
            } else if (velocity < speed) {
                slip->ratio = 4096;
                slip->direction = 1;
            } else {
                slip->ratio = 0;
                slip->direction = 0;
            }
            slip->reference = -1;
        } else if (speed > 0) {
            if (velocity <= speed) {
                slip->ratio = ((long long)fixed_mul_q12_trunc(wheel->speed_factor, velocity - speed) << 12) / speed;
                slip->direction = 1;
                slip->reference = 1;
            } else {
                if ((unsigned int)(velocity + slip_threshold) <= 2 * slip_threshold)
                    slip->ratio = 0;
                else
                    slip->ratio = ((long long)fixed_mul_q12_trunc(wheel->speed_factor, velocity - speed) << 12) / velocity;
                slip->direction = -1;
                slip->reference = -1;
            }
        } else {
            if (velocity >= speed) {
                slip->ratio = ((long long)fixed_mul_q12_trunc(wheel->speed_factor, velocity - speed) << 12) / speed;
                slip->direction = -1;
                slip->reference = 1;
            } else {
                if ((unsigned int)(velocity + slip_threshold) <= 2 * slip_threshold)
                    slip->ratio = 0;
                else
                    slip->ratio = ((long long)fixed_mul_q12_trunc(wheel->speed_factor, velocity - speed) << 12) / velocity;
                slip->direction = 1;
                slip->reference = -1;
            }
        }
        if (slip->ratio > 4096)
            slip->ratio = 4096;
        else if (slip->ratio < -4096)
            slip->ratio = -4096;
        if (!slip->reference) {
            slip->ratio = 0;
        } else {
            int v = slip->reference > 0 ? speed : velocity;
            if (v < 0)
                v = -v;
            if (v < 22760)
                slip->ratio = fixed_mul_q12_low32_trunc((v * 737) >> 12, slip->ratio);
        }
        wheel->slip_ratio = slip->ratio;
        i++;
    }
}

void race_update_longitudinal_slip_ratios(struct RaceSimulationCarEntry *cars, int count)
{
    int i;
    struct RaceSimulationCarEntry *entry;

    i = 0;
    entry = cars;
loop:
    if (i < count) {
        race_car_compute_longitudinal_slip_ratios(&entry->motion, i);
        entry++;
        i++;
        goto loop;
    }
}

/* Evaluate each axle's paired tire curves at the signed wheel slip ratio and retain the absolute slip magnitude and both curve outputs. */
static void race_evaluate_tire_slip_curves(struct RaceSimulationCarEntry *entries, int count)
{
    int i;
    unsigned int j;
    unsigned int scratch;

    i = 0;
    scratch = PSX_SCRATCHPAD_BASE;
    for (; ; i++) {
        struct RaceCarMotion *car;
        struct RaceCarData *data;
        if (i >= count)
            break;
        car = &entries[i].motion;
        data = &car->data;
        for (j = 0; ; j++) {
            struct RaceCarTireCurves *axle;
            struct ScratchWheelView *view;
            struct DriveScratchCar *scratch_car;
            unsigned int car_offset;
            int val;

            if (j >= 4)
                break;
            car_offset = sizeof(int) + i * sizeof(struct DriveScratchCar);
            view = (struct ScratchWheelView *)(j * sizeof(struct DriveSlip) +
                                               i * sizeof(struct DriveScratchCar) + scratch);
            scratch_car = (struct DriveScratchCar *)(car_offset + scratch);
            axle = &data->tire[j >> 1];
            race_interpolate_curve_pair(&axle->slip_grip_x_curve, &axle->slip_grip_y_curve,
                          view->wheel.ratio,
                          &scratch_car->wheels[j].force,
                          &car->wheels[j].slip_curve_y);
            val = view->wheel.ratio;
            if (val < 0)
                val = -val;
            car->wheels[j].slip_magnitude = val;
        }
    }
}

static void race_apply_next_gear(struct RaceCarMotion *car, int index)
{
    struct DriveScratch *scratch = DRIVE_SCRATCH;
    int next = determine_next_gear(car, scratch->flags[index]);

    if (next == -1)
        return;
    if (car->drive_active != CAR_DRIVE_STATE_DISENGAGED) {
        if (next != 0 && car->gear != 0)
            car->drive_active = CAR_DRIVE_STATE_SHIFTING;
        else
            car->drive_active = CAR_DRIVE_STATE_ENGAGING;
    }
    car->gear = next;
}

static void race_update_engine_rpm_unclamped(struct RaceCarMotion *car, int index)
{
    car->rpm = fixed_mul_q12_floor64(car->engine_speed, 60);
}

static void race_select_forward_or_reverse_gear(struct RaceCarMotion *car, int index)
{
    struct DriveScratch *scratch = DRIVE_SCRATCH;
    int gear = car->gear;
    int next = -1;

    if (!scratch->flags[index][0]) {
        if (car->longitudinal_velocity > 1138 || car->throttle_demand) {
            if (!gear)
                next = 1;
        } else if (car->longitudinal_velocity < -1138 && gear) {
            next = 0;
        }
    } else if (gear) {
        next = 0;
    }
    if (next != -1) {
        car->gear = next;
        if (car->data.gears.count == 2)
            car->drive_active = CAR_DRIVE_STATE_ENGAGING;
    }
}

/* Integrates per-wheel tire temperature and wear across all active vehicles
 * and evaluates the resulting Q12 longitudinal and lateral grip multipliers. */
void race_update_tire_wear_and_grip(struct RaceSimulationCarEntry *entries, int count)
{
    int i;
    for (i = 0; ; i++) {
        struct RaceCarMotion *car;
        struct RaceCarData *data;
        int enabled;
        int j;
        unsigned int k;
        int angles[4];
        int delta;
        int *max_wear;

        if (i >= count)
            break;
        max_wear = &g_race_tire_wear_enabled;
        car = &entries[i].motion;
        data = &car->data;
        enabled = *max_wear && !(car->flags & CAR_FLAG_OFF_TRACK_SURFACE);
        if (enabled) {
            for (j = 0; ; j++) {
                struct RaceCarWheel *wheel;
                int wear;
                if (j >= 4)
                    break;
                wheel = &car->wheels[j];
                wear = wheel->tire_wear;
                if (wear >= g_race_tire_wear_enabled) {
                    wheel->tire_wear = g_race_tire_wear_enabled;
                    wheel->grip_factor = 4096 - race_tire_max_wear_grip_reduction_q12;
                    wheel->wear_indicator = 127;
                } else if (wear >= race_tire_wear_breakpoint) {
                    int ratio = ((long long)(wear - race_tire_wear_breakpoint) << 12) / (g_race_tire_wear_enabled - race_tire_wear_breakpoint);
                    wheel->grip_factor = 4096 - race_tire_breakpoint_grip_reduction_q12 - fixed_mul_q12_floor64(ratio, race_tire_max_wear_grip_reduction_q12 - race_tire_breakpoint_grip_reduction_q12);
                    if (ratio >= 4096)
                        wheel->wear_indicator = 127;
                    else
                        wheel->wear_indicator = 64 + (ratio >> 6);
                } else if (wear >= 0) {
                    int ratio = ((long long)wear << 12) / race_tire_wear_breakpoint;
                    wheel->grip_factor = 4096 - fixed_mul_q12_floor64(race_tire_breakpoint_grip_reduction_q12, ratio);
                    if (ratio >= 4096)
                        wheel->wear_indicator = 63;
                    else
                        wheel->wear_indicator = ratio >> 6;
                } else if (wear >= race_initial_tire_condition) {
                    int ratio = ((long long)-wear << 12) / -race_initial_tire_condition;
                    wheel->grip_factor = 4096 - fixed_mul_q12_floor64(*(int *)&race_tire_reset_reduction_q12[0], ratio);
                    if (ratio >= 4096)
                        wheel->wear_indicator = -63;
                    else
                        wheel->wear_indicator = -(ratio >> 6);
                } else {
                    wheel->grip_factor = 4096;
                    wheel->wear_indicator = -128;
                }
            }
        }
        delta = car->roll - car->ground_roll;
        angles[0] = angles[2] = -delta;
        angles[1] = angles[3] = delta;
        for (k = 0; ; k++) {
            struct RaceCarWheel *wheel;
            struct RaceCarTireCurves *tire;
            int load, angle, grip;
            if (k >= 4)
                break;
            wheel = &car->wheels[k];
            load = wheel->contact_load;
            if (enabled)
                load = (wheel->grip_factor * load) >> 12;
            tire = &data->tire[k / 2];
            load = eval_engine_curve_clamped((EngineCurve *)&tire->load_curve, load);
            angle = angles[k] + data->camber[k / 2];
            if (angle < 0)
                angle = -angle;
            angle = (short)race_interpolate_curve(&tire->camber_curve, angle);
            grip = (angle * load) >> 12;
            wheel->grip = (data->surface_scale_q8[wheel->surface_type] * grip) >> 8;
        }
    }
}

/* Compute wheel travel angles and Q12 slip weights from planar velocity, suppressing slip at very low speeds. */
void race_update_wheel_slip_angles_and_weights(struct RaceSimulationCarEntry *entries, int count)
{
    int i;
    unsigned int j;

    for (i = 0; ; i++) {
        struct RaceCarMotion *car;
        if (i >= count)
            break;
        car = &entries[i].motion;
        for (j = 0; ; j++) {
            int vx, vy;
            struct RaceCarWheel *wheel;
            int weight;
            int angle;
            short *weight_out;

            if (j >= 4)
                break;
            wheel = &car->wheels[j];
            vx = wheel->velocity_x;
            vy = wheel->velocity_z;
            weight_out = &wheel->slip_gain;
            if (vx < -11380 || vx > 11380 || vy > 11380 || vy < -11380) {
                weight = 4096;
            } else {
                int speed = ComputeSquareRoot(((vy * vy) >> 12) + ((vx * vx) >> 12), 6);
                if (speed >= 11380) {
                    weight = 4096;
                } else if (speed <= 1138) {
                    weight = 0;
                } else {
                    weight = ((speed - 1138) * 1638) >> 12;
                }
            }
            *weight_out = weight;
            if (weight == 0) {
                angle = 0;
            } else {
                angle = rotation_atan2_i32(-vy, vx);
            }
            wheel->slip_angle = angle;
        }
    }
}

static int race_evaluate_lateral_force_curve(struct RaceCurve *curve, int angle)
{
    short sign;
    short folded;

    if (angle < -1024) {
        folded = angle + 2048;
        sign = -1;
    } else if (angle < 0) {
        folded = -angle;
        sign = -1;
    } else {
        if (angle < 1024) {
            folded = angle;
        } else {
            folded = 2048 - angle;
        }
        sign = 1;
    }
    return sign * (short)race_interpolate_curve(curve, folded);
}

/* Advance free-running or coupled engine speed, resolve engagement transitions, and refresh the clamped RPM reading. */
static inline void drive_engine_update(struct RaceCarMotion *car, int i, struct DriveScratch *scratch)
{
    struct RaceCarData *data = &car->data;
    struct RaceCarTransmission *gears = &data->gears;
    EngineCurve *engine = &data->engine;

    if (!car->drive_active) {
        int minimum = (engine->min_rpm << 12) / 60;
        int torque = race_compute_engine_output(car, car->throttle_demand);
        car->engine_speed += fixed_mul_q16_trunc(fixed_mul_q12_trunc(torque, gears->flywheel_inertia), scratch->dt);
        if (car->engine_speed < minimum)
            car->engine_speed = minimum;
    } else {
        int speed = race_engine_speed_from_driven_axles(car);
        if (car->drive_active == CAR_DRIVE_STATE_ENGAGED) {
            if (gears->count == 2)
                car->engine_speed = scratch->cars[i].scale * speed >> 12;
            else
                car->engine_speed = speed;
        } else if (car->drive_active == CAR_DRIVE_STATE_ENGAGING || car->drive_active == CAR_DRIVE_STATE_SHIFTING) {
            int target = scratch->cars[i].target_speed;
            int previous = scratch->cars[i].previous_speed;
            int engage = (target >= previous && car->engine_speed >= speed) ||
                         (previous >= target && car->engine_speed <= speed);
            if (engage) {
                car->drive_active = CAR_DRIVE_STATE_ENGAGED;
                car->engine_speed = speed;
                car->shift_timer = race_simulation_fps / 5;
            }
            if (car->drive_active == CAR_DRIVE_STATE_SHIFTING && scratch->cars[i].target_speed <= (data->engine.min_rpm << 12) / 60)
                car->drive_active = CAR_DRIVE_STATE_DISENGAGED;
            if (car->drive_active == CAR_DRIVE_STATE_ENGAGING && car->brake_input == 4096 &&
                car->engine_speed < ((data->engine.min_rpm + 500) << 12) / 60)
                car->drive_active = CAR_DRIVE_STATE_DISENGAGED;
        }
        if (car->engine_speed < 0)
            car->engine_speed = 0;
        else {
            int maximum = ((data->engine.max_rpm + 10) << 12) / 60;
            if (car->engine_speed >= maximum)
                car->engine_speed = maximum;
        }
    }
    race_update_engine_rpm_clamped(car);
}

/* Accumulate load-weighted longitudinal and lateral slip wear on asphalt and cap the reported per-tick increment at 255. */
static inline void drive_update_wear(struct RaceCarMotion *car, struct DriveScratch *scratch)
{
    struct RaceCarData *data = &car->data;
    int k;

    for (k = 0; ; k++) {
        struct RaceCarWheel *wheel;
        int axle, load, wear;
        if (k >= 4)
            break;
        wheel = &car->wheels[k];
        axle = k >> 1;
        wheel->wear_delta = 0;
        /* Surface 0 (asphalt) is the only surface that accumulates tire wear. */
        if (wheel->surface_type)
            continue;
        load = wheel->contact_load;
        if (!load)
            continue;
        load = (load + data->sprung_axle_weight[axle]) / 3;
        wear = wheel->slip_magnitude * data->slip_wear[axle] >> 12;
        wear += wheel->lateral_slip * data->lateral_wear[axle] >> 12;
        wear = (wear * load >> 12) * scratch->dt >> 16;
        wheel->tire_wear += wear;
        if (wear > 255)
            wear = 255;
        wheel->wear_delta = wear;
    }
}

/* Advance drivetrain engagement, tire forces, vehicle motion and optional tire wear for one simulation tick. */
void race_update_drivetrains_and_tire_forces(struct RaceSimulationCarEntry *cars, int count)
{
    struct DriveScratch *work = DRIVE_SCRATCH;
    short x[4], z[4];

    {
        int i = 0;
        for (; ; i++) {
            struct RaceCarMotion *car;
            struct RaceCarData *data;

            if (i >= count)
                break;
            car = &cars[i].motion;
            data = &car->data;
            DRIVE_SCRATCH->dt = car->time_step_q16;
            DRIVE_SCRATCH->cars[i].target_speed = 0;
            DRIVE_SCRATCH->cars[i].previous_speed = 0;
            if (car->data.gears.count == 1) {
                race_update_single_gear_drive_state(car, i);
            } else {
                switch (car->drive_active) {
                case CAR_DRIVE_STATE_DISENGAGED:
                    if (car->clutch_engagement) {
                        if ((car->longitudinal_velocity > 11380 && car->gear) || (car->longitudinal_velocity < -11380 && !car->gear)) {
                            if (car->throttle_demand > 1024)
                                car->drive_active = CAR_DRIVE_STATE_SHIFTING;
                        } else if (car->rpm > car->data.gears.idle_rpm)
                            car->drive_active = CAR_DRIVE_STATE_ENGAGING;
                        else
                            car->clutch_engagement = 0;
                    }
                    break;
                case CAR_DRIVE_STATE_ENGAGED:
                    if (!car->clutch_engagement)
                        car->drive_active = CAR_DRIVE_STATE_DISENGAGED;
                    else if (car->data.gears.count == 2)
                        DRIVE_SCRATCH->cars[i].target_speed = race_engine_speed_from_driven_axles(car);
                    break;
                }
                if (car->drive_active == CAR_DRIVE_STATE_ENGAGING || car->drive_active == CAR_DRIVE_STATE_SHIFTING) {
                    DRIVE_SCRATCH->cars[i].previous_speed = car->engine_speed;
                    DRIVE_SCRATCH->cars[i].target_speed = race_engine_speed_from_driven_axles(car);
                    if (car->drive_active == CAR_DRIVE_STATE_SHIFTING) {
                        if (DRIVE_SCRATCH->cars[i].target_speed < DRIVE_SCRATCH->cars[i].previous_speed)
                            car->throttle_demand = 0;
                        else
                            car->throttle_demand = 4096;
                    }
                }
            }
            {
                unsigned int j;
                short rear;

                for (j = 0; ; j++) {
                    unsigned int axle;
                    if (j >= 4)
                        break;
                    axle = j / 2;
                    DRIVE_SCRATCH->cars[i].wheels[j].input = car->wheels[j].brake_input * data->axle_scale[axle] >> 12;
                }
                rear = car->handbrake_input * data->rear_scale >> 12;

                for (j = 2; ; j++) {
                    int input;
                    if (j >= 4)
                        break;
                    input = DRIVE_SCRATCH->cars[i].wheels[j].input + rear;
                    DRIVE_SCRATCH->cars[i].wheels[j].input = input;
                }
            }
            {
                unsigned int j;

                for (j = 0; ; j++) {
                    struct RaceCarWheel *wheel;
                    int flags;
                    if (j >= 4)
                        break;
                    wheel = &car->wheels[j];
                    flags = DRIVE_SCRATCH->cars[i].wheels[j].input ? CAR_WHEEL_FLAG_BRAKING : 0;
                    if (!wheel->contact_load)
                        flags |= CAR_WHEEL_FLAG_AIRBORNE;
                    wheel->flags = flags;
                }
            }
        }
    }

    {
        int i = 0;
        struct DriveScratch *scratch = DRIVE_SCRATCH;

        for (; ; i++) {
            struct RaceCarMotion *car;
            int load, k;
            if (i >= count)
                break;
            car = &cars[i].motion;
            load = 0;
            car->longitudinal_force_adjustment = 0;
            car->drive_force = 0;
            car->lateral_force_adjustment = 0;
            car->longitudinal_accel = 0;
            for (k = 0; k < 4; k++)
                load += fixed_mul_q12_floor64(car->wheels[k].contact_load, race_surface_resistance_scale_q12[car->wheels[k].surface_type]);
            if (car->longitudinal_velocity > 0)
                scratch->cars[i].resistance = -fixed_mul_q12_floor64(eval_engine_curve_clamped((EngineCurve *)&g_race_resistance_curve, car->longitudinal_velocity), load);
            else if (car->longitudinal_velocity < 0)
                scratch->cars[i].resistance = fixed_mul_q12_floor64(eval_engine_curve_clamped((EngineCurve *)&g_race_resistance_curve, -car->longitudinal_velocity), load);
            else
                scratch->cars[i].resistance = 0;
        }
    }

    race_evaluate_tire_slip_curves(cars, count);
    {
        int i = 0;
        struct DriveScratch *scratch = DRIVE_SCRATCH;

        for (; ; i++) {
            struct RaceCarMotion *car;
            if (i >= count)
                break;
            car = &cars[i].motion;
            {
                unsigned int j;

                for (j = 0; ; j++) {
                    struct RaceCarWheel *wheel;
                    struct DriveSlip *slip;
                    unsigned int offset;
                    int force, scaled, drive, brake, drive_scaled, brake_scaled;
                    if (j >= 4)
                        break;
                    offset = sizeof(scratch->dt) + i * sizeof(struct DriveScratchCar);
                    slip = &((struct DriveScratchCar *)(offset + (unsigned int)scratch))->wheels[j];
                    wheel = &car->wheels[j];
                    force = fixed_mul_q12_floor64(slip->force, car->wheels[j].grip);
                    if (slip->direction < 0)
                        force = -force;
                    scaled = fixed_mul_q12_trunc(wheel->speed_factor, force);
                    if (slip->reference >= 0) {
                        drive = force;
                        brake = 0;
                        drive_scaled = scaled;
                        brake_scaled = 0;
                    } else {
                        drive = 0;
                        brake = force;
                        drive_scaled = 0;
                        brake_scaled = scaled;
                    }
                    slip->drive = drive_scaled;
                    slip->brake = brake_scaled;
                    wheel->drive_force = drive;
                    wheel->brake_force = brake;
                }
            }
        }
    }

    {
        int i;

        for (i = 0; ; i++) {
            struct RaceCarMotion *car;
            struct RaceCarData *data;
            if (i >= count)
                break;
            car = &cars[i].motion;
            data = &car->data;
            {
                unsigned int j;

                for (j = 0; ; j++) {
                    struct RaceCarWheel *wheel;
                    int speed, delta;
                    if (j >= 4)
                        break;
                    wheel = &car->wheels[j];
                    if (!wheel->slip_gain) {
                        wheel->lateral_force = 0;
                        wheel->lateral_slip = 0;
                    } else {
                        int direction = wheel->slip_angle;
                        if (wheel->speed > 0) {
                            int angle = angle_delta(wheel->steer_angle, direction);
                            int force = fixed_mul_q12_trunc(wheel->slip_gain, race_evaluate_lateral_force_curve(&data->tire[j / 2].lateral_grip_curve, angle));
                            if (force > wheel->slip_curve_y)
                                force = wheel->slip_curve_y;
                            else if (force < -wheel->slip_curve_y)
                                force = -wheel->slip_curve_y;
                            wheel->lateral_slip = __builtin_abs(force);
                            wheel->lateral_force = fixed_mul_q12_low32_trunc(wheel->grip, force);
                        } else {
                            int angle = angle_delta(wheel->steer_angle + 2048, direction);
                            int force = fixed_mul_q12_trunc(wheel->slip_gain, race_evaluate_lateral_force_curve(&data->tire[j / 2].lateral_grip_curve, angle));
                            if (force > wheel->slip_curve_y)
                                force = wheel->slip_curve_y;
                            else if (force < -wheel->slip_curve_y)
                                force = -wheel->slip_curve_y;
                            wheel->lateral_slip = __builtin_abs(force);
                            wheel->lateral_force = -fixed_mul_q12_low32_trunc(wheel->grip, force);
                        }
                    }
                    speed = wheel->speed;
                    delta = car->longitudinal_velocity - speed;
                    if (speed > -5690 && speed < 5690 && delta > -1138 && delta < 1138) {
                        int wheel_speed;
                        int v = fixed_mul_q12_trunc(gt_cos_tbl[wheel->steer_angle & 4095], wheel->velocity_z)
                              + fixed_mul_q12_trunc(gt_sin_tbl[wheel->steer_angle & 4095], car->wheels[j].velocity_x);
                        short adjustment;
                        wheel_speed = speed;
                        if (v > 0) {
                            if (v > 2275)
                                v = 8192;
                            else
                                v = fixed_mul_q12_low32_trunc(14742, v);
                        } else if (v < 0) {
                            if (v < -2275)
                                v = -8192;
                            else
                                v = fixed_mul_q12_low32_trunc(14742, v);
                        } else {
                            adjustment = 0;
                            goto addAdjustment;
                        }
                        if (wheel_speed < 0)
                            wheel_speed = -wheel_speed;
                        adjustment = fixed_mul_q12_low32_trunc((5690 - wheel_speed) * 2948 >> 12, v);
                    addAdjustment:
                        wheel->lateral_force += adjustment;
                    }
                }
            }
        }
    }

    {
        int i = 0;
        for (; ; i++) {
            struct RaceCarMotion *car;
            int drive_force;
            short mass;
            if (i >= count)
                break;
            car = &cars[i].motion;
            work->dt = car->time_step_q16;
            drive_force = 0;
            {
                unsigned int j;

                for (j = 0; ; j++) {
                    int value;
                    if (j >= 4)
                        break;
                    value = fixed_mul_q12_low32_trunc(DRIVE_SCRATCH->cars[i].wheels[j].z, car->wheels[j].drive_force);
                    drive_force += value;
                }
            }
            car->drive_force += drive_force;
            car->drive_force += DRIVE_SCRATCH->cars[i].resistance;
            mass = 0;
            {
                unsigned int j;

                for (j = 0; ; j++) {
                    struct RaceCarWheel *wheel;
                    if (j >= 4)
                        break;
                    wheel = &car->wheels[j];
                    if (!(wheel->flags & CAR_WHEEL_FLAG_LOCKED_MASK))
                        mass += car->data.gears.wheel_inertia[j / 2];
                }
            }
            if (mass)
                DRIVE_SCRATCH->cars[i].inverse_mass = 0x1000000 / (mass + car->data.mass);
            else
                DRIVE_SCRATCH->cars[i].inverse_mass = car->data.inverse_mass;
            car->longitudinal_accel += fixed_mul_q12_trunc(car->drive_force + car->longitudinal_force_adjustment + car->aero_drag_force,
                                                    DRIVE_SCRATCH->cars[i].inverse_mass);
            car->longitudinal_velocity += fixed_mul_q16_trunc(car->longitudinal_accel, DRIVE_SCRATCH->dt);
            if (car->longitudinal_velocity) {
                int speed, force, accel;
                force = 0;
                {
                    unsigned int j;

                    for (j = 0; ; j++) {
                        int value;
                        if (j >= 4)
                            break;
                        value = fixed_mul_q12_low32_trunc(DRIVE_SCRATCH->cars[i].wheels[j].z, car->wheels[j].brake_force);
                        force += value;
                        /* Retail quirk: induced cornering drag reads wheels[0].lateral_force
                         * (front-left) for all four wheels instead of wheels[j].lateral_force. */
                        force -= fixed_mul_q12_low32_trunc(DRIVE_SCRATCH->cars[i].wheels[j].x, car->wheels[0].lateral_force);
                    }
                }
                accel = fixed_mul_q12_low32_trunc(DRIVE_SCRATCH->cars[i].inverse_mass, force);
                speed = car->longitudinal_velocity + fixed_mul_q16_trunc(accel, DRIVE_SCRATCH->dt);
                if ((car->longitudinal_velocity ^ speed) >= 0) {
                    car->drive_force += force;
                    car->longitudinal_accel += accel;
                } else {
                    speed = 0;
                    /* Retail quirk: multiplies by Q16 dt through a Q12 multiply instead of inv_dt. */
                    car->longitudinal_accel += fixed_mul_q12_trunc(car->time_step_q16, -car->longitudinal_velocity);
                }
                car->longitudinal_velocity = speed;
            }
        }
    }

    race_update_car_wheels(cars, count);
    {
        int i;

        for (i = 0; ; i++) {
            struct RaceCarMotion *car;
            if (i >= count)
                break;
            car = &cars[i].motion;
            work->dt = car->time_step_q16;
            if (car->data.gears.count == 1) {
                race_update_engine_rpm_unclamped(car, i);
                race_select_forward_or_reverse_gear(car, i);
            } else if (car->data.gears.count == 2) {
                drive_engine_update(car, i, work);
                race_select_forward_or_reverse_gear(car, i);
            } else {
                drive_engine_update(car, i, work);
                race_apply_next_gear(car, i);
            }
        }
    }

    {
        int i;

        for (i = 0; ; i++) {
            struct RaceCarMotion *car;
            struct RaceCarData *data;
            int moment, total;
            if (i >= count)
                break;
            car = &cars[i].motion;
            work->dt = car->time_step_q16;
            data = &car->data;
            if (car->airborne) {
                car->lateral_accel = 0;
                car->lateral_load = 0;
                continue;
            }
            x[0] = -data->front_half_track;
            z[0] = data->front_axle_distance;
            x[1] = data->front_half_track;
            z[1] = data->front_axle_distance;
            x[2] = -data->rear_half_track;
            z[2] = -data->rear_axle_distance;
            x[3] = data->rear_half_track;
            z[3] = -data->rear_axle_distance;
            total = 0;
            moment = 0;
            {
                unsigned int j;

                for (j = 0; ; j++) {
                    struct RaceCarWheel *wheel;
                    struct DriveSlip *slip;
                    unsigned int offset;
                    int lateral, longitudinal, fx, fz;
                    if (j >= 4)
                        break;
                    wheel = &car->wheels[j];
                    offset = sizeof(work->dt) + i * sizeof(struct DriveScratchCar);
                    slip = &((struct DriveScratchCar *)(offset + (unsigned int)work))->wheels[j];
                    longitudinal = wheel->drive_force + wheel->brake_force;
                    lateral = wheel->lateral_force;
                    fx = -fixed_mul_q12_trunc(slip->z, lateral) - fixed_mul_q12_trunc(slip->x, longitudinal);
                    fz = fixed_mul_q12_trunc(slip->z, longitudinal) - fixed_mul_q12_trunc(slip->x, lateral);
                    total += fx;
                    moment += fixed_mul_q12_trunc(x[j], fz) - fixed_mul_q12_trunc(z[j], fx);
                }
            }
            car->yaw_velocity += fixed_mul_q16_trunc(work->dt, fixed_mul_q12_trunc(data->inverse_inertia, moment));
            {
                int limit = 0x80000;
                if (car->yaw_velocity > limit)
                    car->yaw_velocity = limit;
                else {
                    limit = -0x80000;
                    if (car->yaw_velocity < limit)
                        car->yaw_velocity = limit;
                }
            }
            car->lateral_accel = fixed_mul_q12_trunc(total - car->lateral_force_adjustment, data->inverse_mass);
            car->lateral_load = fixed_mul_q12_trunc(car->lateral_accel, data->inverse_reference_grip);
        }
    }

    {
        int i;

        for (i = 0; ; i++) {
            struct RaceCarMotion *car;
            if (i >= count)
                break;
            car = &cars[i].motion;
            work->dt = car->time_step_q16;
            if (car->countdown_active || car->ai_delay || car->driving_mode == CAR_DRIVING_MODE_STOPPED) {
                car->drive_force = 0;
                car->yaw_velocity = 0;
                car->velocity[0] = 0;
                car->velocity[1] = 0;
                if (!car->ai_delay) {
                    car->pitch_velocity = 0;
                    car->roll_velocity = 0;
                    car->velocity[2] = 0;
                }
                continue;
            }
            if (!car->airborne) {
                if (car->longitudinal_velocity > -1138 && car->longitudinal_velocity < 1138 &&
                    !car->wheels[0].slip_gain && !car->wheels[1].slip_gain &&
                    !car->wheels[2].slip_gain && !car->wheels[3].slip_gain &&
                    ((car->wheels[0].flags & CAR_WHEEL_FLAG_BRAKING) || (car->wheels[1].flags & CAR_WHEEL_FLAG_BRAKING) ||
                     (car->wheels[2].flags & CAR_WHEEL_FLAG_BRAKING) || (car->wheels[3].flags & CAR_WHEEL_FLAG_BRAKING))) {
                    car->yaw_velocity = 0;
                    car->velocity[0] = 0;
                    car->velocity[1] = 0;
                    car->drive_force = 0;
                    car->longitudinal_accel = 0;
                    car->lateral_accel = 0;
                    car->lateral_load = 0;
                    car->longitudinal_velocity = 0;
                    car->lateral_velocity = 0;
                } else {
                    int k;
                    int forward = fixed_mul_q16_trunc(car->longitudinal_accel, work->dt);
                    int side = fixed_mul_q16_trunc(car->lateral_accel, work->dt);
                    for (k = 0; k < 2; k++)
                        car->velocity[k] += fixed_mul_q12_low32_trunc(forward, car->body_pose.axes[0][k]) +
                                            fixed_mul_q12_low32_trunc(side, car->body_pose.axes[1][k]);
                }
            }
            if (car->overlap_correction[0] || car->overlap_correction[1]) {
                int k;
                for (k = 0; ; k++) {
                    int impulse;
                    if (k >= 2)
                        break;
                    impulse = fixed_mul_q12_trunc(car->overlap_correction[k], car->data.inverse_mass);
                    car->velocity[k] += fixed_mul_q16_trunc(impulse, work->dt);
                }
            }
        }
    }

    if (g_race_tire_wear_enabled) {
        int i = 0;
        struct DriveScratch *scratch = DRIVE_SCRATCH;

        for (; ; i++) {
            struct RaceCarMotion *car;
            if (i >= count)
                break;
            car = &cars[i].motion;
            if (car->flags & CAR_FLAG_OFF_TRACK_SURFACE)
                continue;
            scratch->dt = car->time_step_q16;
            drive_update_wear(car, scratch);
        }
    }

    if (race_is_outside_modes_3_and_6()) {
        int i;
        for (i = 0; ; i++) {
            struct RaceCarMotion *car;
            int flag;
            if (i >= count)
                break;
            car = &cars[i].motion;
            flag = 0;
            if (*(unsigned int *)&car->course_point_type & ((CAR_FLAG_PIT_NEEDED | CAR_FLAG_PIT_REQUESTED) << 8))
                continue;
            if (g_race_tire_wear_enabled) {
                int k;
                for (k = 0; ; k++) {
                    struct RaceCarWheel *wheel;
                    if (k >= 4)
                        break;
                    wheel = &car->wheels[k];
                    if (wheel->tire_wear >= 0 && wheel->grip_factor < race_drivetrain_tire_force_scale_q12) {
                        flag = 1;
                        break;
                    }
                }
            }
            if (!flag && car_get_mode_rule_class(car) == RACE_RULE_CLASS_EVENT_PENALTY) {
                int k;
                for (k = 0; ; k++) {
                    struct RaceCarWheel *wheel;
                    if (k >= 4)
                        break;
                    wheel = &car->wheels[k];
                    if (wheel->toe_correction) {
                        flag = 1;
                        break;
                    }
                }
            }
            if (flag == 1) {
                car->flags |= CAR_FLAG_PIT_NEEDED;
                if (car->data.control_mode)
                    car->flags |= CAR_FLAG_PIT_REQUESTED;
            }
        }
    }
}

int race_find_peak_front_lateral_force_angle(struct RaceCarData *car_data)
{
    int base = 0;
    int max_val = 0;
    int best_deg = 90;
    int deg;

    for (deg = -45; ; deg++) {
        int angle;
        int force;
        int val;

        if (deg > 45)
            break;
        angle = (deg << 12) / 360;
        force = race_evaluate_lateral_force_curve(&car_data->tire[0].lateral_grip_curve, angle - base);
        val = fixed_mul_q12_trunc(gt_cos_tbl[angle & 0xfff], force);

        if (val > max_val) {
            max_val = val;
            best_deg = deg;
        }
    }
    return (best_deg << 12) / 360;
}

static void race_apply_extended_setup_preset(unsigned int preset)
{

    switch (preset) {
    case RACE_SETUP_PRESET_GRIP:
        ((struct RaceOptions *)&g_race_options)->initial_condition = 2;
        ((struct RaceOptions *)&g_race_options)->wear_breakpoint = 16;
        ((struct RaceOptions *)&g_race_options)->wear_limit = 20;
        ((struct RaceOptions *)&g_race_options)->reset_grip_loss_percent = 10;
        ((struct RaceOptions *)&g_race_options)->force_reduction_percent = 13;
        ((struct RaceOptions *)&g_race_options)->breakpoint_grip_loss_percent = 15;
        ((struct RaceOptions *)&g_race_options)->max_grip_loss_percent = 25;
        break;
    case RACE_SETUP_PRESET_WEAR:
        ((struct RaceOptions *)&g_race_options)->initial_condition = 1;
        ((struct RaceOptions *)&g_race_options)->wear_breakpoint = 8;
        ((struct RaceOptions *)&g_race_options)->wear_limit = 10;
        ((struct RaceOptions *)&g_race_options)->reset_grip_loss_percent = 10;
        ((struct RaceOptions *)&g_race_options)->force_reduction_percent = 13;
        ((struct RaceOptions *)&g_race_options)->breakpoint_grip_loss_percent = 15;
        ((struct RaceOptions *)&g_race_options)->max_grip_loss_percent = 25;
        break;
    default:
        ((struct RaceOptions *)&g_race_options)->initial_condition = 0;
        ((struct RaceOptions *)&g_race_options)->wear_breakpoint = 0;
        ((struct RaceOptions *)&g_race_options)->wear_limit = 0;
        ((struct RaceOptions *)&g_race_options)->reset_grip_loss_percent = 0;
        ((struct RaceOptions *)&g_race_options)->force_reduction_percent = 100;
        ((struct RaceOptions *)&g_race_options)->breakpoint_grip_loss_percent = 0;
        ((struct RaceOptions *)&g_race_options)->max_grip_loss_percent = 0;
        break;
    }
}

static unsigned int race_apply_setup_triplet_preset(unsigned int preset)
{
    unsigned int ret = 0;

    switch (preset) {
    case RACE_SETUP_PRESET_GRIP:
        ret = 1;
        ((struct RaceOptions *)&g_race_options)->max_catchup_percent = 15;
        ((struct RaceOptions *)&g_race_options)->catchup_start_gap = 20;
        ((struct RaceOptions *)&g_race_options)->catchup_full_gap_tens = 100;
        break;
    case RACE_SETUP_PRESET_WEAR:
        ret = 1;
        ((struct RaceOptions *)&g_race_options)->max_catchup_percent = 20;
        ((struct RaceOptions *)&g_race_options)->catchup_start_gap = 10;
        ((struct RaceOptions *)&g_race_options)->catchup_full_gap_tens = 20;
        break;
    default:
        ((struct RaceOptions *)&g_race_options)->max_catchup_percent = 0;
        ((struct RaceOptions *)&g_race_options)->catchup_start_gap = 0;
        ((struct RaceOptions *)&g_race_options)->catchup_full_gap_tens = 0;
        break;
    }
    return ret;
}

/* Convert setup values to fixed-point aerodynamic, surface and steering parameters and bind the resistance curve to its converted samples. */
static void race_load_feedback_parameters(void)
{
    /* The setup reader indexes the feedback and input rates as one parameter block. */
    struct RaceParamTable {
        struct FeedbackTable feedback;
        unsigned char rates[17];
        unsigned char steer_gain, damping_tenths, centering_gain;
    };
    int i;

    race_aero_area_scale_q12 = ((int)g_race_feedback_table.aero_area_tenths << 12) / 10;
    if (g_race_feedback_table.aero_area_tenths != 0) {
        race_aero_force_base = ((int)g_race_feedback_table.aero_force_numerator << 12) / g_race_feedback_table.aero_area_tenths;
    } else {
        race_aero_force_base = 0;
    }

    race_feedback_curve_point_count = g_race_feedback_table.feedback_curve_point_count;
    for (i = 0; i < race_feedback_curve_point_count; i++) {
        race_feedback_speed_breakpoints[i] = g_race_feedback_table.feedback_speed_breakpoints_raw[i] * 2276;
        race_feedback_response_q12[i] = ((int)g_race_feedback_table.feedback_response_thousandths[i] << 12) / 1000;
    }

    for (i = 0; i < 8; i++) {
        race_surface_wave_amplitude[i] = ((int)g_race_feedback_table.surface_wave_amplitude_mm[i] << 12) / 1000;
    }

    for (i = 0; i < 8; i++) {
        race_surface_resistance_scale_q12[i] = ((int)g_race_feedback_table.surface_resistance_tenths[i] << 12) / 10;
    }

    for (i = 0; i < 8; i++) {
        race_surface_wave_frequency[i] = ((int)g_race_feedback_table.surface_wave_frequency_tenths[i] << 8) / 10;
    }

    for (i = 0; i < 8; i++) {
        race_surface_wave_scale_flags[i] = g_race_feedback_table.surface_wave_scale_flags[i];
    }

    race_steer_error_gain = (int)((struct RaceParamTable *)&g_race_feedback_table)->steer_gain << 12;
    race_steer_velocity_damping = ((int)((struct RaceParamTable *)&g_race_feedback_table)->damping_tenths << 12) / 10;
    race_steer_centering_gain = (int)((struct RaceParamTable *)&g_race_feedback_table)->centering_gain << 12;
    ((struct RaceIntCurve *)&g_race_resistance_curve)->x = race_feedback_speed_breakpoints;
    ((struct RaceIntCurve *)&g_race_resistance_curve)->y = race_feedback_response_q12;
    ((struct RaceIntCurve *)&g_race_resistance_curve)->count = race_feedback_curve_point_count;
}

/* Build fixed-point tire response and wear parameters from course and race settings, then derive per-tick pedal response limits. */
static void race_initialize_simulation_parameters(int unused)
{
    int i;

    race_load_feedback_parameters();
    for (i = 0; ; i++) {
        struct RaceSlipParam *params;
        unsigned char *src;
        int index;
        if (i >= 4)
            break;
        params = &g_race_tire_slip_params[i];
        index = i;
        if (get_course_entry(g_race_render_options[0x5d2c])[4] & COURSE_FLAG_DIRT)
            index = 4;
        src = g_race_feedback_table.tires[index];
        params->low_slip_gain_q12 = (src[3] << 12) / 100;
        params->min_slip_threshold_q16 = src[7] << 16;
        params->max_slip_threshold_q16 = src[8] << 16;
        params->inverse_speed = fixed_div_shift(4096, src[6] * 2276, 0);
        params->inverse_rate_q12 = 409600 / src[0];
        params->base_slip_scale_q12 = (src[1] << 12) / 100;
        params->speed_offset = (src[2] - 100) * 1138;
        params->mid_slip_gain_q12 = (src[4] << 12) / 100;
        params->high_slip_gain_q12 = (src[5] << 12) / 100;
        params->front_grip_weight = (src[14] << 12) / 100;
        params->limit_rate = (src[9] << 12) / 100;
        params->limit_threshold = (src[10] << 12) / 100;
        params->traction_scale = (src[11] << 12) / 10;
        params->traction_threshold = (src[12] << 12) / 100;
        params->traction_gain = (src[13] << 12) / 10;
    }

    for (i = 0; ; i++) {
        struct RaceSlipParam *params;
        struct RaceOptions *setup;
        int scale, rate;
        if (i >= 4)
            break;
        params = &g_race_tire_slip_params[i];
        setup = (struct RaceOptions *)&g_race_options;
        scale = setup->scale[i];
        if (scale == 0)
            scale = 100;
        if (scale > 100)
            scale = 100;
        params->setup_scale = (scale << 12) / 100;
        rate = setup->rate[i];
        if (rate == 0)
            rate = 100;
        if (rate > 100)
            rate = 100;
        params->inverse_rate_q12 = (params->inverse_rate_q12 * 100) / rate;
    }

    g_race_tire_wear_enabled = 0;
    race_tire_max_wear_grip_reduction_q12 = 0;
    race_drivetrain_tire_force_scale_q12 = 0;
    race_initial_tire_condition = 0;
    *(int *)&race_tire_reset_reduction_q12[0] = 0;
    race_tire_wear_breakpoint = 0;
    race_tire_breakpoint_grip_reduction_q12 = 0;
    {
        struct RaceOptions *setup = (struct RaceOptions *)&g_race_options;
        if (setup->wear_limit && !(get_course_entry(g_race_course_id)[4] & COURSE_FLAG_DIRT) &&
            setup->wear_breakpoint < setup->wear_limit && setup->breakpoint_grip_loss_percent < setup->max_grip_loss_percent && setup->force_reduction_percent < setup->max_grip_loss_percent) {
            g_race_tire_wear_enabled = setup->wear_limit * 10000;
            race_tire_max_wear_grip_reduction_q12 = (setup->max_grip_loss_percent << 12) / 100;
            race_drivetrain_tire_force_scale_q12 = ((100 - setup->force_reduction_percent) << 12) / 100;
            race_initial_tire_condition = -setup->initial_condition * 10000;
            *(int *)&race_tire_reset_reduction_q12[0] = (setup->reset_grip_loss_percent << 12) / 100;
            race_tire_wear_breakpoint = setup->wear_breakpoint * 10000;
            race_tire_breakpoint_grip_reduction_q12 = (setup->breakpoint_grip_loss_percent << 12) / 100;
        }
    }

    for (i = 0; ; i++) {
        int rate;
        if (i >= 2)
            break;
        race_throttle_rise_rates[i] = 409600 / (race_input_response_params[0] * (rate = race_simulation_fps));
        race_throttle_fall_rates[i] = 409600 / (race_input_response_params[1] * rate);
        race_brake_rise_rates[i] = 409600 / (race_input_response_params[2] * rate);
        race_brake_fall_rates[i] = 409600 / (race_input_response_params[3] * rate);
        race_handbrake_rise_rates[i] = 409600 / (race_input_response_params[4] * rate);
        race_handbrake_fall_rates[i] = 409600 / (race_input_response_params[5] * rate);
        if (race_throttle_rise_rates[i] > 4096)
            race_throttle_rise_rates[i] = 4096;
        if (race_throttle_fall_rates[i] > 4096)
            race_throttle_fall_rates[i] = 4096;
        if (race_brake_rise_rates[i] > 4096)
            race_brake_rise_rates[i] = 4096;
        if (race_brake_fall_rates[i] > 4096)
            race_brake_fall_rates[i] = 4096;
        if (race_handbrake_rise_rates[i] > 4096)
            race_handbrake_rise_rates[i] = 4096;
        if (race_handbrake_fall_rates[i] > 4096)
            race_handbrake_fall_rates[i] = 4096;
    }
}

void race_initialize_simulation_session(void)
{
    int enable;
    int setup_mode;
    int idx = 1;

#if GT2_HAS_RACE_TIME_SCALE
    race_set_scale_percent(100);
#endif
    enable = 0;
    setup_mode = 0;

    switch (((struct RaceBlock *)g_race_block_base)[idx].race_type) {
    case RACE_TYPE_FREE_RUN:
        setup_mode = -1;
        break;
    case RACE_TYPE_EVENT_RACE:
    case RACE_TYPE_ARCADE_RACE:
    case RACE_TYPE_DEMO:
        enable = 1;
        setup_mode = -1;
        break;
    case RACE_TYPE_SPLIT_SCREEN: {
        struct RaceBlock *base = (struct RaceBlock *)g_race_block_base;
        int block_index = 1;
        struct RaceBlock *settings = &base[block_index];
        enable = race_apply_setup_triplet_preset(settings->setup_preset);
        setup_mode = settings->extended_setup;
        break;
    }
    }

    race_configure_gap_time_scaling(enable);
    if (setup_mode >= 0) {
        race_apply_extended_setup_preset(setup_mode);
    }
    race_initialize_simulation_parameters(1);
    race_reset_clock_and_sector_timing();
    if (race_is_recorded_car_enabled()) {
        race_reset_motion_and_init_session_records();
    }
}

/* Initialize the collision cache and seed and update positions for all cars in the race context. */
void race_initialize_car_collision_state(void)
{
    struct RaceContext *race = (struct RaceContext *)&g_race_context;
    struct RaceSimulationCarEntry *cars = race->payload.cars;
    unsigned int count = race->payload.car_count;

    race_init_car_collision_cache();
    race_init_car_positions(cars, count);
    race_update_car_positions(cars, count);
}

/* Clear the 12-byte control buffer and populate it from replay playback or the selected controller. */
void race_read_car_input_by_mode(struct RaceCarInputSample *controls, struct RaceSimulationCarEntry *entry)
{
    struct RaceSimulationCarEntry *in = entry;
    struct RaceCarRecordSlot *state;

    memset(controls, 0, sizeof(*controls));
    switch (in->input_mode) {
    case CAR_INPUT_MODE_PRIMARY_PAD:
        race_update_primary_input_and_replay_cursor(in, controls);
        break;
    case CAR_INPUT_MODE_SECONDARY_PAD:
        race_update_secondary_pad_input(in, controls);
        break;
    case CAR_INPUT_MODE_REPLAY:
        state = (struct RaceCarRecordSlot *)race_get_session_state();
        if (state->status != CAR_PLAYBACK_STATE_READY && (state->mode == CAR_PLAYBACK_LOADING || race_session_has_ended())) {
            memset(controls, 0, sizeof(*controls));
        } else {
            state->index++;
            race_play_input_stream_controls(in, controls);
        }
        break;
    }
}

int race_compute_planar_magnitude(int x, int y)
{
    int smaller;

    if (x < 0)
        x = -x;
    if (y < 0)
        y = -y;
    smaller = x < y ? x : y;
    return x + y - (smaller >> 1);
}

int race_compute_speed_from_velocity(int x, int y, int z)
{
    int smaller_component;

    if (x < 0) {
        x = -x;
    }
    if (y < 0) {
        y = -y;
    }
    if (z < 0) {
        z = -z;
    }
    if (x < y) {
        smaller_component = x;
        x = y;
        y = smaller_component;
    }
    if (x < z) {
        smaller_component = x;
        x = z;
        z = smaller_component;
    }
    return x + ((y + z) >> 2);
}
