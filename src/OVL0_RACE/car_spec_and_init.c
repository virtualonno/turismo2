/*
 * Race vehicle specification assembly, initial chassis placement, and shared
 * simulation globals (steering/pedal curves, course-line table, rank order).
 */
#include "race_block.h"
#include "ovl0_sim_internal.h"
#include "race_options.h"
#include "race_context.h"

static short steering_input[9] = { 0, 512, 1024, 1536, 2048, 2560, 3072, 3584, 4096 };
static short steering_output[9] = { 0, 1720, 2600, 3160, 3510, 3730, 3880, 3980, 4096 };
struct RaceCurve race_analog_steer_curve = { 9, steering_input, steering_output };
short race_throttle_rise_rates[2] = { 4096, 4096 };
short race_throttle_fall_rates[2] = { 4096, 4096 };
short race_brake_rise_rates[2] = { 1024, 1024 };
short race_brake_fall_rates[2] = { 4096, 4096 };
short race_handbrake_rise_rates[2] = { 4096, 4096 };
short race_handbrake_fall_rates[2] = { 4096, 4096 };
#if GT2_HAS_RACE_TIME_SCALE
int g_race_scale_q12 = 4096;
#endif
unsigned char race_interpolation_output_at_10 = 16;
unsigned char race_interpolation_output_at_255 = 85;

int *g_race_course_lines __attribute__((section(".sbss"))) = 0;
int race_simulation_step_q16 __attribute__((section(".sbss"))) = 0;
int race_simulation_fps __attribute__((section(".sbss"))) = 0;
signed char g_race_car_rank_order[8];
int g_race_resistance_curve[4];

/* Derive the maximum-RPM speed in top gear before estimating the car's attainable top speed. */
static void race_car_finalize_speed_parameters(struct RaceCarData *car)
{
    int sum, value;
    int second;

    car->top_speed_q12 = fixed_div_shift((car->engine.max_rpm << 12) / 60,
                                     car->gears.wheel_ratios[car->gears.count], 0);
    value = car->mass;
    sum = fixed_mul_q12_trunc(car->axle_scale[0], car->gears.inv_wheel_radius_q12[0]);
    second = fixed_mul_q12_trunc(car->axle_scale[1], car->gears.inv_wheel_radius_q12[1]);
    car->rolling_resistance_ratio = fixed_div_shift(value, (sum + second) << 2, 0);
    race_car_estimate_top_speed(car);
}

/* Stores the setup options byte in the car's simulation data. */
static void race_car_set_setup_options(struct RaceCarData *car, unsigned char value)
{
    car->setup_options = value;
}

/* Select the grip table group from the transmission code: 1 and 2 use group 1; 3, 4 and 6 use group 2; 5 uses group 3. Other codes use group 0. */
static int race_car_get_grip_group(int value)
{
    int group = 0;

    switch (value) {
    case CAR_DRIVE_FWD:
    case CAR_DRIVE_AWD_FRONT_PRIMARY:
        group = 1;
        break;
    case CAR_DRIVE_AWD_CENTER_DIFF:
    case CAR_DRIVE_AWD_VARIABLE:
    case CAR_DRIVE_AWD_TORQUE_SPLIT:
        group = 2;
        break;
    case CAR_DRIVE_AWD_REAR_VARIABLE:
        group = 3;
        break;
    }
    return group;
}

/* Set the car's control mode and apply the build-specific driving mode reset. */
void race_car_set_control_mode(struct RaceCarMotion *car, int value)
{
    car->data.control_mode = value;
#if GT2_RESET_DRIVING_MODE_UNCONDITIONALLY
    car->driving_mode = CAR_DRIVING_MODE_NORMAL;
#else
    if ((signed char)value == CAR_CONTROL_PLAYER || (signed char)value == CAR_CONTROL_AI)
        car->driving_mode = CAR_DRIVING_MODE_NORMAL;
#endif
}

/* Mode 0 accepts the supplied parameter, mode 2 clears it, and other modes retain the current value. */
static void race_car_apply_control_parameter(struct RaceCarMotion *car, int parameter)
{
    switch (car->data.control_mode) {
    case CAR_CONTROL_PLAYER:
        car->control_parameter = parameter;
        break;
    case CAR_CONTROL_AI:
        car->control_parameter = 0;
        break;
    }
}

/* Fits three damping coefficients from two samples. Rejected sample pairs leave all coefficients zero. */
static void race_fit_damper_curve(int *out0, int *out1, int *out2, short d, int e, short f, int g)
{
    int det, num, a, b, c;

    *out2 = 0;
    *out1 = 0;
    *out0 = 0;
    if (e == 0 || g == 0 || d == 0 || f == 0 || d >= f || e >= g)
        return;
    det = fixed_mul_q12_trunc(e, f) - fixed_mul_q12_trunc(g, d);
    if (det <= 0)
        return;
    num = fixed_mul_q12_trunc(fixed_mul_q12_trunc(e, e), f) - fixed_mul_q12_trunc(fixed_mul_q12_trunc(g, g), d);
    if (num > 0)
        return;
    a = fixed_div_shift(fixed_mul_q12_trunc(fixed_mul_q12_trunc(e, g), g - e), det, 0);
    b = fixed_div_shift(num, det * 2, 0);
    *out2 = ComputeSquareRoot(a, 6);
    c = fixed_div_shift(fixed_mul_q12_trunc(b, b), a, 0);
    *out0 = -c;
    *out1 = fixed_mul_q12_trunc(-*out2, ComputeSquareRoot(c, 6));
}

