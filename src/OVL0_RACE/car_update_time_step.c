/*
 * Main per-tick vehicle simulation step: aerodynamics, suspension/motion/heading
 * integration, massless car-to-car collision impulses, and rubber-banding dt scaling.
 */
#include "race_block.h"
#include "psx_scratchpad.h"
#include "gt2_config.h"
#include "gt2_timing.h"
#include <memory.h>
#include "car_suspension_and_gears.h"
#include "angle_wrap.h"
#include "camera_path.h"
#include "car_control.h"
#include "car_pose.h"
#include "car_update_time_step.h"
#include "race_track_nodes.h"
#include "race_car_simulation.h"
#include "race_hooks.h"
#include "race_progress.h"
#include "sound_driver.h"
#include "race_options.h"
#include "race_context.h"

extern int race_simulation_step_q16, race_simulation_fps;
struct CarStep {
    char reserved_before_finished[0x6fc];
    unsigned char finished;
    char reserved;
    short step;
    int word;
    int inverse_step;
    char data[0x5e];
    short scale;
    char data2[0x25];
    unsigned char flags;
};
extern int g_race_max_leader_slowdown_q12, g_race_leader_slowdown_start_gap, g_race_leader_slowdown_full_gap;
extern int g_race_max_catchup_boost_q12, g_race_catchup_start_gap, g_race_catchup_full_gap, g_race_base_time_scale_q12;
static void car_set_trailing_time_scale(struct CarStep *, int, int);

extern unsigned char g_race_timing_mode;

static void car_finish_test_failed(unsigned char *car)
{
    car[0x751] = 2;
    race_set_car_driving_mode(car, 6);
    car[0x6fc] = 1;
    race_hook_timing_event(car[0x45c], g_race_timing_mode, car[0x756],
                  *(int *)(0x75c + car), *(unsigned short *)(car + 0x6f8));
}

static void car_finish_test_success(unsigned char *car)
{
    car[0x751] = 1;
    if (g_race_timing_mode == 5)
        race_set_car_driving_mode(car, 5);
    else
        race_set_car_driving_mode(car, 5);
    car[0x6fc] = 1;
    race_hook_timing_event(car[0x45c], g_race_timing_mode, car[0x756],
                  *(int *)(0x75c + car), *(unsigned short *)(car + 0x6f8));
}

extern struct RaceEntries g_race_context;

struct CourseTiming {
    char reserved_before_sector_count[36];
    unsigned int sector_count;
    char rest[0xb534 - 40];
};

/* Finish a sector-based test at its final sector; otherwise report the lap-relative sector split through the race hook. */
void car_record_sector_time(CarSectorTimingView *car, unsigned int index, int lap,
                  unsigned int sector, unsigned int time)
{
    if (g_race_timing_mode == 3) {
        int block = 1;
        if (sector == ((struct CourseTiming *)&g_race_context)[block].sector_count - 1) {
            car->test_result_code = 1;
            car->test_finish_time = time;
            car_finish_test_success((unsigned char *)car);
            return;
        }
    }
    {
        int block = 1;
        unsigned int count = ((struct CourseTiming *)&g_race_context)[block].sector_count;
        int timing_index = (lap - 1) * (count + 1) + sector;
        race_hook_split_time(index, timing_index, time, car->timing_flags);
    }
}

extern struct CarSetup g_race_options;

/* Finish a lap-based test at the configured lap count or report the lap boundary in the split-time sequence. */
void car_record_lap_time(CarLapTimingView *car, unsigned int index, int lap,
                  unsigned int time, unsigned int elapsed, unsigned short lap_count)
{
    struct RaceOptions *setup = (struct RaceOptions *)&g_race_options;

    if (setup->mode == 5 && setup->lap_count == lap) {
        car->test_result_code = 1;
        car->test_finish_time = time;
        car_finish_test_success((unsigned char *)car);
    } else {
        int block = 1;
        unsigned int count = ((struct CourseTiming *)&g_race_context)[block].sector_count;
        int timing_index = lap * (count + 1) - 1;
        race_hook_split_time(index, timing_index, time, car->timing_flags);
    }
}

static inline int is_wheel_index(int index)
{
    return index < 4;
}

static inline int is_axle_index(int index)
{
    return index < 2;
}

static inline int is_wheel_side(int side)
{
    return side < 2;
}

static inline int is_car_index(int index, int count)
{
    return index < count;
}

static int car_count_wheels_on_invalid_surface(const unsigned char *car)
{
    int wheel_index = 0;
    int invalid_wheel_count = 0;
    for (; is_wheel_index(wheel_index); ++wheel_index) {
        if (car[1140] >= 2)
            invalid_wheel_count++;
        car += 104;
    }
    return invalid_wheel_count;
}

/* Compute the minimum and maximum track distances of the four wheels, wrapping positions near the finish line into negative distances. */
static void car_get_wheel_course_position_range(unsigned char *car, int *out_min, int *out_max)
{
    struct CarWheel {
        char reserved_before_x[36];
        short x;
        short y;
        short z;
        char rest[62];
    };
    struct CarWheelPositionView {
        char reserved_before_wheels[1120];
        struct CarWheel wheels[4];
    };
    int block = 1;
    int min_pos = 0x7fffffff;
    int max_pos = -0x7fffffff;
    int length = *((struct RaceContext *)&g_race_context)[block].course_length;
    int wrap_threshold = (length / 8) * 7;
    int wheel_index = 0;

    for (; is_wheel_index(wheel_index); ++wheel_index) {
        int pos[3];
        int course_pos;
        struct CarWheelPositionView *car_position = (struct CarWheelPositionView *)car;

        pos[0] = (*(int *)(1628 + car) + car_position->wheels[wheel_index].x) << 4;
        pos[1] = (*(int *)(car + 1636) + car_position->wheels[wheel_index].z) << 4;
        pos[2] = (*(int *)(car + 1632) + car_position->wheels[wheel_index].y) << 4;
        course_pos = race_interpolate_distance_along_track(&g_race_context, *(int *)(car + 1536), pos);
        if (course_pos > wrap_threshold)
            course_pos -= length;
        if (course_pos < min_pos)
            min_pos = course_pos;
        if (course_pos > max_pos)
            max_pos = course_pos;
    }
    *out_min = min_pos;
    *out_max = max_pos;
}

extern int g_race_elapsed_time;
extern unsigned char g_race_block_base;

static void car_check_test_failure_and_stop_zone(unsigned char *car)
{
    struct RaceOptions *setup;
    int min_pos, max_pos;
    int speed;

    if (car[0x751] == 2)
        return;
    if (car[0x751] == 1)
        return;

    if (car[0x6fa] & 2) {
        car[0x756] = 4;
        car_finish_test_failed(car);
        return;
    }
    if (car[0x6fa] & 1) {
        car[0x756] = 5;
        car_finish_test_failed(car);
        return;
    }

    setup = (struct RaceOptions *)&g_race_options;
    if (setup->mode != 2)
        return;

    car_get_wheel_course_position_range(car, &min_pos, &max_pos);
    if (max_pos > ((setup->target * 10 + setup->length) << 16)) {
        car[0x756] = 3;
        car_finish_test_failed(car);
        return;
    }
    if (min_pos < ((setup->target * 10) << 16))
        return;

    speed = race_compute_speed_from_velocity(*(int *)(car + 1576), *(int *)(car + 1580), *(int *)(car + 1584));
    if (speed >= GT2_SPEED_TIME_LIMIT)
        return;

    if (car_count_wheels_on_invalid_surface(car)) {
        car[0x756] = 4;
        car_finish_test_failed(car);
        return;
    }

    {
        unsigned char *base = &g_race_block_base;
        int offset = RACE_SETUP_OFFSET;
        struct RaceBlock *block = (struct RaceBlock *)(base + offset);
        int speed_time_adjustment;
        unsigned int time;

        if (block->frame_interval == 1)
            speed_time_adjustment = speed * GT2_LAP_TIME_SCALE_HALF / GT2_SPEED_TIME_LIMIT;
        else
            speed_time_adjustment = speed * GT2_LAP_TIME_SCALE_NUM / GT2_SPEED_TIME_LIMIT;

        time = g_race_elapsed_time + speed_time_adjustment;
        car[0x756] = 1;
        *(int *)(car + 1884) = time / 3 - *(int *)(car + 1920);
        car_finish_test_success(car);
    }
}

/* Decode an indexed two-byte record time into milliseconds; the second byte counts hundredths. */
int race_decode_record_time_ms(unsigned char *record, int index)
{
    unsigned char *packed_time;
    unsigned char minutes, seconds;

    record += 38;
    packed_time = (unsigned char *)(index * 2 + (int)record);
    minutes = packed_time[0] / 100;
    seconds = packed_time[0] - minutes * 100;
    return minutes * 60000 + seconds * 1000 + packed_time[1] * 10;
}

/* Evaluate a piecewise-linear curve with endpoint clamping. */
int race_interpolate_curve(struct RaceCurve *curve, short value)
{
    unsigned short last = curve->count - 1;
    short *x = curve->x;
    short *y = curve->y;
    unsigned short upper_point;
    short lo = x[0];
    short hi = x[last];
    short x0, y0;

    if (value <= lo)
        return y[0];
    if (value >= hi)
        return y[last];
    for (upper_point = 1; upper_point < last; upper_point++) {
        if (value < x[upper_point])
            break;
    }
    x0 = x[upper_point - 1];
    y0 = y[upper_point - 1];
    return y0 + (value - x0) * (y[upper_point] - y0) / (x[upper_point] - x0);
}

extern int race_aero_force_base;

/* Evaluate two curves on the first curve's shared x coordinates, clamping both outputs at the endpoints. */
int race_interpolate_curve_pair(struct RaceCurve *curve, struct RaceCurve *other, short value, short *out, short *other_out)
{
    unsigned short last = curve->count - 1;
    short *x = curve->x;
    short *y1 = curve->y;
    short *y2 = other->y;
    unsigned short upper_point;

    if (value <= x[0]) {
        *out = y1[0];
        *other_out = y2[0];
        return 1;
    }
    if (value >= x[last]) {
        *out = y1[last];
        *other_out = y2[last];
        return 1;
    }
    for (upper_point = 1; upper_point < last; upper_point++) {
        if (value < x[upper_point])
            break;
    }
    {
        short base, interpolated_delta;
        int x0 = x[upper_point - 1];
        int dx = x[upper_point] - x0;
        base = y1[upper_point - 1];
        interpolated_delta = (value - x0) * (y1[upper_point] - base) / dx;
        *out = base + interpolated_delta;
        base = y2[upper_point - 1];
        interpolated_delta = (value - x0) * (y2[upper_point] - base) / dx;
        *other_out = base + interpolated_delta;
    }
    return 1;
}

static void car_update_aerodynamic_forces(unsigned char *car)
{
    unsigned char *state = car, *src, *dst;
    int speed = *(int *)(1700 + car);
    int aero_scale, drag_force, base, axle_index;
    short *level = (short *)(car + 1910);
    int rate;
    if (speed < 0)
        speed = -speed;
    speed >>= 5;
    aero_scale = speed * speed >> 12;
    rate = *(short *)(car + 1908);
    if (rate) {
        *level += rate * DRIVE_SCRATCH->dt >> 16;
        if (*level > 4096)
            *level = 4096;
    } else {
        *level -= DRIVE_SCRATCH->dt / 64;
        if (*level < 0)
            *level = 0;
    }
    base = race_aero_force_base;
    aero_scale = (base + (((4096 - base) * (4096 - *(short *)(state + 1910))) >> 12)) * aero_scale >> 12;
    drag_force = *(int *)(car + 1084) * aero_scale >> 12;
    if (*(int *)(state + 1700) >= 0)
        drag_force = -drag_force;
    *(short *)(state + 1818) = drag_force;
    axle_index = 0;
    dst = state;
    src = car;
    for (; is_axle_index(axle_index); ++axle_index) {
        *(int *)(dst + 1820) = *(int *)(src + 1088) * aero_scale >> 12;
        dst += 4;
        src += 4;
    }
}

