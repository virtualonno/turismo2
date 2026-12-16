/*
 * Tire grip, longitudinal/lateral force integration, drivetrain/engine RPM step,
 * tire wear, and per-tick simulation parameter setup.
 */
#include "race_block.h"
#include "psx_scratchpad.h"
#include "ovl0_sim_internal.h"
#include "race_options.h"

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
    struct GearRatiosView {
        char reserved_before_drive_type[0x370];
        unsigned char drive_type;
        char reserved_before_torque_split[3];
        short torque_split;
        char reserved_before_ratios[0x2e];
        int ratios[8];
    };
    int speed = 0;

    switch (((struct GearRatiosView *)car)->drive_type) {
    case 0:
    case 4:
    case 5:
        speed = car->scaled[1];
        break;
    case 1:
    case 2:
        speed = car->scaled[0];
        break;
    case 3:
        speed = (car->scaled[0] + car->scaled[1]) / 2;
        break;
    case 6:
        speed = car->scaled[1] + fixed_mul_q12_trunc(((struct GearRatiosView *)car)->torque_split, car->scaled[0] - car->scaled[1]);
        break;
    }

    if (car->gear == 0)
        speed = -speed;
    if (speed <= 0)
        return 0;
    return fixed_mul_q12_floor64(652, fixed_mul_q12_floor64(((struct GearRatiosView *)car)->ratios[car->gear], speed));
}

void race_update_engine_rpm_clamped(struct RaceCarMotion *car)
{
    int minimum = car->data.engine.min_rpm - 1;
    int rpm = fixed_mul_q12_floor64(car->engine_speed, 60);

    if (rpm < minimum)
        rpm = minimum;
    car->rpm = rpm;
}

static void race_update_single_gear_drive_state(struct RaceSingleGearDriveState *state, int index)
{
    if (state->value == 0)
        state->flag = 0;
    else
        state->flag = 1;
}

/* Compute each wheel's signed Q12 longitudinal slip ratio, clamp it to unit magnitude and attenuate it at low reference speeds. */
static void race_car_compute_longitudinal_slip_ratios(unsigned int car_address, int car_index)
{
    struct Wheel {
        char reserved_before_speed[24];
        int speed;
        char reserved_before_scale[14];
        short scale;
        int x, z;
        char reserved_before_ratio[16];
        short ratio;
        char reserved_after_ratio[34];
    };
    enum { slip_threshold = GT2_SLIP_THRESHOLD };
    unsigned int i;
    struct DriveSlip *slip, *base;

    i = 0;
    base = DRIVE_SCRATCH->cars[car_index].wheels;
    for (;;) {
        struct Wheel *wheel;
        int velocity, speed;
        if (i >= 4)
            break;
        wheel = (struct Wheel *)(car_address + 1120) + i;
        slip = base + i;
        velocity = fixed_mul_q12_trunc(slip->z, wheel->x) -
                   fixed_mul_q12_trunc(slip->x, wheel->z);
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
                slip->ratio = ((long long)fixed_mul_q12_trunc(wheel->scale, velocity - speed) << 12) / speed;
                slip->direction = 1;
                slip->reference = 1;
            } else {
                if ((unsigned int)(velocity + slip_threshold) <= 2 * slip_threshold)
                    slip->ratio = 0;
                else
                    slip->ratio = ((long long)fixed_mul_q12_trunc(wheel->scale, velocity - speed) << 12) / velocity;
                slip->direction = -1;
                slip->reference = -1;
            }
        } else {
            if (velocity >= speed) {
                slip->ratio = ((long long)fixed_mul_q12_trunc(wheel->scale, velocity - speed) << 12) / speed;
                slip->direction = -1;
                slip->reference = 1;
            } else {
                if ((unsigned int)(velocity + slip_threshold) <= 2 * slip_threshold)
                    slip->ratio = 0;
                else
                    slip->ratio = ((long long)fixed_mul_q12_trunc(wheel->scale, velocity - speed) << 12) / velocity;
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
        wheel->ratio = slip->ratio;
        i++;
    }
}

void race_update_longitudinal_slip_ratios(char *base, int count)
{
    int i;
    char *p;

    i = 0;
    p = base;
loop:
    if (i < count) {
        race_car_compute_longitudinal_slip_ratios((unsigned int)(p + 44), i);
        p += 2880;
        i++;
        goto loop;
    }
}