/* Interpolates the spring-rate setting between the configured outputs at stiffness 10 and 255. */
static unsigned int race_interpolate_spring_rate(unsigned int stiffness)
{
    unsigned int rate_at_10;
    int interpolation_numerator;
    unsigned int spring_rate;

    rate_at_10 = race_interpolation_output_at_10;
    interpolation_numerator = ((int)stiffness - 10) * ((int)(unsigned int)race_interpolation_output_at_255 - (int)rate_at_10);
    spring_rate = rate_at_10 + interpolation_numerator / 245;
    return spring_rate;
}

/* Builds one axle's spring rate, bound and rebound curves, load limits and unsprung weight from its suspension settings. */
static void race_init_axle_suspension_parameters(struct RaceCarSuspension *out, unsigned char *settings, unsigned char damper_percent, int build_flags)
{
    int scale;
    short d, f;
    int e, g;

    out->spring_rate_q12 = race_interpolate_spring_rate(settings[0]) * 3920;

    scale = (100 << 12) / (int)damper_percent;

    d = ((int)settings[4] << 12) / 100;
    e = ((int)settings[5] * 20 * 0x9ccd) / 4096;
    f = ((int)settings[6] << 12) / 100;
    g = ((int)settings[7] * 20 * 0x9ccd) / 4096;
    d = fixed_mul_q12_trunc(scale, d);
    f = fixed_mul_q12_trunc(scale, f);
    ((void (*)(int *, int *, int *, short, int, short, int, int, const char *))race_fit_damper_curve)(
        &out->bound_damper[0], &out->bound_damper[1], &out->bound_damper[2],
        d, e, f, g, build_flags, "Front/Bound");

    d = ((int)settings[8] << 12) / 100;
    e = ((int)settings[9] * 20 * 0x9ccd) / 4096;
    f = ((int)settings[10] << 12) / 100;
    g = ((int)settings[11] * 20 * 0x9ccd) / 4096;
    d = fixed_mul_q12_trunc(scale, d);
    f = fixed_mul_q12_trunc(scale, f);
    ((void (*)(int *, int *, int *, short, int, short, int, int, const char *))race_fit_damper_curve)(
        &out->rebound_damper[0], &out->rebound_damper[1], &out->rebound_damper[2],
        d, e, f, g, build_flags, "Front/Rebound");

    out->anti_roll_stiffness = ((int)settings[1] * 40 * 0x9ccd) / 4096;
    out->bump_stop_stiffness = ((int)settings[2] * 400 * 0x9ccd) / 4096;
    out->unsprung_mass = settings[3];
    out->unsprung_weight = ((int)settings[3] * 4 * 0x9ccd) / 16384;
}

/* Derives static suspension position from sprung weight and ride height, then caps travel by the spring's force limit. */
static void race_compute_suspension_travel_limits(struct RaceCarData *car, struct RaceCarSuspension *susp, struct RaceCarSpec *spec, int axle_index)
{
    int val;
    int limit;

    if (susp->spring_rate_q12 != 0) {
        susp->static_deflection_q12 =
            -fixed_div_shift(car->sprung_axle_weight[axle_index] / 2,
                             susp->spring_rate_q12, 0);
    }
    susp->static_position_q12 =
        susp->static_deflection_q12 +
        (car->gears.wheel_radius_q12[axle_index] - car->axle_height[axle_index]);
    susp->travel_reference_q12 =
        susp->static_position_q12 - car->gears.wheel_radius_q12[axle_index];
    val = ((int)spec->travel_threshold_mm[axle_index] << 12) / 1000;
    if (car->axle_height[axle_index] < val) {
        val = car->axle_height[axle_index];
    }
    susp->travel_threshold_q12 = susp->travel_reference_q12 + val;
    susp->travel_limit_q12 =
        susp->travel_reference_q12 +
        (car->axle_height[axle_index] +
         (((int)spec->additional_travel_mm[axle_index] << 12) / 1000));
    limit = fixed_div_shift(susp->unsprung_weight,
                            susp->spring_rate_q12, 0);
    if (limit < susp->travel_limit_q12) {
        susp->travel_limit_q12 = limit;
    }
}

/* Rebind embedded curve pointers after copying a car. Both slip-grip curves share the same slip axis. */
void race_car_rebind_curve_pointers(struct RaceCarData *car)
{
    EngineCurve *engine = &car->engine;
    int i;

    engine->x_ptr = engine->xs;
    engine->y_ptr = engine->ys;
    car->steering_curve.x = car->steering_speeds;
    car->steering_curve.y = car->steering_angles;
    for (i = 0; ; ) {
        struct RaceCarTireCurves *tire;
        short *slip, *grip;

        if (i >= 2)
            break;
        tire = &car->tire[i++];
        tire->lateral_grip_curve.x = tire->lateral_slip_axis;
        tire->lateral_grip_curve.y = tire->lateral_grip_values;
        do {
            slip = tire->slip_axis;
            grip = tire->slip_grip_x_values;
        } while (0);
        tire->slip_grip_x_curve.x = slip;
        tire->slip_grip_y_curve.x = slip;
        tire->slip_grip_x_curve.y = grip;
        tire->slip_grip_y_curve.y = tire->slip_grip_y_values;
        tire->load_curve.x = tire->load_xs;
        tire->load_curve.y = tire->load_ys;
        tire->camber_curve.x = tire->camber_xs;
        tire->camber_curve.y = tire->camber_ys;
    }
}