extern unsigned char race_wheel_limit_percent[8];

/* Adjust axle limits for yaw deficit and apply lateral-slip correction to a front wheel before scaling each active wheel amount. */
static void car_adjust_wheel_limits(unsigned char *car, int rate, int threshold)
{
    struct Wheel {
        char reserved_before_factor[42];
        short factor;
        char reserved_before_value[8];
        int value;
        char reserved_before_level[12];
        short level;
        char reserved_before_amount[26];
        short amount;
        char tail[6];
    };
    struct Params {
        char reserved_before_front[510];
        short front;
        char reserved_before_rear[214];
        short rear;
        char reserved_before_factors[332];
        int factors[2];
        short scales[2];
        char reserved_before_index[44];
        unsigned char index;
        char reserved_before_direction[495];
        int direction;
    } *p = (struct Params *)car;
    int limits[4];
    int percent = race_wheel_limit_percent[0];
    unsigned i;
    int v, j;

    limits[0] = limits[1] = p->front;
    limits[2] = limits[3] = p->rear;
    if (percent) {
        v = DRIVE_SCRATCH->cars[p->index].yaw_deficit;
        if (v) {
            v = 4096 - v * percent / 100;
            if (v < 0)
                v = 0;
            if (p->direction > 0) {
                limits[1] = v * limits[1] >> 12;
                limits[3] = v * limits[3] >> 12;
            } else {
                limits[0] = v * limits[0] >> 12;
                limits[2] = v * limits[2] >> 12;
            }
            for (j = 0; j < 4; j++)
                if (limits[j] > 4096)
                    limits[j] = 4096;
        }
    }
    if (rate) {
        int delta = DRIVE_SCRATCH->cars[car[1116]].lateral_slip;
        delta -= threshold;
        if (delta > 0) {
            struct Wheel *w;
            int amount;
            if (*(int *)(1612 + car) > 0)
                w = (struct Wheel *)(car + 1224);
            else
                w = (struct Wheel *)(car + 1120);
            delta = rate * delta >> 9;
            amount = w->amount + delta;
            if (amount > 4096)
                amount = 4096;
            w->amount = amount;
        }
    }
    for (i = 0; ; i++) {
        if (i >= 4) return;
        {
            struct Wheel *w = (struct Wheel *)(car + 1120 + i * 104);
            int b, a = p->factors[i >> 1];
            a = w->factor * a >> 12;
            b = w->value * p->scales[i >> 1] >> 12;
            if (w->amount) {
                v = b * (4096 - ((w->level - limits[i]) * a >> 12)) >> 12;
                if (v < 0)
                    v = 0;
                else if (v > 4096)
                    v = 4096;
                v = v * w->amount >> 12;
                if (!v)
                    v = 1;
                w->amount = v;
            }
        }
    }
}

extern int fixed_mul_q12_low32_trunc(int a, int b);

struct CarTractionWheelView {
    unsigned char reserved_before_contact_load[1128];
    int contact_load;
    unsigned char reserved_before_slip[56];
    short slip;
};

/* Reduce pedal demand according to the lowest loaded driven-wheel slip and its axle threshold, clamping the Q12 demand multiplier to unity. */
static void car_apply_traction_control(unsigned char *car, int gain, int slip_scale, int grip_bias)
{
    unsigned char *drivetrain_type;
    int min_slip;
    int threshold;
    int axle;
    int side;
    int demand_scale;

    if (car[1561] != 1)
        return;
    drivetrain_type = car + 880;
    if (*(int *)(1808 + car) <= 0)
        return;
    if (*(short *)(car + 1800) == 0)
        return;

    min_slip = 4096;
    threshold = 4096;

    for (axle = 0; is_axle_index(axle); ++axle) {
        int wheel_base;
        switch (*drivetrain_type) {
        case 0:
        case 5:
            if (axle == 0)
                continue;
            break;
        case 1:
            if (axle == 1)
                continue;
            break;
        }
        wheel_base = axle * 2;
        for (side = 0; is_wheel_side(side); ++side) {
            int wheel = wheel_base + side;
            struct CarTractionWheelView *wheel_state = (struct CarTractionWheelView *)(car + wheel * 104);
            int contact = wheel_state->contact_load;
            int slip = wheel_state->slip;
            if (contact != 0 && slip < min_slip) {
                min_slip = slip;
                threshold = *(short *)(car + axle * 216 + 508);
            }
        }
    }

    threshold = threshold * slip_scale >> 12;
    demand_scale = fixed_mul_q12_low32_trunc(min_slip - threshold, gain * (4096 - grip_bias) >> 12) + 4096;
    if (demand_scale < 0)
        demand_scale = 0;
    else if (demand_scale > 4096)
        demand_scale = 4096;
    *(short *)(car + 1800) = demand_scale * *(short *)(car + 1800) >> 12;
}

static int compute_threshold_falloff_q12(int value, int scale, int threshold)
{
    if (value < 0)
        value = -value;
    value -= threshold;
    if (value < 0)
        return 4096;
    value = value * scale >> 12;
    if (value > 4096)
        return 0;
    return 4096 - value;
}

typedef struct {
    unsigned char pad_0x0[1789];
    unsigned char full_throttle_latch;
    unsigned char pad_0x6fe[106];
    unsigned char steering_percent;
} CarSteeringInputState;
typedef struct {
    unsigned short analog_input_flags;
    short steering_input;
    unsigned char pad_0x4[2];
    unsigned short pedal_input;
} CarSteeringInputSample;

/* Convert digital or analog steering to signed percent and clear the full-throttle latch when pedal input falls below full demand. */
static void car_update_steering_input_state(CarSteeringInputState *car, CarSteeringInputSample *input)
{
    signed char *steer = (signed char *)&car->steering_percent;

    if (!(input->analog_input_flags & 1)) {
        if (input->steering_input == 0)
            *steer = 0;
        else if (input->steering_input > 0)
            *steer = 100;
        else
            *steer = -100;
    } else {
        *steer = input->steering_input * 25 >> 10;
    }

    if (!(input->analog_input_flags & 2)) {
        if ((short)input->pedal_input == 0)
            car->full_throttle_latch = 0;
    } else {
        if ((short)input->pedal_input != 4096)
            car->full_throttle_latch = 0;
    }
}

extern unsigned short g_race_start_countdown_frames;
extern short gt_sin_tbl[], gt_cos_tbl[];
static int s_collision_corner_buffer_index;
static short s_car_pair_hit_times[6][5];
static signed char s_car_pair_hit_corners[6][5];
static signed char s_car_pair_hit_edges[6][5];
struct RaceSlipParam { unsigned char control[36]; short front_grip_weight, setup_scale; };
extern struct RaceSlipParam g_race_tire_slip_params[4];
static int race_get_car_playback_status(void);
extern int eval_engine_curve_clamped(void *, int);
extern int fixed_mul_q12_floor64(int, int);
extern int rotation_atan2_i32(int x, int y);
extern int fixed_mul_q12_floor64_shift(int, int, int);

/* Advances one simulation tick of aero loads, tire wear, slip angles, player
 * or AI inputs, and scratchpad longitudinal wheel-slip preparation for all cars. */
static void race_update_car_control_inputs(struct RaceSimulationCarEntry *cars, int count)
{
    struct Wheel {
        short angle;
        char reserved_before_correction[20];
        unsigned char correction;
        char gap[61];
        short brake;
        char tail[18];
    };
    struct CarSimulationMotionView {
        char reserved_before_length[16];
        short length;
        char gap[11];
        unsigned char index;
        char gap2[70];
        short left, right;
        char gap3[164];
        int factor;
        char gap4[604];
        short toe[2];
        char gap5[224];
        int gain;
        short scale, bias, rate, threshold;
        char reserved;
        signed char mode;
        unsigned char type;
        char gap6[13];
        struct Wheel wheels[4];
        short steer;
        char gap7[2];
        short pedal, brake;
        char gap8[4];
        unsigned char enabled;
        char gap9[11];
        int rpm;
        char gap10[34];
        short slip;
        int rotation;
        char gap11[84];
        int forward, lateral;
        char gap12[81];
        unsigned char active;
        short step, weight;
        char gap13[6];
        short demand;
        char gap14[6];
        int power, torque;
        unsigned char flag;
        char gap15[37];
        short timer;
        char gap16[37];
        unsigned char cooldown;
        char gap17[32];
        unsigned char auto_mode;
        char gap18[7];
        unsigned short delay;
    };
    struct Entry {
        char reserved_before_motion[44];
        struct CarSimulationMotionView motion;
        char rest[2836 - sizeof(struct CarSimulationMotionView)];
    };
    struct Params {
        char reserved_before_rate[24];
        short rate, threshold, scale, limit;
        int gain;
    };
    int i, n, flag = g_race_start_countdown_frames != 0;
    int input[4];
    unsigned int offset;
    struct DriveScratch *control;

    i = 0;
    while (1) {
        struct CarSimulationMotionView *m;
        if (i >= count) break;
        m = &((struct Entry *)cars)[i].motion;
        m->flag = flag;
        if (race_is_recorded_car_enabled() && m->type == 2)
            m->flag |= race_get_car_playback_status();
        if (m->timer)
            m->timer--;
        if (m->delay)
            m->delay--;
        if (m->cooldown && m->cooldown != 255)
            m->cooldown--;
        car_update_time_step((void *)m);
        i++;
    }
    i = 0;
    while (1) {
        struct CarSimulationMotionView *m;
        if (i >= count) break;
        m = &((struct Entry *)cars)[i].motion;
        DRIVE_SCRATCH->dt = m->step;
        car_update_aerodynamic_forces((void *)m);
        i++;
    }
    i = 0;
    while (1) {
        struct CarSimulationMotionView *m;
        if (i >= count) break;
        m = &((struct Entry *)cars)[i].motion;
        m->power = eval_engine_curve_clamped((char *)m + 124, m->rpm);
        m->torque = fixed_mul_q12_floor64(m->factor, m->rpm);
        i++;
    }
    race_update_tire_wear_and_grip(cars, count);
    race_update_wheel_slip_angles_and_weights(cars, count);
    i = 0;
    control = DRIVE_SCRATCH;
    offset = 868;
    while (1) {
        struct CarSimulationMotionView *m;
        if (i >= count) break;
        race_read_car_input_by_mode(input, &((struct Entry *)cars)[i]);
        m = &((struct Entry *)cars)[i].motion;
        control->dt = m->step;
        m->active = 1;
        switch (m->mode) {
        case 0:
            car_update_steering_input_state((void *)m, (void *)input);
            if (!m->auto_mode || m->delay) {
                unsigned int j;
                car_process_control_input(m, input, (void *)(offset + (unsigned int)control), i);
                m->demand = m->pedal;
                for (j = 0; j < 4; j++)
                    m->wheels[j].brake = m->brake;
            } else {
                race_update_ai_driver_controls(m, (int)input, i);
            }
            break;
        case 2:
            race_update_ai_driver_controls(m, 0, i);
            break;
        }
        offset += 4;
        i++;
    }
    i = 0;
    while (1) {
        struct CarSimulationMotionView *m;
        int angle, k;
        unsigned int j;
        struct CarSimulationMotionView *setup;
        if (i >= count) break;
        m = &((struct Entry *)cars)[i].motion;
        setup = m;
        angle = m->steer;
        if (angle >= 0) {
            m->wheels[0].angle = angle * m->left >> 12;
            m->wheels[1].angle = angle * m->right >> 12;
        } else {
            angle = -angle;
            m->wheels[0].angle = -(angle * m->right >> 12);
            m->wheels[1].angle = -(angle * m->left >> 12);
        }
        m->wheels[2].angle = 0;
        m->wheels[3].angle = 0;
        k = 0;
        while (1) {
            unsigned short toe;
            if (k >= 2) break;
            toe = setup->toe[k];
            m->wheels[k * 2].angle -= toe;
            m->wheels[k * 2 + 1].angle += toe;
            k++;
        }
        if (car_get_mode_rule_class(m) == 2) {
            m->wheels[0].angle -= m->wheels[0].correction;
            m->wheels[1].angle += m->wheels[1].correction;
            m->wheels[2].angle += m->wheels[2].correction;
            m->wheels[3].angle -= m->wheels[3].correction;
        }
        j = 0;
        while (1) {
            struct ScratchWheelView *out;
            if (j >= 4) break;
            out = (struct ScratchWheelView *)(PSX_SCRATCH(unsigned char) +
                    (i * sizeof(struct DriveScratchCar) + j * sizeof(struct DriveSlip)));
            out->wheel.z = gt_cos_tbl[m->wheels[j].angle & 4095];
            out->wheel.x = gt_sin_tbl[m->wheels[j].angle & 4095];
            j++;
        }
        i++;
    }
    race_update_longitudinal_slip_ratios(cars, count);
    control = DRIVE_SCRATCH;
    for (n = 0; ; n++) {
        struct CarSimulationMotionView *m;
        int angle, rotation, limit, value, steer, speed;
        if (n >= count) break;
        m = &((struct Entry *)cars)[n].motion;
        control->cars[n].yaw_deficit = 0;
        control->cars[n].lateral_slip = 0;
        if (m->forward <= 0)
            continue;
        steer = m->steer;
        rotation = m->rotation;
        if (steer * rotation >= 0) {
            if (steer < 0) {
                steer = -steer;
                rotation = -rotation;
            }
            speed = fixed_mul_q12_floor64(m->forward, gt_sin_tbl[steer & 4095]);
            limit = ((long long)speed << 12) / (m->length * 25736 >> 12);
            if (limit && rotation < (limit << 7))
                control->cars[n].yaw_deficit = 4096 - ((long long)rotation << 12) / (limit << 7);
        }
        angle = rotation_atan2_i32(-m->lateral, m->forward);
        if (!angle)
            continue;
        if (angle > 0) {
            if (m->rotation > 0)
                continue;
        } else {
            if (m->rotation < 0)
                continue;
            angle = -angle;
        }
        if (m->forward < 0)
            continue;
        race_compute_planar_magnitude(m->forward, m->lateral);
        value = fixed_mul_q12_floor64_shift(angle, m->forward, 2);
        if (value >= 0) {
            if (value > 4096)
                value = 4096;
            control->cars[n].lateral_slip = value;
        }
    }
    i = 0;
    while (1) {
        struct CarSimulationMotionView *m;
        struct Params *p;
        struct CarSimulationMotionView *settings;
        int scale, bias;
        if (i >= count) break;
        m = &((struct Entry *)cars)[i].motion;
        switch (m->mode) {
        case 0:
            if (!m->auto_mode || m->delay) {
                settings = m;
                if (settings->scale) {
                    scale = compute_threshold_falloff_q12(m->slip, m->scale, 1024);
                    if (!m->enabled)
                        bias = 0;
                    else
                        bias = m->weight * m->bias >> 12;
                    car_apply_traction_control((void *)m, settings->gain, scale, bias);
                }
                car_adjust_wheel_limits((void *)m, settings->rate, settings->threshold);
                break;
            }
        case 2:
            p = (struct Params *)&g_race_tire_slip_params[m->index];
            scale = compute_threshold_falloff_q12(m->slip, p->scale, p->limit);
            car_apply_traction_control((void *)m, p->gain, scale, 0);
            car_adjust_wheel_limits((void *)m, p->rate, p->threshold);
            break;
        }
        i++;
    }
    race_update_drivetrains_and_tire_forces(cars, count);
    car_prepare_weighted_motion_factors(cars, count);
}

