#include "car_update_time_step_internal.h"

static void car_finish_test_failed(struct RaceCarMotion *car)
{
    car->test_status = CAR_TEST_STATUS_FAILED;
    race_set_car_driving_mode(car, CAR_DRIVING_MODE_STRAIGHT_STOP);
    car->finished = RACE_CAR_FINISHED_FAILED;
    race_hook_timing_event(car->data.car_index, g_race_timing_mode, car->test_result_code,
                  car->test_finish_time, car->peak_speed);
}

static void car_finish_test_success(struct RaceCarMotion *car)
{
    car->test_status = CAR_TEST_STATUS_PASSED;
    if (g_race_timing_mode == RACE_TIMING_MODE_LAP_TEST)
        race_set_car_driving_mode(car, CAR_DRIVING_MODE_GUIDED_STOP);
    else
        race_set_car_driving_mode(car, CAR_DRIVING_MODE_GUIDED_STOP);
    car->finished = RACE_CAR_FINISHED_FAILED;
    race_hook_timing_event(car->data.car_index, g_race_timing_mode, car->test_result_code,
                  car->test_finish_time, car->peak_speed);
}

/* Finish a sector-based test at its final sector; otherwise report the lap-relative sector split through the race hook. */
void car_record_sector_time(struct RaceCarMotion *car, unsigned int index, int lap,
                  unsigned int sector, unsigned int time)
{
    if (g_race_timing_mode == RACE_TIMING_MODE_SECTOR_TEST) {
        int block = 1;
        if (sector == (unsigned int)((struct RaceContext *)&g_race_context)[block].payload.checkpoints[0] - 1) {
            car->test_result_code = CAR_TEST_RESULT_PASS;
            car->test_finish_time = time;
            car_finish_test_success(car);
            return;
        }
    }
    {
        int block = 1;
        unsigned int count = ((struct RaceContext *)&g_race_context)[block].payload.checkpoints[0];
        int timing_index = (lap - 1) * (count + 1) + sector;
        race_hook_split_time(index, timing_index, time, car->penalty_flags);
    }
}