/* Join negative and positive slip samples at zero, share the resulting axis between both grip curves, and record the slip at each peak longitudinal grip. */
static void race_build_tire_slip_grip_curves(unsigned char *neg_slip, unsigned char *neg_grip_x, unsigned char *neg_grip_y, int neg_count, unsigned char *pos_slip, unsigned char *pos_grip_x, unsigned char *pos_grip_y, int pos_count, struct RaceCarTireCurves *tire)
{
    int idx;
    int i;
    int max_grip;

    neg_slip[0] = 0;
    neg_grip_x[0] = 0;
    pos_slip[0] = 0;
    pos_grip_x[0] = 0;
    neg_grip_y[0] = pos_grip_y[0];

    max_grip = 0;
    tire->peak_slip_neg = 0;
    for (i = 0; i < neg_count; i++) {
        idx = neg_count - 1 - i;
        tire->slip_axis[idx] = (-(int)neg_slip[i] << 12) / 255;
        tire->slip_grip_x_values[idx] = ((int)neg_grip_x[i] << 12) / 200;
        if (tire->slip_grip_x_values[idx] > max_grip) {
            max_grip = tire->slip_grip_x_values[idx];
            tire->peak_slip_neg = tire->slip_axis[idx];
        }
        tire->slip_grip_y_values[idx] = ((int)neg_grip_y[i] << 12) / 200;
    }

    max_grip = 0;
    tire->peak_slip_pos = 0;
    for (i = 0; i < pos_count; i++) {
        int offset = i - 1;
        idx = neg_count + offset;
        tire->slip_axis[idx] = ((int)pos_slip[i] << 12) / 255;
        tire->slip_grip_x_values[idx] = ((int)pos_grip_x[i] << 12) / 200;
        if (tire->slip_grip_x_values[idx] > max_grip) {
            max_grip = tire->slip_grip_x_values[idx];
            tire->peak_slip_pos = tire->slip_axis[idx];
        }
        tire->slip_grip_y_values[idx] = ((int)pos_grip_y[i] << 12) / 200;
    }

    tire->slip_grip_x_curve.count = neg_count + pos_count - 1;
    tire->slip_grip_x_curve.x = tire->slip_axis;
    tire->slip_grip_x_curve.y = tire->slip_grip_x_values;
    tire->slip_grip_y_curve.count = neg_count + pos_count - 1;
    tire->slip_grip_y_curve.x = tire->slip_axis;
    tire->slip_grip_y_curve.y = tire->slip_grip_y_values;
}

/* Anchor the source curve at zero and convert up to eight samples into a Q10 axis and Q12 grip values. */
static void race_build_tire_grip_curve8(unsigned char *src_x, unsigned char *src_y, unsigned char count, struct RaceCarTireCurves *tire)
{
    int i;

    src_x[0] = 0;
    src_y[0] = 0;
    for (i = 0; i < count; i++) {
        tire->lateral_slip_axis[i] = ((int)src_x[i] << 10) / 255;
        tire->lateral_grip_values[i] = ((int)src_y[i] << 12) / 200;
    }
    tire->lateral_grip_curve.count = count;
    tire->lateral_grip_curve.x = tire->lateral_slip_axis;
    tire->lateral_grip_curve.y = tire->lateral_grip_values;
}

/* Scale tire loads into force samples and convert camber samples into angles and Q12 grip factors. */
static void race_build_tire_load_camber_curves(unsigned char *loads, unsigned char *load_grip, unsigned char load_count, unsigned char *camber_angles, unsigned char *camber_grip, unsigned char camber_count, short load_scale, int grip_scale, struct RaceCarTireCurves *tire)
{
    int i;

    loads[0] = 0;
    for (i = 0; ; i++) {
        int x;
        if (i >= load_count)
            break;
        x = (load_scale * (((int)loads[i] * 3211280) / 4096)) >> 12;
        tire->load_xs[i] = x;
        tire->load_ys[i] = (fixed_mul_q12_trunc(grip_scale, x) * load_grip[i]) / 200;
    }
    tire->load_curve.count = load_count;
    tire->load_curve.x = tire->load_xs;
    tire->load_curve.y = tire->load_ys;

    camber_angles[0] = 0;
    for (i = 0; i < camber_count; i++) {
        tire->camber_xs[i] = ((int)camber_angles[i] * 227) / 255;
        tire->camber_ys[i] = ((int)camber_grip[i] << 12) / 200;
    }
    tire->camber_curve.count = camber_count;
    tire->camber_curve.x = tire->camber_xs;
    tire->camber_curve.y = tire->camber_ys;
}

/* Converts millimeter body dimensions, weight distribution, suspension, gear
 * ratios, and tire curves from a car spec into Q12 runtime simulation units. */