void car_update_ground_pose_from_wheels(unsigned char *car)
{
    int left_ground_height, right_ground_height;

    left_ground_height = *(int *)(0x460 + car) + fixed_mul_q12_low32_trunc(*(int *)(car + 0x530) - *(int *)(car + 0x460), *(short *)(car + 0x14));
    right_ground_height = *(int *)(car + 0x4c8) + fixed_mul_q12_low32_trunc(*(int *)(car + 0x598) - *(int *)(car + 0x4c8), *(short *)(car + 0x14));
    *(int *)(car + 0x680) = *(int *)(car + 0x65c);
    *(int *)(car + 0x684) = *(int *)(car + 0x660);
    *(int *)(car + 0x688) = (left_ground_height + right_ground_height) / 2;
    *(short *)(car + 0x6f4) = rotation_atan2_i32(
        (*(int *)(car + 0x460) + *(int *)(car + 0x4c8) -
         (*(int *)(car + 0x530) + *(int *)(car + 0x598))) / 2, *(short *)(car + 0x10));
    *(short *)(car + 0x6f6) = rotation_atan2_i32(left_ground_height - right_ground_height, *(short *)(car + 0x12));
    build_orientation_axes_q12(car + 0x68c, car + 0x694, car + 0x69c,
                  *(short *)(car + 0x6f4), *(short *)(car + 0x6f6), *(short *)(car + 0x648));
}

static const int race_heading_spring_q12_by_mode[2] = { 122880, 409600 };
static const int race_heading_damping_q12_by_mode[2] = { 40960, 81920 };
extern int fixed_mul_q16_low32_trunc(int a, int b);

/* Update suspension and feedback, integrate damped heading and tilt, then refresh wheel offsets, body axes, ground pose and axle speeds. */
static void race_update_car_motion_and_orientation(struct Car *cars, int count)
{
    struct CarSimulationMotionView {
        char reserved_before_vx[1576];
        int vx, vz;
        char reserved_before_pitch[20];
        short pitch, roll, yaw;
        char reserved_before_axes[30];
        short axes[3][4];
        char reserved_before_step[126];
        short step;
        char reserved_before_yaw_error[58];
        short yaw_error, pitch_error;
        char reserved_before_heading[10];
        short heading, yaw_rate, tilt, pitch_rate;
        short reserved, last;
    };
    struct Entry {
        char reserved_before_motion[44];
        struct CarSimulationMotionView motion;
        char tail[2880 - 44 - sizeof(struct CarSimulationMotionView)];
    };
    int i, j;
    if (!g_race_start_countdown_frames)
        update_car_suspensions(cars, count);
    i = 0;
    while (1) {
        struct CarSimulationMotionView *m;
        if (i >= count)
            break;
        m = &((struct Entry *)cars)[i].motion;
        DRIVE_SCRATCH->dt = m->step;
        race_update_car_feedback(m);
        i++;
    }
    /* Retail quirk: Loop 1 writes each car's time-dilated step to scratchpad
     * 0x1F800000, leaving the last car's step active for every car in Loop 2. */
    i = 0;
    while (1) {
        struct CarSimulationMotionView *m;
        int target_heading, mode, spring, damping, accel, delta;
        if (i >= count)
            break;
        m = &((struct Entry *)cars)[i].motion;
        target_heading = m->yaw;
        {
            unsigned char *base = &g_race_block_base;
            mode = base[176];
        }
        spring = race_heading_spring_q12_by_mode[mode];
        damping = race_heading_damping_q12_by_mode[mode];
        if (mode == 1 && race_compute_planar_magnitude(m->vx, m->vz) >= 2276)
            target_heading = rotation_atan2_i32(-m->vx, m->vz);
        accel = (angle_delta(target_heading, m->heading) * spring + m->yaw_rate * -damping) / 4096;
        delta = fixed_mul_q16_low32_trunc(DRIVE_SCRATCH->dt, (m->last + accel) / 2);
        m->yaw_rate += delta;
        m->last = accel;
        m->heading += fixed_mul_q16_low32_trunc(m->yaw_rate, DRIVE_SCRATCH->dt);
        m->heading = angle_wrap_signed(m->heading);
        m->yaw_error = angle_delta(m->yaw, m->heading);
        accel = fixed_mul_q12_low32_trunc(angle_delta(m->pitch, m->tilt), 0x14000)
                - fixed_mul_q12_low32_trunc(m->pitch_rate, 0xa000);
        delta = fixed_mul_q16_low32_trunc(accel, DRIVE_SCRATCH->dt);
        m->pitch_rate += delta;
        m->tilt += fixed_mul_q16_low32_trunc(m->pitch_rate, DRIVE_SCRATCH->dt);
        m->tilt = angle_wrap_signed(m->tilt);
        m->pitch_error = angle_delta(m->pitch, m->tilt);
        i++;
    }
    i = 0;
    while (1) {
        if (i >= count)
            break;
        race_compute_wheel_offsets(&((struct Entry *)cars)[i].motion);
        i++;
    }
    i = 0;
    while (1) {
        struct CarSimulationMotionView *m;
        if (i >= count)
            break;
        m = &((struct Entry *)cars)[i].motion;
        build_orientation_axes_q12(m->axes[0], m->axes[1], m->axes[2], m->pitch, m->roll, m->yaw);
        i++;
    }
    j = 0;
    while (1) {
        if (j >= count)
            break;
        car_update_ground_pose_from_wheels((unsigned char *)&((struct Entry *)cars)[j].motion);
        j++;
    }
    car_update_wheel_spin_and_axle_speeds(cars, count);
}

extern unsigned char g_race_use_adjacent_rank_catchup;
extern signed char g_race_car_rank_order[];
static void race_interpolate_recorded_car_pose(unsigned int);
static void race_advance_motion_snapshot(unsigned int);
static void car_adjust_time_scale_for_gap(struct CarStep *, struct CarStep *);
static void race_apply_pair_catchup_scales(struct CarStep *, struct CarStep *);

/* Return the race type from the active race block. */
static inline int race_current_mode(void)
{
    unsigned char *base = &g_race_block_base;
    int offset = sizeof(struct RaceBlock);
    struct RaceBlock *block = (struct RaceBlock *)(base + offset);
    return block->race_type;
}

/* Advance vehicle physics, progress and render poses by one tick. Mode 0 uses pair catch-up; modes 2, 4 and 12 use gap-based scaling. */
void race_simulation_step(void)
{
    struct Car {
        char reserved_before_step[44];
        struct CarStep step;
        char rest[2880 - 44 - sizeof(struct CarStep)];
    };
    int start = 4;
    unsigned char *entries = (unsigned char *)&g_race_context + start;
    struct Car *cars = (struct Car *)(entries + 388);
    int count = entries[23853];
    int i;
    race_update_car_control_inputs((unsigned int)cars, count);
    if (!*(unsigned short *)(entries + 28))
        race_update_car_collisions(cars, count);
    race_prepare_wheel_surface_queries(cars, count);
    race_query_wheel_surfaces(cars, count);
    race_apply_wheel_surface_results(cars, count);
    race_update_car_motion_and_orientation(cars, count);
    race_update_car_progress_and_sector_gaps((unsigned int)cars, count);
    race_advance_elapsed_time();
    if (race_current_mode() == 3) {
        for (i = 0; is_car_index(i, count); i++)
            car_check_test_failure_and_stop_zone((unsigned char *)&cars[i].step);
    }
    if (!race_is_recorded_car_enabled()) {
        for (i = 0; i < count; i++)
            race_car_update_render_pose(&cars[i]);
    } else {
        race_car_update_render_pose(cars);
        if (count == 2) {
            race_interpolate_recorded_car_pose(1);
            race_car_update_render_pose(&cars[1]);
        }
    }
    race_update_car_positions(cars, count);
    if (race_is_recorded_car_enabled() && count == 2)
        race_advance_motion_snapshot(1);
    switch (race_current_mode()) {
    case 2:
    case 4:
    case 12:
        if (!g_race_use_adjacent_rank_catchup) {
            for (i = 1; i < count; i++)
                car_adjust_time_scale_for_gap(&cars[0].step, &cars[i].step);
        } else {
            for (i = 0; i < ((signed char *)cars)[1916] - 1; i++)
                car_adjust_time_scale_for_gap(&cars[g_race_car_rank_order[i + 1]].step, &cars[g_race_car_rank_order[i]].step);
            for (i = ((signed char *)cars)[1916]; i < count; i++)
                car_adjust_time_scale_for_gap(&cars[g_race_car_rank_order[i - 1]].step, &cars[g_race_car_rank_order[i]].step);
        }
        break;
    case 0:
        race_apply_pair_catchup_scales(&cars[0].step, &cars[1].step);
    }
}

