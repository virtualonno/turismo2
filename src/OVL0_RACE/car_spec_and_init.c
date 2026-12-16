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
                                     car->gears.ratios[car->gears.count], 0);
    value = car->field_28;
    sum = fixed_mul_q12_trunc(car->field_414[0], car->scale[0]);
    second = fixed_mul_q12_trunc(car->field_414[1], car->scale[1]);
    car->field_420 = fixed_div_shift(value, (sum + second) << 2, 0);
    race_car_estimate_top_speed(car);
}

/* Stores the setup options byte in the car's simulation data. */
static void race_car_set_setup_options(unsigned char *state, unsigned char value)
{
    state[0x1c] = value;
}

/* Select the grip table group from the transmission code: 1 and 2 use group 1; 3, 4 and 6 use group 2; 5 uses group 3. Other codes use group 0. */
static int race_car_get_grip_group(int value)
{
    int group = 0;

    switch (value) {
    case 1:
    case 2:
        group = 1;
        break;
    case 3:
    case 4:
    case 6:
        group = 2;
        break;
    case 5:
        group = 3;
        break;
    }
    return group;
}

#if GT2_RESET_DRIVING_MODE_UNCONDITIONALLY
/* Set the car's control mode and apply the build-specific driving mode reset. */
void race_car_set_control_mode(struct RaceCarMotion *car, int value)
{
    car->data.field_45d = value;
    car->driving_mode = 0;
}
#else
void race_car_set_control_mode(state, value)
char *state;
char value;
{
    state[0x45d] = value;
    if (value == 0 || value == 2)
        state[0x786] = 0;
}
#endif

typedef struct {
    unsigned char before_control_mode[1117];
    char control_mode;
    unsigned char before_control_parameter[484];
    unsigned char control_parameter;
} RaceCarModeFlagView;