static int race_car_build_physics_from_spec(struct RaceCarData *car, struct RaceCarSpec *spec, int slot, int build_flags, int options)
{
    int axle_grip[2];
    int grip_percent[2];
    int shared_i;
    int shared_tmp;

    ((void (*)(struct RaceCarData *, int))race_car_set_setup_options)(car, options);
    if (spec->tire_group >= 5) {
        spec->tire_group = 0;
    }

    {
        int ratio = spec->front_weight_percent;
        car->front_extent = (spec->front_extent_mm << 12) / 1000;
        car->rear_extent = (spec->rear_extent_mm << 12) / 1000;
        car->wheelbase = (spec->wheelbase_mm << 12) / 1000;
        car->rear_axle_distance = (car->wheelbase * ratio) / 100;
        car->front_axle_distance = car->wheelbase - car->rear_axle_distance;
        car->front_weight_q12 = (ratio << 12) / 100;
        car->rear_weight_q12 = 4096 - car->front_weight_q12;
        car->center_offset = (car->rear_axle_distance - car->front_axle_distance) / 2;
        car->front_extent -= car->center_offset;
        car->rear_extent += car->center_offset;
        car->body_width = (spec->width_mm << 12) / 1000;
        car->front_half_track = (spec->front_track_mm << 12) / 2000;
        car->rear_half_track = (spec->rear_track_mm << 12) / 2000;
        car->weighted_track = (car->front_half_track * ratio) / 50 + (car->rear_half_track * (100 - ratio)) / 50;
        car->body_height = (spec->height_mm << 12) / 1000;
        car->front_extent -= 128;
        car->rear_extent -= 128;
        { int dd = (short)(car->body_width / 20); car->body_width -= dd; }
    }

    build_engine_curve(spec, &car->engine, build_flags);
    race_build_transmission_data(spec, &car->gears, &car->engine, build_flags);
    car->grip_group = race_car_get_grip_group(car->gears.drivetrain_type);

    race_build_tire_slip_grip_curves(spec->front_negative_slip, spec->front_negative_grip_x, spec->front_negative_grip_y, spec->front_negative_count,
                  spec->front_positive_slip, spec->front_positive_grip_x, spec->front_positive_grip_y, spec->front_positive_count, &car->tire[0]);
    race_build_tire_slip_grip_curves(spec->rear_negative_slip, spec->rear_negative_grip_x, spec->rear_negative_grip_y, spec->rear_negative_count,
                  spec->rear_positive_slip, spec->rear_positive_grip_x, spec->rear_positive_grip_y, spec->rear_positive_count, &car->tire[1]);

    ((void (*)(unsigned char *, unsigned char *, unsigned char, struct RaceCarTireCurves *, int))race_build_tire_grip_curve8)(
        spec->front_grip_x, spec->front_grip_y, spec->front_grip_count, &car->tire[0], build_flags);
    ((void (*)(unsigned char *, unsigned char *, unsigned char, struct RaceCarTireCurves *, int))race_build_tire_grip_curve8)(
        spec->rear_grip_x, spec->rear_grip_y, spec->rear_grip_count, &car->tire[1], build_flags);

    car->peak_slip_angle = race_find_peak_front_lateral_force_angle(car);
    if (car->peak_slip_angle > 341) {
        car->peak_slip_angle = 341;
    }

    {
        unsigned int ui;
        for (ui = 0; ; ui++) {
            int v;
            if (ui >= 8)
                break;
            v = spec->surface_percent[ui];
            if (v == 0) {
                car->surface_scale_q8[ui] = 256;
                car->inverse_surface_scale_q8[ui] = 256;
            } else {
                car->surface_scale_q8[ui] = (v << 8) / 100;
                car->inverse_surface_scale_q8[ui] = 25600 / v;
            }
        }
    }

    {
        int i;
        axle_grip[0] = spec->front_grip;
        axle_grip[1] = spec->rear_grip;
        for (i = 0; i < 2; i++) {
            if (axle_grip[i] == 0) {
                axle_grip[i] = 100;
            }
        }

        {
            int j;
            for (j = 0; ; j++) {
                int v;
                if (j >= 2)
                    break;
                if (axle_grip[j] < 175) {
                    v = ((axle_grip[j] - 175) << 12) / 100 + 4096;
                } else {
                    v = ((axle_grip[j] - 175) << 12) / 50 + 4096;
                }
                if (v < 512) {
                    v = 512;
                }
                car->lateral_wear[j] = (v * 8) / 100;
                car->slip_wear[j] = (v * 35) / 100;
            }
        }

        for (i = 0; i < 2; i++) {
            axle_grip[i] = (axle_grip[i] << 12) / 100;
        }

        grip_percent[0] = spec->front_grip_percent;
        grip_percent[1] = spec->rear_grip_percent;
        for (i = 0; i < 2; i++) {
            if (grip_percent[i] == 0) {
                grip_percent[i] = 100;
            }
            axle_grip[i] = (grip_percent[i] * axle_grip[i]) / 100;
        }

        if (slot == CAR_CONTROL_AI) {
            int idx = car->grip_group;
            grip_percent[0] = ((struct RaceOptions *)&g_race_options)->front_grip_percent[idx];
            grip_percent[1] = ((struct RaceOptions *)&g_race_options)->rear_grip_percent[idx];
            for (i = 0; i < 2; i++) {
                if (grip_percent[i] == 0) {
                    grip_percent[i] = 100;
                }
                axle_grip[i] = (grip_percent[i] * axle_grip[i]) / 100;
            }
        }
    }

    {
        int x = g_race_tire_slip_params[car->grip_group].front_grip_weight;
        int grip = fixed_mul_q12_trunc(fixed_sum_products_q12_trunc64_shift(x, axle_grip[0], 4096 - x, axle_grip[1], 0), 0x9ccd);
        short c0, c1;
        car->inverse_grip = fixed_div_shift(4096, grip, 0);
        c0 = race_interpolate_curve(&car->tire[0].slip_grip_y_curve, 0);
        c1 = race_interpolate_curve(&car->tire[1].slip_grip_y_curve, 0);
        car->reference_grip = fixed_mul_q12_trunc((c0 + c1) / 2, grip);
        car->inverse_reference_grip = fixed_div_shift(4096, car->reference_grip, 0);
    }

    ((void (*)(unsigned char *, unsigned char *, unsigned char, unsigned char *, unsigned char *, unsigned char, short, int, struct RaceCarTireCurves *, int))race_build_tire_load_camber_curves)(
        spec->front_load_axis, spec->front_load_grip, spec->front_load_count, spec->front_camber_axis, spec->front_camber_grip, spec->front_camber_count, car->gears.tire_width[0], axle_grip[0], &car->tire[0], build_flags);
    ((void (*)(unsigned char *, unsigned char *, unsigned char, unsigned char *, unsigned char *, unsigned char, short, int, struct RaceCarTireCurves *, int))race_build_tire_load_camber_curves)(
        spec->rear_load_axis, spec->rear_load_grip, spec->rear_load_count, spec->rear_camber_axis, spec->rear_camber_grip, spec->rear_camber_count, car->gears.tire_width[1], axle_grip[1], &car->tire[1], build_flags);

    shared_tmp = fixed_mul_q12_trunc(car->body_width, car->body_height);
    car->aero_drag_area = fixed_mul_q12_trunc(shared_tmp, fixed_mul_q12_trunc(race_aero_area_scale_q12 / 2, ((int)spec->drag_percent << 12) / 100));
    car->aero_downforce_area[0] = fixed_mul_q12_trunc(shared_tmp, fixed_mul_q12_trunc(race_aero_area_scale_q12 / 2, ((int)spec->front_downforce << 12) / 100));
    car->aero_downforce_area[1] = fixed_mul_q12_trunc(shared_tmp, fixed_mul_q12_trunc(race_aero_area_scale_q12 / 2, ((int)spec->rear_downforce << 12) / 100));
    car->aero_drag_area += (car->aero_downforce_area[0] + car->aero_downforce_area[1]) / 10;

    car->axle_scale[0] = ((int)spec->front_scale * 40 * 0x9ccd) / 4096;
    car->axle_scale[1] = ((int)spec->rear_scale * 40 * 0x9ccd) / 4096;
    car->rear_scale = ((int)spec->rear_scale_base * 40 * 0x9ccd) / 4096;
    if (spec->front_scale != 0 && spec->rear_scale != 0) {
        for (shared_i = 0; shared_i < 2; shared_i++) {
            car->wheel_mass_ratio[shared_i] = fixed_div_shift(car->gears.wheel_radius_q12[shared_i], car->axle_scale[shared_i], 0);
        }
    }

    {
        int i;
        for (i = 0; ; i++) {
            int v;
            if (i >= 2)
                break;
            if (i == 0) {
                v = spec->front_setting_tenths;
            } else {
                v = spec->rear_setting_tenths;
            }
            car->axle_setting_q12[i] = (v << 12) / 10;
        }
    }

    car->wheel_limit_rate = ((int)spec->wheel_limit_rate_percent << 12) / 100;
    car->wheel_limit_threshold = ((int)spec->wheel_limit_threshold_percent << 12) / 100;
    car->traction_scale = ((int)spec->traction_scale_tenths << 12) / 10;
    car->traction_bias = ((int)spec->traction_bias_percent << 12) / 100;
    car->traction_gain = ((int)spec->traction_gain_tenths << 12) / 10;

    car->steering_angle = ((int)spec->steering_angle_degrees << 12) / 360;
    car->steering_rate_limit = ((int)spec->steering_rate_degrees << 12) / 360;
    car->steering_rate = ((int)spec->steering_rate_tens * 10 << 12) / 360;
    if (get_course_entry(((struct RaceCourseInfo *)&g_race_course_id)->id)[4] & COURSE_FLAG_DIRT) {
        car->steering_rate = 1479;
    }

    {
        unsigned char count = spec->steering_point_count;
        unsigned char *p1 = spec->steering_speeds;
        unsigned char *p2 = spec->steering_angles;
        for (shared_i = 0; shared_i < count; shared_i++) {
            car->steering_speeds[shared_i] = p1[shared_i] << 7;
            car->steering_angles[shared_i] = ((int)p2[shared_i] << 12) / 1800;
        }
        car->steering_curve.count = count;
        car->steering_curve.x = car->steering_speeds;
        car->steering_curve.y = car->steering_angles;
    }

    {
        int base = car->front_axle_distance + car->rear_axle_distance;
        int half_track = car->front_half_track;
        car->inner_steer_scale = rotation_atan2_i32(base, base - half_track) << 3;
        car->outer_steer_scale = rotation_atan2_i32(base, base + half_track) << 3;
    }

    car->camber[0] = -(((int)spec->front_camber << 12) / 360) / 10;
    car->camber[1] = -(((int)spec->rear_camber << 12) / 360) / 10;

    {
        unsigned int ui;
        for (ui = 0; ui < 2; ui++) {
            car->toe[ui] = spec->toe_bias[ui] - 128;
        }
    }

    if (spec->yaw_inertia != 0) {
        car->inverse_inertia = fixed_div_shift(652, race_clamp_scaled_spec_f57(spec->yaw_inertia * 400), 7);
    }
    if (spec->pitch_inertia != 0) {
        shared_tmp = spec->pitch_inertia * 400;
        car->front_pitch_gain = fixed_div_shift(car->front_axle_distance, shared_tmp, 4);
        car->rear_pitch_gain = fixed_div_shift(car->rear_axle_distance, shared_tmp, 4);
    }
    if (spec->roll_inertia != 0) {
        shared_tmp = race_clamp_scaled_spec_f59(spec->roll_inertia * 400);
        car->front_roll_gain = fixed_div_shift(car->front_half_track, shared_tmp, 4);
        car->rear_roll_gain = fixed_div_shift(car->rear_half_track, shared_tmp, 4);
    }

    race_init_axle_suspension_parameters(&car->susp[0], spec->front_suspension, spec->front_damper_percent, build_flags);
    race_init_axle_suspension_parameters(&car->susp[1], spec->rear_suspension, spec->rear_damper_percent, build_flags);

    {
        int tmp;
        short s;
        car->axle_height[0] = ((int)spec->front_height_mm << 12) / 1000;
        car->axle_height[1] = ((int)spec->rear_height_mm << 12) / 1000;
        car->ride_height = ((car->axle_height[0] * car->front_weight_q12) >> 12) + ((car->axle_height[1] * car->rear_weight_q12) >> 12);
        tmp = car->ride_height;
        if (tmp > 819) {
            tmp = 819;
        }
        s = ((((unsigned short)(((tmp - 225) * 230) / 594 + 50)) - 150) << 12) / 1000;
        if (s < 0) {
            s = 0;
        }
        s += car->ride_height;
        car->lateral_transfer = fixed_div_shift(s, car->weighted_track, 0) / 2;
        car->longitudinal_transfer = fixed_div_shift(s, car->wheelbase, 0) / 2;
    }

    {
        int tmp;
        int w = race_adjust_low_spec_f5a(spec->mass_kg);
        car->mass = w << 2;
        car->inverse_mass = fixed_div_shift(4096, car->mass, 0);
        car->weight = fixed_mul_q12_trunc(car->mass, 0x9ccd);
        tmp = car->mass - ((car->susp[0].unsprung_mass + car->susp[1].unsprung_mass) << 1);
        if (tmp > 0) {
            int ratio;
            car->inverse_sprung_mass = fixed_div_shift(4096, tmp, 0);
            car->sprung_axle_weight[0] = fixed_mul_q12_trunc(fixed_mul_q12_trunc(tmp, 0x9ccd), car->front_weight_q12);
            car->sprung_axle_weight[1] = fixed_mul_q12_trunc(fixed_mul_q12_trunc(tmp, 0x9ccd), car->rear_weight_q12);
            ratio = fixed_div_shift(tmp, car->mass, 0);
            car->lateral_transfer = (tmp * car->lateral_transfer) >> 12;
            car->longitudinal_transfer = (ratio * car->longitudinal_transfer) >> 12;
        }
    }

    for (shared_i = 0; shared_i < 2; shared_i++) {
        ((void (*)(struct RaceCarData *, struct RaceCarSuspension *, struct RaceCarSpec *, int, int))race_compute_suspension_travel_limits)(car, &car->susp[shared_i], spec, shared_i, build_flags);
    }
    ((void (*)(struct RaceCarData *, int))race_car_finalize_speed_parameters)(car, build_flags);
    return 0;
}