/* Return the unsigned byte sum of the 216-byte motion record for the empty-record check. */
static unsigned int race_sum_car_record_bytes(unsigned char *data)
{
    unsigned int sum = 0;
    unsigned int i;
    for (i = 0; i < 216; i++)
        sum += *data++;
    return sum;
}

struct RaceCarPlaybackData {
    unsigned char recorded_start_fraction[2];
    unsigned char time_offset;
    signed char time_remainder;
    unsigned char timing_sentinel[4];
    unsigned char motion_record[216];
};

struct RaceCarPlaybackSlot {
    unsigned char playback_mode;
    unsigned char playback_state;
    unsigned char reserved_before_input_history[4];
    unsigned char input_history[828];
};

/* Restore an enabled, nonempty motion record while retaining the destination car's slot and index. Return zero on rejection. */
unsigned int race_try_load_recorded_car(unsigned char *car)
{
    struct RaceCarPlaybackSlot *state = (struct RaceCarPlaybackSlot *)(race_get_session_state());
    struct RaceCarPlaybackData *data = (struct RaceCarPlaybackData *)(race_get_session_timing_data());
    unsigned char index, slot;

    state->playback_mode = 3;
    race_rewind_recorded_car_input();
    if (!race_sum_car_record_bytes(data->motion_record))
        state->playback_state = 0;
    if (!state->playback_state)
        return 0;

    memset(state->input_history, 0, sizeof(state->input_history));
    state->playback_state = 1;
    index = car[0x45e];
    slot = car[0x45c];
    race_restore_car_motion_record(car, data->motion_record);
    car[0x45e] = index;
    car[0x45c] = slot;
    return 1;
}

/* Blend two signed angles along the shorter arc using Q12 weights and a 4096-unit turn. */
static int race_blend_wrapped_angles(int weight1, int angle1, int weight2, int angle2)
{
    int delta;

    angle1 = angle_wrap_signed(angle1);
    angle2 = angle_wrap_signed(angle2);
    delta = angle1 - angle2;
    if (delta >= 2048) {
        angle2 += 4096;
    } else if (delta < -2048) {
        angle1 += 4096;
    }
    return angle_wrap_signed((weight1 * angle1 + weight2 * angle2) / 4096);
}

/* Capture the motion and orientation values needed to interpolate a recorded car's pose. */
static void race_capture_motion_snapshot(unsigned int snapshot_address, unsigned int motion)
{
    struct Block {
        int words[9];
    };
    struct CarSimulationMotionView {
        char reserved_before_value[0x604];
        int value;
        char reserved_before_angles[0x3c];
        short angles[3];
        char reserved_before_first[0x12];
        struct Block first, second;
        char reserved_before_x[0x50];
        short x, y;
    } *src = (struct CarSimulationMotionView *)motion;
    struct Snapshot {
        struct Block first, second;
        int value;
        int reserved_before_angles;
        short angles[3];
        short reserved_before_x;
        short x, y;
    } *dst = (struct Snapshot *)snapshot_address;
    int i;

    dst->first = src->first;
    dst->second = src->second;
    dst->value = src->value;
    for (i = 0; i < 3; i++)
        dst->angles[i] = src->angles[i];
    dst->x = src->x;
    dst->y = src->y;
}

/* Restore both transform blocks and their associated motion value from a recorded snapshot. */
static void race_restore_snapshot_transforms(unsigned int motion, unsigned int snapshot_address)
{
    struct Block {
        int words[9];
    };
    struct CarSimulationMotionView {
        char reserved_before_value[0x604];
        int value;
        char reserved_before_first[0x54];
        struct Block first, second;
    } *dst = (struct CarSimulationMotionView *)motion;
    struct Snapshot {
        struct Block first, second;
        int value;
    } *src = (struct Snapshot *)snapshot_address;

    dst->first = src->first;
    dst->second = src->second;
    dst->value = src->value;
}

extern int fixed_mul_q12_trunc(int a, int b);

/* Blend two course distances with Q12 weights, taking the shorter path across the lap boundary. */
static int race_blend_course_positions(short weight1, int pos1, short weight2, int pos2)
{
    int block = 1;
    int length = *((struct RaceContext *)&g_race_context)[block].course_length;
    int pos;

    if (pos1 + length / 2 < pos2) {
        pos = fixed_mul_q12_trunc(weight1, pos1) + fixed_mul_q12_trunc(weight2, pos2 - length);
        if (pos < 0)
            pos += length;
    } else if (pos2 + length / 2 < pos1) {
        pos = fixed_mul_q12_trunc(weight1, pos1 - length) + fixed_mul_q12_trunc(weight2, pos2);
        if (pos < 0)
            pos += length;
    } else {
        pos = fixed_mul_q12_trunc(weight1, pos1) + fixed_mul_q12_trunc(weight2, pos2);
    }
    return pos;
}

int fixed_mul_q12_trunc(int a, int b);

struct CarInterpolatedPoseView {
    unsigned char reserved_before_course_distance[1540];
    int course_distance;
    unsigned char reserved_before_position_x[84];
    int position_x;
    int position_z;
    unsigned char position_height[4];
    short forward_axis[4];
    short side_axis[4];
    short up_axis[4];
    int ground_x;
    int ground_z;
    int ground_height;
    short ground_forward[4];
    short ground_side[4];
    short ground_up[4];
};

/* Capture the next motion sample and blend the recorded car's position, body and ground orientation, and course distance using the playback weight. */
static void race_interpolate_recorded_car_pose(unsigned int index)
{
    struct Sample {
        int pos[3], reserved_before_height[8], height, rest[6], distance, reserved_sample_tail;
        short angle[6];
    };
    struct Pair {
        struct Sample samples[2];
        short current, pending_start_and_value[2], weight;
    };
    struct Entry { char reserved_before_motion[44], motion[2836]; };
    struct Header { char data[392]; };
    int block = 1;
    struct Entry *entries = (struct Entry *)&((struct Header *)&g_race_context)[block];
    struct Pair *pair = race_get_timing_record_pair();
    struct CarInterpolatedPoseView *car = (struct CarInterpolatedPoseView *)(entries[index].motion);
    struct Sample *next_sample = &pair->samples[1 - pair->current];
    struct Sample *current_sample = &pair->samples[pair->current];
    short current_weight, next_weight;
    int i, pitch, roll, yaw;

    race_capture_motion_snapshot((unsigned int)next_sample, (unsigned int)car);
    current_weight = 4096 - pair->weight;
    next_weight = pair->weight;
    for (i = 0; i < 3; i++)
        ((int *)car)[407 + i] = fixed_mul_q12_trunc(current_weight, current_sample->pos[i]) + fixed_mul_q12_trunc(next_weight, next_sample->pos[i]);
    pitch = race_blend_wrapped_angles(current_weight, current_sample->angle[0], next_weight, next_sample->angle[0]);
    roll = race_blend_wrapped_angles(current_weight, current_sample->angle[1], next_weight, next_sample->angle[1]);
    yaw = race_blend_wrapped_angles(current_weight, current_sample->angle[2], next_weight, next_sample->angle[2]);
    build_orientation_axes_q12(car->forward_axis, car->side_axis, car->up_axis, pitch, roll, yaw);
    car->ground_x = car->position_x;
    car->ground_z = car->position_z;
    car->ground_height = fixed_mul_q12_trunc(current_weight, current_sample->height) + fixed_mul_q12_trunc(next_weight, next_sample->height);
    pitch = race_blend_wrapped_angles(current_weight, current_sample->angle[4], next_weight, next_sample->angle[4]);
    roll = race_blend_wrapped_angles(current_weight, current_sample->angle[5], next_weight, next_sample->angle[5]);
    build_orientation_axes_q12(car->ground_forward, car->ground_side, car->ground_up, pitch, roll, yaw);
    car->course_distance = race_blend_course_positions(current_weight, current_sample->distance, next_weight, next_sample->distance);
}

/* Restore the selected car's transforms from the inactive snapshot and make that snapshot current. */
static void race_advance_motion_snapshot(unsigned int index)
{
    struct CarEntry {
        char reserved_before_motion[44];
        char motion[2880 - 44];
    };
    struct RaceMotionSnapshotSlots {
        char data[2][92];
        short active;
    };
    struct RaceEntries *race = &g_race_context;
    struct CarEntry *cars = (struct CarEntry *)((char *)race + 392);
    struct RaceMotionSnapshotSlots *pair = race_get_timing_record_pair();
    struct CarEntry *car = &cars[index];

    race_restore_snapshot_transforms((unsigned int)car->motion, (unsigned int)pair->data[1 - pair->active]);
    pair->active = 1 - pair->active;
}

/* Capture the initial motion record and initialize sampling offsets and the next frame's modulo-three timing phase. */
void race_begin_car_recording(char *car, int sample_fraction, int sample_time_offset)
{
    struct RaceCarRecordingHeader {
        unsigned char active;
        unsigned char mode;
        unsigned short index;
    };
    struct RaceRecord {
        unsigned short sample_fraction;
        unsigned char sample_time_offset;
        unsigned char phase;
        int time;
        unsigned char data[4340];
    };
    struct RaceCarRecordingHeader *header;
    struct RaceRecord *record;
    struct RaceBlock *block;
    unsigned int time;
    unsigned char *base;
    int offset;

    header = race_get_session_progress_header();
    record = call_race_record_group();
    race_store_car_motion_record(record->data, car);
    header->mode = 1;
    header->active = 1;
    header->index = 0;
    record->sample_fraction = sample_fraction;
    record->sample_time_offset = sample_time_offset;
    base = &g_race_block_base;
    offset = RACE_SETUP_OFFSET;
    block = (struct RaceBlock *)(base + offset);
    time = block->frame_interval == 1 ? g_race_elapsed_time + GT2_LAP_TIME_SCALE_HALF : g_race_elapsed_time + GT2_LAP_TIME_SCALE_NUM;
    record->phase = time % 3;
}

/* Capture the initial car motion in recording mode two with zero sample fraction, time offset and phase. */
void race_begin_car_recording_zero_phase(struct RaceCarMotion *car_motion)
{
    struct Prog *record_header;
    unsigned int record_address;

    record_header = (struct Prog *)race_get_session_progress_header();
    record_address = call_race_record_group();
    race_store_car_motion_record((void *)(8 + record_address), car_motion);
    record_header->pan = 2;
    record_header->count = 1;
    record_header->vol = 0;
    *(unsigned short *)(void *)record_address = 0;
    *(unsigned char *)(void *)(record_address + 2) = 0;
    *(unsigned char *)(void *)(record_address + 3) = 0;
}