/* Mode 0 accepts the supplied parameter, mode 2 clears it, and other modes retain the current value. */
static void race_car_apply_control_parameter(RaceCarModeFlagView *car, int parameter)
{
    switch (car->control_mode) {
    case 0:
        car->control_parameter = parameter;
        break;
    case 2:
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
static void race_init_axle_suspension_parameters(void *suspension, unsigned char *settings, unsigned char damper_percent, int build_flags)
{
    struct SuspInitOut {
        char reserved_before_spring_rate[12];
        int spring_rate;
        int bound[3];
        int rebound[3];
        int static_load;
        int bump_load;
        short unsprung_mass;
        short unsprung_weight;
    };
    struct SuspInitOut *out = (struct SuspInitOut *)suspension;
    int scale;
    short d, f;
    int e, g;

    out->spring_rate = race_interpolate_spring_rate(settings[0]) * 3920;

    scale = (100 << 12) / (int)damper_percent;

    d = ((int)settings[4] << 12) / 100;
    e = ((int)settings[5] * 20 * 0x9ccd) / 4096;
    f = ((int)settings[6] << 12) / 100;
    g = ((int)settings[7] * 20 * 0x9ccd) / 4096;
    d = fixed_mul_q12_trunc(scale, d);
    f = fixed_mul_q12_trunc(scale, f);
    ((void (*)(int *, int *, int *, short, int, short, int, int, const char *))race_fit_damper_curve)(
        &out->bound[0], &out->bound[1], &out->bound[2],
        d, e, f, g, build_flags, "Front/Bound");

    d = ((int)settings[8] << 12) / 100;
    e = ((int)settings[9] * 20 * 0x9ccd) / 4096;
    f = ((int)settings[10] << 12) / 100;
    g = ((int)settings[11] * 20 * 0x9ccd) / 4096;
    d = fixed_mul_q12_trunc(scale, d);
    f = fixed_mul_q12_trunc(scale, f);
    ((void (*)(int *, int *, int *, short, int, short, int, int, const char *))race_fit_damper_curve)(
        &out->rebound[0], &out->rebound[1], &out->rebound[2],
        d, e, f, g, build_flags, "Front/Rebound");

    out->static_load = ((int)settings[1] * 40 * 0x9ccd) / 4096;
    out->bump_load = ((int)settings[2] * 400 * 0x9ccd) / 4096;
    out->unsprung_mass = settings[3];
    out->unsprung_weight = ((int)settings[3] * 4 * 0x9ccd) / 16384;
}

/* Derives static suspension position from sprung weight and ride height, then caps travel by the spring's force limit. */
static void race_compute_suspension_travel_limits(void *car_data, void *suspension, void *spec_data, int axle_index)
{
    struct CarBase {
        char reserved_before_ride_height_q12[36];
        short ride_height_q12[2];
        char reserved_before_wheel_radius_q12[956];
        short wheel_radius_q12[2];
        char reserved_before_sprung_axle_weight_q12[76];
        int sprung_axle_weight_q12[2];
    };
    struct SuspState {
        short travel_threshold_q12;
        short travel_reference_q12;
        short travel_limit_q12;
        short reserved_after_travel_limit;
        short static_position_q12;
        short static_deflection_q12;
        int spring_rate_q12;
        char reserved_before_travel_force_limit_q12[34];
        short travel_force_limit_q12;
    };
    struct SuspensionTravelSpec {
        char reserved_before_travel_threshold_mm[414];
        unsigned char travel_threshold_mm[2];
        unsigned char additional_travel_mm[2];
    };
    int val;
    int limit;

    if (((struct SuspState *)suspension)->spring_rate_q12 != 0) {
        ((struct SuspState *)suspension)->static_deflection_q12 =
            -fixed_div_shift(((struct CarBase *)car_data)->sprung_axle_weight_q12[axle_index] / 2,
                             ((struct SuspState *)suspension)->spring_rate_q12, 0);
    }
    ((struct SuspState *)suspension)->static_position_q12 =
        ((struct SuspState *)suspension)->static_deflection_q12 +
        (((struct CarBase *)car_data)->wheel_radius_q12[axle_index] - ((struct CarBase *)car_data)->ride_height_q12[axle_index]);
    ((struct SuspState *)suspension)->travel_reference_q12 =
        ((struct SuspState *)suspension)->static_position_q12 - ((struct CarBase *)car_data)->wheel_radius_q12[axle_index];
    val = ((int)((struct SuspensionTravelSpec *)spec_data)->travel_threshold_mm[axle_index] << 12) / 1000;
    if (((struct CarBase *)car_data)->ride_height_q12[axle_index] < val) {
        val = ((struct CarBase *)car_data)->ride_height_q12[axle_index];
    }
    ((struct SuspState *)suspension)->travel_threshold_q12 = ((struct SuspState *)suspension)->travel_reference_q12 + val;
    ((struct SuspState *)suspension)->travel_limit_q12 =
        ((struct SuspState *)suspension)->travel_reference_q12 +
        (((struct CarBase *)car_data)->ride_height_q12[axle_index] +
         (((int)((struct SuspensionTravelSpec *)spec_data)->additional_travel_mm[axle_index] << 12) / 1000));
    limit = fixed_div_shift(((struct SuspState *)suspension)->travel_force_limit_q12,
                            ((struct SuspState *)suspension)->spring_rate_q12, 0);
    if (limit < ((struct SuspState *)suspension)->travel_limit_q12) {
        ((struct SuspState *)suspension)->travel_limit_q12 = limit;
    }
}

/* Rebind embedded curve pointers after copying a car. Both slip-grip curves share the same slip axis. */
void race_car_rebind_curve_pointers(unsigned int base)
{
    struct TireCurves {
        short count, reserved_before_x_ptr;
        short *x_ptr, *y_ptr;
        short xs[8], ys[8];
        short count1, reserved_before_x_ptr1;
        short *x_ptr1, *y_ptr1;
        short slip[12], grip_x[12];
        short peak_neg, peak_pos;
        short count2, reserved_before_x_ptr2;
        short *x_ptr2, *y_ptr2;
        short grip_y[12];
        short load_count, reserved_before_load_x;
        int *load_x, *load_y;
        int load_xs[4], load_ys[4];
        short camber_count, reserved_before_camber_x;
        short *camber_x, *camber_y;
        short camber_xs[4], camber_ys[4];
    };
    EngineCurve *engine = (EngineCurve *)(base + 124);
    int i;

    engine->x_ptr = engine->xs;
    engine->y_ptr = engine->ys;
    *(unsigned int *)(base + 64) = base + 72;
    *(unsigned int *)(base + 68) = base + 84;
    for (i = 0; ; ) {
        struct TireCurves *tire;
        short *slip, *grip;

        if (i >= 2)
            break;
        tire = (struct TireCurves *)(base + 404 + i++ * sizeof(*tire));
        tire->x_ptr = tire->xs;
        tire->y_ptr = tire->ys;
        do {
            slip = tire->slip;
            grip = tire->grip_x;
        } while (0);
        tire->x_ptr1 = slip;
        tire->x_ptr2 = slip;
        tire->y_ptr1 = grip;
        tire->y_ptr2 = tire->grip_y;
        tire->load_x = tire->load_xs;
        tire->load_y = tire->load_ys;
        tire->camber_x = tire->camber_xs;
        tire->camber_y = tire->camber_ys;
    }
}

/* Join negative and positive slip samples at zero, share the resulting axis between both grip curves, and record the slip at each peak longitudinal grip. */
static void race_build_tire_slip_grip_curves(unsigned char *neg_slip, unsigned char *neg_grip_x, unsigned char *neg_grip_y, int neg_count, unsigned char *pos_slip, unsigned char *pos_grip_x, unsigned char *pos_grip_y, int pos_count, void *curve_out)
{
    struct TireSlipGripCurveData {
        char reserved_before_count1[44];
        short count1;
        short reserved_before_x_ptr1;
        short *x_ptr1;
        short *y1_ptr;
        short xs[12];
        short y1s[12];
        short peak_neg;
        short peak_pos;
        short count2;
        short reserved_before_x_ptr2;
        short *x_ptr2;
        short *y2_ptr;
        short y2s[12];
    };
    int idx;
    int i;
    int max_grip;

    neg_slip[0] = 0;
    neg_grip_x[0] = 0;
    pos_slip[0] = 0;
    pos_grip_x[0] = 0;
    neg_grip_y[0] = pos_grip_y[0];

    max_grip = 0;
    ((struct TireSlipGripCurveData *)curve_out)->peak_neg = 0;
    for (i = 0; i < neg_count; i++) {
        idx = neg_count - 1 - i;
        ((struct TireSlipGripCurveData *)curve_out)->xs[idx] = (-(int)neg_slip[i] << 12) / 255;
        ((struct TireSlipGripCurveData *)curve_out)->y1s[idx] = ((int)neg_grip_x[i] << 12) / 200;
        if (((struct TireSlipGripCurveData *)curve_out)->y1s[idx] > max_grip) {
            max_grip = ((struct TireSlipGripCurveData *)curve_out)->y1s[idx];
            ((struct TireSlipGripCurveData *)curve_out)->peak_neg = ((struct TireSlipGripCurveData *)curve_out)->xs[idx];
        }
        ((struct TireSlipGripCurveData *)curve_out)->y2s[idx] = ((int)neg_grip_y[i] << 12) / 200;
    }

    max_grip = 0;
    ((struct TireSlipGripCurveData *)curve_out)->peak_pos = 0;
    for (i = 0; i < pos_count; i++) {
        int offset = i - 1;
        idx = neg_count + offset;
        ((struct TireSlipGripCurveData *)curve_out)->xs[idx] = ((int)pos_slip[i] << 12) / 255;
        ((struct TireSlipGripCurveData *)curve_out)->y1s[idx] = ((int)pos_grip_x[i] << 12) / 200;
        if (((struct TireSlipGripCurveData *)curve_out)->y1s[idx] > max_grip) {
            max_grip = ((struct TireSlipGripCurveData *)curve_out)->y1s[idx];
            ((struct TireSlipGripCurveData *)curve_out)->peak_pos = ((struct TireSlipGripCurveData *)curve_out)->xs[idx];
        }
        ((struct TireSlipGripCurveData *)curve_out)->y2s[idx] = ((int)pos_grip_y[i] << 12) / 200;
    }

    ((struct TireSlipGripCurveData *)curve_out)->count1 = neg_count + pos_count - 1;
    ((struct TireSlipGripCurveData *)curve_out)->x_ptr1 = ((struct TireSlipGripCurveData *)curve_out)->xs;
    ((struct TireSlipGripCurveData *)curve_out)->y1_ptr = ((struct TireSlipGripCurveData *)curve_out)->y1s;
    ((struct TireSlipGripCurveData *)curve_out)->count2 = neg_count + pos_count - 1;
    ((struct TireSlipGripCurveData *)curve_out)->x_ptr2 = ((struct TireSlipGripCurveData *)curve_out)->xs;
    ((struct TireSlipGripCurveData *)curve_out)->y2_ptr = ((struct TireSlipGripCurveData *)curve_out)->y2s;
}

/* Anchor the source curve at zero and convert up to eight samples into a Q10 axis and Q12 grip values. */
static void race_build_tire_grip_curve8(unsigned char *src_x, unsigned char *src_y, unsigned char count, void *out)
{
    struct Curve8 {
        short count;
        short reserved_before_x_ptr;
        short *x_ptr;
        short *y_ptr;
        short xs[8];
        short ys[8];
    };
    struct Curve8 *curve = (struct Curve8 *)out;
    int i;

    src_x[0] = 0;
    src_y[0] = 0;
    for (i = 0; i < count; i++) {
        curve->xs[i] = ((int)src_x[i] << 10) / 255;
        curve->ys[i] = ((int)src_y[i] << 12) / 200;
    }
    curve->count = count;
    curve->x_ptr = curve->xs;
    curve->y_ptr = curve->ys;
}

/* Scale tire loads into force samples and convert camber samples into angles and Q12 grip factors. */
static void race_build_tire_load_camber_curves(unsigned char *loads, unsigned char *load_grip, unsigned char load_count, unsigned char *camber_angles, unsigned char *camber_grip, unsigned char camber_count, short load_scale, int grip_scale, void *tire)
{
    struct TireLoadCamber {
        char reserved_before_load_count[144];
        short load_count;
        short reserved_before_load_axis;
        int *load_axis;
        int *load_force;
        int loads[4];
        int forces[4];
        short camber_count;
        short reserved_before_camber_axis;
        short *camber_axis;
        short *camber_factor;
        short angles[4];
        short factors[4];
    };
    int i;

    loads[0] = 0;
    for (i = 0; ; i++) {
        int x;
        if (i >= load_count)
            break;
        x = (load_scale * (((int)loads[i] * 3211280) / 4096)) >> 12;
        ((struct TireLoadCamber *)tire)->loads[i] = x;
        ((struct TireLoadCamber *)tire)->forces[i] = (fixed_mul_q12_trunc(grip_scale, x) * load_grip[i]) / 200;
    }
    ((struct TireLoadCamber *)tire)->load_count = load_count;
    ((struct TireLoadCamber *)tire)->load_axis = ((struct TireLoadCamber *)tire)->loads;
    ((struct TireLoadCamber *)tire)->load_force = ((struct TireLoadCamber *)tire)->forces;

    camber_angles[0] = 0;
    for (i = 0; i < camber_count; i++) {
        ((struct TireLoadCamber *)tire)->angles[i] = ((int)camber_angles[i] * 227) / 255;
        ((struct TireLoadCamber *)tire)->factors[i] = ((int)camber_grip[i] << 12) / 200;
    }
    ((struct TireLoadCamber *)tire)->camber_count = camber_count;
    ((struct TireLoadCamber *)tire)->camber_axis = ((struct TireLoadCamber *)tire)->angles;
    ((struct TireLoadCamber *)tire)->camber_factor = ((struct TireLoadCamber *)tire)->factors;
}


struct CarPhys {
    int front_extent;
    int rear_extent;
    short body_width;
    short body_height;
    short front_axle_distance;
    short rear_axle_distance;
    short wheelbase;
    short weighted_track;
    short rear_weight_q12;
    short front_weight_q12;
    short front_half_track;
    short rear_half_track;
    unsigned char reserved_before_grip_group;
    unsigned char grip_group;
    short lateral_transfer;
    short longitudinal_transfer;
    short ride_height;
    short front_height;
    short rear_height;
    short mass;
    short inverse_mass;
    short inverse_sprung_mass;
    short center_offset;
    int reference_grip;
    short inverse_reference_grip;
    short inverse_grip;
    short steering_angle;
    short steering_rate_limit;
    short steering_curve_count;
    short reserved_before_steering_speed_axis;
    short *steering_speed_axis;
    short *steering_angle_axis;
    short steering_speeds[6];
    short steering_angles[6];
    short peak_slip_angle;
    short steering_rate;
    short inner_steer_scale;
    short outer_steer_scale;
    int inverse_inertia;
    int front_pitch_gain;
    int rear_pitch_gain;
    int front_roll_gain;
    int rear_roll_gain;
    unsigned char engine[176];
    struct {
        unsigned char reserved_before_unsprung_mass[48];
        short unsprung_mass;
        short unsprung_weight;
    } susp[2];
    struct {
        unsigned char reserved_before_curve[108];
        unsigned char curve[108];
    } tire[2];
    int reserved_before_surface_scale_q8;
    short surface_scale_q8[8];
    short inverse_surface_scale_q8[8];
    short front_camber;
    short rear_camber;
    short toe[2];
    unsigned char gears[116];
    short wheel_mass[2];
    short reserved_before_front_load_scale[2];
    short front_load_scale;
    short rear_load_scale;
    unsigned char reserved_before_axle_scale[36];
    int axle_scale[2];
    int rear_scale;
    int reserved_before_axle_setting_q12;
    int axle_setting_q12[2];
    short wheel_mass_ratio[2];
    int weight;
    int front_sprung_weight;
    int rear_sprung_weight;
    int drag_area;
    int front_downforce_area;
    int rear_downforce_area;
    short lateral_wear[2];
    short slip_wear[2];
    int traction_gain;
    short traction_scale;
    short traction_bias;
    short wheel_limit_rate;
    short wheel_limit_threshold;
};
struct CarSpec {
    unsigned char reserved_before_front_extent_mm[8];
    short front_extent_mm;
    short rear_extent_mm;
    short width_mm;
    short height_mm;
    short wheelbase_mm;
    unsigned char front_weight_percent;
    unsigned char reserved_before_front_track_mm;
    short front_track_mm;
    short rear_track_mm;
    unsigned char reserved_before_front_setting_tenths[22];
    unsigned char front_setting_tenths;
    unsigned char rear_setting_tenths;
    unsigned char reserved_before_steering_point_count[20];
    unsigned char steering_point_count;
    unsigned char steering_speeds[6];
    unsigned char steering_angles[6];
    unsigned char reserved_before_yaw_inertia[6];
    unsigned char yaw_inertia;
    unsigned char pitch_inertia;
    unsigned char roll_inertia;
    short mass_kg;
    unsigned char reserved_before_steering_angle_degrees[2];
    unsigned char steering_angle_degrees;
    unsigned char steering_rate_degrees;
    unsigned char front_scale;
    unsigned char rear_scale;
    unsigned char drag_percent;
    unsigned char rear_scale_base;
    unsigned char reserved_before_front_camber[8];
    unsigned char front_camber;
    unsigned char rear_camber;
    unsigned char front_suspension[12];
    unsigned char rear_suspension[12];
    unsigned char front_grip;
    unsigned char rear_grip;
    unsigned char front_downforce;
    unsigned char rear_downforce;
    unsigned char tire_group;
    unsigned char reserved_before_front_grip_count[3];
    unsigned char front_grip_count;
    unsigned char front_grip_x[8];
    unsigned char front_grip_y[8];
    unsigned char rear_grip_count;
    unsigned char rear_grip_x[8];
    unsigned char rear_grip_y[8];
    unsigned char front_negative_count;
    unsigned char front_negative_slip[6];
    unsigned char front_negative_grip_x[6];
    unsigned char front_negative_grip_y[6];
    unsigned char front_positive_count;
    unsigned char front_positive_slip[6];
    unsigned char front_positive_grip_x[6];
    unsigned char front_positive_grip_y[6];
    unsigned char rear_negative_count;
    unsigned char rear_negative_slip[6];
    unsigned char rear_negative_grip_x[6];
    unsigned char rear_negative_grip_y[6];
    unsigned char rear_positive_count;
    unsigned char rear_positive_slip[6];
    unsigned char rear_positive_grip_x[6];
    unsigned char rear_positive_grip_y[6];
    unsigned char reserved_before_front_height_mm[26];
    unsigned char front_height_mm;
    unsigned char rear_height_mm;
    unsigned char steering_rate_tens;
    unsigned char reserved_before_front_load_count;
    unsigned char front_load_count;
    unsigned char front_load_axis[4];
    unsigned char front_load_grip[4];
    unsigned char rear_load_count;
    unsigned char rear_load_axis[4];
    unsigned char rear_load_grip[4];
    unsigned char front_camber_count;
    unsigned char front_camber_axis[4];
    unsigned char front_camber_grip[4];
    unsigned char rear_camber_count;
    unsigned char rear_camber_axis[4];
    unsigned char rear_camber_grip[4];
    unsigned char reserved_before_front_grip_percent[64];
    unsigned char front_grip_percent;
    unsigned char rear_grip_percent;
    unsigned char reserved_before_front_damper_percent[12];
    unsigned char front_damper_percent;
    unsigned char rear_damper_percent;
    unsigned char toe_bias[2];
    unsigned char reserved_before_surface_percent[2];
    unsigned char surface_percent[8];
    unsigned char reserved_before_traction_scale_tenths[8];
    unsigned char traction_scale_tenths;
    unsigned char traction_bias_percent;
    unsigned char traction_gain_tenths;
    unsigned char wheel_limit_rate_percent;
    unsigned char wheel_limit_threshold_percent;
};

/* Converts millimeter body dimensions, weight distribution, suspension, gear
 * ratios, and tire curves from a car spec into Q12 runtime simulation units. */
static int race_car_build_physics_from_spec(struct CarPhys *car, struct CarSpec *spec, int slot, int build_flags, int options)
{
    int axle_grip[2];
    int grip_percent[2];
    int shared_i;
    int shared_tmp;

    ((void (*)(void *, int))race_car_set_setup_options)(car, options);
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

    build_engine_curve(spec, car->engine, build_flags);
    race_build_transmission_data((struct DriveSpec *)spec, (struct Transmission *)car->gears, (EngineCurve *)car->engine, build_flags);
    car->grip_group = race_car_get_grip_group(car->gears[0]);

    race_build_tire_slip_grip_curves(spec->front_negative_slip, spec->front_negative_grip_x, spec->front_negative_grip_y, spec->front_negative_count,
                  spec->front_positive_slip, spec->front_positive_grip_x, spec->front_positive_grip_y, spec->front_positive_count, &car->tire[0]);
    race_build_tire_slip_grip_curves(spec->rear_negative_slip, spec->rear_negative_grip_x, spec->rear_negative_grip_y, spec->rear_negative_count,
                  spec->rear_positive_slip, spec->rear_positive_grip_x, spec->rear_positive_grip_y, spec->rear_positive_count, &car->tire[1]);

    ((void (*)(unsigned char *, unsigned char *, unsigned char, void *, int))race_build_tire_grip_curve8)(
        spec->front_grip_x, spec->front_grip_y, spec->front_grip_count, &car->tire[0], build_flags);
    ((void (*)(unsigned char *, unsigned char *, unsigned char, void *, int))race_build_tire_grip_curve8)(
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

        if (slot == 2) {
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
        c0 = race_interpolate_curve(car->tire[0].curve, 0);
        c1 = race_interpolate_curve(car->tire[1].curve, 0);
        car->reference_grip = fixed_mul_q12_trunc((c0 + c1) / 2, grip);
        car->inverse_reference_grip = fixed_div_shift(4096, car->reference_grip, 0);
    }

    ((void (*)(unsigned char *, unsigned char *, unsigned char, unsigned char *, unsigned char *, unsigned char, short, int, void *, int))race_build_tire_load_camber_curves)(
        spec->front_load_axis, spec->front_load_grip, spec->front_load_count, spec->front_camber_axis, spec->front_camber_grip, spec->front_camber_count, car->front_load_scale, axle_grip[0], &car->tire[0], build_flags);
    ((void (*)(unsigned char *, unsigned char *, unsigned char, unsigned char *, unsigned char *, unsigned char, short, int, void *, int))race_build_tire_load_camber_curves)(
        spec->rear_load_axis, spec->rear_load_grip, spec->rear_load_count, spec->rear_camber_axis, spec->rear_camber_grip, spec->rear_camber_count, car->rear_load_scale, axle_grip[1], &car->tire[1], build_flags);

    shared_tmp = fixed_mul_q12_trunc(car->body_width, car->body_height);
    car->drag_area = fixed_mul_q12_trunc(shared_tmp, fixed_mul_q12_trunc(race_aero_area_scale_q12 / 2, ((int)spec->drag_percent << 12) / 100));
    car->front_downforce_area = fixed_mul_q12_trunc(shared_tmp, fixed_mul_q12_trunc(race_aero_area_scale_q12 / 2, ((int)spec->front_downforce << 12) / 100));
    car->rear_downforce_area = fixed_mul_q12_trunc(shared_tmp, fixed_mul_q12_trunc(race_aero_area_scale_q12 / 2, ((int)spec->rear_downforce << 12) / 100));
    car->drag_area += (car->front_downforce_area + car->rear_downforce_area) / 10;

    car->axle_scale[0] = ((int)spec->front_scale * 40 * 0x9ccd) / 4096;
    car->axle_scale[1] = ((int)spec->rear_scale * 40 * 0x9ccd) / 4096;
    car->rear_scale = ((int)spec->rear_scale_base * 40 * 0x9ccd) / 4096;
    if (spec->front_scale != 0 && spec->rear_scale != 0) {
        for (shared_i = 0; shared_i < 2; shared_i++) {
            car->wheel_mass_ratio[shared_i] = fixed_div_shift(car->wheel_mass[shared_i], car->axle_scale[shared_i], 0);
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
    {
        struct CourseInfo {
            unsigned char id;
        };
        if (*(unsigned short *)((char *)get_course_entry(((struct CourseInfo *)&g_race_course_id)->id) + 8) & 4) {
            car->steering_rate = 1479;
        }
    }

    {
        unsigned char count = spec->steering_point_count;
        unsigned char *p1 = spec->steering_speeds;
        unsigned char *p2 = spec->steering_angles;
        for (shared_i = 0; shared_i < count; shared_i++) {
            car->steering_speeds[shared_i] = p1[shared_i] << 7;
            car->steering_angles[shared_i] = ((int)p2[shared_i] << 12) / 1800;
        }
        car->steering_curve_count = count;
        car->steering_speed_axis = car->steering_speeds;
        car->steering_angle_axis = car->steering_angles;
    }

    {
        int base = car->front_axle_distance + car->rear_axle_distance;
        int half_track = car->front_half_track;
        car->inner_steer_scale = rotation_atan2_i32(base, base - half_track) << 3;
        car->outer_steer_scale = rotation_atan2_i32(base, base + half_track) << 3;
    }

    car->front_camber = -(((int)spec->front_camber << 12) / 360) / 10;
    car->rear_camber = -(((int)spec->rear_camber << 12) / 360) / 10;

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
        car->front_height = ((int)spec->front_height_mm << 12) / 1000;
        car->rear_height = ((int)spec->rear_height_mm << 12) / 1000;
        car->ride_height = ((car->front_height * car->front_weight_q12) >> 12) + ((car->rear_height * car->rear_weight_q12) >> 12);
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
            car->front_sprung_weight = fixed_mul_q12_trunc(fixed_mul_q12_trunc(tmp, 0x9ccd), car->front_weight_q12);
            car->rear_sprung_weight = fixed_mul_q12_trunc(fixed_mul_q12_trunc(tmp, 0x9ccd), car->rear_weight_q12);
            ratio = fixed_div_shift(tmp, car->mass, 0);
            car->lateral_transfer = (tmp * car->lateral_transfer) >> 12;
            car->longitudinal_transfer = (ratio * car->longitudinal_transfer) >> 12;
        }
    }

    for (shared_i = 0; shared_i < 2; shared_i++) {
        ((void (*)(void *, void *, void *, int, int))race_compute_suspension_travel_limits)(car, &car->susp[shared_i], spec, shared_i, build_flags);
    }
    ((void (*)(void *, int))race_car_finalize_speed_parameters)(car, build_flags);
    return 0;
}

/* Clear slip and wear activity on all four tires, restoring initial wear and grip according to the tire-wear setting. */
void race_car_reset_tire_state(void *car_state)
{
    struct WheelTireState {
        char reserved_before_wear_active[34];
        unsigned char wear_active;
        char reserved_before_grip_factor[21];
        short grip_factor;
        short slip;
        short lateral_slip;
        unsigned char wear_delta;
        char wear_indicator;
        char reserved_before_wear[36];
        int wear;
    };
    struct CarTireReset {
        char reserved_before_wheels[1120];
        struct WheelTireState wheels[4];
    };
    struct CarTireReset *car = (struct CarTireReset *)car_state;
    int i;

    for (i = 0; ; i++) {
        struct WheelTireState *w;
        if (i >= 4)
            break;
        w = &car->wheels[i];
        w->slip = 0;
        w->lateral_slip = 0;
        if (g_race_tire_wear_enabled != 0) {
            w->wear = race_initial_tire_condition;
            if (race_initial_tire_condition < 0)
                w->wear_indicator = -63;
            else
                w->wear_indicator = 0;
            w->grip_factor = 4096 - race_tire_reset_reduction_q12[0];
        } else {
            w->wear = 0;
            w->wear_indicator = 0;
            w->grip_factor = 4096;
        }
        w->wear_delta = 0;
        w->wear_active = 0;
    }
}

/* Clear wheel angles, suspension forces, traction and surface feedback, setting each surface phase to 255. */
static void race_car_reset_wheel_state(void *car_state)
{
    struct WheelReset {
        char reserved_before_angle[12];
        short angle;
        char reserved_before_roll_angle[4];
        short roll_angle;
        char reserved_before_feedback_level[8];
        unsigned char feedback_level;
        unsigned char feedback_pan;
        unsigned char surface_phase;
        unsigned char surface_feedback;
        short tire_load_q12;
        char reserved_before_speed_scale_q12[30];
        short speed_scale_q12;
        short bump;
        short slip;
        short traction_limit;
        int spring_force;
        int damper_force;
        char reserved_after_damper_force[24];
    };
    struct CarReset {
        char reserved_before_wheels[1120];
        struct WheelReset wheels[4];
    };
    struct CarReset *car = (struct CarReset *)car_state;
    int i;

    for (i = 0; ; i++) {
        struct WheelReset *w;
        if (i >= 4)
            break;
        w = &car->wheels[i];
        w->feedback_level = 0;
        w->surface_phase = 255;
        w->feedback_pan = 0;
        w->tire_load_q12 = 0;
        w->speed_scale_q12 = 0;
        w->slip = 0;
        w->traction_limit = 0;
        w->bump = 0;
        w->roll_angle = 0;
        w->spring_force = 0;
        w->damper_force = 0;
        w->surface_feedback = 0;
        w->angle = 0;
    }
}

/* Place the chassis at the requested heading, sample contact heights and initialize wheel loads before aligning pitch and roll. */
static int race_car_place_on_track(struct PlaceCar *car, int sector, int x, int z, int heading_x, int heading_z)
{
    struct PlaceCarData *data = &car->data;
    struct PlaceVec3 pos;
    struct PlaceSurfaceQuery query;
    int flagged;
    int y;
    int i;

    car->sector = sector;
    y = race_query_track_surface_height(&g_race_context, x, z, 0x64000, &car->sector);
    flagged = 0;
    car->pos_x = x;
    car->pos_z = z;
    car->rot_x = 0;
    car->rot_z = 0;
    car->pos_y = y + car->data.ride_height;
    car->rot_y = rotation_atan2_i32(-heading_x, heading_z);
    pos.x = x << 4;
    pos.y = y << 4;
    pos.z = z << 4;
    car->track_dist = race_interpolate_distance_along_track(&g_race_context, car->sector, &pos);
    build_orientation_axes_q12(car->basis0, car->basis1, car->basis2, car->rot_x, car->rot_z, car->rot_y);
    race_compute_wheel_offsets(car);
    for (i = 0; ; i++) {
        struct PlaceWheel *w;
        int h;
        if (i >= 4)
            break;
        w = &car->wheels[i];
        query.pos.x = (car->pos_x + w->offset_x) << 4;
        query.pos.y = (car->pos_y + w->offset_y) << 4;
        query.pos.z = (car->pos_z + w->offset_z) << 4;
        query.sector = car->sector;
        race_query_track_surface(&g_race_context, &query);
        h = query.height;
        if (h != 0x7fffffff) {
            w->ground_y = h >> 4;
            w->ground_y_hi = h;
            w->surface0 = query.surface0;
            w->surface1 = query.surface1;
            flagged += query.flags & 2;
        } else {
            w->surface0 = 0;
            w->surface1 = 0;
            w->ground_y = y + w->offset_y;
            w->ground_y_hi = w->ground_y << 4;
        }
    }
    if (flagged && race_is_outside_modes_3_and_6())
        car->flags |= 0x10;
    else
        car->flags &= ~0x10;
    for (i = 0; ; i++) {
        struct PlaceWheel *w;
        int axle;
        int val;
        if (i >= 4)
            break;
        w = &car->wheels[i];
        axle = i >> 1;
        val = data->sprung_axle_weight[axle] / 2 + data->susp[axle].static_load;
        w->load = val;
        w->grip = val;
        w->suspension_travel = data->susp[axle].travel_threshold;
    }
    car->corner_buffer_index = 1;
    car_compute_world_corners(car);
    car_copy_current_corners_to_previous(car);
    car_update_ground_pose_from_wheels(car);
    car->rot_x = car->ground_pitch;
    car->rot_z = car->ground_roll;
    car->rot_x += rotation_atan2_i32(data->front_height - data->rear_height, data->wheelbase);
    build_orientation_axes_q12(car->basis0, car->basis1, car->basis2, car->rot_x, car->rot_z, car->rot_y);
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
void race_car_reset_motion_state(struct RaceCarMotion *car_state)
{
    struct WheelState {
        char reserved_before_angular_velocity[22];
        short angular_velocity;
        int speed;
        char reserved_before_speed_scale[14];
        short speed_scale;
        int previous_speed;
        int planar_velocity_y;
        char reserved_before_slip_angle[28];
        short slip_angle, gain;
        int lateral_force, drive_force, brake_force;
        short brake_input;
        char reserved_before_flags;
        unsigned char flags;
        char reserved_after_flags[4];
    };
    struct CarData {
        char reserved_before_drive_type[880];
        unsigned char drive_type;
        char reserved_before_differential_mode[9];
        unsigned char differential_mode[2];
        char reserved_after_differential_mode[228];
    };
    struct CarState {
        struct CarData data;
        struct WheelState wheels[4];
        char reserved_before_gain[10];
        short gain;
        short steer_angle;
        short steer_velocity;
        short throttle;
        short brake;
        char reserved_before_gear[4];
        unsigned char gear;
        unsigned char active;
        unsigned char differential_locked[2];
        unsigned char shift_timer;
        unsigned char clutch_state;
        short boost_gain;
        short boost_rpm[2];
        int engine_speed;
        int vector[3];
        int scaled[2];
        unsigned char variable_transmission;
        unsigned char contact_flags;
        unsigned char wall_contact_state;
        unsigned char car_contact_state;
        short contact_timer;
        unsigned char control_parameter;
        char reserved_before_lateral_load[7];
        short lateral_load;
        int counter;
        short pitch_rate;
        short roll_rate;
        short wall_normal[2];
        char reserved_before_speed[76];
        int speed;
        int acceleration;
        short rpm;
        short converted_speed;
        char reserved_before_suppress_lateral_motion[1];
        unsigned char suppress_lateral_motion;
        char reserved_before_previous_speed[70];
        short previous_speed;
        unsigned char impact_cooldown;
        unsigned char offroad_state;
        char reserved_before_full_throttle_latch[1];
        unsigned char full_throttle_latch;
        char reserved_before_countersteer[2];
        short countersteer;
        char reserved_before_throttle_output[6];
        short throttle_output;
        short steer_limit_left;
        short steer_limit_right;
        char reserved_before_engine_power[2];
        int engine_power;
        int engine_torque;
        char reserved_before_traction_control_state[1];
        unsigned char traction_control_state;
        char reserved_before_filtered_longitudinal_accel[2];
        int filtered_longitudinal_accel;
        int filtered_lateral_accel;
        int longitudinal_accel;
        int lateral_accel;
        int longitudinal_force_adjustment;
        int lateral_force_adjustment;
        int drive_force;
        short held_impact_strength;
        char reserved_before_wall_impact_strength[4];
        short wall_impact_strength;
        short impact_strength;
        short boost;
        short boost_delta;
        short previous_rpm;
        char reserved_before_engine_feedback_gain[15];
        unsigned char engine_feedback_gain;
        unsigned char engine_feedback_pitch;
        unsigned char engine_feedback_state;
        char reserved_before_vibration_timer[6];
        short vibration_timer;
        unsigned char vibration_strength;
        unsigned char impact_vibration_active;
        char reserved_before_time_scale_q12[2];
        short time_scale_q12;
        unsigned char launch_control_state;
        unsigned char launch_throttle_active;
        short steering_percent;
        unsigned char input_history[8];
        short impulse_decay_x;
        short impulse_decay_z;
        int impulse[2];
        char reserved_before_notice[4];
        unsigned char notice;
        unsigned char notice_timer;
        unsigned char driving_mode;
    };
    struct CarState *car = (struct CarState *)car_state;
    struct CarData *data = &car->data;
    unsigned int i, j;

    for (i = 0; ; i++) {
        struct WheelState *wheel;
        if (i >= 4)
            break;
        wheel = &car->wheels[i];
        wheel->slip_angle = 0;
        wheel->gain = 0;
        wheel->lateral_force = 0;
        wheel->drive_force = 0;
        wheel->brake_force = 0;
        wheel->previous_speed = 0;
        wheel->planar_velocity_y = 0;
        wheel->speed = 0;
        wheel->angular_velocity = 0;
        wheel->flags = 0;
        wheel->speed_scale = 4096;
    }
    for (i = 0; i < 2; i++) {
        car->differential_locked[i] = 0;
        if (data->differential_mode[i] == 3 || data->differential_mode[i] == 4)
            car->differential_locked[i] = 1;
        car->scaled[i] = 0;
    }
    car->variable_transmission = 0;
    if (data->drive_type == 4 || data->drive_type == 5)
        car->variable_transmission = 1;

#if GT2_HAS_RACE_TIME_SCALE
    car->time_scale_q12 = *(unsigned short *)&g_race_scale_q12;
#else
    car->time_scale_q12 = 4096;
#endif
    car->steer_angle = 0;
    car->steer_limit_left = 0;
    car->steer_limit_right = 0;
    car->counter = 0;
    car->steer_velocity = 0;
    car->steering_percent = 0;
    car->impulse_decay_x = 0;
    car->impulse_decay_z = 0;
    for (i = 0; i < 8; i++)
        car->input_history[i] = 0;
    car->vector[0] = 0;
    car->vector[1] = 0;
    car->vector[2] = 0;
    car->launch_control_state = 0;
    car->throttle = 0;
    car->throttle_output = 0;
    car->brake = 0;
    for (j = 0; j < 4; j++)
        car->wheels[j].brake_input = 0;

    car->boost_delta = -1;
    car->gear = 1;
    car->full_throttle_latch = 0;
    car->notice = 0;
    car->launch_throttle_active = 0;
    car->boost = 0;
    car->boost_gain = 0;
    car->boost_rpm[1] = 0;
    car->boost_rpm[0] = 0;
    car->previous_rpm = 0;
    car->engine_power = 0;
    car->engine_torque = 0;
    car->clutch_state = 0;
    car->impact_cooldown = 0;
    car->offroad_state = 0;
    car->converted_speed = 0;
    car->previous_speed = 0;
    car->rpm = 0;
    car->notice_timer = 0;
    car->wall_impact_strength = 0;
    car->impact_strength = 0;
    car->held_impact_strength = 0;
    car->suppress_lateral_motion = 0;
    car->vibration_strength = 0;
    car->impact_vibration_active = 0;
    car->vibration_timer = 0;
    car->engine_feedback_gain = 128;
    car->engine_feedback_pitch = 128;
    car->engine_feedback_state = 0;

    race_car_reset_wheel_state(car);

    car->speed = 0;
    car->acceleration = 0;
    car->active = 0;
    car->gain = 0;
    car->engine_speed = 0;
    car->pitch_rate = 0;
    car->roll_rate = 0;
    car->traction_control_state = 0;
    car->contact_flags = 0;
    car->shift_timer = 0;
    if (car->driving_mode || !car->control_parameter)
        car->shift_timer = race_simulation_fps / 5;

    car->filtered_longitudinal_accel = 0;
    car->filtered_lateral_accel = 0;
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
        car->impulse[i] = 0;
}

/* Initializes a rolling start from speed in km/h, matching wheel speeds, gear, engine RPM and boost. */
static void race_car_set_starting_speed(struct RaceCarMotion *car, int speed)
{
    struct RaceCarData *data = &car->data;
    int fixed_speed = speed * 1138;
    unsigned int i;

    car->counter = 0;
    for (i = 0; i < 3; i++)
        car->vector[i] = fixed_mul_q12_trunc(car->factors[i], fixed_speed);
    car->previous_speed = car->converted_speed = GT2_SPEED_HUNDREDTHS(speed);
    car->gear = select_gear_for_speed(car, fixed_speed);
    car->engine_speed = fixed_mul_q12_trunc(data->gears.ratios[car->gear], fixed_speed);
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
    car->active = 1;
    car->speed = fixed_speed;
    car->acceleration = 0;
    car->gain = 4096;
    for (i = 0; ; i++) {
        struct WheelSpeedState *wheel;
        if (i >= 4)
            break;
        wheel = &car->wheels[i];
        wheel->speed = fixed_speed;
        wheel->previous_speed = fixed_speed;
    }
    for (i = 0; i < 2; i++)
        car->scaled[i] = fixed_mul_q12_trunc(car->data.scale[i], fixed_speed);
}


/* Build the vehicle physics and initialize track placement, checkpoint validity, motion, tires and AI targets unless a recorded car is restored. */
int race_initialize_car(void *state, void *setup, int sector, int x, int y, int dx, int dy,
                  int control, int param, int mode, int options, int index, int distance)
{
    struct Car {
        char reserved_before_index[1116];
        unsigned char index;
        signed char slot;
        unsigned char mode;
        char reserved_before_distance[421];
        int distance;
        short valid;
        char reserved_before_dust_accumulator[78];
        int dust_accumulator;
        char reserved_before_checkpoint[84];
        unsigned char checkpoint;
        char reserved_before_reverse_index[1];
        unsigned char reverse_index;
        char reserved_before_finished[73];
        unsigned char finished;
        char reserved_before_countdown_active[27];
        unsigned char countdown_active;
        char reserved_before_position[55];
        unsigned char position;
        char reserved_before_notice[19];
        unsigned char notice;
        unsigned char notice_timer;
        char reserved_before_elapsed_ms[26];
        int elapsed_ms;
        char reserved_before_ai_driving_state[4];
        unsigned char ai_driving_state;
        char reserved_before_flags[4];
        unsigned char flags;
        short ai_delay;
        int ai_target_speed_q12;
        int ai_alternate_target_speed_q12;
    };
    struct RaceCarData *data = state;
    int result, failed, i, count;
    int *p;
    struct RaceContext *race;

    ((struct Car *)state)->index = index;
    ((struct Car *)state)->mode = mode;
    if (g_race_timing_mode == 1 && !index)
        control = 1;
    race_car_set_control_mode(state, control);
    result = race_car_build_physics_from_spec(data, setup, ((struct Car *)state)->slot, 0, options);
    race_car_apply_control_parameter(state, param);
    if (race_is_recorded_car_enabled() && ((struct Car *)state)->mode == 2 && race_try_load_recorded_car(state))
        return result;
    ((struct Car *)state)->flags = 0;
    failed = 0;
    if (distance)
        failed = race_compute_car_placement_at_distance(&sector, &x, &y, &dx, &dy, distance) < 0;
    race_car_place_on_track(state, sector, x, y, dx, dy);
    race_car_reset_rotation_history(state);
    race_car_reset_motion_state(state);
    race_car_reset_tire_state(state);
    car_update_time_step(state);
    if (!failed) {
        i = 0;
        race = (struct RaceContext *)&g_race_context;
        race++;
        p = race->checkpoints;
        count = *p;
        ((struct Car *)state)->checkpoint = count;
        for (;;) {
            if (i < count) {
                int next = p[1];
                if (((struct Car *)state)->distance >= next) {
                    i++;
                    p++;
                    continue;
                }
                ((struct Car *)state)->checkpoint = i;
            }
            break;
        }
        if (((struct Car *)state)->checkpoint != count)
            goto valid;
    }
    ((struct Car *)state)->checkpoint = 0;
    ((struct Car *)state)->valid = 0;
    goto initialized;
valid:
    ((struct Car *)state)->valid = 1;
initialized:
    ((struct Car *)state)->elapsed_ms = 0;
    ((struct Car *)state)->ai_driving_state = 0;
    ((struct Car *)state)->countdown_active = 0;
    ((struct Car *)state)->ai_delay = 0;
    ((struct Car *)state)->finished = 0;
    ((struct Car *)state)->dust_accumulator = 0;
    ((struct Car *)state)->notice = 0;
    ((struct Car *)state)->notice_timer = 0;
    ((struct Car *)state)->ai_target_speed_q12 = data->top_speed_q12;
    ((struct Car *)state)->ai_alternate_target_speed_q12 = data->top_speed_q12;
    ((struct Car *)state)->reverse_index = race_initial_car_reverse_index(index);
    ((struct Car *)state)->position = index + 1;
    race_set_car_course_line(state, race_select_available_course_line(6));
    if (!race_active_block(&g_race_block_base)->has_countdown && *(unsigned char *)&g_race_options)
        race_car_set_starting_speed(state, *(unsigned char *)&g_race_options);
    race_reset_car_timing_fields(state);
    return result;
}