/* Clear slip and wear activity on all four tires, restoring initial wear and grip according to the tire-wear setting. */
void race_car_reset_tire_state(struct RaceCarMotion *car)
{
    int i;

    for (i = 0; ; i++) {
        struct RaceCarWheel *w;
        if (i >= 4)
            break;
        w = &car->wheels[i];
        w->slip_magnitude = 0;
        w->lateral_slip = 0;
        if (g_race_tire_wear_enabled != 0) {
            w->tire_wear = race_initial_tire_condition;
            if (race_initial_tire_condition < 0)
                w->wear_indicator = -63;
            else
                w->wear_indicator = 0;
            w->grip_factor = 4096 - race_tire_reset_reduction_q12[0];
        } else {
            w->tire_wear = 0;
            w->wear_indicator = 0;
            w->grip_factor = 4096;
        }
        w->wear_delta = 0;
        w->toe_correction = 0;
    }
}

/* Clear wheel angles, suspension forces, traction and surface feedback, setting each surface phase to 255. */
static void race_car_reset_wheel_state(struct RaceCarMotion *car)
{
    int i;

    for (i = 0; ; i++) {
        struct RaceCarWheel *w;
        if (i >= 4)
            break;
        w = &car->wheels[i];
        w->feedback_level = 0;
        w->surface_phase = 255;
        w->feedback_pan = 0;
        w->spin_angle = 0;
        w->speed_scale_q12 = 0;
        w->slip_ratio = 0;
        w->slip_curve_y = 0;
        w->bump = 0;
        w->compression_vel = 0;
        w->spring_force = 0;
        w->damper_force = 0;
        w->surface_feedback = 0;
        w->steer_angle = 0;
    }
}