struct RaceSnapshotPair {
    char data[2][92];
    short active, pending_start, pending_value, weight;
    int time_adjustment;
};

/* Synchronize playback to the recorded start fraction, deferring the start when the requested fraction has already passed it. */
void race_start_recorded_car_playback(char *car, int value, int start_fraction)
{
    unsigned char *state = race_get_session_state();
    struct RaceCarPlaybackData *data = (struct RaceCarPlaybackData *)(race_get_session_timing_data());
    struct RaceSnapshotPair *pair = race_get_timing_record_pair();
    unsigned char index, slot;
    int flag;

    struct Snapshot { unsigned char bytes[828]; };
    short step = start_fraction;

    if (!pair->pending_start) {
        short recorded_fraction = *(short *)data;
        if (step <= recorded_fraction) {
            pair->weight = recorded_fraction - step;
        } else {
            step -= 4096;
            pair->weight = recorded_fraction - step;
            pair->pending_value = value;
            pair->pending_start = 2;
            return;
        }
    } else {
        value = pair->pending_value;
        pair->pending_start = 0;
    }
    pair->active = 0;
    index = car[0x45e];
    slot = car[0x45c];
    flag = ((signed char *)car)[0x45d];
    race_restore_car_motion_record(car, data->motion_record);
    race_capture_motion_snapshot((unsigned int)pair->data[pair->active], (unsigned int)car);
    *(struct Snapshot *)(1116 + car) = *(struct Snapshot *)(state + 6);
    race_capture_motion_snapshot((unsigned int)pair->data[pair->active], (unsigned int)car);
    car[0x45e] = index;
    car[0x45c] = slot;
    car[0x45d] = flag;
    *(short *)(car + 1544) = value;
    state[0] = 2;
    race_rewind_recorded_car_input();
    race_step_recorded_car_input();
    pair->time_adjustment = data->time_remainder - (unsigned int)g_race_elapsed_time % 3;
    *(int *)(car + 1920) = (unsigned int)(g_race_elapsed_time + pair->time_adjustment - data->time_offset) / 3;
}

/* Restore the recorded car, seed both interpolation slots and rewind its input and timing state. */
void race_reset_recorded_car_playback(unsigned char *car)
{
    struct RaceCarPlaybackSlot *state = (struct RaceCarPlaybackSlot *)(race_get_session_state());
    struct RaceCarPlaybackData *data = (struct RaceCarPlaybackData *)(race_get_session_timing_data());
    struct RaceSnapshotPair *pair = race_get_timing_record_pair();
    unsigned char index, slot;
    int flag;

    pair->pending_start = 0;
    pair->pending_value = 0;
    pair->weight = 0;
    pair->active = 0;
    index = car[0x45e];
    slot = car[0x45c];
    flag = ((signed char *)car)[0x45d];
    race_restore_car_motion_record(car, data->motion_record);
    race_capture_motion_snapshot((unsigned int)pair->data[pair->active], (unsigned int)car);
    race_capture_motion_snapshot((unsigned int)pair->data[1 - pair->active], (unsigned int)car);
    car[0x45e] = index;
    car[0x45c] = slot;
    car[0x45d] = flag;
    state->playback_mode = 2;
    race_rewind_recorded_car_input();
    if (*(short *)(1544 + car) == 0) {
        g_race_elapsed_time = 0;
        pair->time_adjustment = 0;
        *(int *)(car + 1920) = 0;
    } else {
        g_race_elapsed_time = 180000;
        pair->time_adjustment = data->time_remainder - (unsigned int)g_race_elapsed_time % 3;
        *(int *)(car + 1920) = (unsigned int)(g_race_elapsed_time + pair->time_adjustment - data->time_offset) / 3;
    }
    state->playback_state = 2;
}

extern unsigned int *get_course_entry(int);
extern int g_race_course_id;

/* Return the recorded-car status bits used during control updates, accounting for course-specific session-end handling. */
static int race_get_car_playback_status(void)
{
    unsigned short *state = race_get_session_state();
    int ended;

    if (!((unsigned char *)state)[1])
        return 2;
    if (*state == 0x203)
        return 1;
    ended = 0;
    if (!(*(unsigned short *)(get_course_entry(*(unsigned char *)&g_race_course_id) + 2) & 0x20))
        ended = race_session_has_ended() != 0;
    return ended * 2;
}

/* Capture eligible recording and playback snapshots and start recorded-car playback when its countdown reaches one. */
void race_update_car_record_snapshots(unsigned int car_address)
{
    struct Record { unsigned short data[414]; };
    struct Slot { unsigned char active, status; unsigned short index, reserved_before_record; struct Record record; };
    struct Slot *recording_slot = race_get_session_progress_header();
    struct Slot *playback_slot = race_get_session_state();
    short *pair = race_get_timing_record_pair();
    struct RaceEntries *race = &g_race_context;
    char *entries = (char *)race + 392;

    if (*(unsigned char *)(1118 + car_address) == 2 && playback_slot->status == 1) {
        playback_slot->record = *(struct Record *)(car_address + 1116);
        playback_slot->status = 2;
    }
    if (*(unsigned char *)(car_address + 1118) == 0) {
        if (pair[93]) {
            if (pair[93] == 1)
                race_start_recorded_car_playback(entries + 2924, 0, 0);
            else
                pair[93]--;
        }
        if (recording_slot->active == 1 && recording_slot->index == 1) {
            recording_slot->record = *(struct Record *)(car_address + 1116);
            recording_slot->status = 2;
        }
    }
}

struct RaceCarRecordSlotHeader {
    unsigned char playback_mode;
    unsigned char playback_state;
};

/* Clear the 834-byte car record slot and reset both playback mode and playback state. */
void race_clear_car_record_slot(struct RaceCarRecordSlotHeader *record_slot)
{
    struct RaceCarRecordSlotHeader *state = (struct RaceCarRecordSlotHeader *)(record_slot);

    memset(state, 0, 834);
    state->playback_mode = 0;
    state->playback_state = 0;
}

/* Clear the 224-byte car recording record and initialize its timing sentinel. */
void race_reset_car_record_header(struct RaceCarPlaybackData *state)
{
    memset(state, 0, 0xe0);
    ((int *)state)[1] = 0x157529ff;
}

/* Clear both motion snapshots, select the first slot and reset interpolation to half weight with no pending start or timing adjustment. */
void race_reset_motion_snapshot_pair(struct RaceSnapshotPair *snapshot_pair)
{
    struct RaceSnapshotPair *state = snapshot_pair;

    memset(state, 0, sizeof(state->data));
    state->active = 0;
    state->weight = 2048;
    state->pending_start = 0;
    state->time_adjustment = 0;
}

char g_race_car_collision_cache[6 * 5 * 4 * 20];

/* Reset both corner-history buffers and mark every ordered car pair as having no recorded contact. */
void race_init_car_collision_cache(void)
{
    int buffer_index, car_index, other_slot, k, n;

    buffer_index = 0;
    while (1) {
        if (buffer_index >= 2)
            break;
        car_index = 0;
        while (1) {
            if (car_index >= 6)
                break;
            other_slot = 0;
            while (1) {
                if (other_slot >= 5)
                    break;
                for (n = 0; n < 4; n++)
                    g_race_car_collision_cache[buffer_index + n * 20 + other_slot * 80 + car_index * 400] = 15;
                for (k = 0; k < 4; k++) {
                    int *p = (int *)(g_race_car_collision_cache + (buffer_index * 4 + k * 20 + other_slot * 80 + car_index * 400));
                    int row;
                    p[1] = 0;
                    p[3] = 0;
                    *(short *)((char *)&s_car_pair_hit_times + (car_index * 10 + other_slot * 2)) = 4096;
                    row = car_index * 5;
                    ((signed char *)&s_car_pair_hit_corners)[other_slot + row] = -1;
                    ((signed char *)&s_car_pair_hit_edges)[other_slot + row] = -1;
                }
                other_slot++;
            }
            car_index++;
        }
        buffer_index++;
    }
    s_collision_corner_buffer_index = 1;
}

/* Invalidate both corner-history buffers for every ordered vehicle pair involving the specified car. */
void race_invalidate_car_collision_corners(int car, int count)
{
    int buffer_index, other_slot, j, index;

    buffer_index = 0;
    while (1) {
        if (buffer_index >= 2)
            break;
        index = car;
        other_slot = 0;
        while (1) {
            if (other_slot >= count - 1)
                break;
            for (j = 0; j < 4; j++)
                g_race_car_collision_cache[buffer_index + j * 20 + other_slot * 80 + index * 400] = 15;
            other_slot++;
        }
        index = 0;
        while (1) {
            if (index >= count)
                break;
            if (index != car) {
                int k;
                other_slot = car - (car >= index);
                for (k = 0; k < 4; k++)
                    g_race_car_collision_cache[buffer_index + k * 20 + other_slot * 80 + index * 400] = 15;
            }
            index++;
        }
        buffer_index++;
    }
}

/* Advance the collision history buffer and classify nearby cars' corners against each eligible car's local bounding rectangle. */
void race_update_car_collision_corners(struct RaceSimulationCarEntry *cars_arg, int count)
{
    struct CarMotion {
        int front;
        int rear;
        short width;
        char reserved_before_flag_45e[1118 - 10];
        unsigned char flag_45e;
        char reserved_before_yaw[1608 - 1119];
        unsigned short yaw;
        char reserved_before_pos[1628 - 1610];
        int pos[3];
        char reserved_before_current[1715 - 1640];
        unsigned char current;
        int points[2][4][2];
        char reserved_before_mode_789[1929 - 1780];
        unsigned char mode_789;
        char reserved_after_mode_789[2836 - 1930];
    };
    struct CarEntry {
        char reserved_before_motion[44];
        struct CarMotion motion;
    };
    union RaceCollisionCornerState {
        unsigned char code[2];
        int words[5];
    };
    int i, j, corner_index, m;
    int pos[3];
    int diff[2];

    s_collision_corner_buffer_index = 1 - s_collision_corner_buffer_index;
    i = 0;
    while (1) {
        struct CarMotion *car_i;
        int buffer_index;

        if (i >= count)
            break;
        buffer_index = s_collision_corner_buffer_index;
        car_i = &((struct CarEntry *)cars_arg)[i].motion;
        if (car_i->flag_45e == 0 && car_i->mode_789 != 4) {
            int angle = car_i->yaw & 0xfff;
            int sin_val = gt_sin_tbl[angle];
            int cos_val = (gt_sin_tbl + 1024)[angle];
            int other_idx = 0;

            j = 0;
            while (1) {
                if (j >= count)
                    break;
                if (i != j) {
                    struct CarMotion *car_j = &((struct CarEntry *)cars_arg)[j].motion;

                    if (car_j->flag_45e == 0 && car_j->mode_789 != 4) {
                        int dz;

                        for (m = 0; m < 3; m++)
                            pos[m] = car_i->pos[m];
                        dz = car_j->pos[2] - pos[2];
                        if (((-8192 - dz) ^ (8192 - dz)) <= 0) {
                            corner_index = 0;
                            while (1) {
                                union RaceCollisionCornerState *corner_state;

                                if (corner_index >= 4)
                                    break;
                                corner_state = &((union RaceCollisionCornerState (*)[5][4])g_race_car_collision_cache)[i][other_idx][corner_index];
                                for (m = 0; m < 2; m++)
                                    diff[m] = car_j->points[car_j->current][corner_index][m] - pos[m];
                                if ((((-65536 - diff[1]) ^ (65535 - diff[1])) > 0) ||
                                    (((-65536 - diff[0]) ^ (65535 - diff[0])) > 0)) {
                                    corner_state->code[buffer_index] = 15;
                                } else {
                                    long long sum_x, sum_z;
                                    int rx, rz;
                                    int half_width;
                                    int code;
                                    int *out = corner_state->words + buffer_index;

                                    sum_x = (long long)cos_val * diff[0] + (long long)sin_val * diff[1];
                                    if (sum_x < 0)
                                        sum_x += 4095;
                                    rx = sum_x >> 12;
                                    out[1] = rx;

                                    sum_z = (long long)(-sin_val) * diff[0] + (long long)cos_val * diff[1];
                                    if (sum_z < 0)
                                        sum_z += 4095;
                                    rz = sum_z >> 12;
                                    out[3] = rz;

                                    half_width = car_i->width / 2;
                                    code = 0;
                                    if (rz > car_i->front)
                                        code |= 8;
                                    if (rz < -car_i->rear)
                                        code |= 4;
                                    if (rx < -half_width)
                                        code |= 2;
                                    if (rx > half_width)
                                        code |= 1;
                                    corner_state->code[buffer_index] = code;
                                }
                                corner_index++;
                            }
                        }
                    }
                    other_idx++;
                }
                j++;
            }
        }
        i++;
    }
}