/* Finish a lap-based test at the configured lap count or report the lap boundary in the split-time sequence. */
void car_record_lap_time(struct RaceCarMotion *car, unsigned int index, int lap,
                  unsigned int time, unsigned int elapsed, unsigned short lap_count)
{
    struct RaceOptions *setup = (struct RaceOptions *)&g_race_options;

    if (setup->mode == RACE_OPTIONS_TEST_LAP_COUNT && setup->lap_count == lap) {
        car->test_result_code = CAR_TEST_RESULT_PASS;
        car->test_finish_time = time;
        car_finish_test_success(car);
    } else {
        int block = 1;
        unsigned int count = ((struct RaceContext *)&g_race_context)[block].payload.checkpoints[0];
        int timing_index = lap * (count + 1) - 1;
        race_hook_split_time(index, timing_index, time, car->penalty_flags);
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

static int car_count_wheels_on_invalid_surface(const struct RaceCarMotion *car)
{
    int wheel_index = 0;
    int invalid_wheel_count = 0;
    for (; is_wheel_index(wheel_index); ++wheel_index) {
        if (car->wheels[wheel_index].surface_type >= 2)
            invalid_wheel_count++;
    }
    return invalid_wheel_count;
}

/* Compute the minimum and maximum track distances of the four wheels, wrapping positions near the finish line into negative distances. */
static void car_get_wheel_course_position_range(struct RaceCarMotion *car, int *out_min, int *out_max)
{
    int block = 1;
    int min_pos = 0x7fffffff;
    int max_pos = -0x7fffffff;
    int length = *((struct RaceContext *)&g_race_context)[block].payload.course_length;
    int wrap_threshold = (length / 8) * 7;
    int wheel_index = 0;

    for (; is_wheel_index(wheel_index); ++wheel_index) {
        int pos[3];
        int course_pos;

        pos[0] = (car->body_pose.pos[0] + car->wheels[wheel_index].offset_x) << 4;
        pos[1] = (car->body_pose.pos[2] + car->wheels[wheel_index].offset_y) << 4;
        pos[2] = (car->body_pose.pos[1] + car->wheels[wheel_index].offset_z) << 4;
        course_pos = race_interpolate_distance_along_track((RaceState *)&g_race_context, car->sector, (Vec3i *)pos);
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

static void car_check_test_failure_and_stop_zone(struct RaceCarMotion *car)
{
    struct RaceOptions *setup;
    int min_pos, max_pos;
    int speed;

    if (car->test_status == CAR_TEST_STATUS_FAILED)
        return;
    if (car->test_status == CAR_TEST_STATUS_PASSED)
        return;

    if (car->penalty_flags & CAR_PENALTY_OFF_COURSE) {
        car->test_result_code = CAR_TEST_RESULT_OFF_COURSE;
        car_finish_test_failed(car);
        return;
    }
    if (car->penalty_flags & CAR_PENALTY_HARD_IMPACT) {
        car->test_result_code = CAR_TEST_RESULT_IMPACT;
        car_finish_test_failed(car);
        return;
    }

    setup = (struct RaceOptions *)&g_race_options;
    if (setup->mode != RACE_OPTIONS_TEST_STOP_ZONE)
        return;

    car_get_wheel_course_position_range(car, &min_pos, &max_pos);
    if (max_pos > ((setup->target * 10 + setup->length) << 16)) {
        car->test_result_code = CAR_TEST_RESULT_OVERSHOT;
        car_finish_test_failed(car);
        return;
    }
    if (min_pos < ((setup->target * 10) << 16))
        return;

    speed = race_compute_speed_from_velocity(car->velocity[0], car->velocity[1], car->velocity[2]);
    if (speed >= GT2_SPEED_TIME_LIMIT)
        return;

    if (car_count_wheels_on_invalid_surface(car)) {
        car->test_result_code = CAR_TEST_RESULT_OFF_COURSE;
        car_finish_test_failed(car);
        return;
    }

    {
        unsigned char *base = g_race_block_base;
        int offset = RACE_SETUP_OFFSET;
        struct RaceBlock *block = (struct RaceBlock *)(base + offset);
        int speed_time_adjustment;
        unsigned int time;

        if (block->frame_interval == 1)
            speed_time_adjustment = speed * GT2_LAP_TIME_SCALE_HALF / GT2_SPEED_TIME_LIMIT;
        else
            speed_time_adjustment = speed * GT2_LAP_TIME_SCALE_NUM / GT2_SPEED_TIME_LIMIT;

        time = g_race_elapsed_time + speed_time_adjustment;
        car->test_result_code = CAR_TEST_RESULT_PASS;
        car->test_finish_time = time / 3 - car->lap_start_time;
        car_finish_test_success(car);
    }
}

struct RecordTimeRow {
    unsigned char times[1][2];
};

static __inline__ int decode_packed_record_time(unsigned char *packed_time)
{
    unsigned char minutes, seconds;

    minutes = packed_time[0] / 100;
    seconds = packed_time[0] - minutes * 100;
    return minutes * 60000 + seconds * 1000 + packed_time[1] * 10;
}

/* Decode an indexed two-byte record time into milliseconds; the second byte counts hundredths. */
int race_decode_record_time_ms(unsigned char *record, int index)
{
    record += 38;
    return decode_packed_record_time(index[((struct RecordTimeRow *)record)->times]);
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

static void car_update_aerodynamic_forces(struct RaceCarMotion *car)
{
    struct RaceCarMotion *state = car;
    struct RaceCarMotion *dst;
    struct RaceCarData *src;
    int speed = car->longitudinal_velocity;
    int aero_scale, drag_force, base, axle_index;
    short *level = &car->slipstream_level;
    int rate;
    if (speed < 0)
        speed = -speed;
    speed >>= 5;
    aero_scale = speed * speed >> 12;
    rate = car->slipstream_rate;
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
    aero_scale = (base + (((4096 - base) * (4096 - state->slipstream_level)) >> 12)) * aero_scale >> 12;
    drag_force = car->data.aero_drag_area * aero_scale >> 12;
    if (state->longitudinal_velocity >= 0)
        drag_force = -drag_force;
    state->aero_drag_force = drag_force;
    axle_index = 0;
    dst = state;
    src = &car->data;
    for (; is_axle_index(axle_index); ++axle_index) {
        dst->aero_downforce[0] = src->aero_downforce_area[0] * aero_scale >> 12;
        dst = (struct RaceCarMotion *)((int *)dst + 1);
        src = (struct RaceCarData *)((int *)src + 1);
    }
}

/* Adjust axle limits for yaw deficit and apply lateral-slip correction to a front wheel before scaling each active wheel amount. */
static void car_adjust_wheel_limits(struct RaceCarMotion *car, int rate, int threshold)
{
    struct RaceCarData *p = &car->data;
    int limits[4];
    int percent = race_wheel_limit_percent[0];
    unsigned i;
    int v, j;

    limits[0] = limits[1] = p->tire[0].peak_slip_pos;
    limits[2] = limits[3] = p->tire[1].peak_slip_pos;
    if (percent) {
        v = DRIVE_SCRATCH->cars[p->car_index].yaw_deficit;
        if (v) {
            v = 4096 - v * percent / 100;
            if (v < 0)
                v = 0;
            if (car->yaw_velocity > 0) {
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
        int delta = DRIVE_SCRATCH->cars[car->data.car_index].lateral_slip;
        delta -= threshold;
        if (delta > 0) {
            struct RaceCarWheel *w;
            int amount;
            if (car->yaw_velocity > 0)
                w = &car->wheels[1];
            else
                w = &car->wheels[0];
            delta = rate * delta >> 9;
            amount = w->brake_input + delta;
            if (amount > 4096)
                amount = 4096;
            w->brake_input = amount;
        }
    }
    for (i = 0; ; i++) {
        if (i >= 4) return;
        {
            struct RaceCarWheel *w = &car->wheels[i];
            int b, a = p->axle_setting_q12[i >> 1];
            a = w->speed_factor * a >> 12;
            b = w->grip * p->wheel_mass_ratio[i >> 1] >> 12;
            if (w->brake_input) {
                v = b * (4096 - ((w->slip_ratio - limits[i]) * a >> 12)) >> 12;
                if (v < 0)
                    v = 0;
                else if (v > 4096)
                    v = 4096;
                v = v * w->brake_input >> 12;
                if (!v)
                    v = 1;
                w->brake_input = v;
            }
        }
    }
}

/* Reduce pedal demand according to the lowest loaded driven-wheel slip and its axle threshold, clamping the Q12 demand multiplier to unity. */
static void car_apply_traction_control(struct RaceCarMotion *car, int gain, int slip_scale, int grip_bias)
{
    unsigned char *drivetrain_type;
    int min_slip;
    int threshold;
    int axle;
    int side;
    int demand_scale;

    if (car->drive_active != CAR_DRIVE_STATE_ENGAGED)
        return;
    drivetrain_type = &car->data.gears.drivetrain_type;
    if (car->engine_power <= 0)
        return;
    if (car->throttle_demand == 0)
        return;

    min_slip = 4096;
    threshold = 4096;

    for (axle = 0; is_axle_index(axle); ++axle) {
        int wheel_base;
        switch (*drivetrain_type) {
        case CAR_DRIVE_RWD:
        case CAR_DRIVE_AWD_REAR_VARIABLE:
            if (axle == 0)
                continue;
            break;
        case CAR_DRIVE_FWD:
            if (axle == 1)
                continue;
            break;
        }
        wheel_base = axle * 2;
        for (side = 0; is_wheel_side(side); ++side) {
            int wheel = wheel_base + side;
            int contact = car->wheels[wheel].contact_load;
            int slip = car->wheels[wheel].slip_ratio;
            if (contact != 0 && slip < min_slip) {
                min_slip = slip;
                threshold = car->data.tire[axle].peak_slip_neg;
            }
        }
    }

    threshold = threshold * slip_scale >> 12;
    demand_scale = fixed_mul_q12_low32_trunc(min_slip - threshold, gain * (4096 - grip_bias) >> 12) + 4096;
    if (demand_scale < 0)
        demand_scale = 0;
    else if (demand_scale > 4096)
        demand_scale = 4096;
    car->throttle_demand = demand_scale * car->throttle_demand >> 12;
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

/* Convert digital or analog steering to signed percent and clear the full-throttle latch when pedal input falls below full demand. */
static void car_update_steering_input_state(struct RaceCarMotion *car, struct RaceCarInputSample *input)
{
    signed char *steer = &car->steering_percent;

    if (!(input->flags & CAR_INPUT_ANALOG_STEER)) {
        if (input->steer == 0)
            *steer = 0;
        else if (input->steer > 0)
            *steer = 100;
        else
            *steer = -100;
    } else {
        *steer = input->steer * 25 >> 10;
    }

    if (!(input->flags & CAR_INPUT_ANALOG_THROTTLE)) {
        if (input->throttle == 0)
            car->full_throttle_latch = 0;
    } else {
        if (input->throttle != 4096)
            car->full_throttle_latch = 0;
    }
}

static int race_get_car_playback_status(void);

/* Advance per-car countdown/impact timers, aerodynamics, engine curves, tire grip, and player/AI controls. */
static void race_update_car_control_inputs(struct RaceSimulationCarEntry *cars, int count)
{
    int i, n, flag = g_race_start_countdown_frames != 0;
    int input[4];
    unsigned int offset;
    struct DriveScratch *control;

    i = 0;
    while (1) {
        struct RaceCarMotion *m;
        if (i >= count) break;
        m = &cars[i].motion;
        m->countdown_active = flag;
        if (race_is_recorded_car_enabled() && m->data.car_role == CAR_SLOT_RECORDED)
            m->countdown_active |= race_get_car_playback_status();
        if (m->impact_timer)
            m->impact_timer--;
        if (m->ai_delay)
            m->ai_delay--;
        if (m->notice_timer && m->notice_timer != 255)
            m->notice_timer--;
        car_update_time_step(m);
        i++;
    }
    i = 0;
    while (1) {
        struct RaceCarMotion *m;
        if (i >= count) break;
        m = &cars[i].motion;
        DRIVE_SCRATCH->dt = m->time_step_q16;
        car_update_aerodynamic_forces(m);
        i++;
    }
    i = 0;
    while (1) {
        struct RaceCarMotion *m;
        if (i >= count) break;
        m = &cars[i].motion;
        m->engine_power = eval_engine_curve_clamped(&m->data.engine, m->engine_speed);
        m->engine_torque = fixed_mul_q12_floor64(m->data.engine.engine_brake_slope, m->engine_speed);
        i++;
    }
    race_update_tire_wear_and_grip(cars, count);
    race_update_wheel_slip_angles_and_weights(cars, count);
    i = 0;
    control = DRIVE_SCRATCH;
    offset = 868;
    while (1) {
        struct RaceCarMotion *m;
        if (i >= count) break;
        race_read_car_input_by_mode(input, &cars[i]);
        m = &cars[i].motion;
        control->dt = m->time_step_q16;
        m->full_throttle_latch = 1;
        switch (m->data.control_mode) {
        case CAR_CONTROL_PLAYER:
            car_update_steering_input_state(m, (struct RaceCarInputSample *)input);
            if (!m->driving_mode || m->ai_delay) {
                unsigned int j;
                car_process_control_input(m, input, (unsigned char *)(offset + (unsigned int)control), i);
                m->throttle_demand = m->throttle_input;
                for (j = 0; j < 4; j++)
                    m->wheels[j].brake_input = m->brake_input;
            } else {
                race_update_ai_driver_controls(m, (int)input, i);
            }
            break;
        case CAR_CONTROL_AI:
            race_update_ai_driver_controls(m, 0, i);
            break;
        }
        offset += 4;
        i++;
    }
    i = 0;
    while (1) {
        struct RaceCarMotion *m;
        int angle, k;
        unsigned int j;
        struct RaceCarData *setup;
        if (i >= count) break;
        m = &cars[i].motion;
        setup = &m->data;
        angle = m->steer_angle;
        if (angle >= 0) {
            m->wheels[0].steer_angle = angle * setup->inner_steer_scale >> 12;
            m->wheels[1].steer_angle = angle * setup->outer_steer_scale >> 12;
        } else {
            angle = -angle;
            m->wheels[0].steer_angle = -(angle * setup->outer_steer_scale >> 12);
            m->wheels[1].steer_angle = -(angle * setup->inner_steer_scale >> 12);
        }
        m->wheels[2].steer_angle = 0;
        m->wheels[3].steer_angle = 0;
        k = 0;
        while (1) {
            unsigned short toe;
            if (k >= 2) break;
            toe = setup->toe[k];
            m->wheels[k * 2].steer_angle -= toe;
            m->wheels[k * 2 + 1].steer_angle += toe;
            k++;
        }
        if (car_get_mode_rule_class(m) == RACE_RULE_CLASS_EVENT_PENALTY) {
            m->wheels[0].steer_angle -= m->wheels[0].toe_correction;
            m->wheels[1].steer_angle += m->wheels[1].toe_correction;
            m->wheels[2].steer_angle += m->wheels[2].toe_correction;
            m->wheels[3].steer_angle -= m->wheels[3].toe_correction;
        }
        j = 0;
        while (1) {
            struct ScratchWheelView *out;
            if (j >= 4) break;
            out = (struct ScratchWheelView *)(PSX_SCRATCH(unsigned char) +
                    (i * sizeof(struct DriveScratchCar) + j * sizeof(struct DriveSlip)));
            out->wheel.z = gt_cos_tbl[m->wheels[j].steer_angle & 4095];
            out->wheel.x = gt_sin_tbl[m->wheels[j].steer_angle & 4095];
            j++;
        }
        i++;
    }
    race_update_longitudinal_slip_ratios(cars, count);
    control = DRIVE_SCRATCH;
    for (n = 0; ; n++) {
        struct RaceCarMotion *m;
        int angle, rotation, limit, value, steer, speed;
        if (n >= count) break;
        m = &cars[n].motion;
        control->cars[n].yaw_deficit = 0;
        control->cars[n].lateral_slip = 0;
        if (m->longitudinal_velocity <= 0)
            continue;
        steer = m->steer_angle;
        rotation = m->yaw_velocity;
        if (steer * rotation >= 0) {
            if (steer < 0) {
                steer = -steer;
                rotation = -rotation;
            }
            speed = fixed_mul_q12_floor64(m->longitudinal_velocity, gt_sin_tbl[steer & 4095]);
            limit = ((long long)speed << 12) / (m->data.wheelbase * 25736 >> 12);
            if (limit && rotation < (limit << 7))
                control->cars[n].yaw_deficit = 4096 - ((long long)rotation << 12) / (limit << 7);
        }
        angle = rotation_atan2_i32(-m->lateral_velocity, m->longitudinal_velocity);
        if (!angle)
            continue;
        if (angle > 0) {
            if (m->yaw_velocity > 0)
                continue;
        } else {
            if (m->yaw_velocity < 0)
                continue;
            angle = -angle;
        }
        if (m->longitudinal_velocity < 0)
            continue;
        race_compute_planar_magnitude(m->longitudinal_velocity, m->lateral_velocity);
        value = fixed_mul_q12_floor64_shift(angle, m->longitudinal_velocity, 2);
        if (value >= 0) {
            if (value > 4096)
                value = 4096;
            control->cars[n].lateral_slip = value;
        }
    }
    i = 0;
    while (1) {
        struct RaceCarMotion *m;
        struct RaceSlipParam *p;
        struct RaceCarData *settings;
        int scale, bias;
        if (i >= count) break;
        m = &cars[i].motion;
        switch (m->data.control_mode) {
        case CAR_CONTROL_PLAYER:
            if (!m->driving_mode || m->ai_delay) {
                settings = &m->data;
                if (settings->traction_scale) {
                    scale = compute_threshold_falloff_q12(m->lateral_load, settings->traction_scale, 1024);
                    if (!m->gear)
                        bias = 0;
                    else
                        bias = m->countersteer * settings->traction_bias >> 12;
                    car_apply_traction_control(m, settings->traction_gain, scale, bias);
                }
                car_adjust_wheel_limits(m, settings->wheel_limit_rate, settings->wheel_limit_threshold);
                break;
            }
        case CAR_CONTROL_AI:
            p = &g_race_tire_slip_params[m->data.grip_group];
            scale = compute_threshold_falloff_q12(m->lateral_load, p->traction_scale, p->traction_threshold);
            car_apply_traction_control(m, p->traction_gain, scale, 0);
            car_adjust_wheel_limits(m, p->limit_rate, p->limit_threshold);
            break;
        }
        i++;
    }
    race_update_drivetrains_and_tire_forces(cars, count);
    car_prepare_weighted_motion_factors(cars, count);
}

void car_update_ground_pose_from_wheels(struct RaceCarMotion *car)
{
    int left_ground_height, right_ground_height;

    left_ground_height = car->wheels[0].ground_y + fixed_mul_q12_low32_trunc(car->wheels[2].ground_y - car->wheels[0].ground_y, car->data.rear_weight_q12);
    right_ground_height = car->wheels[1].ground_y + fixed_mul_q12_low32_trunc(car->wheels[3].ground_y - car->wheels[1].ground_y, car->data.rear_weight_q12);
    car->ground_pose.pos[0] = car->body_pose.pos[0];
    car->ground_pose.pos[1] = car->body_pose.pos[1];
    car->ground_pose.pos[2] = (left_ground_height + right_ground_height) / 2;
    car->ground_pitch = rotation_atan2_i32(
        (car->wheels[0].ground_y + car->wheels[1].ground_y -
         (car->wheels[2].ground_y + car->wheels[3].ground_y)) / 2, car->data.wheelbase);
    car->ground_roll = rotation_atan2_i32(left_ground_height - right_ground_height, car->data.weighted_track);
    build_orientation_axes_q12(car->ground_pose.axes[0], car->ground_pose.axes[1], car->ground_pose.axes[2],
                  car->ground_pitch, car->ground_roll, car->yaw);
}

/* Update suspension and feedback, integrate damped heading and tilt, then refresh wheel offsets, body axes, ground pose and axle speeds. */
static void race_update_car_motion_and_orientation(struct RaceSimulationCarEntry *cars, int count)
{
    int i, j;
    if (!g_race_start_countdown_frames)
        update_car_suspensions(cars, count);
    i = 0;
    while (1) {
        struct RaceCarMotion *m;
        if (i >= count)
            break;
        m = &cars[i].motion;
        DRIVE_SCRATCH->dt = m->time_step_q16;
        race_update_car_feedback(m);
        i++;
    }
    /* Retail quirk: Loop 1 writes each car's time-dilated step to scratchpad
     * 0x1F800000, leaving the last car's step active for every car in Loop 2. */
    i = 0;
    while (1) {
        struct RaceCarMotion *m;
        int target_heading, mode, spring, damping, accel, delta;
        if (i >= count)
            break;
        m = &cars[i].motion;
        target_heading = m->yaw;
        {
            unsigned char *base = g_race_block_base;
            mode = base[176];
        }
        spring = race_heading_spring_q12_by_mode[mode];
        damping = race_heading_damping_q12_by_mode[mode];
        if (mode == 1 && race_compute_planar_magnitude(m->velocity[0], m->velocity[1]) >= 2276)
            target_heading = rotation_atan2_i32(-m->velocity[0], m->velocity[1]);
        accel = (angle_delta(target_heading, m->smoothed_yaw) * spring + m->yaw_rate * -damping) / 4096;
        delta = fixed_mul_q16_low32_trunc(DRIVE_SCRATCH->dt, (m->previous_yaw_accel + accel) / 2);
        m->yaw_rate += delta;
        m->previous_yaw_accel = accel;
        m->smoothed_yaw += fixed_mul_q16_low32_trunc(m->yaw_rate, DRIVE_SCRATCH->dt);
        m->smoothed_yaw = angle_wrap_signed(m->smoothed_yaw);
        m->yaw_error = angle_delta(m->yaw, m->smoothed_yaw);
        accel = fixed_mul_q12_low32_trunc(angle_delta(m->pitch, m->smoothed_pitch), 0x14000)
                - fixed_mul_q12_low32_trunc(m->pitch_rate, 0xa000);
        delta = fixed_mul_q16_low32_trunc(accel, DRIVE_SCRATCH->dt);
        m->pitch_rate += delta;
        m->smoothed_pitch += fixed_mul_q16_low32_trunc(m->pitch_rate, DRIVE_SCRATCH->dt);
        m->smoothed_pitch = angle_wrap_signed(m->smoothed_pitch);
        m->pitch_error = angle_delta(m->pitch, m->smoothed_pitch);
        i++;
    }
    i = 0;
    while (1) {
        if (i >= count)
            break;
        race_compute_wheel_offsets(&cars[i].motion);
        i++;
    }
    i = 0;
    while (1) {
        struct RaceCarMotion *m;
        if (i >= count)
            break;
        m = &cars[i].motion;
        build_orientation_axes_q12(m->body_pose.axes[0], m->body_pose.axes[1], m->body_pose.axes[2], m->pitch, m->roll, m->yaw);
        i++;
    }
    j = 0;
    while (1) {
        if (j >= count)
            break;
        car_update_ground_pose_from_wheels(&cars[j].motion);
        j++;
    }
    car_update_wheel_spin_and_axle_speeds(cars, count);
}

static void race_interpolate_recorded_car_pose(unsigned int);
static void race_advance_motion_snapshot(unsigned int);
static void car_adjust_time_scale_for_gap(struct RaceCarMotion *, struct RaceCarMotion *);
static void race_apply_pair_catchup_scales(struct RaceCarMotion *, struct RaceCarMotion *);

/* Return the race type from the active race block. */
static inline int race_current_mode(void)
{
    unsigned char *base = g_race_block_base;
    int offset = sizeof(struct RaceBlock);
    struct RaceBlock *block = (struct RaceBlock *)(base + offset);
    return block->race_type;
}

/* Advance vehicle physics, progress and render poses by one tick. Mode 0 uses pair catch-up; modes 2, 4 and 12 use gap-based scaling. */
void race_simulation_step(void)
{
    struct RaceContext *ctx = (struct RaceContext *)&g_race_context;
    struct RaceContextPayload *entries = &ctx->payload;
    struct RaceSimulationCarEntry *cars = entries->cars;
    int count = entries->car_count;
    int i;
    race_update_car_control_inputs(cars, count);
    if (!entries->paused)
        race_update_car_collisions(cars, count);
    race_prepare_wheel_surface_queries(cars, count);
    race_query_wheel_surfaces(cars, count);
    race_apply_wheel_surface_results(cars, count);
    race_update_car_motion_and_orientation(cars, count);
    race_update_car_progress_and_sector_gaps(cars, count);
    race_advance_elapsed_time();
    if (race_current_mode() == RACE_TYPE_LICENSE_TEST) {
        for (i = 0; is_car_index(i, count); i++)
            car_check_test_failure_and_stop_zone(&cars[i].motion);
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
    case RACE_TYPE_EVENT_RACE:
    case RACE_TYPE_ARCADE_RACE:
    case RACE_TYPE_DEMO:
        if (!g_race_use_adjacent_rank_catchup) {
            for (i = 1; i < count; i++)
                car_adjust_time_scale_for_gap(&cars[0].motion, &cars[i].motion);
        } else {
            for (i = 0; i < (signed char)cars[0].motion.position - 1; i++)
                car_adjust_time_scale_for_gap(&cars[g_race_car_rank_order[i + 1]].motion, &cars[g_race_car_rank_order[i]].motion);
            for (i = (signed char)cars[0].motion.position; i < count; i++)
                car_adjust_time_scale_for_gap(&cars[g_race_car_rank_order[i - 1]].motion, &cars[g_race_car_rank_order[i]].motion);
        }
        break;
    case RACE_TYPE_SPLIT_SCREEN:
        race_apply_pair_catchup_scales(&cars[0].motion, &cars[1].motion);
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

/* Restore an enabled, nonempty motion record while retaining the destination car's slot and index. Return zero on rejection. */
unsigned int race_try_load_recorded_car(struct RaceCarMotion *car)
{
    struct RaceCarRecordSlot *state = (struct RaceCarRecordSlot *)race_get_session_state();
    struct RaceCarPlaybackData *data = (struct RaceCarPlaybackData *)race_get_session_timing_data();
    unsigned char role, index;

    state->mode = CAR_PLAYBACK_LOADING;
    race_rewind_recorded_car_input();
    if (!race_sum_car_record_bytes((unsigned char *)&data->motion_record))
        state->status = CAR_PLAYBACK_STATE_EMPTY;
    if (!state->status)
        return 0;

    memset(&state->record, 0, sizeof(state->record));
    state->status = CAR_PLAYBACK_STATE_READY;
    role = car->data.car_role;
    index = car->data.car_index;
    race_restore_car_motion_record(car, &data->motion_record);
    car->data.car_role = role;
    car->data.car_index = index;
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
static void race_capture_motion_snapshot(struct RaceMotionSnapshot *dst, struct RaceCarMotion *src)
{
    int i;

    dst->body_pose = src->body_pose;
    dst->ground_pose = src->ground_pose;
    dst->track_dist = src->track_dist;
    for (i = 0; i < 3; i++)
        dst->angles[i] = (&src->pitch)[i];
    dst->ground_pitch = src->ground_pitch;
    dst->ground_roll = src->ground_roll;
}

/* Restore both transform blocks and their associated motion value from a recorded snapshot. */
static void race_restore_snapshot_transforms(struct RaceCarMotion *dst, struct RaceMotionSnapshot *src)
{
    dst->body_pose = src->body_pose;
    dst->ground_pose = src->ground_pose;
    dst->track_dist = src->track_dist;
}

/* Blend two course distances with Q12 weights, taking the shorter path across the lap boundary. */
static int race_blend_course_positions(short weight1, int pos1, short weight2, int pos2)
{
    int block = 1;
    int length = *((struct RaceContext *)&g_race_context)[block].payload.course_length;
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

/* Capture the next motion sample and blend the recorded car's position, body and ground orientation, and course distance using the playback weight. */
static void race_interpolate_recorded_car_pose(unsigned int index)
{
    struct RaceContext *race = (struct RaceContext *)&g_race_context;
    struct RaceSimulationCarEntry *entries = race->payload.cars;
    struct RaceSnapshotPair *pair = (struct RaceSnapshotPair *)race_get_timing_record_pair();
    struct RaceCarMotion *car = &entries[index].motion;
    struct RaceMotionSnapshot *next_sample = &pair->samples[1 - pair->active];
    struct RaceMotionSnapshot *current_sample = &pair->samples[pair->active];
    short current_weight, next_weight;
    int i, pitch, roll, yaw;

    race_capture_motion_snapshot(next_sample, car);
    current_weight = 4096 - pair->weight;
    next_weight = pair->weight;
    for (i = 0; i < 3; i++)
        car->body_pose.pos[i] = fixed_mul_q12_trunc(current_weight, current_sample->body_pose.pos[i]) + fixed_mul_q12_trunc(next_weight, next_sample->body_pose.pos[i]);
    pitch = race_blend_wrapped_angles(current_weight, current_sample->angles[0], next_weight, next_sample->angles[0]);
    roll = race_blend_wrapped_angles(current_weight, current_sample->angles[1], next_weight, next_sample->angles[1]);
    yaw = race_blend_wrapped_angles(current_weight, current_sample->angles[2], next_weight, next_sample->angles[2]);
    build_orientation_axes_q12(car->body_pose.axes[0], car->body_pose.axes[1], car->body_pose.axes[2], pitch, roll, yaw);
    car->ground_pose.pos[0] = car->body_pose.pos[0];
    car->ground_pose.pos[1] = car->body_pose.pos[1];
    car->ground_pose.pos[2] = fixed_mul_q12_trunc(current_weight, current_sample->ground_pose.pos[2]) + fixed_mul_q12_trunc(next_weight, next_sample->ground_pose.pos[2]);
    pitch = race_blend_wrapped_angles(current_weight, current_sample->ground_pitch, next_weight, next_sample->ground_pitch);
    roll = race_blend_wrapped_angles(current_weight, current_sample->ground_roll, next_weight, next_sample->ground_roll);
    build_orientation_axes_q12(car->ground_pose.axes[0], car->ground_pose.axes[1], car->ground_pose.axes[2], pitch, roll, yaw);
    car->track_dist = race_blend_course_positions(current_weight, current_sample->track_dist, next_weight, next_sample->track_dist);
}

/* Restore the selected car's transforms from the inactive snapshot and make that snapshot current. */
static void race_advance_motion_snapshot(unsigned int index)
{
    struct RaceContext *race = (struct RaceContext *)&g_race_context;
    struct RaceSimulationCarEntry *cars = race->payload.cars;
    struct RaceSnapshotPair *pair = (struct RaceSnapshotPair *)race_get_timing_record_pair();
    struct RaceSimulationCarEntry *car = &cars[index];

    race_restore_snapshot_transforms(&car->motion, &pair->samples[1 - pair->active]);
    pair->active = 1 - pair->active;
}

/* Capture the initial motion record and initialize sampling offsets and the next frame's modulo-three timing phase. */
void race_begin_car_recording(struct RaceCarMotion *car, int sample_fraction, int sample_time_offset)
{
    struct RaceCarRecordSlot *header;
    struct RaceCarPlaybackData *record;
    struct RaceBlock *block;
    unsigned int time;
    unsigned char *base;
    int offset;

    header = (struct RaceCarRecordSlot *)race_get_session_progress_header();
    record = (struct RaceCarPlaybackData *)call_race_record_group();
    race_store_car_motion_record(&record->motion_record, car);
    header->status = CAR_PLAYBACK_STATE_READY;
    header->mode = CAR_PLAYBACK_RECORDING;
    header->index = 0;
    record->recorded_start_fraction = sample_fraction;
    record->time_offset = sample_time_offset;
    base = g_race_block_base;
    offset = RACE_SETUP_OFFSET;
    block = (struct RaceBlock *)(base + offset);
    time = block->frame_interval == 1 ? g_race_elapsed_time + GT2_LAP_TIME_SCALE_HALF : g_race_elapsed_time + GT2_LAP_TIME_SCALE_NUM;
    record->time_remainder = time % 3;
}

/* Capture the initial car motion in recording mode two with zero sample fraction, time offset and phase. */
void race_begin_car_recording_zero_phase(struct RaceCarMotion *car_motion)
{
    struct RaceCarRecordSlot *record_header;
    struct RaceCarPlaybackData *record;

    record_header = (struct RaceCarRecordSlot *)race_get_session_progress_header();
    record = (struct RaceCarPlaybackData *)call_race_record_group();
    race_store_car_motion_record(&record->motion_record, car_motion);
    record_header->status = CAR_PLAYBACK_STATE_CAPTURED;
    record_header->mode = CAR_PLAYBACK_RECORDING;
    record_header->index = 0;
    record->recorded_start_fraction = 0;
    record->time_offset = 0;
    record->time_remainder = 0;
}

/* Synchronize playback to the recorded start fraction, deferring the start when the requested fraction has already passed it. */
void race_start_recorded_car_playback(struct RaceCarMotion *car, int value, int start_fraction)
{
    struct RaceCarRecordSlot *state = (struct RaceCarRecordSlot *)race_get_session_state();
    struct RaceCarPlaybackData *data = (struct RaceCarPlaybackData *)race_get_session_timing_data();
    struct RaceSnapshotPair *pair = (struct RaceSnapshotPair *)race_get_timing_record_pair();
    unsigned char role, index;
    int control_mode;
    short step = start_fraction;

    if (!pair->pending_start) {
        short recorded_fraction = data->recorded_start_fraction;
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
    role = car->data.car_role;
    index = car->data.car_index;
    control_mode = car->data.control_mode;
    race_restore_car_motion_record(car, &data->motion_record);
    race_capture_motion_snapshot(&pair->samples[pair->active], car);
    *(struct RaceCarDynamicRecord *)&car->data.car_index = state->record;
    race_capture_motion_snapshot(&pair->samples[pair->active], car);
    car->data.car_role = role;
    car->data.car_index = index;
    car->data.control_mode = control_mode;
    car->current_lap = value;
    state->mode = CAR_PLAYBACK_ACTIVE;
    race_rewind_recorded_car_input();
    race_step_recorded_car_input();
    pair->time_adjustment = data->time_remainder - (unsigned int)g_race_elapsed_time % 3;
    car->lap_start_time = (unsigned int)(g_race_elapsed_time + pair->time_adjustment - data->time_offset) / 3;
}

/* Restore the recorded car, seed both interpolation slots and rewind its input and timing state. */
void race_reset_recorded_car_playback(struct RaceCarMotion *car)
{
    struct RaceCarRecordSlot *state = (struct RaceCarRecordSlot *)race_get_session_state();
    struct RaceCarPlaybackData *data = (struct RaceCarPlaybackData *)race_get_session_timing_data();
    struct RaceSnapshotPair *pair = (struct RaceSnapshotPair *)race_get_timing_record_pair();
    unsigned char role, index;
    int control_mode;

    pair->pending_start = 0;
    pair->pending_value = 0;
    pair->weight = 0;
    pair->active = 0;
    role = car->data.car_role;
    index = car->data.car_index;
    control_mode = car->data.control_mode;
    race_restore_car_motion_record(car, &data->motion_record);
    race_capture_motion_snapshot(&pair->samples[pair->active], car);
    race_capture_motion_snapshot(&pair->samples[1 - pair->active], car);
    car->data.car_role = role;
    car->data.car_index = index;
    car->data.control_mode = control_mode;
    state->mode = CAR_PLAYBACK_ACTIVE;
    race_rewind_recorded_car_input();
    if (car->current_lap == 0) {
        g_race_elapsed_time = 0;
        pair->time_adjustment = 0;
        car->lap_start_time = 0;
    } else {
        g_race_elapsed_time = 180000;
        pair->time_adjustment = data->time_remainder - (unsigned int)g_race_elapsed_time % 3;
        car->lap_start_time = (unsigned int)(g_race_elapsed_time + pair->time_adjustment - data->time_offset) / 3;
    }
    state->status = CAR_PLAYBACK_STATE_CAPTURED;
}

/* Return the recorded-car status bits used during control updates, accounting for course-specific session-end handling. */
static int race_get_car_playback_status(void)
{
    struct RaceCarRecordSlot *state = (struct RaceCarRecordSlot *)race_get_session_state();
    int ended;

    if (!state->status)
        return 2;
    if (*(unsigned short *)state == ((CAR_PLAYBACK_STATE_CAPTURED << 8) | CAR_PLAYBACK_LOADING))
        return 1;
    ended = 0;
    if (!(get_course_entry(*(unsigned char *)&g_race_course_id)[4] & COURSE_FLAG_POINT_TO_POINT))
        ended = race_session_has_ended() != 0;
    return ended * 2;
}

/* Capture eligible recording and playback snapshots and start recorded-car playback when its countdown reaches one. */
void race_update_car_record_snapshots(struct RaceCarMotion *car)
{
    struct RaceCarRecordSlot *recording_slot = (struct RaceCarRecordSlot *)race_get_session_progress_header();
    struct RaceCarRecordSlot *playback_slot = (struct RaceCarRecordSlot *)race_get_session_state();
    struct RaceSnapshotPair *pair = (struct RaceSnapshotPair *)race_get_timing_record_pair();
    struct RaceContext *race = (struct RaceContext *)&g_race_context;
    struct RaceSimulationCarEntry *entries = race->payload.cars;

    if (car->data.car_role == CAR_SLOT_RECORDED && playback_slot->status == CAR_PLAYBACK_STATE_READY) {
        playback_slot->record = *(struct RaceCarDynamicRecord *)&car->data.car_index;
        playback_slot->status = CAR_PLAYBACK_STATE_CAPTURED;
    }
    if (car->data.car_role == CAR_SLOT_ACTIVE) {
        if (pair->pending_start) {
            if (pair->pending_start == 1)
                race_start_recorded_car_playback(&entries[1].motion, 0, 0);
            else
                pair->pending_start--;
        }
        if (recording_slot->mode == CAR_PLAYBACK_RECORDING && recording_slot->index == 1) {
            recording_slot->record = *(struct RaceCarDynamicRecord *)&car->data.car_index;
            recording_slot->status = CAR_PLAYBACK_STATE_CAPTURED;
        }
    }
}

/* Clear the 834-byte car record slot and reset both playback mode and playback state. */
void race_clear_car_record_slot(struct RaceCarRecordSlot *record_slot)
{
    struct RaceCarRecordSlot *state = record_slot;

    memset(state, 0, sizeof(*state));
    state->mode = CAR_PLAYBACK_INACTIVE;
    state->status = CAR_PLAYBACK_STATE_EMPTY;
}

/* Clear the 224-byte car recording record and initialize its timing sentinel. */
void race_reset_car_record_header(struct RaceCarPlaybackData *state)
{
    memset(state, 0, sizeof(*state));
    state->best_lap_time = RACE_TIME_UNSET_SENTINEL;
}

/* Clear both motion snapshots, select the first slot and reset interpolation to half weight with no pending start or timing adjustment. */
void race_reset_motion_snapshot_pair(struct RaceSnapshotPair *snapshot_pair)
{
    struct RaceSnapshotPair *state = snapshot_pair;

    memset(state, 0, sizeof(state->samples));
    state->active = 0;
    state->weight = 2048;
    state->pending_start = 0;
    state->time_adjustment = 0;
}