/* Place the chassis at the requested heading, sample contact heights and initialize wheel loads before aligning pitch and roll. */
static int race_car_place_on_track(struct RaceCarMotion *car, int sector, int x, int z, int heading_x, int heading_z)
{
    struct RaceCarData *data = &car->data;
    struct PlaceVec3 pos;
    struct PlaceSurfaceQuery query;
    int flagged;
    int y;
    int i;

    car->sector = sector;
    y = race_query_track_surface_height(&g_race_context, x, z, 0x64000, &car->sector);
    flagged = 0;
    car->body_pose.pos[0] = x;
    car->body_pose.pos[1] = z;
    car->pitch = 0;
    car->roll = 0;
    car->body_pose.pos[2] = y + car->data.ride_height;
    car->yaw = rotation_atan2_i32(-heading_x, heading_z);
    pos.x = x << 4;
    pos.y = y << 4;
    pos.z = z << 4;
    car->track_dist = race_interpolate_distance_along_track(&g_race_context, car->sector, &pos);
    build_orientation_axes_q12(car->body_pose.axes[0], car->body_pose.axes[1], car->body_pose.axes[2], car->pitch, car->roll, car->yaw);
    race_compute_wheel_offsets(car);
    for (i = 0; ; i++) {
        struct RaceCarWheel *w;
        int h;
        if (i >= 4)
            break;
        w = &car->wheels[i];
        query.pos.x = (car->body_pose.pos[0] + w->offset_x) << 4;
        query.pos.y = (car->body_pose.pos[2] + w->offset_y) << 4;
        query.pos.z = (car->body_pose.pos[1] + w->offset_z) << 4;
        query.sector = car->sector;
        race_query_track_surface(&g_race_context, &query);
        h = query.height;
        if (h != 0x7fffffff) {
            w->ground_y = h >> 4;
            w->ground_y_hi = h;
            w->surface_type = query.surface0;
            w->surface_detail = query.surface1;
            flagged += query.flags & 2;
        } else {
            w->surface_type = 0;
            w->surface_detail = 0;
            w->ground_y = y + w->offset_y;
            w->ground_y_hi = w->ground_y << 4;
        }
    }
    if (flagged && race_is_outside_modes_3_and_6())
        car->flags |= CAR_FLAG_OFF_TRACK_SURFACE;
    else
        car->flags &= ~CAR_FLAG_OFF_TRACK_SURFACE;
    for (i = 0; ; i++) {
        struct RaceCarWheel *w;
        int axle;
        int val;
        if (i >= 4)
            break;
        w = &car->wheels[i];
        axle = i >> 1;
        val = data->sprung_axle_weight[axle] / 2 + data->susp[axle].unsprung_weight;
        w->contact_load = val;
        w->grip = val;
        w->suspension_travel = data->susp[axle].static_deflection_q12;
    }
    car->corner_buffer_index = 1;
    car_compute_world_corners(car);
    car_copy_current_corners_to_previous(car);
    car_update_ground_pose_from_wheels(car);
    car->pitch = car->ground_pitch;
    car->roll = car->ground_roll;
    car->pitch += rotation_atan2_i32(data->axle_height[0] - data->axle_height[1], data->wheelbase);
    build_orientation_axes_q12(car->body_pose.axes[0], car->body_pose.axes[1], car->body_pose.axes[2], car->pitch, car->roll, car->yaw);
    race_compute_wheel_offsets(car);
    return 0;
}