static int collision_in_inclusive_range(int low, int value, int high)
{
    if (low <= value && value <= high)
        return 1;
    return 0;
}

extern int fixed_div_shift(int a, int b, int shift);

static unsigned int collision_find_first_corner_edge_hit(int car, int other, void *car_bounds, int *corner, int *edge)
{
    struct RaceCarCollisionBounds {
        int front, rear;
        short width;
    };
    struct RaceCarCollisionCorner {
        unsigned char code[2];
        int x[2], y[2];
    };
    int cur, prev;
    int earliest_hit_time, hit_corner, hit_edge;
    struct RaceCarCollisionBounds *bounds;
    int i;

    bounds = car_bounds;
    cur = s_collision_corner_buffer_index;
    prev = 1 - cur;
    earliest_hit_time = 4096;
    hit_corner = -1;
    hit_edge = -1;
    i = 0;
    while (1) {
        struct RaceCarCollisionCorner *p;
        int previous_outcode;

        if (i >= 4)
            break;
        p = &((struct RaceCarCollisionCorner (*)[5][4])g_race_car_collision_cache)[car][other][i];
        previous_outcode = p->code[prev];

        if (previous_outcode && previous_outcode != 15) {
            int current_outcode = p->code[cur];
            if (current_outcode != 15 && !(previous_outcode & current_outcode)) {
                int mask, front, rear, half_width, x, y, nx, ny, crossing_time;
                front = bounds->front;
                rear = bounds->rear;
                half_width = bounds->width / 2;
                mask = previous_outcode ^ current_outcode;
                x = p->x[prev];
                y = p->y[prev];
                nx = p->x[cur];
                ny = p->y[cur];
                if (mask & 8) {
                    crossing_time = fixed_div_shift(front - y, ny - y, 0);
                    if (crossing_time < earliest_hit_time && collision_in_inclusive_range(-half_width, x + fixed_mul_q12_low32_trunc(crossing_time, nx - x), half_width)) {
                        earliest_hit_time = crossing_time;
                        hit_corner = i;
                        hit_edge = 0;
                    }
                }
                if (mask & 4) {
                    crossing_time = fixed_div_shift(-rear - y, ny - y, 0);
                    if (crossing_time < earliest_hit_time && collision_in_inclusive_range(-half_width, x + fixed_mul_q12_low32_trunc(crossing_time, nx - x), half_width)) {
                        earliest_hit_time = crossing_time;
                        hit_corner = i;
                        hit_edge = 1;
                    }
                }
                if (mask & 2) {
                    crossing_time = fixed_div_shift(-half_width - x, nx - x, 0);
                    if (crossing_time < earliest_hit_time && collision_in_inclusive_range(-rear, y + fixed_mul_q12_low32_trunc(crossing_time, ny - y), front)) {
                        earliest_hit_time = crossing_time;
                        hit_corner = i;
                        hit_edge = 2;
                    }
                }
                if (mask & 1) {
                    crossing_time = fixed_div_shift(half_width - x, nx - x, 0);
                    if (crossing_time < earliest_hit_time && collision_in_inclusive_range(-rear, y + fixed_mul_q12_low32_trunc(crossing_time, ny - y), front)) {
                        earliest_hit_time = crossing_time;
                        hit_corner = i;
                        hit_edge = 3;
                    }
                }
            }
        }
        i++;
    }
    *corner = hit_corner;
    *edge = hit_edge;
    return earliest_hit_time;
}

/* Cache the first corner-edge contact for each eligible ordered pair, omitting the car itself from its row. */
void race_detect_car_pair_collisions(unsigned int cars, int count)
{
    int row, i, j, other_slot, corner, edge;
    unsigned char *car_motion, *other_motion;

    i = 0;
    while (1) {
        if (i >= count)
            break;
        car_motion = (unsigned char *)cars + i * 2880 + 44;
        if (!car_motion[1118] && car_motion[1929] != 4) {
            j = 0;
            other_slot = 0;
            while (1) {
                if (j >= count)
                    break;
                if (i != j) {
                    other_motion = (unsigned char *)cars + j * 2880 + 44;
                    if (!other_motion[1118] && other_motion[1929] != 4) {
                        *(short *)((char *)&s_car_pair_hit_times + (i * 10 + other_slot * 2)) = collision_find_first_corner_edge_hit(i, other_slot, car_motion, &corner, &edge);
                        row = i * 5;
                        ((signed char *)&s_car_pair_hit_corners)[other_slot + row] = corner;
                        ((signed char *)&s_car_pair_hit_edges)[other_slot + row] = edge;
                    }
                    other_slot++;
                }
                j++;
            }
        }
        i++;
    }
}

extern short gt_cos_tbl[];
extern int fixed_mul_q12_trunc_shift(int a, int b, int shift);

/* Evaluates pairwise vehicle-to-vehicle contact tests from the pair hit-time
 * matrix and accumulates Q12 linear and yaw collision impulses. */
void race_resolve_car_collision_impulses(struct RaceSimulationCarEntry *cars, int count)
{
    struct CarCollisionBody {
        char reserved_before_velocity[1576];
        int velocity[3];
        char gap[9];
        unsigned char flags;
        char gap2[10];
        unsigned short angle;
        char gap3[18];
        int position[3];
        char gap4[216];
        short impact;
        char gap5[36];
        short mass;
    } *a, *b;
    int i, j, k;
    int impulse[4];
    short delta[4], normal[4];
    int da, db;

    for (i = 1;; i++) {
        if (i < count) {
            int row = i * 5, column = (i - 1) * 2;
            for (j = 0;; j++) {
                unsigned int timeA, timeB;
                short remaining_step_fraction, impact_time, yaw_sin, yaw_cos;
                int signedTimeA;
                short *entry;
                int impact_edge, normal_velocity_a, opposing_normal_velocity_b, speed, hit1, hit2;
                int angle, offset, stride;
                unsigned long sideAddr;
                signed char *sides;
                if (j >= i)
                    break;
                offset = row + j;
                offset <<= 1;
                entry = (short *)((char *)&s_car_pair_hit_times + offset);
                signedTimeA = *entry;
                timeA = (unsigned short)*entry;
                stride = (j * 5) * 2;
                timeB = *(unsigned short *)((char *)&s_car_pair_hit_times + (column + stride));
                if (signedTimeA == 4096 && (short)timeB == 4096)
                    continue;
                if (signedTimeA <= (short)timeB) {
                    impact_time = timeA;
                    a = (struct CarCollisionBody *)(((unsigned char (*)[2880])cars)[i] + 44);
                    b = (struct CarCollisionBody *)(((unsigned char (*)[2880])cars)[j] + 44);
                    sides = (signed char *)&s_car_pair_hit_edges;
                    sideAddr = j + row;
                    sideAddr = (unsigned long)(sides + sideAddr);
                    impact_edge = *(signed char *)sideAddr;
                } else {
                    impact_time = timeB;
                    a = (struct CarCollisionBody *)(((unsigned char (*)[2880])cars)[j] + 44);
                    b = (struct CarCollisionBody *)(((unsigned char (*)[2880])cars)[i] + 44);
                    sideAddr = j * 5 - 1;
                    sides = (signed char *)&s_car_pair_hit_edges;
                    offset = i + sideAddr;
                    sideAddr = offset;
                    sideAddr = (unsigned long)(sides + sideAddr);
                    impact_edge = *(signed char *)sideAddr;
                }
                remaining_step_fraction = 4096 - impact_time;
                angle = a->angle;
                yaw_sin = gt_sin_tbl[angle & 4095];
                yaw_cos = gt_cos_tbl[angle & 4095];
                switch (impact_edge) {
                case 0: normal[0] = -yaw_sin; normal[1] = yaw_cos; break;
                case 1: normal[0] = yaw_sin; normal[1] = -yaw_cos; break;
                case 2: normal[0] = -yaw_cos; normal[1] = -yaw_sin; break;
                case 3: normal[0] = yaw_cos; normal[1] = yaw_sin; break;
                }
                normal[2] = 0;
                normal_velocity_a = opposing_normal_velocity_b = 0;
                for (k = 0; k < 3; k++) {
                    normal_velocity_a += fixed_mul_q12_trunc(normal[k], a->velocity[k]);
                    opposing_normal_velocity_b -= fixed_mul_q12_trunc(normal[k], b->velocity[k]);
                }
                speed = ((long long)normal_velocity_a * a->mass + (long long)opposing_normal_velocity_b * b->mass) /
                        (a->mass + b->mass);
                for (k = 0; k < 3; k++)
                    impulse[k] = fixed_mul_q12_trunc(normal[k], speed);
                if (speed < 0)
                    speed = -speed;
                speed = speed * 164 >> 12;
                a->impact += speed;
                b->impact += speed;
                a->flags |= 2;
                b->flags |= 2;
                for (k = 0;; k++) {
                    int v;
                    if (k >= 3) break;
                    v = impulse[k] + fixed_mul_q12_trunc(normal[k], 0);
                    a->velocity[k] -= v;
                    b->velocity[k] += v;
                }
                for (k = 0; k < 3; k++) {
                    delta[k] = fixed_mul_q16_low32_trunc(race_simulation_step_q16, fixed_mul_q12_trunc(remaining_step_fraction, impulse[k]));
                    delta[k] += fixed_mul_q12_trunc_shift(normal[k], 4096, 5);
                }
                for (k = 0;; k++) {
                    if (k < 3) {
                        CONTACT_SCRATCH->delta[0][k] = -delta[k];
                        CONTACT_SCRATCH->delta[1][k] = delta[k];
                    } else {
                        break;
                    }
                }
                CONTACT_SCRATCH->delta[0][3] = 0;
                CONTACT_SCRATCH->delta[1][3] = 0;
                hit1 = race_car_advance_and_test_wall_contact((unsigned int)a, (unsigned int)CONTACT_SCRATCH->delta[0], &da, 2);
                hit2 = race_car_advance_and_test_wall_contact((unsigned int)b, (unsigned int)CONTACT_SCRATCH->delta[1], &db, 2);
                if (hit1) {
                    if (!hit2) {
                        int scale = da;
                        for (k = 0; k < 3; k++)
                            b->position[k] += fixed_mul_q12_trunc(scale, delta[k]);
                    }
                } else if (hit2) {
                    int scale = db;
                    for (k = 0; k < 3; k++)
                        a->position[k] -= fixed_mul_q12_trunc(scale, delta[k]);
                }
            }
        } else {
            break;
        }
    }
}

/* Recomputes world-space bounding corners for cars flagged with active contact
 * and records updated corner geometry in the double-buffered collision table. */