/* Evaluate each axle's paired tire curves at the signed wheel slip ratio and retain the absolute slip magnitude and both curve outputs. */
static void race_evaluate_tire_slip_curves(void *cars, int count)
{
    struct TireAxle {
        char reserved_before_curve1[44];
        char curve1[64];
        char curve2[108];
    };
    struct TireData {
        char reserved_before_axles[404];
        struct TireAxle axles[2];
        char reserved_after_axles[1120 - 404 - 2 * 216];
    };
    struct TireWheel {
        char reserved_before_slip_magnitude[58];
        short slip_magnitude;
        char reserved_before_slip_curve_output_2[10];
        short slip_curve_output_2;
        char reserved_after_slip_curve_output_2[32];
    };
    struct TireCar {
        struct TireData data;
        struct TireWheel wheels[4];
    };
    struct TireEntry {
        char reserved_before_car[44];
        struct TireCar car;
        char pad_end[2880 - 44 - 1120 - 4 * 104];
    };
    struct TireEntry *entries = (struct TireEntry *)cars;
    int i;
    unsigned int j;
    unsigned int scratch;

    i = 0;
    scratch = PSX_SCRATCHPAD_BASE;
    for (; ; i++) {
        struct TireCar *car;
        struct TireData *data;
        if (i >= count)
            break;
        car = &entries[i].car;
        data = &car->data;
        for (j = 0; ; j++) {
            struct TireAxle *axle;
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
            axle = &data->axles[j >> 1];
            race_interpolate_curve_pair(axle->curve1, axle->curve2,
                          view->wheel.ratio,
                          &scratch_car->wheels[j].force,
                          &car->wheels[j].slip_curve_output_2);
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
    if (car->active != 0) {
        if (next != 0 && car->gear != 0)
            car->active = 3;
        else
            car->active = 2;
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
        if (car->speed > 1138 || car->throttle_demand) {
            if (!gear)
                next = 1;
        } else if (car->speed < -1138 && gear) {
            next = 0;
        }
    } else if (gear) {
        next = 0;
    }
    if (next != -1) {
        car->gear = next;
        if (car->data.gears.count == 2)
            car->active = 2;
    }
}

/* Integrates per-wheel tire temperature and wear across all active vehicles
 * and evaluates the resulting Q12 longitudinal and lateral grip multipliers. */
void race_update_tire_wear_and_grip(void *cars, int count)
{
    struct TireParams {
        char reserved_before_load_curve[144];
        char load_curve[44];
        char angle_curve[28];
    };
    struct WearWheel {
        char reserved_before_load[8];
        int load;
        char reserved_before_surface[8];
        unsigned char surface;
        char reserved_before_grip[31];
        int grip;
        short factor;
        char reserved_before_indicator[5];
        char indicator;
        char reserved_before_wear[36];
        int wear;
    };
    struct WearData {
        char reserved_before_tire[404];
        struct TireParams tire[2];
        char reserved_before_surface_factor[4];
        short surface_factor[16];
        short camber[2];
        char reserved_after_camber[244];
    };
    struct WearCar {
        struct WearData data;
        struct WearWheel wheels[4];
        char reserved_before_angle[70];
        short angle;
        char reserved_before_previous_angle[174];
        short previous_angle;
        char reserved_before_flags[149];
        unsigned char flags;
        char reserved_after_flags[902];
    };
    struct WearEntry {
        char reserved_before_car[44];
        struct WearCar car;
    };
    struct WearEntry *entries = cars;
    int i;
    for (i = 0; ; i++) {
        struct WearCar *car;
        struct WearData *data;
        int enabled;
        int j;
        unsigned int k;
        int angles[4];
        int delta;
        int *max_wear;

        if (i >= count)
            break;
        max_wear = &g_race_tire_wear_enabled;
        car = &entries[i].car;
        data = &car->data;
        enabled = *max_wear && !(car->flags & 16);
        if (enabled) {
            for (j = 0; ; j++) {
                struct WearWheel *wheel;
                int wear;
                if (j >= 4)
                    break;
                wheel = &car->wheels[j];
                wear = wheel->wear;
                if (wear >= g_race_tire_wear_enabled) {
                    wheel->wear = g_race_tire_wear_enabled;
                    wheel->factor = 4096 - race_tire_max_wear_grip_reduction_q12;
                    wheel->indicator = 127;
                } else if (wear >= race_tire_wear_breakpoint) {
                    int ratio = ((long long)(wear - race_tire_wear_breakpoint) << 12) / (g_race_tire_wear_enabled - race_tire_wear_breakpoint);
                    wheel->factor = 4096 - race_tire_breakpoint_grip_reduction_q12 - fixed_mul_q12_floor64(ratio, race_tire_max_wear_grip_reduction_q12 - race_tire_breakpoint_grip_reduction_q12);
                    if (ratio >= 4096)
                        wheel->indicator = 127;
                    else
                        wheel->indicator = 64 + (ratio >> 6);
                } else if (wear >= 0) {
                    int ratio = ((long long)wear << 12) / race_tire_wear_breakpoint;
                    wheel->factor = 4096 - fixed_mul_q12_floor64(race_tire_breakpoint_grip_reduction_q12, ratio);
                    if (ratio >= 4096)
                        wheel->indicator = 63;
                    else
                        wheel->indicator = ratio >> 6;
                } else if (wear >= race_initial_tire_condition) {
                    int ratio = ((long long)-wear << 12) / -race_initial_tire_condition;
                    wheel->factor = 4096 - fixed_mul_q12_floor64(*(int *)&race_tire_reset_reduction_q12[0], ratio);
                    if (ratio >= 4096)
                        wheel->indicator = -63;
                    else
                        wheel->indicator = -(ratio >> 6);
                } else {
                    wheel->factor = 4096;
                    wheel->indicator = -128;
                }
            }
        }
        delta = car->angle - car->previous_angle;
        angles[0] = angles[2] = -delta;
        angles[1] = angles[3] = delta;
        for (k = 0; ; k++) {
            struct WearWheel *wheel;
            struct TireParams *tire;
            int load, angle, grip;
            if (k >= 4)
                break;
            wheel = &car->wheels[k];
            load = wheel->load;
            if (enabled)
                load = (wheel->factor * load) >> 12;
            tire = &data->tire[k / 2];
            load = eval_engine_curve_clamped(tire->load_curve, load);
            angle = angles[k] + data->camber[k / 2];
            if (angle < 0)
                angle = -angle;
            angle = (short)race_interpolate_curve(tire->angle_curve, angle);
            grip = (angle * load) >> 12;
            wheel->grip = (data->surface_factor[wheel->surface] * grip) >> 8;
        }
    }
}

/* Compute wheel travel angles and Q12 slip weights from planar velocity, suppressing slip at very low speeds. */
void race_update_wheel_slip_angles_and_weights(void *cars, int count)
{
    struct SlipWheel {
        char reserved_before_vx[44];
        int vx;
        int vy;
        char reserved_before_slip_angle[28];
        short slip_angle;
        short slip_weight;
        char reserved_after_slip_weight[20];
    };
    struct SlipCar {
        char reserved_before_wheels[1120];
        struct SlipWheel wheels[4];
    };
    struct SlipEntry {
        char reserved_before_car[44];
        struct SlipCar car;
        char pad_end[2880 - 44 - 1120 - 4 * 104];
    };
    struct SlipEntry *entries = (struct SlipEntry *)cars;
    int i;
    unsigned int j;

    for (i = 0; ; i++) {
        struct SlipCar *car;
        if (i >= count)
            break;
        car = &entries[i].car;
        for (j = 0; ; j++) {
            int vx, vy;
            struct SlipWheel *wheel;
            int weight;
            int angle;
            short *weight_out;

            if (j >= 4)
                break;
            wheel = &car->wheels[j];
            vx = wheel->vx;
            vy = wheel->vy;
            weight_out = &wheel->slip_weight;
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

static int race_evaluate_lateral_force_curve(void *curve, int angle)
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

extern int fixed_mul_q16_trunc(int, int);

struct DriveWheel {
    char reserved_before_load[8];
    int load;
    short angle;
    char reserved_before_surface[6];
    unsigned char surface;
    char reserved_before_speed[3];
    int speed;
    char reserved_before_wear_active[6];
    unsigned char wear_active;
    char reserved_before_scale[7];
    short scale;
    int previous_speed;
    int planar_velocity_y;
    int grip;
    short grip_factor;
    short slip;
    short lateral_slip;
    unsigned char wear_delta;
    char reserved_before_limit[7];
    short limit;
    char reserved_before_direction[8];
    short direction;
    short gain;
    int lateral;
    int drive;
    int brake;
    short input;
    char reserved_before_flags;
    unsigned char flags;
    int wear;
};

struct DriveGears {
    char reserved_before_count[2];
    unsigned char count;
    char reserved_before_limit[33];
    unsigned short limit;
    char reserved_before_engine_response[118];
    int engine_response;
};

struct DriveData {
    char reserved_before_axle[12];
    short axle[2];
    char reserved_before_track[8];
    short track[2];
    char reserved_before_mass[12];
    short mass, inverse_mass;
    char reserved_before_inverse_reference_grip[8];
    short inverse_reference_grip;
    char reserved_before_inverse_inertia[50];
    int inverse_inertia;
    char reserved_before_engine[16];
    EngineCurve engine;
    char pad_engine[404 - 124 - sizeof(EngineCurve)];
    char curves[2][216];
    char reserved_before_gears[44];
    struct DriveGears gears;
    short wheel_mass[2];
    int scales[2];
    int rear_scale;
    char reserved_before_base_load[20];
    int base_load[2];
    char reserved_before_lateral_wear[12];
    short lateral_wear[2], slip_wear[2];
    char reserved_before_control_mode[13];
    signed char control_mode;
    char reserved_after_control_mode[2];
};

struct DriveBody {
    struct DriveData data;
    struct DriveWheel wheels[4];
    char reserved_before_gain[10];
    short gain;
    char reserved_before_brake_pressure[6];
    short brake_pressure;
    short rear_input;
    char reserved_before_gear[2];
    unsigned char gear, active;
    char reserved_before_timer[2];
    unsigned char timer;
    char reserved_before_engine_speed[7];
    int engine_speed;
    int velocity[3];
    char reserved_before_lateral_load[22];
    short lateral_load;
    int yaw_rate;
    short pitch_rate, roll_rate;
    char reserved_before_forward[20];
    short forward[4], side[4];
    char reserved_before_speed[44];
    int speed, acceleration;
    short rpm;
    char reserved_before_suppress_lateral_motion[3];
    signed char suppress_lateral_motion;
    char reserved_before_dt[76];
    short dt;
    char reserved_before_throttle[8];
    short throttle;
    char reserved_before_countdown_active[14];
    unsigned char countdown_active;
    char reserved_before_longitudinal_bias;
    short longitudinal_bias;
    char reserved_before_longitudinal_accel[8];
    int longitudinal_accel, lateral_accel;
    int longitudinal_force_adjustment, lateral_force_adjustment, force;
    char reserved_before_impulse[64];
    int impulse[2];
    char reserved_before_driving_mode[6];
    unsigned char driving_mode;
    char reserved_before_status[5];
    union {
        unsigned int word;
        struct {
            unsigned char low, flags;
            unsigned short timer;
        } parts;
    } status;
};

struct DriveEntry {
    char reserved_before_body[44];
    struct DriveBody body;
    char tail[2880 - 44 - sizeof(struct DriveBody)];
};

/* Advance free-running or coupled engine speed, resolve engagement transitions, and refresh the clamped RPM reading. */
static inline void drive_engine_update(struct DriveBody *car, int i, struct DriveScratch *scratch)
{
    struct DriveData *data = &car->data;
    struct DriveGears *gears = &data->gears;
    EngineCurve *engine = &data->engine;

    if (!car->active) {
        int minimum = (engine->min_rpm << 12) / 60;
        int torque = race_compute_engine_output((struct RaceCarMotion *)car, car->throttle);
        car->engine_speed += fixed_mul_q16_trunc(fixed_mul_q12_trunc(torque, gears->engine_response), scratch->dt);
        if (car->engine_speed < minimum)
            car->engine_speed = minimum;
    } else {
        int speed = race_engine_speed_from_driven_axles((struct RaceCarMotion *)car);
        if (car->active == 1) {
            if (gears->count == 2)
                car->engine_speed = scratch->cars[i].scale * speed >> 12;
            else
                car->engine_speed = speed;
        } else if (car->active == 2 || car->active == 3) {
            int target = scratch->cars[i].target_speed;
            int previous = scratch->cars[i].previous_speed;
            int engage = (target >= previous && car->engine_speed >= speed) ||
                         (previous >= target && car->engine_speed <= speed);
            if (engage) {
                car->active = 1;
                car->engine_speed = speed;
                car->timer = race_simulation_fps / 5;
            }
            if (car->active == 3 && scratch->cars[i].target_speed <= (data->engine.min_rpm << 12) / 60)
                car->active = 0;
            if (car->active == 2 && car->brake_pressure == 4096 &&
                car->engine_speed < ((data->engine.min_rpm + 500) << 12) / 60)
                car->active = 0;
        }
        if (car->engine_speed < 0)
            car->engine_speed = 0;
        else {
            int maximum = ((data->engine.max_rpm + 10) << 12) / 60;
            if (car->engine_speed >= maximum)
                car->engine_speed = maximum;
        }
    }
    race_update_engine_rpm_clamped((struct RaceCarMotion *)car);
}

/* Accumulate load-weighted longitudinal and lateral slip wear on asphalt and cap the reported per-tick increment at 255. */
static inline void drive_update_wear(struct DriveBody *car, struct DriveScratch *scratch)
{
    struct DriveData *data = &car->data;
    int k;

    for (k = 0; ; k++) {
        struct DriveWheel *wheel;
        int axle, load, wear;
        if (k >= 4)
            break;
        wheel = &car->wheels[k];
        axle = k >> 1;
        wheel->wear_delta = 0;
        /* Surface 0 (asphalt) is the only surface that accumulates tire wear. */
        if (wheel->surface)
            continue;
        load = wheel->load;
        if (!load)
            continue;
        load = (load + data->base_load[axle]) / 3;
        wear = wheel->slip * data->slip_wear[axle] >> 12;
        wear += wheel->lateral_slip * data->lateral_wear[axle] >> 12;
        wear = (wear * load >> 12) * scratch->dt >> 16;
        wheel->wear += wear;
        if (wear > 255)
            wear = 255;
        wheel->wear_delta = wear;
    }
}

/* Advance drivetrain engagement, tire forces, vehicle motion and optional tire wear for one simulation tick. */
void race_update_drivetrains_and_tire_forces(struct DriveEntry *cars, int count)
{
    struct DriveScratch *work = DRIVE_SCRATCH;
    short x[4], z[4];

    {
        int i = 0;
        for (; ; i++) {
            struct DriveBody *car;
            struct DriveData *data;

            if (i >= count)
                break;
            car = &((struct DriveEntry *)cars)[i].body;
            data = &car->data;
            DRIVE_SCRATCH->dt = car->dt;
            DRIVE_SCRATCH->cars[i].target_speed = 0;
            DRIVE_SCRATCH->cars[i].previous_speed = 0;
            if (car->data.gears.count == 1) {
                race_update_single_gear_drive_state((struct RaceSingleGearDriveState *)car, i);
            } else {
                switch (car->active) {
                case 0:
                    if (car->gain) {
                        if ((car->speed > 11380 && car->gear) || (car->speed < -11380 && !car->gear)) {
                            if (car->throttle > 1024)
                                car->active = 3;
                        } else if (car->rpm > car->data.gears.limit)
                            car->active = 2;
                        else
                            car->gain = 0;
                    }
                    break;
                case 1:
                    if (!car->gain)
                        car->active = 0;
                    else if (car->data.gears.count == 2)
                        DRIVE_SCRATCH->cars[i].target_speed = race_engine_speed_from_driven_axles((struct RaceCarMotion *)car);
                    break;
                }
                if (car->active == 2 || car->active == 3) {
                    DRIVE_SCRATCH->cars[i].previous_speed = car->engine_speed;
                    DRIVE_SCRATCH->cars[i].target_speed = race_engine_speed_from_driven_axles((struct RaceCarMotion *)car);
                    if (car->active == 3) {
                        if (DRIVE_SCRATCH->cars[i].target_speed < DRIVE_SCRATCH->cars[i].previous_speed)
                            car->throttle = 0;
                        else
                            car->throttle = 4096;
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
                    DRIVE_SCRATCH->cars[i].wheels[j].input = car->wheels[j].input * data->scales[axle] >> 12;
                }
                rear = car->rear_input * data->rear_scale >> 12;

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
                    struct DriveWheel *wheel;
                    int flags;
                    if (j >= 4)
                        break;
                    wheel = &car->wheels[j];
                    flags = DRIVE_SCRATCH->cars[i].wheels[j].input ? 2 : 0;
                    if (!wheel->load)
                        flags |= 1;
                    wheel->flags = flags;
                }
            }
        }
    }

    {
        int i = 0;
        struct DriveScratch *scratch = DRIVE_SCRATCH;

        for (; ; i++) {
            struct DriveBody *car;
            int load, k;
            if (i >= count)
                break;
            car = &((struct DriveEntry *)cars)[i].body;
            load = 0;
            car->longitudinal_force_adjustment = 0;
            car->force = 0;
            car->lateral_force_adjustment = 0;
            car->longitudinal_accel = 0;
            for (k = 0; k < 4; k++)
                load += fixed_mul_q12_floor64(car->wheels[k].load, race_surface_resistance_scale_q12[car->wheels[k].surface]);
            if (car->speed > 0)
                scratch->cars[i].resistance = -fixed_mul_q12_floor64(eval_engine_curve_clamped(&g_race_resistance_curve, car->speed), load);
            else if (car->speed < 0)
                scratch->cars[i].resistance = fixed_mul_q12_floor64(eval_engine_curve_clamped(&g_race_resistance_curve, -car->speed), load);
            else
                scratch->cars[i].resistance = 0;
        }
    }

    race_evaluate_tire_slip_curves((struct DriveEntry *)cars, count);
    {
        int i = 0;
        struct DriveScratch *scratch = DRIVE_SCRATCH;

        for (; ; i++) {
            struct DriveBody *car;
            if (i >= count)
                break;
            car = &((struct DriveEntry *)cars)[i].body;
            {
                unsigned int j;

                for (j = 0; ; j++) {
                    struct DriveWheel *wheel;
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
                    scaled = fixed_mul_q12_trunc(wheel->scale, force);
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
                    wheel->drive = drive;
                    wheel->brake = brake;
                }
            }
        }
    }

    {
        int i;

        for (i = 0; ; i++) {
            struct DriveBody *car;
            struct DriveData *data;
            if (i >= count)
                break;
            car = &((struct DriveEntry *)cars)[i].body;
            data = &car->data;
            {
                unsigned int j;

                for (j = 0; ; j++) {
                    struct DriveWheel *wheel;
                    int speed, delta;
                    if (j >= 4)
                        break;
                    wheel = &car->wheels[j];
                    if (!wheel->gain) {
                        wheel->lateral = 0;
                        wheel->lateral_slip = 0;
                    } else {
                        int direction = wheel->direction;
                        if (wheel->speed > 0) {
                            int angle = angle_delta(wheel->angle, direction);
                            int force = fixed_mul_q12_trunc(wheel->gain, race_evaluate_lateral_force_curve(data->curves[j / 2], angle));
                            if (force > wheel->limit)
                                force = wheel->limit;
                            else if (force < -wheel->limit)
                                force = -wheel->limit;
                            wheel->lateral_slip = __builtin_abs(force);
                            wheel->lateral = fixed_mul_q12_low32_trunc(wheel->grip, force);
                        } else {
                            int angle = angle_delta(wheel->angle + 2048, direction);
                            int force = fixed_mul_q12_trunc(wheel->gain, race_evaluate_lateral_force_curve(data->curves[j / 2], angle));
                            if (force > wheel->limit)
                                force = wheel->limit;
                            else if (force < -wheel->limit)
                                force = -wheel->limit;
                            wheel->lateral_slip = __builtin_abs(force);
                            wheel->lateral = -fixed_mul_q12_low32_trunc(wheel->grip, force);
                        }
                    }
                    speed = wheel->speed;
                    delta = car->speed - speed;
                    if (speed > -5690 && speed < 5690 && delta > -1138 && delta < 1138) {
                        int wheel_speed;
                        int v = fixed_mul_q12_trunc(gt_cos_tbl[wheel->angle & 4095], wheel->planar_velocity_y)
                              + fixed_mul_q12_trunc(gt_sin_tbl[wheel->angle & 4095], car->wheels[j].previous_speed);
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
                        wheel->lateral += adjustment;
                    }
                }
            }
        }
    }

    {
        int i = 0;
        for (; ; i++) {
            struct DriveBody *car;
            int drive_force;
            short mass;
            if (i >= count)
                break;
            car = &((struct DriveEntry *)cars)[i].body;
            work->dt = car->dt;
            drive_force = 0;
            {
                unsigned int j;

                for (j = 0; ; j++) {
                    int value;
                    if (j >= 4)
                        break;
                    value = fixed_mul_q12_low32_trunc(DRIVE_SCRATCH->cars[i].wheels[j].z, car->wheels[j].drive);
                    drive_force += value;
                }
            }
            car->force += drive_force;
            car->force += DRIVE_SCRATCH->cars[i].resistance;
            mass = 0;
            {
                unsigned int j;

                for (j = 0; ; j++) {
                    struct DriveWheel *wheel;
                    if (j >= 4)
                        break;
                    wheel = &car->wheels[j];
                    if (!(wheel->flags & 13))
                        mass += car->data.wheel_mass[j / 2];
                }
            }
            if (mass)
                DRIVE_SCRATCH->cars[i].inverse_mass = 0x1000000 / (mass + car->data.mass);
            else
                DRIVE_SCRATCH->cars[i].inverse_mass = car->data.inverse_mass;
            car->longitudinal_accel += fixed_mul_q12_trunc(car->force + car->longitudinal_force_adjustment + car->longitudinal_bias,
                                                    DRIVE_SCRATCH->cars[i].inverse_mass);
            car->speed += fixed_mul_q16_trunc(car->longitudinal_accel, DRIVE_SCRATCH->dt);
            if (car->speed) {
                int speed, force, accel;
                force = 0;
                {
                    unsigned int j;

                    for (j = 0; ; j++) {
                        int value;
                        if (j >= 4)
                            break;
                        value = fixed_mul_q12_low32_trunc(DRIVE_SCRATCH->cars[i].wheels[j].z, car->wheels[j].brake);
                        force += value;
                        /* Retail quirk: induced cornering drag reads wheels[0].lateral
                         * (front-left) for all four wheels instead of wheels[j].lateral. */
                        force -= fixed_mul_q12_low32_trunc(DRIVE_SCRATCH->cars[i].wheels[j].x, car->wheels[0].lateral);
                    }
                }
                accel = fixed_mul_q12_low32_trunc(DRIVE_SCRATCH->cars[i].inverse_mass, force);
                speed = car->speed + fixed_mul_q16_trunc(accel, DRIVE_SCRATCH->dt);
                if ((car->speed ^ speed) >= 0) {
                    car->force += force;
                    car->longitudinal_accel += accel;
                } else {
                    speed = 0;
                    /* Retail quirk: multiplies by Q16 dt through a Q12 multiply instead of inv_dt. */
                    car->longitudinal_accel += fixed_mul_q12_trunc(car->dt, -car->speed);
                }
                car->speed = speed;
            }
        }
    }

    race_update_car_wheels((unsigned int)cars, count);
    {
        int i;

        for (i = 0; ; i++) {
            struct DriveBody *car;
            if (i >= count)
                break;
            car = &((struct DriveEntry *)cars)[i].body;
            work->dt = car->dt;
            if (car->data.gears.count == 1) {
                race_update_engine_rpm_unclamped((struct RaceCarMotion *)car, i);
                race_select_forward_or_reverse_gear((struct RaceCarMotion *)car, i);
            } else if (car->data.gears.count == 2) {
                drive_engine_update(car, i, work);
                race_select_forward_or_reverse_gear((struct RaceCarMotion *)car, i);
            } else {
                drive_engine_update(car, i, work);
                race_apply_next_gear((struct RaceCarMotion *)car, i);
            }
        }
    }

    {
        int i;

        for (i = 0; ; i++) {
            struct DriveBody *car;
            struct DriveData *data;
            int moment, total;
            if (i >= count)
                break;
            car = &((struct DriveEntry *)cars)[i].body;
            work->dt = car->dt;
            data = &car->data;
            if (car->suppress_lateral_motion) {
                car->lateral_accel = 0;
                car->lateral_load = 0;
                continue;
            }
            x[0] = -data->track[0];
            z[0] = data->axle[0];
            x[1] = data->track[0];
            z[1] = data->axle[0];
            x[2] = -data->track[1];
            z[2] = -data->axle[1];
            x[3] = data->track[1];
            z[3] = -data->axle[1];
            total = 0;
            moment = 0;
            {
                unsigned int j;

                for (j = 0; ; j++) {
                    struct DriveWheel *wheel;
                    struct DriveSlip *slip;
                    unsigned int offset;
                    int lateral, longitudinal, fx, fz;
                    if (j >= 4)
                        break;
                    wheel = &car->wheels[j];
                    offset = sizeof(work->dt) + i * sizeof(struct DriveScratchCar);
                    slip = &((struct DriveScratchCar *)(offset + (unsigned int)work))->wheels[j];
                    longitudinal = wheel->drive + wheel->brake;
                    lateral = wheel->lateral;
                    fx = -fixed_mul_q12_trunc(slip->z, lateral) - fixed_mul_q12_trunc(slip->x, longitudinal);
                    fz = fixed_mul_q12_trunc(slip->z, longitudinal) - fixed_mul_q12_trunc(slip->x, lateral);
                    total += fx;
                    moment += fixed_mul_q12_trunc(x[j], fz) - fixed_mul_q12_trunc(z[j], fx);
                }
            }
            car->yaw_rate += fixed_mul_q16_trunc(work->dt, fixed_mul_q12_trunc(data->inverse_inertia, moment));
            {
                int limit = 0x80000;
                if (car->yaw_rate > limit)
                    car->yaw_rate = limit;
                else {
                    limit = -0x80000;
                    if (car->yaw_rate < limit)
                        car->yaw_rate = limit;
                }
            }
            car->lateral_accel = fixed_mul_q12_trunc(total - car->lateral_force_adjustment, data->inverse_mass);
            car->lateral_load = fixed_mul_q12_trunc(car->lateral_accel, data->inverse_reference_grip);
        }
    }

    {
        int i;

        for (i = 0; ; i++) {
            struct DriveBody *car;
            if (i >= count)
                break;
            car = &((struct DriveEntry *)cars)[i].body;
            work->dt = car->dt;
            if (car->countdown_active || car->status.parts.timer || car->driving_mode == 7) {
                car->force = 0;
                car->yaw_rate = 0;
                car->velocity[0] = 0;
                car->velocity[1] = 0;
                if (!car->status.parts.timer) {
                    car->pitch_rate = 0;
                    car->roll_rate = 0;
                    car->velocity[2] = 0;
                }
                continue;
            }
            if (!car->suppress_lateral_motion) {
                if (car->speed > -1138 && car->speed < 1138 &&
                    !car->wheels[0].gain && !car->wheels[1].gain &&
                    !car->wheels[2].gain && !car->wheels[3].gain &&
                    ((car->wheels[0].flags & 2) || (car->wheels[1].flags & 2) ||
                     (car->wheels[2].flags & 2) || (car->wheels[3].flags & 2))) {
                    car->yaw_rate = 0;
                    car->velocity[0] = 0;
                    car->velocity[1] = 0;
                    car->force = 0;
                    car->longitudinal_accel = 0;
                    car->lateral_accel = 0;
                    car->lateral_load = 0;
                    car->speed = 0;
                    car->acceleration = 0;
                } else {
                    int k;
                    int forward = fixed_mul_q16_trunc(car->longitudinal_accel, work->dt);
                    int side = fixed_mul_q16_trunc(car->lateral_accel, work->dt);
                    for (k = 0; k < 2; k++)
                        car->velocity[k] += fixed_mul_q12_low32_trunc(forward, car->forward[k]) +
                                            fixed_mul_q12_low32_trunc(side, car->side[k]);
                }
            }
            if (car->impulse[0] || car->impulse[1]) {
                int k;
                for (k = 0; ; k++) {
                    int impulse;
                    if (k >= 2)
                        break;
                    impulse = fixed_mul_q12_trunc(car->impulse[k], car->data.inverse_mass);
                    car->velocity[k] += fixed_mul_q16_trunc(impulse, work->dt);
                }
            }
        }
    }

    if (g_race_tire_wear_enabled) {
        int i = 0;
        struct DriveScratch *scratch = DRIVE_SCRATCH;

        for (; ; i++) {
            struct DriveBody *car;
            if (i >= count)
                break;
            car = &((struct DriveEntry *)cars)[i].body;
            if (car->status.parts.flags & 16)
                continue;
            scratch->dt = car->dt;
            drive_update_wear(car, scratch);
        }
    }

    if (race_is_outside_modes_3_and_6()) {
        int i;
        for (i = 0; ; i++) {
            struct DriveBody *car;
            int flag;
            if (i >= count)
                break;
            car = &((struct DriveEntry *)cars)[i].body;
            flag = 0;
            if (car->status.word & 0xc00)
                continue;
            if (g_race_tire_wear_enabled) {
                int k;
                for (k = 0; ; k++) {
                    struct DriveWheel *wheel;
                    if (k >= 4)
                        break;
                    wheel = &car->wheels[k];
                    if (wheel->wear >= 0 && wheel->grip_factor < race_drivetrain_tire_force_scale_q12) {
                        flag = 1;
                        break;
                    }
                }
            }
            if (!flag && car_get_mode_rule_class(car) == 2) {
                int k;
                for (k = 0; ; k++) {
                    struct DriveWheel *wheel;
                    if (k >= 4)
                        break;
                    wheel = &car->wheels[k];
                    if (wheel->wear_active) {
                        flag = 1;
                        break;
                    }
                }
            }
            if (flag == 1) {
                car->status.parts.flags |= 4;
                if (car->data.control_mode)
                    car->status.parts.flags |= 8;
            }
        }
    }
}

int race_find_peak_front_lateral_force_angle(void *car_data)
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
        force = race_evaluate_lateral_force_curve((unsigned char *)car_data + 404, angle - base);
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
    case 1:
        ((struct RaceOptions *)&g_race_options)->initial_condition = 2;
        ((struct RaceOptions *)&g_race_options)->wear_breakpoint = 16;
        ((struct RaceOptions *)&g_race_options)->wear_limit = 20;
        ((struct RaceOptions *)&g_race_options)->reset_grip_loss_percent = 10;
        ((struct RaceOptions *)&g_race_options)->force_reduction_percent = 13;
        ((struct RaceOptions *)&g_race_options)->breakpoint_grip_loss_percent = 15;
        ((struct RaceOptions *)&g_race_options)->max_grip_loss_percent = 25;
        break;
    case 2:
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
    case 1:
        ret = 1;
        ((struct RaceOptions *)&g_race_options)->max_catchup_percent = 15;
        ((struct RaceOptions *)&g_race_options)->catchup_start_gap = 20;
        ((struct RaceOptions *)&g_race_options)->catchup_full_gap_tens = 100;
        break;
    case 2:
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
    struct CurveHeader {
        short count;
        short reserved_before_x;
        int *x;
        int *y;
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
    ((struct CurveHeader *)&g_race_resistance_curve)->x = race_feedback_speed_breakpoints;
    ((struct CurveHeader *)&g_race_resistance_curve)->y = race_feedback_response_q12;
    ((struct CurveHeader *)&g_race_resistance_curve)->count = race_feedback_curve_point_count;
}

extern unsigned char g_race_render_options[];

/* Build fixed-point tire response and wear parameters from course and race settings, then derive per-tick pedal response limits. */
static void race_initialize_simulation_parameters(int unused)
{
    struct TireParams {
        short inverse_rate_q12, base_slip_scale_q12;
        int speed_offset;
        short low_slip_gain_q12, mid_slip_gain_q12, high_slip_gain_q12, inverse_speed;
        int min_slip_threshold_q16, max_slip_threshold_q16;
        short limit_rate, limit_threshold, traction_scale, traction_threshold;
        int traction_gain;
        short front_grip_weight, setup_scale;
    };
    int i;

    race_load_feedback_parameters();
    for (i = 0; ; i++) {
        struct TireParams *params;
        unsigned char *src;
        int index;
        if (i >= 4)
            break;
        params = (struct TireParams *)&g_race_tire_slip_params[i];
        index = i;
        if (*(unsigned short *)(get_course_entry(g_race_render_options[0x5d2c]) + 8) & 4)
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
        struct TireParams *params;
        struct RaceOptions *setup;
        int scale, rate;
        if (i >= 4)
            break;
        params = (struct TireParams *)&g_race_tire_slip_params[i];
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
        if (setup->wear_limit && !(*(unsigned short *)(get_course_entry(*(unsigned char *)&g_race_course_id) + 8) & 4) &&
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

extern void race_set_scale_percent(int);

unsigned int race_initialize_simulation_session(void)
{
    int enable;
    int setup_mode;
    int idx = 1;

#if GT2_HAS_RACE_TIME_SCALE
    race_set_scale_percent(100);
#endif
    enable = 0;
    setup_mode = 0;

    switch (((struct RaceBlock *)&g_race_block_base)[idx].race_type) {
    case 1:
        setup_mode = -1;
        break;
    case 2:
    case 4:
    case 12:
        enable = 1;
        setup_mode = -1;
        break;
    case 0: {
        struct RaceBlock *base = (struct RaceBlock *)&g_race_block_base;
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
    struct RaceCollisionInitView {
        unsigned char reserved_before_car_records[0x188];
        unsigned char car_records[0x5d31 - 0x188];
        unsigned char car_count;
    };
    struct RaceCollisionInitView *race = (struct RaceCollisionInitView *)&g_race_context;
    unsigned char *ptr = race->car_records;
    unsigned int count = race->car_count;

    race_init_car_collision_cache();
    race_init_car_positions(ptr, count);
    race_update_car_positions(ptr, count);
}

/* Clear the 12-byte control buffer and populate it from replay playback or the selected controller. */
void race_read_car_input_by_mode(void *controls, void *entry)
{
    struct RaceCarInputArgs {
        unsigned char reserved_before_mode[0x18];
        short mode;
    };
    struct RaceCarInputState {
        unsigned char playback_mode;
        unsigned char playback_state;
        unsigned short input_playback_count;
    };
    struct RaceCarInputArgs *in = entry;
    struct RaceCarInputState *state;

    memset(controls, 0, 12);
    switch (in->mode) {
    case 2:
        race_update_primary_input_and_replay_cursor((unsigned int)in, (unsigned int)controls);
        break;
    case 3:
        race_update_secondary_pad_input(in, controls);
        break;
    case 1:
        state = race_get_session_state();
        if (state->playback_state != 1 && (state->playback_mode == 3 || race_session_has_ended())) {
            memset(controls, 0, 12);
        } else {
            state->input_playback_count++;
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