/* Clear rotational rates and errors and restart angle smoothing at the current yaw and pitch. */
void race_car_reset_rotation_history(struct RaceCarMotion *car)
{
    car->previous_yaw_accel = 0;
    car->yaw_rate = 0;
    car->yaw_error = 0;
    car->pitch_rate = 0;
    car->pitch_error = 0;
    car->smoothed_yaw = car->yaw;
    car->smoothed_pitch = car->pitch;
}

/* Zeroes vehicle velocities, angular momentum, aero loads, contact flags, and
 * all four wheel states when placing a car on the grid or leaving pit lane. */
void race_car_reset_motion_state(struct RaceCarMotion *car)
{
    struct RaceCarData *data = &car->data;
    unsigned int i, j;

    for (i = 0; ; i++) {
        struct RaceCarWheel *wheel;
        if (i >= 4)
            break;
        wheel = &car->wheels[i];
        wheel->slip_angle = 0;
        wheel->slip_gain = 0;
        wheel->lateral_force = 0;
        wheel->drive_force = 0;
        wheel->brake_force = 0;
        wheel->velocity_x = 0;
        wheel->velocity_z = 0;
        wheel->speed = 0;
        wheel->angular_velocity = 0;
        wheel->flags = 0;
        wheel->speed_factor = 4096;
    }
    for (i = 0; i < 2; i++) {
        car->differential_locked[i] = 0;
        if (data->gears.differential[i] == 3 || data->gears.differential[i] == 4)
            car->differential_locked[i] = 1;
        car->axle_speed[i] = 0;
    }
    car->variable_transmission = 0;
    if (data->gears.drivetrain_type == CAR_DRIVE_AWD_VARIABLE || data->gears.drivetrain_type == CAR_DRIVE_AWD_REAR_VARIABLE)
        car->variable_transmission = 1;

#if GT2_HAS_RACE_TIME_SCALE
    car->time_scale_q12 = *(unsigned short *)&g_race_scale_q12;
#else
    car->time_scale_q12 = 4096;
#endif
    car->steer_angle = 0;
    car->steer_limit_left = 0;
    car->steer_limit_right = 0;
    car->yaw_velocity = 0;
    car->steer_velocity = 0;
    car->ai_throttle_reduction = 0;
    car->slipstream_rate = 0;
    car->slipstream_level = 0;
    for (i = 0; i < 8; i++)
        car->ai_traffic_zones[i] = 0;
    car->velocity[0] = 0;
    car->velocity[1] = 0;
    car->velocity[2] = 0;
    car->steering_percent = 0;
    car->throttle_input = 0;
    car->throttle_demand = 0;
    car->brake_input = 0;
    for (j = 0; j < 4; j++)
        car->wheels[j].brake_input = 0;

    car->boost_delta = -1;
    car->gear = 1;
    car->full_throttle_latch = 0;
    car->pit_slow_zone = 0;
    car->launch_throttle_active = 0;
    car->boost = 0;
    car->boost_gain = 0;
    car->boost_rpm[1] = 0;
    car->boost_rpm[0] = 0;
    car->previous_rpm = 0;
    car->engine_power = 0;
    car->engine_torque = 0;
    car->rev_limiter_active = 0;
    car->penalty_flags = 0;
    car->offroad_frames = 0;
    car->converted_speed = 0;
    car->peak_speed = 0;
    car->rpm = 0;
    car->ai_recovery_flags = 0;
    car->impact_timer = 0;
    car->impact_strength = 0;
    car->held_impact_strength = 0;
    car->airborne = 0;
    car->vibration_strength = 0;
    car->impact_vibration_active = 0;
    car->vibration_timer = 0;
    car->engine_feedback_gain = 128;
    car->engine_feedback_pitch = 128;
    car->boost_level = 0;

    race_car_reset_wheel_state(car);

    car->longitudinal_velocity = 0;
    car->lateral_velocity = 0;
    car->drive_active = CAR_DRIVE_STATE_DISENGAGED;
    car->clutch_engagement = 0;
    car->engine_speed = 0;
    car->pitch_velocity = 0;
    car->roll_velocity = 0;
    car->traction_control_state = 0;
    car->collision_flags = 0;
    car->shift_timer = 0;
    if (car->driving_mode || !car->control_parameter)
        car->shift_timer = race_simulation_fps / 5;

    car->aero_downforce[0] = 0;
    car->aero_downforce[1] = 0;
    car->longitudinal_accel = 0;
    car->lateral_accel = 0;
    car->lateral_load = 0;
    car->countersteer = 0;
    car->longitudinal_force_adjustment = 0;
    car->lateral_force_adjustment = 0;
    car->drive_force = 0;
    for (i = 0; i < 2; i++)
        car->wall_normal[i] = 0;
    car->car_contact_state = 0;
    car->wall_contact_state = 0;
    car->contact_timer = 0;
    for (i = 0; i < 2; i++)
        car->overlap_correction[i] = 0;
}