void race_refresh_impacted_car_corners(struct RaceSimulationCarEntry *cars, int count)
{
    struct CarMotion {
        int front;
        int rear;
        short width;
        char reserved_before_flag_45e[1118 - 10];
        unsigned char flag_45e;
        char reserved_before_yaw[1608 - 1119];
        unsigned short yaw;
        char reserved_before_pos[1628 - 1610];
        int pos[3];
        char reserved_before_current[1715 - 1640];
        unsigned char current;
        int points[2][4][2];
        char reserved_before_mode_789[1929 - 1780];
        unsigned char mode_789;
        char reserved_after_mode_789[2836 - 1930];
    };
    struct CarEntry {
        char reserved_before_motion[44];
        struct CarMotion motion;
    };
    struct RaceCollisionCornerState {
        unsigned char code[2];
        int x[2];
        int z[2];
    };
    int i, j, corner_index, m;
    int pos[3];
    int diff[2];

    i = 0;
    while (1) {
        struct CarMotion *motion;
        int buffer_index;

        if (i >= count)
            break;
        motion = &((struct CarEntry *)cars)[i].motion;
        if (((unsigned char *)motion)[0x63d] & 2) {
            struct CarMotion *car_i;
            car_compute_world_corners((unsigned char *)motion);
            buffer_index = s_collision_corner_buffer_index;
            car_i = motion;
            if (car_i->flag_45e == 0 && car_i->mode_789 != 4) {
                int angle = car_i->yaw & 0xfff;
                int sin_val = gt_sin_tbl[angle];
                int cos_val = gt_cos_tbl[angle];
                int other_idx = 0;

                j = 0;
                while (1) {
                    if (j >= count)
                        break;
                    if (i != j) {
                        struct CarMotion *car_j = &((struct CarEntry *)cars)[j].motion;

                        if (car_j->flag_45e == 0 && car_j->mode_789 != 4) {
                            int dz;

                            for (m = 0; m < 3; m++)
                                pos[m] = car_i->pos[m];
                            dz = car_j->pos[2] - pos[2];
                            if (((-8192 - dz) ^ (8192 - dz)) <= 0) {
                                corner_index = 0;
                                while (1) {
                                    struct RaceCollisionCornerState *corner_state;

                                    if (corner_index >= 4)
                                        break;
                                    corner_state = &((struct RaceCollisionCornerState (*)[5][4])g_race_car_collision_cache)[i][other_idx][corner_index];
                                    for (m = 0; m < 2; m++)
                                        diff[m] = car_j->points[car_j->current][corner_index][m] - pos[m];
                                    if ((((-65536 - diff[1]) ^ (65535 - diff[1])) > 0) ||
                                        (((-65536 - diff[0]) ^ (65535 - diff[0])) > 0)) {
                                        corner_state->code[buffer_index] = 15;
                                    } else {
                                        long long sum_x, sum_z;
                                        int rx, rz;
                                        int half_width;
                                        int code;

                                        sum_x = (long long)cos_val * diff[0] + (long long)sin_val * diff[1];
                                        rx = corner_state->x[buffer_index] = ({
                                            if (sum_x < 0)
                                                sum_x += 4095;
                                            sum_x >> 12;
                                        });

                                        sum_z = (long long)(-sin_val) * diff[0] + (long long)cos_val * diff[1];
                                        if (sum_z < 0)
                                            sum_z += 4095;
                                        rz = sum_z >> 12;
                                        corner_state->z[buffer_index] = rz;

                                        half_width = car_i->width / 2;
                                        code = 0;
                                        if (rz > car_i->front)
                                            code |= 8;
                                        if (rz < -car_i->rear)
                                            code |= 4;
                                        if (rx < -half_width)
                                            code |= 2;
                                        if (rx > half_width)
                                            code |= 1;
                                        corner_state->code[buffer_index] = code;
                                    }
                                    corner_index++;
                                }
                            }
                        }
                        other_idx++;
                    }
                    j++;
                }
            }
        }
        i++;
    }
}

extern int fixed_sum_products_q12_trunc64_shift(int, int, int, int, int);
/* Solves pairwise planar penetration depths between non-ghost vehicles and
 * accumulates inverse-mass-weighted Q12 positional separation vectors. */
void race_compute_car_overlap_corrections(unsigned int cars, int count)
{
    struct CarMotion {
        int front, rear;
        short width;
        char reserved_before_flag_45e[1118 - 10];
        unsigned char flag_45e;
        char reserved_before_yaw[1608 - 1119];
        unsigned short yaw;
        char reserved_before_pos[1628 - 1610];
        int pos[3];
        char reserved_before_correction[1912 - 1640];
        int correction[2];
        char reserved_before_mode_789[1929 - 1920];
        unsigned char mode_789;
        char reserved_after_mode_789[2836 - 1930];
    };
    struct CarEntry {
        char reserved_before_motion[44];
        struct CarMotion motion;
    };
    int i, j, k, m, n, corner, l;
    int x[4], z[4], inside[4], normal[2];
    i = 0;
    while (1) {
        if (i >= count)
            break;
        {
            struct CarMotion *car = &((struct CarEntry *)cars)[i].motion;
            for (m = 1; m >= 0; m--)
                car->correction[m] = 0;
        }
        i++;
    }
    i = 0;
    while (1) {
        if (i >= count)
            break;
        {
            struct CarMotion *a = &((struct CarEntry *)cars)[i].motion;
            int front = a->front * 15 / 16;
            int rear = a->rear * 15 / 16;
            int reduced_half_width = a->width * 15 / 32;
            int other_slot = 0;
            if (!a->flag_45e && a->mode_789 != 4) {
                j = 0;
                while (1) {
                    struct CarMotion *b;
                    int side, has_inside_corner, dx, dz, other_car_lateral_offset, other_car_longitudinal_offset, rx, rz, depth, dir;
                    short s, c;
                    if (j >= count)
                        break;
                    if (i != j) {
                        b = &((struct CarEntry *)cars)[j].motion;
                        if (!b->flag_45e && b->mode_789 != 4) {
                            has_inside_corner = 0;
                            side = s_collision_corner_buffer_index;
                            corner = 0;
                            while (1) {
                                if (corner >= 4)
                                    break;
                                inside[corner] = 0;
                                if ((unsigned char)g_race_car_collision_cache[side + corner * 20 + other_slot * 80 + i * 400] !=
                                    15) {
                                    int *p =
                                        (int *)(g_race_car_collision_cache + (side * 4 + corner * 20 + other_slot * 80 + i * 400));
                                    int px = p[1];
                                    if (px < reduced_half_width && px > -reduced_half_width) {
                                        int pz = p[3];
                                        if (pz < front && pz > -rear) {
                                            x[corner] = px;
                                            z[corner] = pz;
                                            inside[corner] = has_inside_corner = 1;
                                        }
                                    }
                                }
                                corner++;
                            }
                            if (has_inside_corner) {
                                short *sin_table = gt_sin_tbl;
                                int angle;
                                angle = a->yaw & 4095;
                                s = sin_table[angle];
                                c = gt_cos_tbl[angle];
                                dx = b->pos[0] - a->pos[0];
                                dz = b->pos[1] - a->pos[1];
                                other_car_lateral_offset = fixed_sum_products_q12_trunc64_shift(c, dx, s, dz, 0);
                                other_car_longitudinal_offset = fixed_sum_products_q12_trunc64_shift(-s, dx, c, dz, 0);
                                rx = other_car_lateral_offset;
                                if (rx < 0)
                                    rx = -other_car_lateral_offset;
                                rx = (rx << 12) / reduced_half_width;
                                rz = other_car_longitudinal_offset >= 0 ? (other_car_longitudinal_offset << 12) / front : (-other_car_longitudinal_offset << 12) / rear;
                                depth = 0;
                                dir = -1;
                                if (rx > rz) {
                                    int *xp;
                                    k = 0;
                                    xp = x;
                                    while (1) {
                                        if (k >= 4)
                                            break;
                                        if (inside[k]) {
                                            int d;
                                            if (other_car_lateral_offset > 0)
                                                d = fixed_div_shift(reduced_half_width - *xp, reduced_half_width * 2, 0);
                                            else
                                                d = fixed_div_shift(reduced_half_width + *xp, reduced_half_width * 2, 0);
                                            if (d > depth) {
                                                depth = d;
                                                dir = other_car_lateral_offset > 0 ? 3 : 2;
                                            }
                                        }
                                        xp++;
                                        k++;
                                    }
                                } else {
                                    int *zp;
                                    l = 0;
                                    zp = z;
                                    while (1) {
                                        if (l >= 4)
                                            break;
                                        if (inside[l]) {
                                            int d;
                                            if (other_car_longitudinal_offset > 0)
                                                d = fixed_div_shift(front - *zp, front + rear, 0);
                                            else
                                                d = fixed_div_shift(rear + *zp, front + rear, 0);
                                            if (d > depth) {
                                                depth = d;
                                                dir = other_car_longitudinal_offset > 0 ? 0 : 1;
                                            }
                                        }
                                        zp++;
                                        l++;
                                    }
                                }
                                if (depth) {
                                    switch (dir) {
                                    case 0:
                                        normal[0] = -s;
                                        normal[1] = c;
                                        break;
                                    case 1:
                                        normal[0] = s;
                                        normal[1] = -c;
                                        break;
                                    case 3:
                                        normal[0] = c;
                                        normal[1] = s;
                                        break;
                                    case 2:
                                        normal[0] = -c;
                                        normal[1] = -s;
                                        break;
                                    }
                                    depth += 2048;
                                    if (depth > 4096)
                                        depth = 4096;
                                    depth = fixed_mul_q12_floor64(depth, 0x4c901);
                                    n = 0;
                                    while (1) {
                                        if (n >= 2)
                                            break;
                                        {
                                            int delta;
                                            delta = fixed_mul_q12_trunc(normal[n], depth);
                                            b->correction[n] += delta;
                                            a->correction[n] -= delta;
                                        }
                                        n++;
                                    }
                                }
                            }
                        }
                        other_slot++;
                    }
                    j++;
                }
            }
        }
        i++;
    }
}

/* Return class 1 for test mode 3, or class 2 for eligible split-screen mode 0 and event modes 2, 4 and 12. Otherwise return 0. */
unsigned int race_get_mode_rule_class(void)
{
    unsigned int result = 0;

    unsigned char mode;

    {
        struct RaceBlock *blocks = (struct RaceBlock *)&g_race_block_base;
        int i = 1;
        mode = blocks[i].race_type;
    }
    switch (mode) {
    case 3:
        result = 1;
        break;
    case 0:
        if (!(*(unsigned short *)(get_course_entry(*(unsigned char *)&g_race_course_id) + 2) & 4)) {
            struct RaceBlock *blocks = (struct RaceBlock *)&g_race_block_base;
            int i = 1;
            if (blocks[i].split_screen_rule == 1)
                result = 2;
        }
        break;
    case 2:
    case 4:
    case 12:
        if (!(*(unsigned short *)(get_course_entry(*(unsigned char *)&g_race_course_id) + 2) & 4)) {
            struct RaceBlock *blocks = (struct RaceBlock *)&g_race_block_base;
            int i = 1;
            if (blocks[i].mode_dispatch != 1 && blocks[i].event_rule == 1)
                result = 2;
        }
        break;
    }
    return result;
}

unsigned int car_get_mode_rule_class(void *motion)
{
    struct CarSimulationMotionView {
        char reserved_before_control_mode[0x45d];
        signed char control_mode;
        char reserved_before_driving_mode[0x786 - 0x45e];
        unsigned char driving_mode;
    } *m = motion;

    if (m->control_mode != 0)
        return 0;
    if (m->driving_mode != 0)
        return 0;
    return race_get_mode_rule_class();
}