/* Initializes a rolling start from speed in km/h, matching wheel speeds, gear, engine RPM and boost. */
static void race_car_set_starting_speed(struct RaceCarMotion *car, int speed)
{
    struct RaceCarData *data = &car->data;
    int fixed_speed = speed * 1138;
    unsigned int i;

    car->yaw_velocity = 0;
    for (i = 0; i < 3; i++)
        car->velocity[i] = fixed_mul_q12_trunc(car->body_pose.axes[0][i], fixed_speed);
    car->peak_speed = car->converted_speed = GT2_SPEED_HUNDREDTHS(speed);
    car->gear = select_gear_for_speed(car, fixed_speed);
    car->engine_speed = fixed_mul_q12_trunc(data->gears.wheel_ratios[car->gear], fixed_speed);
    if (car->engine_speed < data->engine.min_rpm * 4096 / 60)
        car->engine_speed = data->engine.min_rpm * 4096 / 60;
    else if (car->engine_speed > data->engine.max_rpm * 4096 / 60)
        car->engine_speed = data->engine.max_rpm * 4096 / 60;
    car->rpm = car->engine_speed * 60 / 4096;
    if (data->engine.boost_limit) {
        car->boost_rpm[0] = car->rpm;
        if (data->engine.boost_peak[1])
            car->boost_rpm[1] = car->rpm;
        car->boost = eval_turbo_boost_clamped(&data->engine, car->rpm, car->rpm);
        car->boost_gain = 4096;
        car->boost_delta = 0;
        car->previous_rpm = car->rpm;
    }
    car->drive_active = CAR_DRIVE_STATE_ENGAGED;
    car->longitudinal_velocity = fixed_speed;
    car->lateral_velocity = 0;
    car->clutch_engagement = 4096;
    for (i = 0; ; i++) {
        struct RaceCarWheel *wheel;
        if (i >= 4)
            break;
        wheel = &car->wheels[i];
        wheel->speed = fixed_speed;
        wheel->velocity_x = fixed_speed;
    }
    for (i = 0; i < 2; i++)
        car->axle_speed[i] = fixed_mul_q12_trunc(car->data.gears.inv_wheel_radius_q12[i], fixed_speed);
}

/* Build the vehicle physics and initialize track placement, checkpoint validity, motion, tires and AI targets unless a recorded car is restored. */
int race_initialize_car(struct RaceCarMotion *car, struct RaceCarSpec *spec, int sector, int x, int y, int dx, int dy,
                  int control, int param, int mode, int options, int index, int distance)
{
    struct RaceCarData *data = &car->data;
    int result, failed, i, count;
    int *p;
    struct RaceContext *race;

    car->data.car_index = index;
    car->data.car_role = mode;
    if (g_race_timing_mode == RACE_TIMING_MODE_AUTO_LEAD && !index)
        control = CAR_CONTROL_TIMED_AUTO;
    race_car_set_control_mode(car, control);
    result = race_car_build_physics_from_spec(data, spec, car->data.control_mode, 0, options);
    race_car_apply_control_parameter(car, param);
    if (race_is_recorded_car_enabled() && car->data.car_role == CAR_SLOT_RECORDED && race_try_load_recorded_car(car))
        return result;
    car->flags = 0;
    failed = 0;
    if (distance)
        failed = race_compute_car_placement_at_distance(&sector, &x, &y, &dx, &dy, distance) < 0;
    race_car_place_on_track(car, sector, x, y, dx, dy);
    race_car_reset_rotation_history(car);
    race_car_reset_motion_state(car);
    race_car_reset_tire_state(car);
    car_update_time_step(car);
    if (!failed) {
        i = 0;
        race = (struct RaceContext *)&g_race_context;
        race++;
        p = race->payload.checkpoints;
        count = *p;
        car->checkpoint = count;
        for (;;) {
            if (i < count) {
                int next = p[1];
                if (car->track_dist >= next) {
                    i++;
                    p++;
                    continue;
                }
                car->checkpoint = i;
            }
            break;
        }
        if (car->checkpoint != count)
            goto valid;
    }
    car->checkpoint = 0;
    car->current_lap = 0;
    goto initialized;
valid:
    car->current_lap = 1;
initialized:
    car->lap_start_time = 0;
    car->ai_driving_state = 0;
    car->countdown_active = 0;
    car->ai_delay = 0;
    car->finished = 0;
    car->dust_accumulator = 0;
    car->notice = 0;
    car->notice_timer = 0;
    car->ai_target_speed_q12 = data->top_speed_q12;
    car->ai_alternate_target_speed_q12 = data->top_speed_q12;
    car->reverse_index = race_initial_car_reverse_index(index);
    car->position = index + 1;
    race_set_car_course_line(car, race_select_available_course_line(CAR_COURSE_LINE_DEFAULT));
    if (!race_active_block(&g_race_block_base)->has_countdown && ((struct RaceOptions *)&g_race_options)->rolling_start_speed_kmh)
        race_car_set_starting_speed(car, ((struct RaceOptions *)&g_race_options)->rolling_start_speed_kmh);
    race_reset_car_timing_fields(car);
    return result;
}