int car_is_eligible_for_mode_3_or_6(void *motion)
{
    struct CarSimulationMotionView {
        char reserved_before_control_mode[0x45d];
        signed char control_mode;
        char reserved_before_driving_mode[0x786 - 0x45e];
        unsigned char driving_mode;
    } *m = motion;
    int result = 0;

    if (!m->control_mode && !m->driving_mode) {
        struct RaceBlock *blocks = (struct RaceBlock *)&g_race_block_base;
        int i = 1;
        unsigned char mode = blocks[i].race_type;

        if (mode == 3 || mode == 6) {
            if (!(*(unsigned short *)(get_course_entry(*(unsigned char *)&g_race_course_id) + 2) & 4))
                result = 1;
        }
    }
    return result;
}

/* Return nonzero unless the active race type is 3 or 6. */
int race_is_outside_modes_3_and_6(void)
{
    struct RaceBlock *blocks = (struct RaceBlock *)&g_race_block_base;
    int i = 1;
    unsigned char mode = blocks[i].race_type;

    if (mode == 6)
        return 0;
    return mode != 3;
}

extern int fixed_mul_q12_low32_trunc_shift(int a, int b, int shift);

void car_compute_world_corners(unsigned char *car)
{
    struct Corners {
        int front, rear;
        short width;
        unsigned char reserved_before_angle[1608 - 10];
        unsigned short angle;
        unsigned char reserved_before_x[1628 - 1610];
        int x, y;
        unsigned char reserved_before_index[1715 - 1636];
        unsigned char index;
        int points[2][4][2];
    } *state = (struct Corners *)car;
    int index = state->index;
    int angle = state->angle & 0xfff;
    int yaw_sin = gt_sin_tbl[angle];
    int yaw_cos = gt_cos_tbl[angle];
    int front_offset_x = -fixed_mul_q12_low32_trunc(state->front, yaw_sin);
    int front_offset_y = fixed_mul_q12_low32_trunc(state->front, yaw_cos);
    int rear_offset_x = -fixed_mul_q12_low32_trunc(state->rear, yaw_sin);
    int rear_offset_y = fixed_mul_q12_low32_trunc(state->rear, yaw_cos);
    int half_width_x = fixed_mul_q12_low32_trunc_shift(state->width, yaw_cos, 1);
    int half_width_y = fixed_mul_q12_low32_trunc_shift(state->width, yaw_sin, 1);

    state->points[index][0][0] = state->x - half_width_x + front_offset_x;
    state->points[index][0][1] = state->y - half_width_y + front_offset_y;
    state->points[index][1][0] = state->x + half_width_x + front_offset_x;
    state->points[index][1][1] = state->y + half_width_y + front_offset_y;
    state->points[index][2][0] = state->x - half_width_x - rear_offset_x;
    state->points[index][2][1] = state->y - half_width_y - rear_offset_y;
    state->points[index][3][0] = state->x + half_width_x - rear_offset_x;
    state->points[index][3][1] = state->y + half_width_y - rear_offset_y;
}

void car_copy_current_corners_to_previous(unsigned char *car)
{
    struct Corners {
        char reserved_before_current[0x6b3];
        unsigned char current;
        struct {
            int x, z;
        } points[2][4];
    } *state = (struct Corners *)car;
    int src = state->current;
    int previous_buffer = 1 - src;
    int corner_index;

    for (corner_index = 0; corner_index < 4; corner_index++) {
        state->points[previous_buffer][corner_index].x = state->points[src][corner_index].x;
        state->points[previous_buffer][corner_index].z = state->points[src][corner_index].z;
    }
}

int car_probe_corner_wall_hits(unsigned char *car, int *out_hit_time, int *out_hit_corner)
{
    struct RaceCarCollisionCorner { int x, z; };
    struct Car {
        char reserved_before_current[0x6b3];
        unsigned char current;
        struct RaceCarCollisionCorner corners[2][4];
    };
    unsigned i;
    int hit_corner_mask, corner_bit, first_hit_corner;
    short first_hit_time;
    int cur = ((struct Car *)car)->current;
    int prev = 1 - cur;
    i = 0;
    do {
        if (i < 4) {
            struct ContactScratch *scratch = CONTACT_SCRATCH;
            struct WallProbe *p = &scratch->probes[i];
            p->x0 = ((struct Car *)car)->corners[prev][i].x << 4;
            p->z0 = ((struct Car *)car)->corners[prev][i].z << 4;
            p->y0 = 0;
            p->x1 = ((struct Car *)car)->corners[cur][i].x << 4;
            p->z1 = ((struct Car *)car)->corners[cur][i].z << 4;
            p->y1 = 0;
            i++;
        } else
            break;
    } while (1);
    race_find_nearest_track_wall_hits(&g_race_context, *(int *)(0x600 + car), WALL_PROBES);
    hit_corner_mask = 0;
    first_hit_time = 4096;
    first_hit_corner = 0;
    corner_bit = 1;
    i = 0;
    do {
        if (i < 4) {
            short t = WALL_PROBES[i].hit.time;
            if (t != 4096) {
                hit_corner_mask |= corner_bit;
                if (t < first_hit_time) {
                    first_hit_corner = i;
                    first_hit_time = t;
                }
            }
            corner_bit <<= 1;
            i++;
        } else
            break;
    } while (1);
    *out_hit_corner = first_hit_corner;
    *out_hit_time = first_hit_time;
    if (!hit_corner_mask)
        return 0;
    else {
        *(short *)(car + 0x654) = WALL_PROBES[first_hit_corner].hit_normal_x;
        *(short *)(car + 0x656) = WALL_PROBES[first_hit_corner].hit_normal_z;
        return hit_corner_mask;
    }
}

#if GT2_HAS_RACE_TIME_SCALE
extern int g_race_scale_q12;
#define RACE_TIME_SCALE_Q12 g_race_scale_q12
#else
#define RACE_TIME_SCALE_Q12 4096
#endif

/* Convert race-option percentages and gap thresholds to fixed-point time scales, or disable gap adjustments. */
void race_configure_gap_time_scaling(int enable)
{
    if (enable) {
        unsigned char *setup = (unsigned char *)&g_race_options;
        int base_scale_percent = setup[20];

        g_race_leader_slowdown_start_gap = setup[24] << 16;
        g_race_leader_slowdown_full_gap = (setup[25] * 10) << 16;
        g_race_max_leader_slowdown_q12 = (setup[23] << 12) / 100;
        g_race_catchup_start_gap = setup[27] << 16;
        g_race_catchup_full_gap = (setup[28] * 10) << 16;
        g_race_max_catchup_boost_q12 = (setup[26] << 12) / 100;
        if (base_scale_percent == 0)
            base_scale_percent = 100;
        g_race_base_time_scale_q12 = (base_scale_percent * RACE_TIME_SCALE_Q12) / 100;
    } else {
        g_race_leader_slowdown_start_gap = 0;
        g_race_leader_slowdown_full_gap = 0;
        g_race_max_leader_slowdown_q12 = 0;
        g_race_catchup_start_gap = 0;
        g_race_catchup_full_gap = 0;
        g_race_max_catchup_boost_q12 = 0;
        g_race_base_time_scale_q12 = RACE_TIME_SCALE_Q12;
    }
}

static void car_set_pair_catchup_scale(struct CarStep *other, struct CarStep *car, int lap_gap, int distance_gap)
{
    int scale;
    if ((car->flags & 0x10) || lap_gap < 0)
        scale = 4096;
    else if (lap_gap > 0 || distance_gap >= g_race_catchup_full_gap)
        scale = g_race_max_catchup_boost_q12 + 4096;
    else if (distance_gap > g_race_catchup_start_gap) {
        int fraction = ((long long)(distance_gap - g_race_catchup_start_gap) << 12) / (g_race_catchup_full_gap - g_race_catchup_start_gap);
        scale = ((fraction * g_race_max_catchup_boost_q12) >> 12) + 4096;
    } else
        scale = 4096;
#if GT2_HAS_RACE_TIME_SCALE
    car->scale = (g_race_scale_q12 * scale) >> 12;
#else
    car->scale = scale;
#endif
}

/* Apply catch-up scaling to both cars using opposite signed lap and distance differences when boost is enabled. */
static void race_apply_pair_catchup_scales(struct CarStep *car0, struct CarStep *car1)
{
    int lap_diff, distance_diff;

    if (g_race_max_catchup_boost_q12 == 0)
        return;
    get_car_progress_difference(car0, car1, &lap_diff, &distance_diff);
    car_set_pair_catchup_scale(car0, car1, lap_diff, distance_diff);
    car_set_pair_catchup_scale(car1, car0, -lap_diff, -distance_diff);
}

static void car_set_trailing_time_scale(struct CarStep *car, int lap_gap, int distance_gap)
{
    int scale;
    if (car->flags & 0x10)
        scale = 4096;
    else if (lap_gap > 0 || distance_gap >= g_race_catchup_full_gap)
        scale = g_race_max_catchup_boost_q12 + 4096;
    else if (distance_gap > g_race_catchup_start_gap) {
        int fraction = ((long long)(distance_gap - g_race_catchup_start_gap) << 12) / (g_race_catchup_full_gap - g_race_catchup_start_gap);
        scale = ((fraction * g_race_max_catchup_boost_q12) >> 12) + 4096;
    } else
        scale = 4096;
    car->scale = scale;
}

static void car_set_leading_time_scale(struct CarStep *car, int lap_lead, int distance_lead)
{
    int scale;
    if (lap_lead > 0 || distance_lead >= g_race_leader_slowdown_full_gap)
        scale = 4096 - g_race_max_leader_slowdown_q12;
    else if (distance_lead > g_race_leader_slowdown_start_gap) {
        int fraction = ((long long)(distance_lead - g_race_leader_slowdown_start_gap) << 12) / (g_race_leader_slowdown_full_gap - g_race_leader_slowdown_start_gap);
        scale = 4096 - ((fraction * g_race_max_leader_slowdown_q12) >> 12);
    } else
        scale = 4096;
    car->scale = scale;
}

static void car_adjust_time_scale_for_gap(struct CarStep *neighbour, struct CarStep *car)
{
    int lap_diff, distance_diff;
    int trailing;

    if (car->finished)
        return;

    get_car_progress_difference(neighbour, car, &lap_diff, &distance_diff);
    if (lap_diff > 0)
        trailing = 1;
    else if (lap_diff < 0)
        trailing = 0;
    else
        trailing = distance_diff > 0;
    if (trailing) {
        if (g_race_max_catchup_boost_q12 == 0) {
            car->scale = g_race_base_time_scale_q12;
            return;
        }
        car_set_trailing_time_scale(car, lap_diff, distance_diff);
    } else {
        if (g_race_max_leader_slowdown_q12 == 0) {
            car->scale = g_race_base_time_scale_q12;
            return;
        }
        car_set_leading_time_scale(car, -lap_diff, -distance_diff);
    }
    car->scale = (g_race_base_time_scale_q12 * car->scale) >> 12;
}

void car_update_time_step(struct CarStep *car)
{
    int scale = car->scale;
    if (scale == 4096) {
        car->step = race_simulation_step_q16;
        car->inverse_step = race_simulation_fps << 12;
    } else {
        car->step = (race_simulation_step_q16 * scale) >> 12;
        car->inverse_step = (race_simulation_fps << 24) / car->scale;
    }
}
int g_race_max_leader_slowdown_q12 = 409;
int g_race_leader_slowdown_start_gap = 655360;
int g_race_leader_slowdown_full_gap = 3276800;
int g_race_max_catchup_boost_q12 = 409;
int g_race_catchup_start_gap = 3276800;
int g_race_catchup_full_gap = 6553600;
int g_race_base_time_scale_q12 = 4096;
