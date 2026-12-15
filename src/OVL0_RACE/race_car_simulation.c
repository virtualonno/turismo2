#include "car_suspension_and_gears.h"
#include "car_wheel_update_dispatch.h"
#include "angle_wrap.h"
#include "camera_path.h"
#include "car_control.h"
#include "car_update_time_step.h"
#include "gt2_config.h"
#include "gt2_timing.h"
#include "race_track_nodes.h"
#include "race_car_performance.h"
#include "race_car_simulation.h"
#include "race_car_data.h"
#include "race_hooks.h"
#include "race_input_control.h"
#include "race_progress.h"
#include <memory.h>

static short steering_input[9] = { 0, 512, 1024, 1536, 2048, 2560, 3072, 3584, 4096 };
static short steering_output[9] = { 0, 1720, 2600, 3160, 3510, 3730, 3880, 3980, 4096 };
struct RaceCurve race_analog_steer_curve = { 9, steering_input, steering_output };
short race_throttle_rise_rates[2] = { 4096, 4096 };
short race_throttle_fall_rates[2] = { 4096, 4096 };
short race_brake_rise_rates[2] = { 1024, 1024 };
short race_brake_fall_rates[2] = { 4096, 4096 };
short race_handbrake_rise_rates[2] = { 4096, 4096 };
short race_handbrake_fall_rates[2] = { 4096, 4096 };
#if GT2_EARLY_JP_ARCADE_LAYOUT
int g_race_scale_q12 = 4096;
#endif
unsigned char race_interpolation_output_at_10 = 16;
unsigned char race_interpolation_output_at_255 = 85;
char race_differential_type_codes[8] = "frnmhvyt";
int race_course_line_priority_by_mode[9] = { -1, 33947904, 100794371, 50332417, 131334, -252, -256, 393471, 197121 };
unsigned char race_course_line_setup_order[8] = { 6, 0, 1, 2, 5, 3, 4, 0 };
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
int g_race_elapsed_time = 0;
unsigned char g_race_lap_split_crossing_state = 0;
unsigned char g_race_finish_check_state = 0;

struct RaceFlagState {
    char pad[1546];
    short value;
    char pad2[13];
    char flag;
};

int *g_race_course_lines __attribute__((section(".sbss"))) = 0;
int race_simulation_step_q16 __attribute__((section(".sbss"))) = 0;
int race_simulation_fps __attribute__((section(".sbss"))) = 0;
signed char g_race_car_rank_order[8];
int g_race_resistance_curve[4];

struct WheelSpeedState {
    char pad[24];
    int speed;
    char pad2[16];
    int previous_speed;
    char pad3[56];
};

struct RaceCarMotion {
    struct RaceCarData data;
    struct WheelSpeedState wheels[4];
    char pad4[10];
    short gain;
    char pad5[12];
    unsigned char gear;
    unsigned char active;
    char pad6[4];
    short boost_gain;
    short boost_rpm[2];
    int engine_speed;
    int vector[3];
    int scaled[2];
    char pad7[8];
    unsigned short field_644;
    char pad7b[2];
    unsigned short field_648;
    char pad7c[2];
    int counter;
    char pad8[24];
    short factors[3];
    char pad9[54];
    int speed;
    int acceleration;
    short rpm;
    short converted_speed;
    char pad10[72];
    short previous_speed;
    char pad_6fa[14];
    short field_708;
    char pad_70a[48];
    unsigned short field_73a;
    unsigned short field_73c;
    char pad12[4];
    short boost;
    short boost_delta;
    unsigned short previous_rpm;
    unsigned short field_748;
    unsigned short field_74a;
    unsigned short field_74c;
    unsigned short field_74e;
    char pad13[2];
    unsigned short field_752;
    char pad14[5];
    unsigned char boost_level;
    char pad15[44];
    unsigned char driving_mode;
};

int fixed_mul_q12_trunc(int, int);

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

static void race_car_set_setup_options(unsigned char *state, unsigned char value)
{
    state[0x1c] = value;
}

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

#if GT2_STANDARD_LAYOUT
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
    unsigned char pad_0x0[1117];
    char field_0x45d;
    unsigned char pad_0x45e[484];
    unsigned char field_0x642;
} RaceCarModeFlagView;

static void race_car_apply_control_parameter(RaceCarModeFlagView *arg1, int arg2)
{
    switch (arg1->field_0x45d) {
    case 0:
        arg1->field_0x642 = arg2;
        break;
    case 2:
        arg1->field_0x642 = 0;
        break;
    }
}

extern int fixed_div_shift(int a, int b, int shift);
extern int ComputeSquareRoot(int, int);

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

static unsigned int race_interpolate_spring_rate(unsigned int arg1)
{
    unsigned int rate_at_10;
    int interpolation_numerator;
    unsigned int spring_rate;

    rate_at_10 = race_interpolation_output_at_10;
    interpolation_numerator = ((int)arg1 - 10) * ((int)(unsigned int)race_interpolation_output_at_255 - (int)rate_at_10);
    spring_rate = rate_at_10 + interpolation_numerator / 245;
    return spring_rate;
}

static void race_init_axle_suspension_parameters(void *arg1, unsigned char *arg2, unsigned char arg3, int arg4)
{
    struct SuspInitOut {
        char pad0[12];
        int spring_rate;
        int bound[3];
        int rebound[3];
        int field_28;
        int field_2c;
        short unsprung_mass;
        short unsprung_weight;
    };
    struct SuspInitOut *out = (struct SuspInitOut *)arg1;
    int scale;
    short d, f;
    int e, g;

    out->spring_rate = race_interpolate_spring_rate(arg2[0]) * 3920;

    scale = (100 << 12) / (int)arg3;

    d = ((int)arg2[4] << 12) / 100;
    e = ((int)arg2[5] * 20 * 0x9ccd) / 4096;
    f = ((int)arg2[6] << 12) / 100;
    g = ((int)arg2[7] * 20 * 0x9ccd) / 4096;
    d = fixed_mul_q12_trunc(scale, d);
    f = fixed_mul_q12_trunc(scale, f);
    ((void (*)(int *, int *, int *, short, int, short, int, int, const char *))race_fit_damper_curve)(
        &out->bound[0], &out->bound[1], &out->bound[2],
        d, e, f, g, arg4, "Front/Bound");

    d = ((int)arg2[8] << 12) / 100;
    e = ((int)arg2[9] * 20 * 0x9ccd) / 4096;
    f = ((int)arg2[10] << 12) / 100;
    g = ((int)arg2[11] * 20 * 0x9ccd) / 4096;
    d = fixed_mul_q12_trunc(scale, d);
    f = fixed_mul_q12_trunc(scale, f);
    ((void (*)(int *, int *, int *, short, int, short, int, int, const char *))race_fit_damper_curve)(
        &out->rebound[0], &out->rebound[1], &out->rebound[2],
        d, e, f, g, arg4, "Front/Rebound");

    out->field_28 = ((int)arg2[1] * 40 * 0x9ccd) / 4096;
    out->field_2c = ((int)arg2[2] * 400 * 0x9ccd) / 4096;
    out->unsprung_mass = arg2[3];
    out->unsprung_weight = ((int)arg2[3] * 4 * 0x9ccd) / 16384;
}

static void race_compute_suspension_travel_limits(void *car_data, void *suspension, void *spec_data, int axle_index)
{
    struct CarBase {
        char pad0[36];
        short ride_height_q12[2];
        char pad28[956];
        short wheel_radius_q12[2];
        char pad3e8[76];
        int sprung_axle_weight_q12[2];
    };
    struct SuspState {
        short travel_threshold_q12;
        short travel_reference_q12;
        short travel_limit_q12;
        short field_06;
        short static_position_q12;
        short static_deflection_q12;
        int spring_rate_q12;
        char pad10[34];
        short travel_force_limit_q12;
    };
    struct SpecData {
        char pad0[414];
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
    val = ((int)((struct SpecData *)spec_data)->travel_threshold_mm[axle_index] << 12) / 1000;
    if (((struct CarBase *)car_data)->ride_height_q12[axle_index] < val) {
        val = ((struct CarBase *)car_data)->ride_height_q12[axle_index];
    }
    ((struct SuspState *)suspension)->travel_threshold_q12 = ((struct SuspState *)suspension)->travel_reference_q12 + val;
    ((struct SuspState *)suspension)->travel_limit_q12 =
        ((struct SuspState *)suspension)->travel_reference_q12 +
        (((struct CarBase *)car_data)->ride_height_q12[axle_index] +
         (((int)((struct SpecData *)spec_data)->additional_travel_mm[axle_index] << 12) / 1000));
    limit = fixed_div_shift(((struct SuspState *)suspension)->travel_force_limit_q12,
                            ((struct SuspState *)suspension)->spring_rate_q12, 0);
    if (limit < ((struct SuspState *)suspension)->travel_limit_q12) {
        ((struct SuspState *)suspension)->travel_limit_q12 = limit;
    }
}

void race_car_rebind_curve_pointers(unsigned int base)
{
    struct TireCurves {
        short count, pad2;
        short *x_ptr, *y_ptr;
        short xs[8], ys[8];
        short count1, pad2e;
        short *x_ptr1, *y_ptr1;
        short slip[12], grip_x[12];
        short peak_neg, peak_pos;
        short count2, pad6e;
        short *x_ptr2, *y_ptr2;
        short grip_y[12];
        short load_count, pad92;
        int *load_x, *load_y;
        int load_xs[4], load_ys[4];
        short camber_count, padbe;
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

static void race_build_tire_slip_grip_curves(unsigned char *neg_slip, unsigned char *neg_grip_x, unsigned char *neg_grip_y, int neg_count,
                   unsigned char *pos_slip, unsigned char *pos_grip_x, unsigned char *pos_grip_y, int pos_count,
                   void *curve_out)
{
    struct TireCurveData {
        char pad0[44];
        short count1;
        short pad2e;
        short *x_ptr1;
        short *y1_ptr;
        short xs[12];
        short y1s[12];
        short peak_neg;
        short peak_pos;
        short count2;
        short pad6e;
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
    ((struct TireCurveData *)curve_out)->peak_neg = 0;
    for (i = 0; i < neg_count; i++) {
        idx = neg_count - 1 - i;
        ((struct TireCurveData *)curve_out)->xs[idx] = (-(int)neg_slip[i] << 12) / 255;
        ((struct TireCurveData *)curve_out)->y1s[idx] = ((int)neg_grip_x[i] << 12) / 200;
        if (((struct TireCurveData *)curve_out)->y1s[idx] > max_grip) {
            max_grip = ((struct TireCurveData *)curve_out)->y1s[idx];
            ((struct TireCurveData *)curve_out)->peak_neg = ((struct TireCurveData *)curve_out)->xs[idx];
        }
        ((struct TireCurveData *)curve_out)->y2s[idx] = ((int)neg_grip_y[i] << 12) / 200;
    }

    max_grip = 0;
    ((struct TireCurveData *)curve_out)->peak_pos = 0;
    for (i = 0; i < pos_count; i++) {
        int offset = i - 1;
        idx = neg_count + offset;
        ((struct TireCurveData *)curve_out)->xs[idx] = ((int)pos_slip[i] << 12) / 255;
        ((struct TireCurveData *)curve_out)->y1s[idx] = ((int)pos_grip_x[i] << 12) / 200;
        if (((struct TireCurveData *)curve_out)->y1s[idx] > max_grip) {
            max_grip = ((struct TireCurveData *)curve_out)->y1s[idx];
            ((struct TireCurveData *)curve_out)->peak_pos = ((struct TireCurveData *)curve_out)->xs[idx];
        }
        ((struct TireCurveData *)curve_out)->y2s[idx] = ((int)pos_grip_y[i] << 12) / 200;
    }

    ((struct TireCurveData *)curve_out)->count1 = neg_count + pos_count - 1;
    ((struct TireCurveData *)curve_out)->x_ptr1 = ((struct TireCurveData *)curve_out)->xs;
    ((struct TireCurveData *)curve_out)->y1_ptr = ((struct TireCurveData *)curve_out)->y1s;
    ((struct TireCurveData *)curve_out)->count2 = neg_count + pos_count - 1;
    ((struct TireCurveData *)curve_out)->x_ptr2 = ((struct TireCurveData *)curve_out)->xs;
    ((struct TireCurveData *)curve_out)->y2_ptr = ((struct TireCurveData *)curve_out)->y2s;
}

static void race_build_tire_grip_curve8(unsigned char *src_x, unsigned char *src_y, unsigned char count, void *out)
{
    struct Curve8 {
        short count;
        short pad2;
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

static void race_build_tire_load_camber_curves(unsigned char *arg1, unsigned char *arg2, unsigned char arg3,
                   unsigned char *arg4, unsigned char *arg5, unsigned char arg6,
                   short arg7, int arg8, void *arg9)
{
    struct TireLoadCamber {
        char pad0[144];
        short count1;
        short pad92;
        int *x_ptr1;
        int *y_ptr1;
        int xs1[4];
        int ys1[4];
        short count2;
        short padbe;
        short *x_ptr2;
        short *y_ptr2;
        short xs2[4];
        short ys2[4];
    };
    int i;

    arg1[0] = 0;
    for (i = 0; ; i++) {
        int x;
        if (i >= arg3)
            break;
        x = (arg7 * (((int)arg1[i] * 3211280) / 4096)) >> 12;
        ((struct TireLoadCamber *)arg9)->xs1[i] = x;
        ((struct TireLoadCamber *)arg9)->ys1[i] = (fixed_mul_q12_trunc(arg8, x) * arg2[i]) / 200;
    }
    ((struct TireLoadCamber *)arg9)->count1 = arg3;
    ((struct TireLoadCamber *)arg9)->x_ptr1 = ((struct TireLoadCamber *)arg9)->xs1;
    ((struct TireLoadCamber *)arg9)->y_ptr1 = ((struct TireLoadCamber *)arg9)->ys1;

    arg4[0] = 0;
    for (i = 0; i < arg6; i++) {
        ((struct TireLoadCamber *)arg9)->xs2[i] = ((int)arg4[i] * 227) / 255;
        ((struct TireLoadCamber *)arg9)->ys2[i] = ((int)arg5[i] << 12) / 200;
    }
    ((struct TireLoadCamber *)arg9)->count2 = arg6;
    ((struct TireLoadCamber *)arg9)->x_ptr2 = ((struct TireLoadCamber *)arg9)->xs2;
    ((struct TireLoadCamber *)arg9)->y_ptr2 = ((struct TireLoadCamber *)arg9)->ys2;
}

static void race_build_transmission_data(void *, void *, void *, int);
static int race_find_peak_front_lateral_force_angle(void *);
int fixed_sum_products_q12_trunc64_shift();
extern void *get_course_entry(int);
extern int rotation_atan2_i32(int, int);
extern int g_race_course_id;
extern struct CarSetup g_race_options;
struct RaceSlipParam {
    unsigned char pad0[36];
    short f24;
    short pad26;
};
extern struct RaceSlipParam g_race_tire_slip_params[4];

static int race_car_build_physics_from_spec(void *arg1, void *arg2, int arg3, int arg4, int arg5)
{
    struct CarPhys {
        int f00;
        int f04;
        short f08;
        short f0a;
        short f0c;
        short f0e;
        short f10;
        short f12;
        short f14;
        short f16;
        short f18;
        short f1a;
        unsigned char f1c;
        unsigned char f1d;
        short f1e;
        short f20;
        short f22;
        short f24;
        short f26;
        short f28;
        short f2a;
        short f2c;
        short f2e;
        int f30;
        short f34;
        short f36;
        short f38;
        short f3a;
        short f3c;
        short pad3e;
        short *f40;
        short *f44;
        short f48[6];
        short f54[6];
        short f60;
        short f62;
        short f64;
        short f66;
        int f68;
        int f6c;
        int f70;
        int f74;
        int f78;
        unsigned char engine[176];
        struct {
            unsigned char pad0[48];
            short f30;
            short f32;
        } susp[2];
        struct {
            unsigned char pad0[108];
            unsigned char curve[108];
        } tire[2];
        int pad344;
        short f348[8];
        short f358[8];
        short f368;
        short f36a;
        short f36c[2];
        unsigned char gears[116];
        short f3e4[2];
        short pad3e8[2];
        short f3ec;
        short f3ee;
        unsigned char pad3f0[36];
        int f414[2];
        int f41c;
        int pad420;
        int f424[2];
        short f42c[2];
        int f430;
        int f434;
        int f438;
        int f43c;
        int f440;
        int f444;
        short f448[2];
        short f44c[2];
        int f450;
        short f454;
        short f456;
        short f458;
        short f45a;
    };
    struct CarSpec {
        unsigned char pad0[8];
        short f08;
        short f0a;
        short f0c;
        short f0e;
        short f10;
        unsigned char f12;
        unsigned char pad13;
        short f14;
        short f16;
        unsigned char pad18[22];
        unsigned char f2e;
        unsigned char f2f;
        unsigned char pad30[20];
        unsigned char f44;
        unsigned char f45[6];
        unsigned char f4b[6];
        unsigned char pad51[6];
        unsigned char f57;
        unsigned char f58;
        unsigned char f59;
        short f5a;
        unsigned char pad5c[2];
        unsigned char f5e;
        unsigned char f5f;
        unsigned char f60;
        unsigned char f61;
        unsigned char f62;
        unsigned char f63;
        unsigned char pad64[8];
        unsigned char f6c;
        unsigned char f6d;
        unsigned char f6e[12];
        unsigned char f7a[12];
        unsigned char f86;
        unsigned char f87;
        unsigned char f88;
        unsigned char f89;
        unsigned char f8a;
        unsigned char pad8b[3];
        unsigned char f8e;
        unsigned char f8f[8];
        unsigned char f97[8];
        unsigned char f9f;
        unsigned char fa0[8];
        unsigned char fa8[8];
        unsigned char fb0;
        unsigned char fb1[6];
        unsigned char fb7[6];
        unsigned char fbd[6];
        unsigned char fc3;
        unsigned char fc4[6];
        unsigned char fca[6];
        unsigned char fd0[6];
        unsigned char fd6;
        unsigned char fd7[6];
        unsigned char fdd[6];
        unsigned char fe3[6];
        unsigned char fe9;
        unsigned char fea[6];
        unsigned char ff0[6];
        unsigned char ff6[6];
        unsigned char padfc[26];
        unsigned char f116;
        unsigned char f117;
        unsigned char f118;
        unsigned char pad119;
        unsigned char f11a;
        unsigned char f11b[4];
        unsigned char f11f[4];
        unsigned char f123;
        unsigned char f124[4];
        unsigned char f128[4];
        unsigned char f12c;
        unsigned char f12d[4];
        unsigned char f131[4];
        unsigned char f135;
        unsigned char f136[4];
        unsigned char f13a[4];
        unsigned char pad13e[64];
        unsigned char f17e;
        unsigned char f17f;
        unsigned char pad180[12];
        unsigned char f18c;
        unsigned char f18d;
        unsigned char f18e[2];
        unsigned char pad190[2];
        unsigned char f192[8];
        unsigned char pad19a[8];
        unsigned char f1a2;
        unsigned char f1a3;
        unsigned char f1a4;
        unsigned char f1a5;
        unsigned char f1a6;
    };
#define car ((struct CarPhys *)arg1)
#define spec ((struct CarSpec *)arg2)
    int arr1[2];
    int arr2[2];
    int shared_i;
    int shared_tmp;

    ((void (*)(void *, int))race_car_set_setup_options)(arg1, arg5);
    if (spec->f8a >= 5) {
        spec->f8a = 0;
    }

    {
        int ratio = spec->f12;
        car->f00 = (spec->f08 << 12) / 1000;
        car->f04 = (spec->f0a << 12) / 1000;
        car->f10 = (spec->f10 << 12) / 1000;
        car->f0e = (car->f10 * ratio) / 100;
        car->f0c = car->f10 - car->f0e;
        car->f16 = (ratio << 12) / 100;
        car->f14 = 4096 - car->f16;
        car->f2e = (car->f0e - car->f0c) / 2;
        car->f00 -= car->f2e;
        car->f04 += car->f2e;
        car->f08 = (spec->f0c << 12) / 1000;
        car->f18 = (spec->f14 << 12) / 2000;
        car->f1a = (spec->f16 << 12) / 2000;
        car->f12 = (car->f18 * ratio) / 50 + (car->f1a * (100 - ratio)) / 50;
        car->f0a = (spec->f0e << 12) / 1000;
        car->f00 -= 128;
        car->f04 -= 128;
        { int dd = (short)(car->f08 / 20); car->f08 -= dd; }
    }

    build_engine_curve(spec, car->engine, arg4);
    race_build_transmission_data(spec, car->gears, car->engine, arg4);
    car->f1d = race_car_get_grip_group(car->gears[0]);

    race_build_tire_slip_grip_curves(spec->fb1, spec->fb7, spec->fbd, spec->fb0,
                  spec->fc4, spec->fca, spec->fd0, spec->fc3, &car->tire[0]);
    race_build_tire_slip_grip_curves(spec->fd7, spec->fdd, spec->fe3, spec->fd6,
                  spec->fea, spec->ff0, spec->ff6, spec->fe9, &car->tire[1]);

    ((void (*)(unsigned char *, unsigned char *, unsigned char, void *, int))race_build_tire_grip_curve8)(
        spec->f8f, spec->f97, spec->f8e, &car->tire[0], arg4);
    ((void (*)(unsigned char *, unsigned char *, unsigned char, void *, int))race_build_tire_grip_curve8)(
        spec->fa0, spec->fa8, spec->f9f, &car->tire[1], arg4);

    car->f60 = race_find_peak_front_lateral_force_angle(car);
    if (car->f60 > 341) {
        car->f60 = 341;
    }

    {
        unsigned int ui;
        for (ui = 0; ; ui++) {
            int v;
            if (ui >= 8)
                break;
            v = spec->f192[ui];
            if (v == 0) {
                car->f348[ui] = 256;
                car->f358[ui] = 256;
            } else {
                car->f348[ui] = (v << 8) / 100;
                car->f358[ui] = 25600 / v;
            }
        }
    }

    {
        int i;
        arr1[0] = spec->f86;
        arr1[1] = spec->f87;
        for (i = 0; i < 2; i++) {
            if (arr1[i] == 0) {
                arr1[i] = 100;
            }
        }

        {
            int j;
            for (j = 0; ; j++) {
                int v;
                if (j >= 2)
                    break;
                if (arr1[j] < 175) {
                    v = ((arr1[j] - 175) << 12) / 100 + 4096;
                } else {
                    v = ((arr1[j] - 175) << 12) / 50 + 4096;
                }
                if (v < 512) {
                    v = 512;
                }
                car->f448[j] = (v * 8) / 100;
                car->f44c[j] = (v * 35) / 100;
            }
        }

        for (i = 0; i < 2; i++) {
            arr1[i] = (arr1[i] << 12) / 100;
        }

        arr2[0] = spec->f17e;
        arr2[1] = spec->f17f;
        for (i = 0; i < 2; i++) {
            if (arr2[i] == 0) {
                arr2[i] = 100;
            }
            arr1[i] = (arr2[i] * arr1[i]) / 100;
        }

        if (arg3 == 2) {
            struct CarSetupGrip {
                unsigned char pad0[4];
                unsigned char f04[4];
                unsigned char f08[4];
            };
            int idx = car->f1d;
            arr2[0] = ((struct CarSetupGrip *)&g_race_options)->f04[idx];
            arr2[1] = ((struct CarSetupGrip *)&g_race_options)->f08[idx];
            for (i = 0; i < 2; i++) {
                if (arr2[i] == 0) {
                    arr2[i] = 100;
                }
                arr1[i] = (arr2[i] * arr1[i]) / 100;
            }
        }
    }

    {
        int x = g_race_tire_slip_params[car->f1d].f24;
        int grip = fixed_mul_q12_trunc(fixed_sum_products_q12_trunc64_shift(x, arr1[0], 4096 - x, arr1[1], 0), 0x9ccd);
        short c0, c1;
        car->f36 = fixed_div_shift(4096, grip, 0);
        c0 = race_interpolate_curve(car->tire[0].curve, 0);
        c1 = race_interpolate_curve(car->tire[1].curve, 0);
        car->f30 = fixed_mul_q12_trunc((c0 + c1) / 2, grip);
        car->f34 = fixed_div_shift(4096, car->f30, 0);
    }

    ((void (*)(unsigned char *, unsigned char *, unsigned char, unsigned char *, unsigned char *, unsigned char, short, int, void *, int))race_build_tire_load_camber_curves)(
        spec->f11b, spec->f11f, spec->f11a, spec->f12d, spec->f131, spec->f12c, car->f3ec, arr1[0], &car->tire[0], arg4);
    ((void (*)(unsigned char *, unsigned char *, unsigned char, unsigned char *, unsigned char *, unsigned char, short, int, void *, int))race_build_tire_load_camber_curves)(
        spec->f124, spec->f128, spec->f123, spec->f136, spec->f13a, spec->f135, car->f3ee, arr1[1], &car->tire[1], arg4);

    shared_tmp = fixed_mul_q12_trunc(car->f08, car->f0a);
    car->f43c = fixed_mul_q12_trunc(shared_tmp, fixed_mul_q12_trunc(race_aero_area_scale_q12 / 2, ((int)spec->f62 << 12) / 100));
    car->f440 = fixed_mul_q12_trunc(shared_tmp, fixed_mul_q12_trunc(race_aero_area_scale_q12 / 2, ((int)spec->f88 << 12) / 100));
    car->f444 = fixed_mul_q12_trunc(shared_tmp, fixed_mul_q12_trunc(race_aero_area_scale_q12 / 2, ((int)spec->f89 << 12) / 100));
    car->f43c += (car->f440 + car->f444) / 10;

    car->f414[0] = ((int)spec->f60 * 40 * 0x9ccd) / 4096;
    car->f414[1] = ((int)spec->f61 * 40 * 0x9ccd) / 4096;
    car->f41c = ((int)spec->f63 * 40 * 0x9ccd) / 4096;
    if (spec->f60 != 0 && spec->f61 != 0) {
        for (shared_i = 0; shared_i < 2; shared_i++) {
            car->f42c[shared_i] = fixed_div_shift(car->f3e4[shared_i], car->f414[shared_i], 0);
        }
    }

    {
        int i;
        for (i = 0; ; i++) {
            int v;
            if (i >= 2)
                break;
            if (i == 0) {
                v = spec->f2e;
            } else {
                v = spec->f2f;
            }
            car->f424[i] = (v << 12) / 10;
        }
    }

    car->f458 = ((int)spec->f1a5 << 12) / 100;
    car->f45a = ((int)spec->f1a6 << 12) / 100;
    car->f454 = ((int)spec->f1a2 << 12) / 10;
    car->f456 = ((int)spec->f1a3 << 12) / 100;
    car->f450 = ((int)spec->f1a4 << 12) / 10;

    car->f38 = ((int)spec->f5e << 12) / 360;
    car->f3a = ((int)spec->f5f << 12) / 360;
    car->f62 = ((int)spec->f118 * 10 << 12) / 360;
    {
        struct CourseInfo {
            unsigned char id;
        };
        if (*(unsigned short *)((char *)get_course_entry(((struct CourseInfo *)&g_race_course_id)->id) + 8) & 4) {
            car->f62 = 1479;
        }
    }

    {
        unsigned char count = spec->f44;
        unsigned char *p1 = spec->f45;
        unsigned char *p2 = spec->f4b;
        for (shared_i = 0; shared_i < count; shared_i++) {
            car->f48[shared_i] = p1[shared_i] << 7;
            car->f54[shared_i] = ((int)p2[shared_i] << 12) / 1800;
        }
        car->f3c = count;
        car->f40 = car->f48;
        car->f44 = car->f54;
    }

    {
        int base = car->f0c + car->f0e;
        int half_track = car->f18;
        car->f64 = rotation_atan2_i32(base, base - half_track) << 3;
        car->f66 = rotation_atan2_i32(base, base + half_track) << 3;
    }

    car->f368 = -(((int)spec->f6c << 12) / 360) / 10;
    car->f36a = -(((int)spec->f6d << 12) / 360) / 10;

    {
        unsigned int ui;
        for (ui = 0; ui < 2; ui++) {
            car->f36c[ui] = spec->f18e[ui] - 128;
        }
    }

    if (spec->f57 != 0) {
        car->f68 = fixed_div_shift(652, race_clamp_scaled_spec_f57(spec->f57 * 400), 7);
    }
    if (spec->f58 != 0) {
        shared_tmp = spec->f58 * 400;
        car->f6c = fixed_div_shift(car->f0c, shared_tmp, 4);
        car->f70 = fixed_div_shift(car->f0e, shared_tmp, 4);
    }
    if (spec->f59 != 0) {
        shared_tmp = race_clamp_scaled_spec_f59(spec->f59 * 400);
        car->f74 = fixed_div_shift(car->f18, shared_tmp, 4);
        car->f78 = fixed_div_shift(car->f1a, shared_tmp, 4);
    }

    race_init_axle_suspension_parameters(&car->susp[0], spec->f6e, spec->f18c, arg4);
    race_init_axle_suspension_parameters(&car->susp[1], spec->f7a, spec->f18d, arg4);

    {
        int tmp;
        short s;
        car->f24 = ((int)spec->f116 << 12) / 1000;
        car->f26 = ((int)spec->f117 << 12) / 1000;
        car->f22 = ((car->f24 * car->f16) >> 12) + ((car->f26 * car->f14) >> 12);
        tmp = car->f22;
        if (tmp > 819) {
            tmp = 819;
        }
        s = ((((unsigned short)(((tmp - 225) * 230) / 594 + 50)) - 150) << 12) / 1000;
        if (s < 0) {
            s = 0;
        }
        s += car->f22;
        car->f1e = fixed_div_shift(s, car->f12, 0) / 2;
        car->f20 = fixed_div_shift(s, car->f10, 0) / 2;
    }

    {
        int tmp;
        int w = race_adjust_low_spec_f5a(spec->f5a);
        car->f28 = w << 2;
        car->f2a = fixed_div_shift(4096, car->f28, 0);
        car->f430 = fixed_mul_q12_trunc(car->f28, 0x9ccd);
        tmp = car->f28 - ((car->susp[0].f30 + car->susp[1].f30) << 1);
        if (tmp > 0) {
            int ratio;
            car->f2c = fixed_div_shift(4096, tmp, 0);
            car->f434 = fixed_mul_q12_trunc(fixed_mul_q12_trunc(tmp, 0x9ccd), car->f16);
            car->f438 = fixed_mul_q12_trunc(fixed_mul_q12_trunc(tmp, 0x9ccd), car->f14);
            ratio = fixed_div_shift(tmp, car->f28, 0);
            car->f1e = (tmp * car->f1e) >> 12;
            car->f20 = (ratio * car->f20) >> 12;
        }
    }

    for (shared_i = 0; shared_i < 2; shared_i++) {
        ((void (*)(void *, void *, void *, int, int))race_compute_suspension_travel_limits)(car, &car->susp[shared_i], spec, shared_i, arg4);
    }
    ((void (*)(void *, int))race_car_finalize_speed_parameters)(car, arg4);
#undef car
#undef spec
    return 0;
}

static void race_car_reset_tire_state(void *arg1)
{
    struct WheelTireState {
        char pad0[34];
        unsigned char f22;
        char pad23[21];
        short f38;
        short f3a;
        short f3c;
        unsigned char f3e;
        char f3f;
        char pad40[36];
        int f64;
    };
    struct CarTireReset {
        char pad[1120];
        struct WheelTireState wheels[4];
    };
    struct CarTireReset *car = (struct CarTireReset *)arg1;
    int i;

    for (i = 0; ; i++) {
        struct WheelTireState *w;
        if (i >= 4)
            break;
        w = &car->wheels[i];
        w->f3a = 0;
        w->f3c = 0;
        if (g_race_tire_wear_enabled != 0) {
            w->f64 = race_initial_tire_condition;
            if (race_initial_tire_condition < 0)
                w->f3f = -63;
            else
                w->f3f = 0;
            w->f38 = 4096 - race_tire_reset_reduction_q12[0];
        } else {
            w->f64 = 0;
            w->f3f = 0;
            w->f38 = 4096;
        }
        w->f3e = 0;
        w->f22 = 0;
    }
}

static void race_car_reset_wheel_state(void *arg1)
{
    struct WheelReset {
        char pad0[12];
        short f0c;
        char pad0e[4];
        short f12;
        char pad14[8];
        unsigned char f1c;
        unsigned char f1d;
        unsigned char f1e;
        unsigned char f1f;
        short f20;
        char pad22[30];
        short f40;
        short f42;
        short f44;
        short f46;
        int f48;
        int f4c;
        char pad50[24];
    };
    struct CarReset {
        char pad[1120];
        struct WheelReset wheels[4];
    };
    struct CarReset *car = (struct CarReset *)arg1;
    int i;

    for (i = 0; ; i++) {
        struct WheelReset *w;
        if (i >= 4)
            break;
        w = &car->wheels[i];
        w->f1c = 0;
        w->f1e = 255;
        w->f1d = 0;
        w->f20 = 0;
        w->f40 = 0;
        w->f44 = 0;
        w->f46 = 0;
        w->f42 = 0;
        w->f12 = 0;
        w->f48 = 0;
        w->f4c = 0;
        w->f1f = 0;
        w->f0c = 0;
    }
}

struct PlaceVec3 {
    int x;
    int y;
    int z;
};

struct PlaceSurfaceQuery {
    unsigned char surface0;
    unsigned char surface1;
    unsigned char flags;
    unsigned char pad3;
    unsigned short sector;
    unsigned short pad6;
    struct PlaceVec3 pos;
    int height;
};

struct PlaceSusp {
    unsigned short f00;
    char pad02[38];
    short f28;
    char pad2a[10];
};

struct PlaceCarData {
    char pad0[16];
    short f10;
    char pad12[16];
    short f22;
    short f24;
    short f26;
    char pad28[270];
    struct PlaceSusp susp[2];
    char pad19e[662];
    int f434[2];
    char pad43c[36];
};

struct PlaceWheel {
    int ground_y;
    int ground_y_hi;
    int f08;
    char pad0c[4];
    short f10;
    char pad12[2];
    unsigned char surface0;
    unsigned char surface1;
    char pad16[14];
    short offset_x;
    short offset_z;
    short offset_y;
    char pad2a[10];
    int f34;
    char pad38[48];
};

struct PlaceCar {
    struct PlaceCarData data;
    struct PlaceWheel wheels[4];
    unsigned int sector;
    int track_dist;
    char pad_608[53];
    unsigned char collision_flags;
    char pad_63e[6];
    short rot_x;
    short rot_z;
    short rot_y;
    char pad64a[18];
    int pos_x;
    int pos_z;
    int pos_y;
    short basis0[4];
    short basis1[4];
    short basis2[4];
    char pad_680[36];
    int longitudinal_velocity;
    int lateral_velocity;
    char pad_6ac[7];
    unsigned char f6b3;
    char pad6b4[64];
    short f6f4;
    short f6f6;
    char pad_6f8[142];
    unsigned char driving_mode;
    char pad_787[6];
    unsigned char f78d;
};

extern struct RaceEntries g_race_context;
struct RaceEntries {
    unsigned char pad_00[32];
    unsigned short field_20;
};

static int race_car_place_on_track(struct PlaceCar *car, int arg2, int arg3, int arg4, int arg5, int arg6)
{
    struct PlaceCarData *data = &car->data;
    struct PlaceVec3 pos;
    struct PlaceSurfaceQuery query;
    int flagged;
    int y;
    int i;

    car->sector = arg2;
    y = race_query_track_surface_height(&g_race_context, arg3, arg4, 0x64000, &car->sector);
    flagged = 0;
    car->pos_x = arg3;
    car->pos_z = arg4;
    car->rot_x = 0;
    car->rot_z = 0;
    car->pos_y = y + car->data.f22;
    car->rot_y = rotation_atan2_i32(-arg5, arg6);
    pos.x = arg3 << 4;
    pos.y = y << 4;
    pos.z = arg4 << 4;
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
        car->f78d |= 0x10;
    else
        car->f78d &= ~0x10;
    for (i = 0; ; i++) {
        struct PlaceWheel *w;
        int axle;
        int val;
        if (i >= 4)
            break;
        w = &car->wheels[i];
        axle = i >> 1;
        val = data->f434[axle] / 2 + data->susp[axle].f28;
        w->f08 = val;
        w->f34 = val;
        w->f10 = data->susp[axle].f00;
    }
    car->f6b3 = 1;
    car_compute_world_corners(car);
    car_copy_current_corners_to_previous(car);
    car_update_ground_pose_from_wheels(car);
    car->rot_x = car->f6f4;
    car->rot_z = car->f6f6;
    car->rot_x += rotation_atan2_i32(data->f24 - data->f26, data->f10);
    build_orientation_axes_q12(car->basis0, car->basis1, car->basis2, car->rot_x, car->rot_z, car->rot_y);
    race_compute_wheel_offsets(car);
    return 0;
}

static void race_car_reset_rotation_history(struct RaceCarMotion *car)
{
    car->field_752 = 0;
    car->field_74a = 0;
    car->field_73a = 0;
    car->field_74e = 0;
    car->field_73c = 0;
    car->field_748 = car->field_648;
    car->field_74c = car->field_644;
}

extern int race_simulation_fps;

static void race_car_reset_motion_state(void *arg1)
{
    struct WheelState {
        char pad0[22];
        short field_16;
        int speed;
        char pad1c[14];
        short field_2a;
        int previous_speed;
        int field_30;
        char pad34[28];
        short field_50, field_52;
        int field_54, field_58, field_5c;
        short field_60;
        char pad62;
        unsigned char field_63;
        char pad64[4];
    };
    struct CarData {
        char pad0[880];
        unsigned char field_370;
        char pad371[9];
        unsigned char field_37a[2];
        char pad37c[228];
    };
    struct CarState {
        struct CarData data;
        struct WheelState wheels[4];
        char pad600[10];
        short gain;
        short field_60c;
        short field_60e;
        short field_610;
        short field_612;
        char pad614[4];
        unsigned char gear;
        unsigned char active;
        unsigned char field_61a[2];
        unsigned char field_61c;
        unsigned char field_61d;
        short boost_gain;
        short boost_rpm[2];
        int engine_speed;
        int vector[3];
        int scaled[2];
        unsigned char field_63c;
        unsigned char field_63d;
        unsigned char field_63e;
        unsigned char field_63f;
        short field_640;
        unsigned char field_642;
        char pad643[7];
        short field_64a;
        int counter;
        short field_650;
        short field_652;
        short field_654[2];
        char pad658[76];
        int speed;
        int acceleration;
        short rpm;
        short converted_speed;
        char pad6b0[1];
        unsigned char field_6b1;
        char pad6b2[70];
        short previous_speed;
        unsigned char field_6fa;
        unsigned char field_6fb;
        char pad6fc[1];
        unsigned char field_6fd;
        char pad6fe[2];
        short field_700;
        char pad702[6];
        short field_708;
        short field_70a;
        short field_70c;
        char pad70e[2];
        int field_710;
        int field_714;
        char pad718[1];
        unsigned char field_719;
        char pad71a[2];
        int field_71c;
        int field_720;
        int field_724;
        int field_728;
        int field_72c;
        int field_730;
        int field_734;
        short field_738;
        char pad73a[4];
        short field_73e;
        short field_740;
        short boost;
        short boost_delta;
        short previous_rpm;
        char pad748[15];
        unsigned char field_757;
        unsigned char field_758;
        unsigned char field_759;
        char pad75a[6];
        short field_760;
        unsigned char field_762;
        unsigned char field_763;
        char pad764[2];
        short field_766;
        unsigned char field_768;
        unsigned char field_769;
        short field_76a;
        unsigned char field_76c[8];
        short field_774;
        short field_776;
        int field_778[2];
        char pad780[4];
        unsigned char field_784;
        unsigned char field_785;
        unsigned char field_786;
    };
    struct CarState *car = (struct CarState *)arg1;
    struct CarData *data = &car->data;
    unsigned int i, j;

    for (i = 0; ; i++) {
        struct WheelState *wheel;
        if (i >= 4)
            break;
        wheel = &car->wheels[i];
        wheel->field_50 = 0;
        wheel->field_52 = 0;
        wheel->field_54 = 0;
        wheel->field_58 = 0;
        wheel->field_5c = 0;
        wheel->previous_speed = 0;
        wheel->field_30 = 0;
        wheel->speed = 0;
        wheel->field_16 = 0;
        wheel->field_63 = 0;
        wheel->field_2a = 4096;
    }
    for (i = 0; i < 2; i++) {
        car->field_61a[i] = 0;
        if (data->field_37a[i] == 3 || data->field_37a[i] == 4)
            car->field_61a[i] = 1;
        car->scaled[i] = 0;
    }
    car->field_63c = 0;
    if (data->field_370 == 4 || data->field_370 == 5)
        car->field_63c = 1;

#if GT2_EARLY_JP_ARCADE_LAYOUT
    car->field_766 = *(unsigned short *)&g_race_scale_q12;
#else
    car->field_766 = 4096;
#endif
    car->field_60c = 0;
    car->field_70a = 0;
    car->field_70c = 0;
    car->counter = 0;
    car->field_60e = 0;
    car->field_76a = 0;
    car->field_774 = 0;
    car->field_776 = 0;
    for (i = 0; i < 8; i++)
        car->field_76c[i] = 0;
    car->vector[0] = 0;
    car->vector[1] = 0;
    car->vector[2] = 0;
    car->field_768 = 0;
    car->field_610 = 0;
    car->field_708 = 0;
    car->field_612 = 0;
    for (j = 0; j < 4; j++)
        car->wheels[j].field_60 = 0;

    car->boost_delta = -1;
    car->gear = 1;
    car->field_6fd = 0;
    car->field_784 = 0;
    car->field_769 = 0;
    car->boost = 0;
    car->boost_gain = 0;
    car->boost_rpm[1] = 0;
    car->boost_rpm[0] = 0;
    car->previous_rpm = 0;
    car->field_710 = 0;
    car->field_714 = 0;
    car->field_61d = 0;
    car->field_6fa = 0;
    car->field_6fb = 0;
    car->converted_speed = 0;
    car->previous_speed = 0;
    car->rpm = 0;
    car->field_785 = 0;
    car->field_73e = 0;
    car->field_740 = 0;
    car->field_738 = 0;
    car->field_6b1 = 0;
    car->field_762 = 0;
    car->field_763 = 0;
    car->field_760 = 0;
    car->field_757 = 128;
    car->field_758 = 128;
    car->field_759 = 0;

    race_car_reset_wheel_state(car);

    car->speed = 0;
    car->acceleration = 0;
    car->active = 0;
    car->gain = 0;
    car->engine_speed = 0;
    car->field_650 = 0;
    car->field_652 = 0;
    car->field_719 = 0;
    car->field_63d = 0;
    car->field_61c = 0;
    if (car->field_786 || !car->field_642)
        car->field_61c = race_simulation_fps / 5;

    car->field_71c = 0;
    car->field_720 = 0;
    car->field_724 = 0;
    car->field_728 = 0;
    car->field_64a = 0;
    car->field_700 = 0;
    car->field_72c = 0;
    car->field_730 = 0;
    car->field_734 = 0;
    for (i = 0; i < 2; i++)
        car->field_654[i] = 0;
    car->field_63f = 0;
    car->field_63e = 0;
    car->field_640 = 0;
    for (i = 0; i < 2; i++)
        car->field_778[i] = 0;
}

static void race_car_set_starting_speed(struct RaceCarMotion *car, int speed)
{
    struct RaceCarData *data = &car->data;
    int fixed_speed = speed * 1138;
    unsigned int i;

    car->counter = 0;
    for (i = 0; i < 3; i++)
        car->vector[i] = fixed_mul_q12_trunc(car->factors[i], fixed_speed);
#if GT2_LOCALE_US
    car->previous_speed = car->converted_speed = speed * 1000000 / 16093;
#else
    car->previous_speed = car->converted_speed = speed * 100;
#endif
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

extern unsigned char g_race_timing_mode;
extern unsigned char g_race_block_base;
static int race_compute_car_placement_at_distance(int *, int *, int *, int *, int *, int);
static unsigned int race_initial_car_reverse_index(unsigned int);
static unsigned int race_select_available_course_line(unsigned int);
static void race_set_car_course_line(void *, int);
static void race_reset_car_timing_fields(unsigned char *);

int race_initialize_car(void *state, void *setup, int sector, int x, int y, int dx, int dy,
                  int control, int param, int mode, int options, int index, int distance)
{
    struct Car {
        char pad0[1116];
        unsigned char index;
        signed char slot;
        unsigned char mode;
        char pad1119[421];
        int distance;
        short valid;
        char pad1546[78];
        int f658;
        char pad1628[84];
        unsigned char checkpoint;
        char pad1713[1];
        unsigned char f6b2;
        char pad1715[73];
        unsigned char f6fc;
        char pad1789[27];
        unsigned char f718;
        char pad1817[55];
        unsigned char position;
        char pad1873[19];
        unsigned char f764;
        unsigned char f765;
        char pad1894[26];
        int f780;
        char pad1924[4];
        unsigned char ai_driving_state;
        char pad1929[4];
        unsigned char flags;
        short f78e;
        int ai_target_speed_q12;
        int ai_alternate_target_speed_q12;
    };
    struct RaceBlock {
        char pad[36];
        int checkpoints[32];
        char rest[0xb534 - 164];
    };
    struct StateBlock {
        char pad[13];
        unsigned char mode;
        char rest[0xbf7c - 14];
    };
    struct RaceCarData *data = state;
    int result, failed, i, count;
    int *p;
    struct RaceBlock *race;
    int block;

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
        race = (struct RaceBlock *)&g_race_context;
        block = 1;
        race += block;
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
    ((struct Car *)state)->f780 = 0;
    ((struct Car *)state)->ai_driving_state = 0;
    ((struct Car *)state)->f718 = 0;
    ((struct Car *)state)->f78e = 0;
    ((struct Car *)state)->f6fc = 0;
    ((struct Car *)state)->f658 = 0;
    ((struct Car *)state)->f764 = 0;
    ((struct Car *)state)->f765 = 0;
    ((struct Car *)state)->ai_target_speed_q12 = data->top_speed_q12;
    ((struct Car *)state)->ai_alternate_target_speed_q12 = data->top_speed_q12;
    ((struct Car *)state)->f6b2 = race_initial_car_reverse_index(index);
    ((struct Car *)state)->position = index + 1;
    race_set_car_course_line(state, race_select_available_course_line(6));
    block = 1;
    if (!((struct StateBlock *)&g_race_block_base)[block].mode && *(unsigned char *)&g_race_options)
        race_car_set_starting_speed(state, *(unsigned char *)&g_race_options);
    race_reset_car_timing_fields(state);
    return result;
}

static void race_car_reset_proximity_state(unsigned int arg1)
{
    int i = 7;
    unsigned char *slot = (unsigned char *)arg1 + i;

    *(unsigned short *)(void *)(1908 + arg1) = 0;
    *(unsigned short *)(void *)(arg1 + 1898) = 0;
    for (; i >= 0; i--) {
        slot[1900] = 0;
        slot--;
    }
}

static void race_car_mark_proximity_zones(void *arg1, int x, int y, int front, int rear, int width)
{
    struct CarProxZone {
        char pad[1900];
        unsigned char prox[8];
    };
    struct CarProxZone *car = (struct CarProxZone *)arg1;

    if (x > front) {
        if (y < -width / 2) {
            car->prox[1] = 2;
        } else if (y > width / 2) {
            car->prox[2] = 2;
        } else {
            car->prox[0] = 2;
            if (y > 0) {
                car->prox[2] = 1;
            } else {
                car->prox[1] = 1;
            }
        }
    } else if (x < -rear) {
        if (y < -width / 2) {
            car->prox[5] = 2;
        } else if (y > width / 2) {
            car->prox[6] = 2;
        } else {
            car->prox[7] = 2;
            if (y > 0) {
                car->prox[6] = 1;
            } else {
                car->prox[5] = 1;
            }
        }
    } else {
        if (y < 0) {
            car->prox[3] = 2;
            if (x > 0) {
                car->prox[1] = 1;
            } else {
                car->prox[5] = 1;
            }
        } else {
            car->prox[4] = 2;
            if (x > 0) {
                car->prox[2] = 1;
            } else {
                car->prox[6] = 1;
            }
        }
    }
}

extern int fixed_mul_q12_low32_trunc(int, int);

struct RaceCarDimensions {
    int front;
    int rear;
    short half_width;
    short height;
};
struct RaceCarProximity {
    struct RaceCarDimensions dim;
    char pad0c[0x45d - 0x0c];
    signed char flag_45d;
    unsigned char flag_45e;
    char pad45f[0x628 - 0x45f];
    int vel[3];
    char pad634[0x65c - 0x634];
    int pos[3];
    short forward[3];
    short pad66e;
    short right[3];
    char pad676[0x6a4 - 0x676];
    int speed;
    char pad6a8[0x76a - 0x6a8];
    short danger;
    unsigned char prox[8];
    short slipstream;
    char pad776[0x786 - 0x776];
    unsigned char driving_mode;
    char pad787[2];
    unsigned char field_789;
    char pad78a[3];
    unsigned char track_flags;
};

static int race_update_car_pair_proximity(struct RaceCarProximity *car1, struct RaceCarProximity *car2)
{
    struct RaceCarDimensions *dim1 = &car1->dim;
    struct RaceCarDimensions *dim2 = &car2->dim;
    int dp[3];
    int dv[3];
    int fwd1, lat1, fwd2, lat2;
    int front1, rear1, width1;
    int front2, rear2, width2;
    int h1, h2;
    int dist;

    if (car1->flag_45e != 0 || car2->flag_45e != 0) {
        return 0;
    }
    if (car1->field_789 == 4 || car2->field_789 == 4) {
        return 0;
    }
    if ((car1->track_flags & 0x10) != (car2->track_flags & 0x10)) {
        return 0;
    }

    dist = race_compute_speed_from_velocity(car1->pos[0] - car2->pos[0],
                         car1->pos[1] - car2->pos[1],
                         car1->pos[2] - car2->pos[2]);
    if (dist > 0x64000) {
        return 0;
    }

    h1 = car1->dim.height;
    h2 = car2->dim.height;
    {
        int i;
        for (i = 0; i < 3; i++) {
            dp[i] = car2->pos[i] - car1->pos[i];
        }
    }
    if (dp[2] < -(h2 + 0x5000) || dp[2] > h1 + 0x5000) {
        return 0;
    }

    fwd1 = lat1 = fwd2 = lat2 = 0;
    {
        int i;
        for (i = 0; i < 3; i++) {
            fwd1 += fixed_mul_q12_low32_trunc(car1->forward[i], dp[i]);
            lat1 += fixed_mul_q12_low32_trunc(car1->right[i], dp[i]);
            fwd2 -= fixed_mul_q12_low32_trunc(car2->forward[i], dp[i]);
            lat2 -= fixed_mul_q12_low32_trunc(car2->right[i], dp[i]);
        }
    }

    front1 = dim1->front;
    rear1 = dim1->rear;
    width1 = dim1->half_width;
    front2 = dim2->front;
    rear2 = dim2->rear;
    width2 = dim2->half_width;

    if (dist <= 0x14000) {
        int front_span = front1 + rear2;
        int rear_span = rear1 + front2;
        int total_width = width1 + width2;

        race_car_mark_proximity_zones(car1, fwd1, lat1, front_span, rear_span, total_width);
        race_car_mark_proximity_zones(car2, fwd2, lat2, rear_span, front_span, total_width);

        {
            int i;
            for (i = 0; ; i++) {
                int car1_velocity_component, v2;
                if (i >= 3)
                    break;
                car1_velocity_component = car1->vel[i];
                v2 = car2->vel[i];
                dv[i] = v2 - car1_velocity_component;
            }
        }

        if (car1->flag_45d != 0 || car1->driving_mode != 0) {
            int gap = fwd1 - rear2 - front1;
            if (gap > 0) {
                int w = width1 + width2;
                if (-w < lat1 && lat1 < w) {
                    int rel_v = 0;
                    int i;
                    for (i = 0; i < 3; i++) {
                        rel_v += fixed_mul_q12_trunc(car1->forward[i], dv[i]);
                    }
                    if (rel_v < -40968) {
                        car1->danger = 4096;
                    } else if (rel_v < -1138) {
                        if ((gap << 12) / -rel_v < 12288) {
                            car1->danger = 2048;
                        }
                    }
                    if (car1->danger == 0 && gap < 8192) {
                        car1->danger = 1024;
                    }
                }
            }
        }

        if (car2->flag_45d != 0 || car2->driving_mode != 0) {
            int gap = fwd2 - rear1 - front2;
            if (gap > 0) {
                int w = width1 + width2;
                if (-w < lat2 && lat2 < w) {
                    int rel_v = 0;
                    int i;
                    for (i = 0; i < 3; i++) {
                        rel_v -= fixed_mul_q12_trunc(car2->forward[i], dv[i]);
                    }
                    if (rel_v < -40968) {
                        car2->danger = 4096;
                    } else if (rel_v < -1138) {
                        if (-((gap << 12) / rel_v) < 12288) {
                            car2->danger = 2048;
                        }
                    }
                    if (car2->danger == 0 && gap < 8192) {
                        car2->danger = 1024;
                    }
                }
            }
        }
    }

    if (car1->slipstream != 4096) {
        int speed = car2->speed;
        if (speed > 113800 && fwd2 < 0 && fwd2 > -speed && lat2 > -width2 && lat2 < width2) {
            car1->slipstream += ((long long)(speed + fwd2) << 12) / speed;
            if (car1->slipstream > 4096) {
                car1->slipstream = 4096;
            }
        }
    }

    if (car2->slipstream != 4096) {
        int speed = car1->speed;
        if (speed > 113800 && fwd1 < 0 && fwd1 > -speed && lat1 > -width1 && lat1 < width1) {
            car2->slipstream += ((long long)(speed + fwd1) << 12) / speed;
            if (car2->slipstream > 4096) {
                car2->slipstream = 4096;
            }
        }
    }

    return 0;
}

static void car_update_wall_slide_speed(void *arg1)
{
    struct CarWall {
        char pad0[0x63e];
        signed char f63e;
        unsigned char f63f;
        char pad640[0x14];
        short f654;
        short f656;
        char pad658[0x5b];
        unsigned char f6b3;
        struct {
            int x;
            int z;
        } corners[2][4];
    };
    int ny = ((struct CarWall *)arg1)->f656;
    int buf = ((struct CarWall *)arg1)->f6b3;
    int prev = 1 - buf;
    int corner = ((struct CarWall *)arg1)->f63f;
    int nx = ((struct CarWall *)arg1)->f654;
    int dx = ((struct CarWall *)arg1)->corners[buf][corner].x - ((struct CarWall *)arg1)->corners[prev][corner].x;
    int dz = ((struct CarWall *)arg1)->corners[buf][corner].z - ((struct CarWall *)arg1)->corners[prev][corner].z;

    if (fixed_sum_products_q12_trunc64_shift(-ny, dx, nx, dz, 0) <= 0) {
        int v = fixed_sum_products_q12_trunc64_shift(nx, dx, ny, dz, 0);
        int prod = v * race_simulation_fps;
        int thresh = 4096 / race_simulation_fps;
        int val = prod / 2048;

        if (val > 64) {
            val = 64;
        } else if (val < -64) {
            val = -64;
        }

        if (v > thresh || v < -thresh) {
            ((struct CarWall *)arg1)->f63e = val;
        } else {
            ((struct CarWall *)arg1)->f63e = 0;
        }
    }
}

extern unsigned short g_race_start_countdown_frames;

unsigned int race_car_test_contact(unsigned int arg1, unsigned int arg2, void *arg3, int arg4)
{
    struct CarAdvance {
        char pad0[0x63e];
        signed char f63e;
        unsigned char f63f;
        char pad640[0x8];
        short yaw;
        char pad64a[0xa];
        short f654;
        short f656;
        char pad658[0x4];
        int pos[3];
        char pad668[0x4b];
        unsigned char f6b3;
    };
    struct CarDelta {
        int pos[3];
        int yaw;
    };
    int i;
    int t;
    int corner_idx = 0;
    int hit;

    for (i = 0; i < 3; i++) {
        ((struct CarAdvance *)arg1)->pos[i] += ((struct CarDelta *)arg2)->pos[i];
    }

    ((struct CarAdvance *)arg1)->yaw += ((struct CarDelta *)arg2)->yaw;
    if (((struct CarAdvance *)arg1)->yaw >= 4096) {
        ((struct CarAdvance *)arg1)->yaw -= 4096;
    }
    if (((struct CarAdvance *)arg1)->yaw <= -4096) {
        ((struct CarAdvance *)arg1)->yaw += 4096;
    }

    if (arg4 != 1) {
        ((struct CarAdvance *)arg1)->f6b3 = 1 - ((struct CarAdvance *)arg1)->f6b3;
    }

    car_compute_world_corners((void *)arg1);
    *(int *)arg3 = 0;

    if (g_race_start_countdown_frames != 0) {
        return 0;
    }

    hit = car_probe_corner_wall_hits((void *)arg1, &t, &corner_idx);
    if (hit == 0) {
        return 0;
    }

    ((struct CarAdvance *)arg1)->f63f = corner_idx;
    switch (arg4) {
    case 0:
        ((struct CarAdvance *)arg1)->f63e = 0;
    case 1:
    case 2:
        car_update_wall_slide_speed((void *)arg1);
        break;
    }

    t = 4096 - t;
    *(int *)arg3 = t;

    for (i = 0; i < 3; i++) {
        ((struct CarAdvance *)arg1)->pos[i] -= fixed_mul_q12_low32_trunc(((struct CarDelta *)arg2)->pos[i], t);
    }

    ((struct CarAdvance *)arg1)->yaw -= fixed_mul_q12_low32_trunc(((struct CarDelta *)arg2)->yaw, t);
    if (((struct CarAdvance *)arg1)->yaw >= 4096) {
        ((struct CarAdvance *)arg1)->yaw -= 4096;
    }
    if (((struct CarAdvance *)arg1)->yaw <= -4096) {
        ((struct CarAdvance *)arg1)->yaw += 4096;
    }

    ((struct CarAdvance *)arg1)->pos[0] -= ((struct CarAdvance *)arg1)->f656 >> 4;
    ((struct CarAdvance *)arg1)->pos[1] += ((struct CarAdvance *)arg1)->f654 >> 4;

    if (arg4 != 0) {
        car_compute_world_corners((void *)arg1);
    }

    return hit;
}

static unsigned int car_resolve_wall_impact(void *arg1, int *delta, int arg3, int mode)
{
    struct Car {
        char pad[0x628];
        int velocity[3];
        char pad634[0xc];
        short impact;
        char pad642[0x12];
        short nx, ny;
        char pad658[0xa6];
        short f6fe;
        char pad700[0x40];
        short f740;
    };
    struct Course {
        char pad[0x5d2c];
        unsigned char id;
    } *course;
    struct Game {
        int pad;
        struct Course course;
    } *game;
    struct Params {
        char pad[2];
        unsigned char limit, percent;
        unsigned char alt_limit, alt_percent;
    } *params;
    int dot;
    int x = ((struct Car *)arg1)->velocity[0];
    int y = ((struct Car *)arg1)->velocity[1];
    int nx = ((struct Car *)arg1)->nx;
    int ny = ((struct Car *)arg1)->ny;
    int speed, factor, percent, threshold, impact, scale, i;
    unsigned char limit;
    int result;

    dot = fixed_sum_products_q12_trunc64_shift(x, nx, y, ny, 0);
    ((struct Car *)arg1)->velocity[0] = fixed_mul_q12_trunc(nx, dot);
    ((struct Car *)arg1)->velocity[1] = fixed_mul_q12_trunc(ny, dot);
    speed = race_compute_planar_magnitude(x, y);
    if (((struct Car *)arg1)->velocity[2] > 4096 && speed > 0) {
        factor = fixed_div_shift(dot, speed, 0);
        ((struct Car *)arg1)->velocity[2] = fixed_mul_q12_trunc(((struct Car *)arg1)->velocity[2], factor);
    }
    if (mode == 1)
        return 1;

    dot = race_compute_planar_magnitude(x - ((struct Car *)arg1)->velocity[0], y - ((struct Car *)arg1)->velocity[1]);
    game = (struct Game *)&g_race_context;
    course = &game->course;
    ((struct Car *)arg1)->f740 = 0;
    factor = 41;
    if (*(unsigned short *)(get_course_entry(course->id) + 8) & 4)
        factor = 27;
    if (speed > 2276)
        ((struct Car *)arg1)->f740 = (dot * factor) >> 12;

    *(int *)0x1f800000 = ((struct Car *)arg1)->f6fe;
    params = (struct Params *)&g_race_feedback_table;
    limit = params->limit;
    percent = params->percent;
    if (*(unsigned short *)(get_course_entry(course->id) + 8) & 4) {
        limit = params->alt_limit;
        percent = params->alt_percent;
    }
    threshold = limit * 1138;
    impact = 4096;
    if (dot <= threshold)
        impact = fixed_div_shift(dot, threshold, 0);
    if (((struct Car *)arg1)->impact < impact) {
        ((struct Car *)arg1)->impact = impact;
        scale = 4096 - impact * (100 - percent) / 100;
        for (i = 0; i < 3; i++)
            ((struct Car *)arg1)->velocity[i] = fixed_mul_q12_trunc(scale, ((struct Car *)arg1)->velocity[i]);
    }
    car_compute_scaled_motion_delta(((struct Car *)arg1), delta, arg3);
    return race_car_test_contact((unsigned int)((struct Car *)arg1), (unsigned int)delta, &result, 1);
}

extern int race_simulation_step_q16;
int fixed_mul_q16_low32_trunc(int, int);

static void race_update_car_wall_collisions(void *arg1, int count)
{
    struct WheelSlot {
        char pad0[0x22];
        unsigned char impact_damage;
        char pad1[0x68 - 0x23];
    };
    struct MotionSub {
        char pad0[0x460];
        struct WheelSlot wheels[4];
        char pad600[0x3d];
        unsigned char f63d;
        char pad63e;
        unsigned char f63f;
        short f640;
        char pad642[0xfe];
        short impact_strength_q12;
        char pad742[0x43];
        unsigned char wall_contact_result;
    };
    struct CarEntry {
        char pad0[0x2c];
        struct MotionSub motion;
        char pad_end[2880 - 0x2c - sizeof(struct MotionSub)];
    };
    struct CarEntry *cars = (struct CarEntry *)arg1;
    int i;
    struct Scratch {
        char pad[180];
        char slots[6][16];
    };
    unsigned int local_28;

    for (i = 0; ; i++) {
        struct Scratch *scratch = (struct Scratch *)0x1f800000;
        struct MotionSub *m;
        void *s;
        unsigned char res;

        if (i >= count)
            break;
        m = &cars[i].motion;
        s = scratch->slots[i];
        res = race_car_test_contact(m, s, &local_28, 0);
        m->wall_contact_result = res;
        if (res == 0) {
            m->f640 -= fixed_mul_q16_low32_trunc(race_simulation_step_q16, 1365);
            if (m->f640 < 0)
                m->f640 = 0;
            m->impact_strength_q12 = 0;
        } else {
            m->f63d |= 1;
            car_resolve_wall_impact(m, s, local_28, 0);
            if (car_get_mode_rule_class(m) == 2) {
                int diff = m->impact_strength_q12;
                diff -= 341;
                if (diff >= 0) {
                    int idx = m->f63f;
                    diff = (diff >> 3) + m->wheels[idx].impact_damage;
                    if (diff > 255)
                        diff = 255;
                    m->wheels[idx].impact_damage = diff;
                }
            }
        }
    }
}

void race_update_car_collisions(void *arg1, int count)
{
    struct CollisionBody {
        char pad[0x45c];
        unsigned char index;
        char pad45d[0x63d - 0x45d];
        unsigned char f63d;
        char pad63e[0x6fa - 0x63e];
        unsigned char f6fa;
        char pad6fb[0x73e - 0x6fb];
        short f73e;
        short impact_strength_q12;
    };
    struct CarSlot {
        char pad[0x2c];
        struct CollisionBody body;
        char rest[2880 - 0x2c - sizeof(struct CollisionBody)];
    };
    int i;

    for (i = 0; ; i++) {
        struct CollisionBody *body;
        if (i >= count)
            break;
        body = &((struct CarSlot *)arg1)[i].body;
        body->f63d = 0;
        race_car_reset_proximity_state((unsigned int)body);
    }
    race_update_car_wall_collisions(arg1, count);
    race_update_car_collision_corners(arg1, count);
    race_detect_car_pair_collisions((unsigned int)arg1, count);
    race_resolve_car_collision_impulses(arg1, count);
    race_refresh_impacted_car_corners(arg1, count);
    race_compute_car_overlap_corrections((unsigned int)arg1, count);

    for (i = 0; ; i++) {
        int j;
        if (i >= count)
            break;
        for (j = i + 1; j < count; j++)
            race_update_car_pair_proximity(&((struct CarSlot *)arg1)[i].body, &((struct CarSlot *)arg1)[j].body);
    }
    for (i = 0; ; i++) {
        struct CollisionBody *body;
        if (i >= count)
            break;
        body = &((struct CarSlot *)arg1)[i].body;
        if (body->impact_strength_q12) {
            if (body->impact_strength_q12 > 4096)
                body->impact_strength_q12 = 4096;
            if (car_get_mode_rule_class(body) == 1 && !body->f6fa && body->impact_strength_q12 > 682) {
                race_set_timed_car_state(body->index, 1);
                body->f6fa = 1;
            }
            if (body->f73e < race_simulation_fps * 3 / 5)
                body->f73e = race_simulation_fps;
        }
    }
}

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

extern void calculateGearRatios(void *, int, short *);

static int race_try_recalculate_gear_ratios(void *arg1)
{
    struct S {
        char pad0[0x18];
        short f18[8];
        char pad28[0x1aa - 0x28];
        unsigned char f1aa;
        unsigned char f1ab;
    };
    struct S *s = (struct S *)arg1;
    int val;
    int i;

    if (s->f1aa == 0 || s->f1ab == 0)
        return 0;
    if (s->f1ab == 255)
        val = 255;
    else
        val = s->f1ab * 10;
    for (i = 0; i < 8; i++)
        s->f18[i] = -1;
    calculateGearRatios(s, val, s->f18);
    return 1;
}

extern int resolve_drivetrain_settings(unsigned char *, unsigned char *, unsigned char *, short *, short *);
extern short calculate_tire_dimensions_q12(unsigned char *, int, short *, short *, short *);
extern int eval_engine_curve_clamped(void *, int);

static void race_build_transmission_data(void *arg1, void *arg2, void *arg3, int arg4)
{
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
#define spec ((struct DriveSpec *)arg1)
#define gears ((struct Transmission *)arg2)
#define eng ((EngineCurve *)arg3)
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

    ((int (*)(void *, int))race_try_recalculate_gear_ratios)(spec, arg4);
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
#undef eng
#undef gears
#undef spec
}

void race_store_car_motion_record(void *arg1, void *arg2)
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
    struct CarSnapshot *dst = (struct CarSnapshot *)arg1;
    struct CarState *src = (struct CarState *)arg2;
    int i;

    for (i = 0; i < 4; i++) {
        dst->wheels[i] = src->wheels[i].snap;
    }
    dst->body = src->body;
}

static void race_update_engine_rpm_clamped(struct RaceCarMotion *);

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

extern int fixed_mul_q12_floor64(int, int);

int race_compute_throttle_output(void *car, int effective_throttle_q12)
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

extern int fixed_mul_q16_floor64(int, int);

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
                    *(int *)0x1f800000);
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
#if GT2_EARLY_JP_ARCADE_LAYOUT
        int val = car->boost_gain - 4096;
#else
        int val = car->boost_gain - 3072;
#endif
        if (val <= 0 || torque <= 0) {
            car->boost_level = 0;
        } else {
            int level;
            if (torque >= 2352) {
                level = val;
            } else {
#if GT2_EARLY_JP_ARCADE_LAYOUT
                level = (torque * 2352) >> 12;
#else
                level = (torque * 7133) >> 12;
#endif
                level = (val * level) >> 12;
            }
#if GT2_EARLY_JP_ARCADE_LAYOUT
            level = (level * level) >> 16;
#else
            level = (level * level) >> 17;
#endif
            if (level > 255) {
                level = 255;
            }
            car->boost_level = level;
        }
    }
    return torque;
}

static unsigned int race_car_check_finish_condition(RaceCarStateView *arg1)
{
    struct RaceStateBlock {
        char pad[15];
        unsigned char laps;
        char rest[0xbf7c - 16];
    };
    struct RaceEntriesBlock {
        char pad[16];
        unsigned int *course_length;
        char rest[0xb534 - 20];
    };
    int i = 1;
    int j = 1;
    int laps;

    if (((struct RaceStateBlock *)&g_race_block_base)[i].laps == 0 || (arg1->field_0x78d & 2) != 0)
        return 0;
    if (race_check_finish_condition() != 0)
        return 1;
    laps = ((struct RaceStateBlock *)&g_race_block_base)[i].laps;
    if (arg1->field_0x604 < (*((struct RaceEntriesBlock *)&g_race_context)[j].course_length >> 1))
        laps++;
    return arg1->current_lap >= laps;
}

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

static int race_interpolate_scaled_range_q12(void *arg1, int arg2)
{
    struct {
        char pad[14];
        short scale;
        int min;
        int max;
    } *s = arg1;
    int t;

    if (arg2 <= 0)
        return s->min;
    t = fixed_mul_q12_floor64(s->scale, arg2);
    if (t >= 4096)
        return s->max;
    return s->min + fixed_mul_q12_floor64(t, s->max - s->min);
}

static unsigned int race_select_available_course_line(unsigned int mode)
{
    struct Slots { int pad[2]; int active[5]; };
    unsigned int order;
    int i = 0, index;
    unsigned int offset;

    if (mode >= 7)
        mode = 6;
    order = (unsigned int)&race_course_line_priority_by_mode[0];
    offset = mode * 5;
    for (;; i++) {
        if (i < 5) {
            index = *(signed char *)(i + offset + order);
        if (((struct Slots *)g_race_course_lines)->active[index])
            return index;
        } else { return -1; }
    }

    return -1;
}

static int car_compute_course_line_corner_speed(unsigned int arg1, int idx)
{
    struct CourseLineEntry {
        int flags;
        int x, y;
        char pad[6];
        signed char index;
        char pad2;
        int dist;
        int radius;
        int pad3;
        int bank;
        int angle;
    };
    struct CourseLine {
        int count;
        struct CourseLineEntry entries[1];
    };
    struct CourseLines {
        int pad[2];
        struct CourseLine *lines[6];
    };
    struct CarLineState {
        char pad[29];
        unsigned char index;
        char pad2[18];
        int grip;
        char pad3[784];
        int limit;
        short factors[100];
        char pad4[80];
        struct Wheel {
            char pad[56];
            unsigned short value;
            char pad2[46];
        } wheels[4];
        char pad5[393];
        unsigned char line_idx;
        char pad6[3];
        unsigned char flags;
    };
    struct SpeedParams {
        short pad;
        short scale;
        int bias;
        char pad2[32];
    };
    extern short gt_sin_tbl[];
    struct CarLineState *car = (struct CarLineState *)arg1;
    struct CourseLine *line = ((struct CourseLines *)g_race_course_lines)->lines[car->line_idx];
    struct CourseLineEntry *entries = line->entries;
    int grip = car->grip;
    int radius = entries[idx].radius;
    int bank, speed;
    struct SpeedParams *params;

    grip = (car->factors[entries[idx].index] * grip) >> 8;
    if (g_race_tire_wear_enabled && !(car->flags & 16)) {
        int i = 0;
        short sum = 0;
        for (; i < 4; i++)
            sum += car->wheels[i].value;
        grip = ((sum >> 2) * grip) >> 12;
    }
    if (radius >= 0) {
        grip = fixed_mul_q12_floor64(radius, grip);
        bank = entries[idx].bank;
        if (bank < 0) {
            int slope = gt_sin_tbl[bank & 0xfff];
            grip = ((long long)grip << 12) / (4096 + slope);
        }
    } else {
        grip = fixed_mul_q12_floor64(-radius, grip);
        bank = entries[idx].bank;
        if (bank > 0)
            grip = ((long long)grip << 12) / (4096 - gt_sin_tbl[bank & 0xfff]);
    }
    params = (struct SpeedParams *)&g_race_tire_slip_params[car->index];
    speed = fixed_mul_q12_floor64(params->scale, ComputeSquareRoot(grip, 6)) + params->bias;
    if (speed > car->limit)
        speed = car->limit;
    else if (speed < 22760)
        speed = 22760;
    return speed;
}

static void car_update_course_line_point_state(void *arg1)
{
    struct CourseLineEntry {
        unsigned char type;
        char pad[39];
    };
    struct CourseLine {
        int count;
        struct CourseLineEntry entries[1];
    };
    struct CourseLines {
        int pad[2];
        struct CourseLine *lines[6];
    };
    struct CarLineState {
        struct RaceCarData data;
        char pad[1929 - sizeof(struct RaceCarData)];
        unsigned char line_idx;
        unsigned char point_idx;
        unsigned char prev_type;
        unsigned char type;
        char pad2[3];
        int prev_val;
        int val;
    };
    struct CarLineState *car = arg1;
    struct RaceCarData *data = &car->data;
    struct CourseLine *line = ((struct CourseLines *)g_race_course_lines)->lines[car->line_idx];
    struct CourseLineEntry *entries = line->entries;
    int count = line->count;

    car->prev_type = car->type;
    car->prev_val = car->val;
    if (car->point_idx != count) {
        car->type = entries[car->point_idx].type;
    } else {
        car->type = entries[count - 1].type;
    }
    switch (car->type) {
    case 0:
        car->val = data->top_speed_q12;
        break;
    case 1:
    case 2: {
        int idx = car->point_idx;

        if (idx == count) {
            idx--;
        }
        car->val = car_compute_course_line_corner_speed((unsigned int)car, idx);
        break;
    }
    }
}

static int race_find_course_line_segment_at_distance(int line_idx, int start, int dist, int *out_next, int *out_prev)
{
    struct CourseLineEntry {
        int flags;
        char pad[16];
        int dist;
        char pad2[16];
    };
    struct CourseLine {
        int count;
        struct CourseLineEntry entries[1];
    };
    struct CourseLines {
        int pad[2];
        struct CourseLine *lines[6];
    };
    struct CourseLine *line = ((struct CourseLines *)g_race_course_lines)->lines[line_idx];
    struct CourseLineEntry *entries = line->entries;
    int count = line->count;
    int i;

    if (dist < entries[0].dist) {
        *out_prev = count - 1;
        *out_next = 0;
        return 1;
    }
    if (dist >= entries[count - 1].dist) {
        *out_prev = count - 1;
        *out_next = 0;
        return 2;
    }
    for (i = 0; ; i++) {
        int idx, prev;

        if (i > count) {
            break;
        }
        if ((i & 1) == 0) {
            start -= i;
        } else {
            start += i;
        }
        idx = start;
        if (idx < 0) {
            idx += count;
        } else if (idx >= count) {
            idx -= count;
        }
        if (idx != 0) {
            prev = idx - 1;
            if (prev < 0) {
                prev += count;
            }
            if (dist >= entries[prev].dist && dist < entries[idx].dist) {
                *out_prev = prev;
                *out_next = idx;
                return 3;
            }
        }
    }
    return 0;
}

extern short gt_sin_tbl[];
extern short gt_cos_tbl[];

static int race_interpolate_course_line_position(int line_idx, int start, int dist, int *out_x, int *out_y)
{
    struct CourseLineEntry {
        int flags;
        int x, y;
        int pad[2];
        int dist;
        int radius;
        int pad2[2];
        int angle;
    };
    struct CourseLine {
        int count;
        struct CourseLineEntry entries[1];
    };
    struct CourseLines {
        int pad[2];
        struct CourseLine *lines[6];
    };
    struct RaceEntriesBlock {
        char pad[16];
        int *course_length;
        char rest[0xb534 - 20];
    };
    int next = 0;
    int prev = 0;
    int j = 1;
    int length = *((struct RaceEntriesBlock *)&g_race_context)[j].course_length;
    struct CourseLineEntry *entries = ((struct CourseLines *)g_race_course_lines)->lines[line_idx]->entries;
    int offset, span, t;
    int x0, y0, x1, y1;

    if (dist < 0) {
        dist += length;
    } else if (dist >= length) {
        dist -= length;
    }
    switch (race_find_course_line_segment_at_distance(line_idx, start, dist, &next, &prev)) {
    case 1:
        offset = dist + length - entries[prev].dist;
        span = entries[next].dist + length - entries[prev].dist;
        break;
    case 2:
        offset = dist - entries[prev].dist;
        span = entries[next].dist + length - entries[prev].dist;
        break;
    case 3:
        offset = dist - entries[prev].dist;
        span = entries[next].dist - entries[prev].dist;
        break;
    default:
        return 0;
    }
    t = ((long long)offset << 12) / span;
    x0 = entries[prev].x;
    y0 = entries[prev].y;
    x1 = entries[next].x;
    y1 = entries[next].y;
    if (entries[prev].flags == 0) {
        *out_x = fixed_mul_q12_trunc(t, x1 - x0) + x0;
        *out_y = fixed_mul_q12_trunc(t, y1 - y0) + y0;
    } else {
        int radius = entries[prev].radius;
        int angle = entries[prev].angle;
        int sin = -gt_sin_tbl[angle & 0xfff];
        int cos = gt_cos_tbl[angle & 0xfff];
        int cx = x0 - fixed_mul_q12_trunc(cos, radius);
        int cy = y0 + fixed_mul_q12_trunc(sin, radius);
        int start_angle = rotation_atan2_i32(cx - x0, y0 - cy);
        int end_angle = rotation_atan2_i32(cx - x1, y1 - cy);

        if (radius > 0) {
            if (end_angle < start_angle) {
                end_angle += 4096;
            }
        } else {
            radius = -radius;
            if (start_angle < end_angle) {
                start_angle += 4096;
            }
        }
        start_angle += fixed_mul_q12_low32_trunc(t, end_angle - start_angle);
        *out_x = cx - fixed_mul_q12_trunc(gt_sin_tbl[start_angle & 0xfff], radius);
        *out_y = cy + fixed_mul_q12_trunc(gt_cos_tbl[start_angle & 0xfff], radius);
    }
    return 1;
}

static unsigned int race_are_passing_lines_swapped(int arg1, int arg2)
{
    struct CourseLineEntry {
        int flags;
        char pad[16];
        int dist;
        char pad2[16];
    };
    struct CourseLine {
        int count;
        struct CourseLineEntry entries[1];
    };
    struct CourseLines {
        int pad[2];
        struct CourseLine *lines[6];
    };
    struct CourseLine *line = ((struct CourseLines *)g_race_course_lines)->lines[5];
    int next;
    int prev;

    if (line == 0) {
        return 0;
    }
    if (arg1 > line->count) {
        arg1 = 0;
    }
    if (race_find_course_line_segment_at_distance(5, arg1, arg2, &next, &prev) == 0) {
        return 0;
    }
    return ((struct CourseLines *)g_race_course_lines)->lines[5]->entries[prev].flags != 0;
}

static int race_interpolate_pit_line_position(int line_idx, int start, int dist, int *out_x, int *out_y)
{
    struct CourseLineEntry {
        int flags;
        int x, y;
        int pad[2];
        int dist;
        int radius;
        int pad2[2];
        int angle;
    };
    struct CourseLine {
        int count;
        struct CourseLineEntry entries[1];
    };
    struct CourseLines {
        int pad[2];
        struct CourseLine *lines[6];
    };
    struct RaceEntriesBlock {
        char pad[16];
        int *course_length;
        char rest[0xb534 - 20];
    };
    int next = 0;
    int prev = 0;
    int t = 0;
    int j = 1;
    int length = *((struct RaceEntriesBlock *)&g_race_context)[j].course_length;
    struct CourseLine *line = ((struct CourseLines *)g_race_course_lines)->lines[line_idx];
    struct CourseLineEntry *entries = line->entries;
    int count = line->count;
    int i, x0, y0, x1, y1;

    if (dist < 0) {
        dist += length;
    } else if (dist >= length) {
        dist -= length;
    }
    if (dist < length / 2) {
        dist += length;
    }
    if (dist < entries[0].dist || dist >= entries[count - 1].dist) {
        return 0;
    }
    for (i = 0; i < count - 1; i++) {
        prev = i;
        next = i + 1;
        if (dist >= entries[prev].dist && dist < entries[next].dist) {
            t = ((long long)(dist - entries[prev].dist) << 12) /
                (entries[next].dist - entries[prev].dist);
            break;
        }
    }
    x0 = entries[prev].x;
    y0 = entries[prev].y;
    x1 = entries[next].x;
    y1 = entries[next].y;
    *out_x = fixed_mul_q12_trunc(t, x1 - x0) + x0;
    *out_y = fixed_mul_q12_trunc(t, y1 - y0) + y0;
    return 1;
}

static void race_sync_car_course_line(void *arg1)
{
    struct CourseLineEntry {
        unsigned char type;
        char pad[19];
        int dist;
        char pad2[16];
    };
    struct CourseLine {
        int count;
        struct CourseLineEntry entries[1];
    };
    struct CourseLines {
        int pad[2];
        struct CourseLine *lines[6];
    };
    struct CarLineState {
        struct RaceCarData data;
        char pad[1540 - sizeof(struct RaceCarData)];
        int track_dist;
        char pad2[1929 - 1544];
        unsigned char line_idx;
        unsigned char point_idx;
        unsigned char prev_type;
        unsigned char type;
        char pad3[3];
        int prev_val;
        int val;
    };
    struct CarLineState *car = arg1;
    struct RaceCarData *data = &car->data;
    struct CourseLine *line = ((struct CourseLines *)g_race_course_lines)->lines[car->line_idx];
    struct CourseLineEntry *entries = line->entries;
    int count = line->count;
    int dist = car->track_dist;
    int i, prev;

    car->point_idx = count;
    for (i = 0; i < count; i++) {
        if (dist < entries[i].dist) {
            car->point_idx = i;
            break;
        }
    }
    prev = car->point_idx + count - 1;
    while (prev >= count)
        prev -= count;
    car->type = entries[prev].type;
    if (car->type == 0)
        car->val = data->top_speed_q12;
    else
        car->val = car_compute_course_line_corner_speed((unsigned int)car, prev);
    car_update_course_line_point_state(car);
}

struct LineCarData {
    char pad[29];
    unsigned char index;
    char pad2[24];
    short grip;
    char pad3[800];
    short factors[100];
    int limit;
    char pad4[60];
};
struct BrakeLineState {
    struct LineCarData data;
    struct LineWheel {
        char pad[56];
        unsigned short value;
        char pad2[46];
    } wheels[4];
    int pad;
    int track_dist;
    char pad2[84];
    int x, y;
    char pad3[64];
    int speed;
    char pad4[194];
    short adjustment;
    char pad5[29];
    unsigned char line_idx;
    unsigned char point_idx;
    unsigned char prev_type;
    unsigned char type;
    unsigned char flags;
    char pad6[2];
    int prev_val;
    int val;
};

static int race_update_ai_braking_and_throttle_scale(struct BrakeLineState *car, int arg2, int *out)
{
    struct CourseLineEntry {
        int flags;
        int x, y;
        char pad[6];
        signed char index;
        char pad2;
        int dist;
        int radius;
        int angle;
        int pad3[2];
    };
    struct CourseLine {
        int count;
        struct CourseLineEntry entries[1];
    };
    struct CourseLines {
        int pad[2];
        struct CourseLine *lines[6];
    };
    struct RaceEntriesBlock {
        char pad[16];
        int *course_length;
        char rest[0xb534 - 20];
    };
    struct LineCarData *data;
    struct CourseLine *line;
    struct CourseLineEntry *entries;
    short *params;
    int count, length;
    int result = 4096;
    int j = 1;

    *out = 0;
    if (car->line_idx == 4)
        return result;
    line = ((struct CourseLines *)g_race_course_lines)->lines[car->line_idx];
    entries = line->entries;
    count = line->count;
    length = *((struct RaceEntriesBlock *)&g_race_context)[j].course_length;
    data = &car->data;
    if (car->point_idx == count && car->track_dist < length / 2) {
        car->point_idx = 0;
        car_update_course_line_point_state(car);
    } else if (car->point_idx < count && car->track_dist >= entries[car->point_idx].dist) {
        car->point_idx++;
        car_update_course_line_point_state(car);
    }
    params = (short *)&g_race_tire_slip_params[data->index];
    if (car->prev_type == 3 || car->prev_type == 4) {
        goto brake;
    } else if (car->type && car->speed > car->val) {
        int delta = fixed_mul_q12_floor64(car->speed + car->val, car->speed - car->val);
        int grip, limit, braking, distance;

        if (!g_race_tire_wear_enabled || (car->flags & 16)) {
            grip = data->grip >> 1;
        } else {
            int i = 0;
            short sum = 0;
            for (; i < 4; i++)
                sum += car->wheels[i].value;
            grip = (sum * data->grip) >> 15;
        }
        grip = (grip * data->factors[entries[car->point_idx].index]) >> 8;
        limit = data->limit;
        if (limit < grip)
            limit = grip;
        braking = fixed_mul_q12_floor64(delta, ((4096 - gt_sin_tbl[entries[car->point_idx].angle & 0xfff]) * limit) >> 12);
        if (car->adjustment)
            braking += (car->adjustment * (20 << 12)) >> 12;
        distance = race_compute_planar_magnitude(entries[car->point_idx].x - car->x, entries[car->point_idx].y - car->y);
        if (braking < distance) {
            if (params[0] > 4096) {
                int range = fixed_mul_q12_floor64(braking, params[0] - 4096);
                int remaining = distance - braking;
                if (remaining < range + (50 << 12))
                    *out = 1;
                if (remaining < range)
                    result = fixed_div_shift(remaining, range, 0);
            }
        } else {
            if (!car->prev_type)
                car->prev_type = 3;
            else
                car->prev_type = 4;
brake:
            *out = 2;
        }
    }
    if (car->line_idx != 3)
        result = (result * params[19]) >> 12;
    return result;
}

static void race_set_car_course_line(void *arg1, int arg2)
{
    *(unsigned char *)(1929 + (char *)arg1) = arg2;
    race_sync_car_course_line(arg1);
}

static int race_select_passing_line_2(int mode)
{
    if ((mode == 1 || mode == 6) && g_race_course_lines[4])
        return 2;
    return -1;
}

static int race_select_passing_line_1(unsigned int arg1)
{
    if ((arg1 == 2 || arg1 == 6) && g_race_course_lines[3]) {
        return 1;
    }
    return -1;
}

static unsigned int race_select_left_passing_line(unsigned int arg1, unsigned int arg2, unsigned int arg3)
{
    unsigned int var1;

    var1 = race_are_passing_lines_swapped(arg2, arg3);
    if (var1 == 0) {
        return race_select_passing_line_2(arg1);
    } else {
        return race_select_passing_line_1(arg1);
    }
}

static unsigned int race_select_right_passing_line(unsigned int arg1, unsigned int arg2, unsigned int arg3)
{
    unsigned int var1;

    var1 = race_are_passing_lines_swapped(arg2, arg3);
    if (var1 == 0) {
        return race_select_passing_line_1(arg1);
    } else {
        return race_select_passing_line_2(arg1);
    }
}

static unsigned int race_select_return_to_default_line(unsigned int arg1)
{
    if (arg1 == 6) {
        return 0xffffffff;
    } else {
        return race_select_available_course_line(6);
    }
}

static int race_select_pit_lane_line(int index)
{
    if (!g_race_course_lines[5]) {
        return -1;
    }
    if (index == 3) {
        return -1;
    }
    return 3;
}

static int race_select_pit_service_line(int index)
{
    if (!g_race_course_lines[6]) {
        return -1;
    }
    if (index == 4) {
        return -1;
    }
    return 4;
}

unsigned int race_get_mode_rule_class();

extern int g_race_car_count;

int race_set_car_driving_mode(unsigned char *car, int mode)
{
    int count = *(unsigned char *)&g_race_car_count;
    int index;

    switch (mode) {
    case 2:
        car[1933] |= 8;
    case 4:
        if (car[1929] != 3) {
            index = race_select_pit_lane_line(car[1929]);
            if (index == -1)
                return 0;
            race_set_car_course_line(car, index);
        }
        break;
    case 3:
        index = race_select_pit_service_line(car[1929]);
        if (index == -1)
            return 0;
        race_set_car_course_line(car, index);
        race_invalidate_car_collision_corners(car[1116], count);
        break;
    case 0:
        car[1928] = 0;
    default:
        if (car[1926] == 2 || car[1926] == 4 || car[1926] == 3) {
    case 5:
            race_set_car_course_line(car, race_select_available_course_line(6));
        } else if (!((signed char *)car)[1117] && !car[1926]) {
            race_sync_car_course_line(car);
        }
        break;
    case 6:
    case 7:
        break;
    }
    car[1926] = mode;
    return 1;
}

void race_apply_post_finish_driving_mode(void *vehicle)
{
    unsigned char *car;
    unsigned char *settings;

    car = (unsigned char *)vehicle;
    if (car[1788] == 0) {
        car[1788] = 1;
        if ((unsigned int)(car[1926] - 2) < 3)
            return;
    }
    if (((unsigned short *)get_course_entry(*(unsigned char *)&g_race_course_id))[4] & 0x20) {
        race_set_car_driving_mode(car, 5);
    } else {
        settings = &g_race_block_base;
        settings += 0xbf7c;
        switch (settings[10]) {
        case 3:
        case 7:
        case 8:
        case 11:
            race_set_car_driving_mode(car, 5);
            break;
        default:
            race_set_car_driving_mode(car, 1);
            break;
        }
    }
}

static int race_is_rule_class_2_or_override(unsigned int arg1)
{
    if (g_race_tire_wear_enabled != 0 || race_get_mode_rule_class(arg1) == 2) {
        return 1;
    } else {
        return 0;
    }
}

int race_is_distance_in_pit_lane(int arg1, int arg2)
{
    struct CourseSyncEntry {
        int pad0[5];
        int distance;
        int pad1[4];
    };
    struct CourseSyncTable {
        int count;
        struct CourseSyncEntry entries[1];
    };
    struct RaceEntriesBlock {
        char pad[16];
        int *course_length;
        char rest[0xb534 - 20];
    };
    struct CourseSyncTable *table;
    int count;
    int course_length;
    struct CourseSyncEntry *entries;
    int j = 1;

    table = (struct CourseSyncTable *)g_race_course_lines[6];
    if (table == 0) {
        return 0;
    }
    count = table->count;
    if (count < 6) {
        return 0;
    }
    course_length = *((struct RaceEntriesBlock *)&g_race_context)[j].course_length;
    entries = table->entries;
    if (arg1 < course_length / 2) {
        arg1 += course_length;
    }
    if (arg1 > entries[arg2 + 1].distance) {
        int last = count - 2;
        if (arg1 < entries[last - arg2].distance) {
            return 1;
        }
    }
    return 0;
}

static void race_update_pit_stop_state(unsigned char *car, int dist, int old)
{
    struct CourseSyncEntry {
        int pad0[5];
        int distance;
        int pad1[4];
    };
    struct CourseSyncTable {
        int count;
        struct CourseSyncEntry entries[1];
    };
    struct RaceEntriesBlock {
        char pad[16];
        int *course_length;
        char rest[0xb534 - 20];
    };
    struct CourseSyncTable *table;
    struct CourseSyncEntry *points;
    int flags, count, length, mark, start, i, service, blocked;
    int j = 1;
    table = (struct CourseSyncTable *)g_race_course_lines[6];
    if (!table)
        return;
    length = *((struct RaceEntriesBlock *)&g_race_context)[j].course_length;
    count = table->count;
    points = table->entries;
    if (dist < length / 2)
        dist += length;
    if (old < length / 2)
        old += length;
    if (*(unsigned short *)(car + 1934))
        car_set_timed_notice(car, 11, 0);
    flags = car[1933];
    if (flags & 1) {
        if (((char *)car)[1117] != 2 && !car[1926] && (flags & 16) &&
            points[3].distance < dist && dist < points[count-2].distance) {
            mark = points[count-3].distance;
            if (mark < old && dist <= mark) {
                race_set_car_driving_mode(car, 4);
                car_set_timed_notice(car, 12, race_simulation_fps * 2);
            } else if ((*(int *)(car + 1700) > 5690 || *(int *)(car + 1700) < -5690 ||
                        *(int *)(car + 1704) > 5690 || *(int *)(car + 1704) < -5690) && !car[1597]) {
                car_set_timed_notice(car, 2, 0);
            }
        }
        return;
    }
#if GT2_LOCALE_JP
    if (((char *)car)[1117] && !(flags & 8))
        return;
#endif
    service = 0;
    race_is_rule_class_2_or_override(flags);
    for (i = 0; i < 4; i++) {
        if (*(int *)(car + i * 104 + 1220) != race_initial_tire_condition)
            service |= 1;
        if (car[i * 104 + 1154])
            service |= 2;
    }
    blocked = race_car_check_finish_condition((RaceCarStateView *)car);
    switch (car[1926]) {
    case 2:
        if (blocked) {
            race_set_car_driving_mode(car, 4);
            car_set_timed_notice(car, 8, race_simulation_fps * 2);
        } else if (!service) {
            race_set_car_driving_mode(car, 4);
            car_set_timed_notice(car, 9, race_simulation_fps * 2);
        } else {
            mark = points[((char *)car)[1714]].distance - 0x190000;
            if (old < mark && dist >= mark) {
                if (*(int *)(car + 1700) > 0x1bc87) {
                    race_set_car_driving_mode(car, 4);
                    car_set_timed_notice(car, 7, race_simulation_fps * 2);
                } else {
                    race_set_car_driving_mode(car, 3);
                }
            } else {
                car_set_timed_notice(car, 10, 0);
                if (!((char *)car)[1117] && !(car[1933] & 16)) {
                    race_set_car_driving_mode(car, 0);
                    car_set_timed_notice(car, 0, 0);
                }
            }
        }
        break;
    case 3:
        if (!*(unsigned short *)(car + 1934)) {
            mark = points[((char *)car)[1714]].distance;
            if (service && old < mark && dist >= mark) {
                race_car_reset_motion_state(car);
                *(unsigned short *)(car + 1934) = race_simulation_fps * 5;
                car_set_timed_notice(car, 11, 0);
            } else if (dist >= mark + 0x8000) {
                race_set_car_driving_mode(car, 4);
                car[1933] &= ~4;
            }
        } else if (*(unsigned short *)(car + 1934) == race_simulation_fps) {
            race_car_reset_tire_state(car);
        }
        break;
    case 4:
        if (!((char *)car)[1117] && !(car[1933] & 16) && dist < length) {
            race_set_car_driving_mode(car, 0);
            car_set_timed_notice(car, 0, 0);
        }
        if (((char *)car)[1117] || car[1788]) {
            mark = points[count-1].distance;
            start = points[count-2].distance;
        } else {
            mark = points[count-2].distance;
            start = points[count-3].distance;
        }
        if (old < mark && dist >= mark) {
            if (!car[1788]) {
                race_set_car_driving_mode(car, 0);
                if (!blocked)
                    car_set_timed_notice(car, 6, race_simulation_fps * 2);
            } else {
                race_apply_post_finish_driving_mode(car);
            }
            car[1933] &= ~8;
        } else if (dist >= start) {
            if (!blocked) {
                if (car[1789])
                    car_set_timed_notice(car, 5, 0);
                else
                    car_set_timed_notice(car, 4, 0);
            }
        } else if (!car[1788]) {
            car_set_timed_notice(car, 10, 0);
        }
        break;
    default:
#if GT2_LOCALE_JP
        if (!((char *)car)[1117]) {
            if (car[1933] & 16)
                goto second;
            break;
        }
        if (blocked)
            break;
        mark = points[0].distance;
        goto check;
second:
        mark = points[1].distance;
check:
        if (old < mark && dist >= mark)
            race_set_car_driving_mode(car, 2);
        else if ((car[1933] & 16) && ((char *)car)[1117]) {
            mark = points[1].distance;
            if (old < mark && dist >= mark)
                race_set_car_driving_mode(car, 2);
        }
#else
        if (!((char *)car)[1117]) {
            if (car[1933] & 16) {
                mark = points[1].distance;
                if (old < mark && dist >= mark)
                    race_set_car_driving_mode(car, 2);
            }
        } else if ((car[1933] & 16) && car[1925] && dist < length) {
            race_set_car_driving_mode(car, 2);
            car[1928] = 4;
        } else if ((car[1933] & 8) && !blocked) {
            mark = points[0].distance;
            if (old < mark && dist >= mark)
                race_set_car_driving_mode(car, 2);
        }
#endif
        break;
    }
}

static void race_ai_update_launch_controls(void *arg1, int arg2, int arg3)
{
    struct StartWheel {
        char pad[0x60];
        short brake;
        char pad2[6];
    };
    struct StartCar {
        char pad0[0x108];
        unsigned short f108;
        char pad10a[0x28c];
        unsigned short f396;
        char pad398[0xc8];
        struct StartWheel wheels[4];
        char pad600[10];
        short f60a;
        short f60c;
        char pad60e[2];
        short f610;
        short f612;
        char pad614[0x98];
        short rpm;
        char pad6ae[0x5a];
        short f708;
        char pad70a[0x5f];
        unsigned char f769;
    };
    unsigned int i;

    ((struct StartCar *)arg1)->f60a = 0;
    if ((race_simulation_fps * 2) / 5 < arg3) {
        if (((struct StartCar *)arg1)->f769 == 0) {
            if (((struct StartCar *)arg1)->rpm < (((struct StartCar *)arg1)->f396 * 2) - ((struct StartCar *)arg1)->f108) {
                ((struct StartCar *)arg1)->f769 = 1;
            }
        } else {
            if (((struct StartCar *)arg1)->rpm >= (((struct StartCar *)arg1)->f108 + ((struct StartCar *)arg1)->f396) >> 1) {
                ((struct StartCar *)arg1)->f769 = 0;
            }
        }
        if (((struct StartCar *)arg1)->f769 != 0) {
            ((struct StartCar *)arg1)->f610 = 4096;
        } else {
            ((struct StartCar *)arg1)->f610 = 0;
        }
    } else {
        ((struct StartCar *)arg1)->f610 = 2560 - (((((struct StartCar *)arg1)->rpm - ((struct StartCar *)arg1)->f396) << 13) / (int)((struct StartCar *)arg1)->f108);
        if (((struct StartCar *)arg1)->f610 > 4096) {
            ((struct StartCar *)arg1)->f610 = 4096;
        } else if (((struct StartCar *)arg1)->f610 < 0) {
            ((struct StartCar *)arg1)->f610 = 0;
        }
    }
    ((struct StartCar *)arg1)->f612 = 0;
    ((struct StartCar *)arg1)->f708 = ((struct StartCar *)arg1)->f610;
    for (i = 0; i < 4; i++) {
        ((struct StartCar *)arg1)->wheels[i].brake = 0;
    }
    ((struct StartCar *)arg1)->f60c = 0;
}

static unsigned int race_ai_compute_speed_error_throttle(unsigned int arg1, int arg2, int arg3, unsigned int arg4)
{
    int diff;
    int result;

    diff = arg1 - arg2;
    if (diff < -11380) {
        diff = -11380;
    } else if (diff > 11380) {
        diff = 11380;
    }
    result = arg3 + fixed_mul_q12_low32_trunc(arg4, diff);
    if (result > 4096) {
        result = 4096;
    } else if (result < 0) {
        result = 0;
    }
    return result;
}

static void race_ai_apply_target_speed(unsigned char *car, int arg2, unsigned int arg3)
{
    unsigned int val;
    unsigned int i;

    val = race_ai_compute_speed_error_throttle(*(int *)(1700 + car), arg2 - 2276, 3072, arg3);
    *(short *)(car + 1800) = val;
    if (val == 0 && arg2 < *(int *)(car + 1700)) {
        for (i = 0; i < 4; i++) {
            *(short *)(car + i * 104 + 1216) = 4096;
        }
    }
    if (val != 4096 && val != 0) {
        car[1564]++;
    }
}

static int race_ai_compute_lookahead_vector(void *arg1, int arg2, void *arg3, void *arg4)
{
    struct CarLookahead {
        char pad0[0x604];
        int distance;
        char pad608[0x54];
        int pos_x;
        int pos_y;
        char pad664[0x125];
        unsigned char line_id;
        unsigned char sub_id;
    };
    int x;
    int y;
    int dy = 0;
    int dx = 0;
    int i = 0;
    int line_id = ((struct CarLookahead *)arg1)->line_id;
    int sub_id = ((struct CarLookahead *)arg1)->sub_id;

    for (;;) {
        int target;
        if (i >= 10) {
            break;
        }
        target = ((struct CarLookahead *)arg1)->distance + arg2;
        if (line_id != 4) {
            race_interpolate_course_line_position(line_id, sub_id, target, &x, &y);
        } else {
            race_interpolate_pit_line_position(4, sub_id, target, &x, &y);
        }
        dx = x - ((struct CarLookahead *)arg1)->pos_x;
        dy = y - ((struct CarLookahead *)arg1)->pos_y;
        if (race_compute_planar_magnitude(dx, dy) >= 20480) {
            break;
        }
        if (i < 9) {
            arg2 += 0x10000;
        }
        i++;
    }
    *(int *)arg3 = dx;
    *(int *)arg4 = dy;
    return arg2;
}

static void race_ai_step_steering_toward_target(unsigned int arg1, int arg2)
{
    struct {
        char pad0[98];
        short rate;
        char pad64[1448];
        short value;
    } *car = (void *)arg1;
    int step;

    step = (car->rate * *(int *)0x1f800000) >> 16;
    if (car->value < arg2) {
        car->value += step;
        if (car->value > arg2) {
            car->value = arg2;
        }
    } else if (car->value > arg2) {
        car->value -= step;
        if (car->value < arg2) {
            car->value = arg2;
        }
    }
}

static void race_ai_brake_to_stop(unsigned char *car, int arg2)
{
    int x, y, z;
    int a, b;
    int stopped;

    race_ai_step_steering_toward_target((unsigned int)car, arg2);
    *(short *)(1552 + car) = 0;
    *(short *)(car + 1800) = 0;
    x = *(int *)(car + 1612) / 128;
    y = *(short *)(car + 1618) / 16;
    z = *(short *)(car + 1616) / 16;
    a = race_compute_speed_from_velocity(*(int *)(car + 1576), *(int *)(car + 1580), *(int *)(car + 1584));
    b = race_compute_speed_from_velocity(x, y, z);
    stopped = (a < 284 && b < 34);
    if (stopped) {
        unsigned int i;
        *(short *)(car + 1554) = 0;
        for (i = 0; i < 4; i++) {
            *(short *)(car + i * 104 + 1216) = 0;
        }
        race_set_car_driving_mode(car, 7);
    } else {
        unsigned int j;
        *(short *)(car + 1554) = 4096;
        for (j = 0; j < 4; j++) {
            *(short *)(car + j * 104 + 1216) = 4096;
        }
    }
}

static void race_ai_release_controls_at_rest(unsigned int arg1)
{
    unsigned int var1;

    race_ai_step_steering_toward_target(arg1, 0);
    *(unsigned short *)(void *)(1552 + arg1) = 0;
    *(unsigned short *)(void *)(arg1 + 1554) = 0;
    *(unsigned short *)(void *)(arg1 + 1800) = 0;
    var1 = 0;
    do {
        *(unsigned short *)(void *)(arg1 + 1216) = 0;
        var1 += 1;
        arg1 += 104;
    } while (var1 < 4);
}

static void race_ai_update_driving_controls(void *arg1, int arg2)
{
    struct Driver {
        char pad[29];
        unsigned char index;
        char pad1[66];
        short limit;
        char pad2[1019];
        signed char control;
        char pad3[82];
        short front;
        char pad4[14];
        short brake;
        char pad5[86];
        short rear;
        char pad6[234];
        int dist;
        char pad7[8];
        short throttle_out, brake_out;
        char pad8[4];
        unsigned char gear;
        char pad9[15];
        int vx, vy;
        char pad10[24];
        short heading;
        char pad11[2];
        int yaw;
        char pad12[84];
        int speed;
        char pad13[96];
        short throttle;
        char pad14[96];
        short reduction;
        signed char traffic[5];
        char pad15[19];
        unsigned char slow, flags, mode, unused, state, line, point, action,
            preferred;
        char pad16[3];
        int target, alt;
    } *car = arg1;
    struct Course {
        char pad[16];
        int *length;
        char rest[0xb534 - 20];
    };
    struct Entry {
        char pad[20];
        int dist;
        char rest[16];
    };
    struct Line {
        int count;
        struct Entry entries[1];
    };
    struct Driver *data = car;
    short *params;
    int block, x, y, scale, dx, dy;
    int direction, drive, stop, excess, steer;
    int distance, angle, absAngle, threshold;
    unsigned i;
    struct Scratch {
        char pad[868];
        char reverse;
    };
    if (car->mode == 6) {
        race_ai_brake_to_stop((void *)car, 0);
        return;
    }
    direction = 0;
    drive = 0;
    stop = 0;
    excess = 0;
    params = (short *)&g_race_tire_slip_params[car->index];
    scale = race_update_ai_braking_and_throttle_scale((void *)car, arg2, &block);
    if (!car->action && (unsigned)g_race_elapsed_time < 9000) {
        steer = 0;
        drive = 1;
    } else {
        dx = -gt_sin_tbl[car->heading & 4095];
        dy = gt_cos_tbl[car->heading & 4095];
        if (car->mode == 3)
            distance = 5 << 16;
        else if (car->mode == 4 && car->slow)
            distance = 20 << 16;
        else if (car->state >= 3)
#if GT2_LOCALE_JP
            distance = 40 << 16;
#else
            distance = car->state == 3 ? 10 << 16 : 40 << 16;
#endif
        else
            distance = race_interpolate_scaled_range_q12(params, car->speed);
        race_ai_compute_lookahead_vector(car, distance, &x, &y);
        angle = angle_delta(rotation_atan2_i32(-x, y), car->heading);
        absAngle = angle < 0 ? -angle : angle;
        switch (car->state) {
        case 3:
            if (absAngle < (GT2_LOCALE_JP ? 455 : 113)) {
                if (car->speed > 34140)
                    car->state = 0;
                else
                    car->state = 4;
            } else if (car->flags & 12)
                car->state = 4;
            break;
        case 4:
#if GT2_LOCALE_JP
            if (absAngle < 455 && car->speed > 34140)
                car->state = 0;
            else if (absAngle >= 683 && (car->flags & 3))
                car->state = 3;
#else
            if (absAngle < 455 && car->speed > 34140)
                car->state = 0;
            else if ((car->flags & 3) && (car->flags == 3 || absAngle >= 683))
                car->state = 3;
#endif
            break;
        default:
            if (absAngle >= 911)
                car->state = 4;
#if GT2_LOCALE_WEST
            else if (car->flags == 3)
                car->state = 3;
#endif
            break;
        }
        if (car->speed > 2276)
            direction = 1;
        else if (car->speed < -2276)
            direction = -1;
#if GT2_LOCALE_JP
        if (car->state != 3 || absAngle < 682) {
            if (car->speed <= -2276)
                stop = 1;
            else
                drive = 1;
        } else if (car->speed > 2276)
            stop = 1;
        else
            drive = -1;
#else
        threshold = 682;
        if (car->state == 3) {
            if (car->speed >= 0)
                threshold = 113;
            else if (car->speed > -34140)
                threshold = 113 - car->speed * 568 / 34140;
        }
#if GT2_VIDEO_PAL
        if (absAngle < threshold || car->state == 4) {
            if (car->speed <= -2276)
                stop = 1;
            else
                drive = 1;
        } else if (car->speed > 2276)
            stop = 1;
        else
            drive = -1;
#else
        if (absAngle < threshold) {
            if (car->speed <= -2276)
                stop = 1;
            else
                drive = 1;
        } else if (car->speed > 2276)
            stop = 1;
        else
            drive = -1;
#endif
#endif
        if (!direction)
            steer = 0;
        else {
            if (drive == 1) {
                int len = ((long long)x * x + (long long)y * y) >> 12;
                int speed = ComputeSquareRoot(((long long)car->vx * car->vx +
                                           (long long)car->vy * car->vy) >>
                                              12,
                                          6);
                int sx, sy, cross, turn, desired, rate;
                if (speed < 5690) {
                    sx = dx;
                    sy = dy;
                } else {
                    int a = rotation_atan2_i32(-car->vx, car->vy);
                    sx = -gt_sin_tbl[a & 4095];
                    sy = gt_cos_tbl[a & 4095];
                }
                cross = (sy * x + -sx * y) / 4096;
                turn = fixed_mul_q12_trunc((long long)speed * cross / len, 1304);
                desired = -turn;
                if (car->speed < 0)
                    desired = turn;
                rate = car->yaw;
                if (rate < 0)
                    rate = -(-rate >> 7);
                else
                    rate >>= 7;
                steer = 0;
                if (desired > 0) {
                    if (desired > rate) {
                        steer = fixed_mul_q12_low32_trunc(desired - rate, params[4]);
                        if (steer > data->limit) {
                            excess = (steer << 12) / data->limit;
                            if (!(((unsigned short *)get_course_entry(
                                      *(unsigned char *)&g_race_course_id))[4] &
                                  4))
                                steer = data->limit;
                        }
                    }
                } else if (desired < 0 && desired < rate) {
                    steer = -(((rate - desired) * params[4]) >> 12);
                    if (steer < -data->limit) {
                        excess = (-steer << 12) / data->limit;
                        if (!(((unsigned short *)get_course_entry(*(unsigned char *)&g_race_course_id))[4] &
                              4))
                            steer = -data->limit;
                    }
                }
                steer += (car->front + car->rear) / 2;
                if (steer > 512)
                    steer = 512;
                else if (steer < -512)
                    steer = -512;
                if (direction == -1)
                    steer = -steer;
            } else {
                if (angle < -227)
                    steer = -341;
                else if (angle > 227)
                    steer = 341;
                else
                    steer = fixed_mul_q12_low32_trunc(angle, 6153);
                if (direction == -1)
                    steer = -steer;
            }
        }
    }
    if (car->mode == 5) {
        race_ai_brake_to_stop((void *)car, steer);
        return;
    }
    if (car->control == 2 || car->mode)
        race_ai_step_steering_toward_target((unsigned)car, steer);
    car->throttle = 0;
    for (i = 0; i < 4; i++)
        *(short *)((char *)car + i * 104 + 1216) = 0;
    car->throttle_out = 0;
    car->brake_out = 0;
    if (drive == 1) {
        int change = 0, target, alt, action;
        car->slow = 0;
        if (car->line == 4) {
            alt = target = 22760;
            action = 3;
            car->slow = 1;
        } else if (car->line != 3) {
            change = 1;
            goto normal;
        } else {
            int j = 1;
            int length = *((struct Course *)&g_race_context)[j].length;
            struct Line *line = (struct Line *)g_race_course_lines[6];
            struct Entry *entries = line->entries;
            int count = line->count;
            int pos = car->dist;
            if (pos < length / 2)
                pos += length;
            if (pos < entries[1].dist) {
                target = 116076;
                if (car->target < target)
                    target = car->target;
                alt = 116076;
                if (car->alt < alt)
                    alt = car->alt;
                action = car->action;
            } else if (pos < entries[2].dist) {
                alt = target = 89902;
                action = 3;
            } else if (pos < entries[count - 3].dist) {
                alt = target = 89902;
                action = 1;
                car->slow = 1;
            } else {
            normal:
                target = car->target;
                alt = car->alt;
                action = car->action;
            }
        }
        switch (action) {
        case 3:
            race_ai_apply_target_speed((void *)car, alt, -8192);
            break;
        case 4:
            race_ai_apply_target_speed((void *)car, alt, -4096);
            break;
        case 1:
        case 2:
            race_ai_apply_target_speed((void *)car, target, -2048);
            if (!block) {
                if (car->throttle == 4096)
                    block = action == 1 ? 4 : 3;
                else
                    block = 5;
            }
            break;
        case 0:
            car->throttle = 4096;
            break;
        }
        car->throttle = scale * car->throttle >> 12;
        if (car->line != 3) {
            if (block > 0 && (block < 3 || block == 5))
                change = 0;
            if (change) {
                if (car->reduction) {
                    int right = -1, left = -1, line = car->line;
                    if (!car->traffic[1])
                        left = race_select_left_passing_line(line, car->point, car->dist);
                    if (!car->traffic[2])
                        right = race_select_right_passing_line(line, car->point, car->dist);
                    if (car->preferred == 1) {
                        if (left >= 0)
                            race_set_car_course_line(car, left);
                        else
                            goto try_right;
                    } else if (car->preferred == 2 && right >= 0)
                        race_set_car_course_line(car, right);
                    else if (left >= 0 && block != 3)
                        race_set_car_course_line(car, left);
                    else {
                    try_right:
                        if (right >= 0 && block != 4)
                            race_set_car_course_line(car, right);
                        else
                            goto reduce;
                    }
                } else {
                    int next;
                reduce:
                    car->throttle =
                        (4096 - car->reduction) * car->throttle >> 12;
                    if (!(car->traffic[0] + car->traffic[1] + car->traffic[2] +
                          car->traffic[3] + car->traffic[4])) {
                        next = race_select_return_to_default_line(car->line);
                        if (next != -1)
                            race_set_car_course_line(car, next);
                    } else {
                        int a = car->traffic[3], b = car->traffic[4];
                        int both = a && b, either = a || b;
                        if (either && !both) {
                            int line = car->line;
                            if (a && block != 4 &&
                                (next = race_select_right_passing_line(line, car->point,
                                                      car->dist)) != -1)
                                race_set_car_course_line(car, next);
                            else if (b && block != 3 &&
                                     (next = race_select_left_passing_line(line, car->point,
                                                           car->dist)) != -1)
                                race_set_car_course_line(car, next);
                        }
                    }
                }
            }
        } else if ((car->traffic[3] && car->traffic[1]) ||
                   (car->traffic[4] && car->traffic[2]))
            car->throttle /= 2;
        car->throttle_out = car->throttle;
        car->brake_out = car->brake;
        if (car->control == 2 || car->mode)
            ((struct Scratch *)(0x1f800000 + arg2 * 4))->reverse = 0;
    } else {
        unsigned i;
        int brake;
        if (drive == -1) {
            char *scratch = (char *)0x1f800000;
            ((struct Scratch *)(scratch + arg2 * 4))->reverse = 1;
            car->throttle = 4096;
        } else {
            ((struct Scratch *)(0x1f800000 + arg2 * 4))->reverse = 0;
            car->throttle = 0;
        }
        brake = stop << 12;
        for (i = 0; i < 4; i++)
            *(short *)((char *)car + i * 104 + 1216) = brake;
        car->throttle_out = car->throttle;
        car->brake_out = car->brake;
    }
    if (excess && car->gear >= 2) {
        unsigned wheel;
        short brake;
        int factor, delta = excess - 4096;
        factor = 4096 - (params[5] * delta >> 12);
        if (factor < 0)
            factor = 0;
        car->throttle_out = car->throttle = factor * car->throttle >> 12;
        delta = params[6] * delta >> 12;
        brake = car->brake + delta;
        if (brake > 4096)
            brake = 4096;
        for (wheel = 0; wheel < 4; wheel++)
            *(short *)((char *)car + wheel * 104 + 1216) = brake;
        car->brake_out = brake;
    }
}

void race_update_car_from_input(unsigned char *car, int arg2, int arg3)
{
    unsigned char *slot = (unsigned char *)0x1f800364 + arg3 * 4;

    *(short *)(car + 1556) = 0;
    slot[0] = 0;
    slot[1] = 0;
    if (car[882] == 1) {
        car_update_speed_based_engagement(car);
        if (*(short *)(car + 1546) != 0)
            race_ai_update_driving_controls(car, arg3);
        else if (car[1926] == 7)
            race_ai_release_controls_at_rest((unsigned int)car);
    } else if (car[1816]) {
        race_ai_update_launch_controls(car, arg3, g_race_start_countdown_frames - race_simulation_fps);
    } else if (*(unsigned short *)(car + 1934)) {
        race_ai_update_launch_controls(car, arg3, *(unsigned short *)(car + 1934));
    } else if (car[1926] == 7) {
        *(short *)(car + 1546) = 0;
        race_ai_release_controls_at_rest((unsigned int)car);
    } else {
        if (!car[1561]) {
            *(short *)(car + 1546) = 0;
            if (*(short *)(car + 1708) > *(unsigned short *)(car + 918) * 3 / 4)
                *(short *)(car + 1546) = 4096;
        } else {
            *(short *)(car + 1546) = 4096;
            if (*(short *)(car + 1708) < *(unsigned short *)(car + 266))
                *(short *)(car + 1546) = 0;
        }
        race_ai_update_driving_controls(car, arg3);
    }
}

extern int race_resolve_track_sector(void *, int, void *);

static int race_resolve_course_line_point_sector(int x, int z, int index)
{
    struct Vec3 { long x, y, z; } pos;

    pos.x = x << 4;
    pos.y = 0;
    pos.z = z << 4;
    return race_resolve_track_sector(&g_race_context, index, &pos);
}

struct CourseLineEntry {
    int type, x, z, pad[3], radius, pad2[2], angle;
};

static int race_trace_course_line_segment_sector(struct CourseLineEntry *line, int point, int sector, int mode)
{
    int prev = point - 1;
    int x = line[prev].x, z = line[prev].z;
    int end_x = line[point].x, end_z = line[point].z;
    int i, count;

    if (!line[prev].type) {
        count = race_compute_planar_magnitude(x - end_x, z - end_z) / 81920;
        if (!count) count = 1;
        for (i = 1;; i++) {
            int t, px, pz;
            if (i > count) goto done;
            t = (i << 12) / count;
            px = fixed_mul_q12_trunc(t, end_x - x) + x;
            pz = fixed_mul_q12_trunc(t, end_z - z) + z;
            sector = race_resolve_course_line_point_sector(px, pz, sector);
        }
    } else {
        int radius = line[prev].radius;
        int angle = line[prev].angle;
        int dz = -gt_sin_tbl[angle & 4095], dx = gt_cos_tbl[angle & 4095];
        int cx = x - fixed_mul_q12_trunc(dx, radius);
        int cz = z + fixed_mul_q12_trunc(dz, radius);
        int start = rotation_atan2_i32(cx - x, z - cz);
        int end = rotation_atan2_i32(cx - end_x, end_z - cz);

        if (radius > 0) {
            line[prev].type = 1;
            if (end < start) end += 4096;
            count = (end - start) / 170;
        } else {
            line[prev].type = 2;
            radius = -radius;
            if (start < end) start += 4096;
            count = (start - end) / 170;
        }
        if (!count) count = 1;
        if (mode == 5) line[prev].type = 1;
        for (i = 1;; i++) {
            int t, px, pz, angle;
            if (i > count) goto done;
            t = (i << 12) / count;
            angle = (start + fixed_mul_q12_trunc(t, end - start)) & 4095;
            px = cx - fixed_mul_q12_trunc(gt_sin_tbl[angle], radius);
            pz = cz + fixed_mul_q12_trunc(gt_cos_tbl[angle], radius);
            sector = race_resolve_course_line_point_sector(px, pz, sector);
        }
    }
    done:
    return sector;
}

static int race_sample_course_line_surface(int *height, int *pitch, int *bank, int *surface0, int *surface1, int *flags, int x, int z, int angle, unsigned int sector)
{
    struct PlaceSurfaceQuery query;
    unsigned int index;
    int dx, dz, h, front, back, left, right;

    dx = fixed_mul_q12_trunc(gt_sin_tbl[angle & 0xfff], 2048);
    dz = fixed_mul_q12_trunc(gt_cos_tbl[angle & 0xfff], 2048);
    query.pos.x = x << 4;
    query.pos.y = 0x640000;
    query.pos.z = z << 4;
    index = sector;
    query.sector = index;
    race_query_track_surface(&g_race_context, &query);
    if (query.height != 0x7fffffff) {
        h = query.height >> 4;
        *flags = query.flags & 2;
        *surface0 = query.surface0;
        *surface1 = query.surface1;
    } else {
        h = 0x7fffffff;
        *flags = 0;
        *surface0 = 0;
        *surface1 = 0;
    }
    front = race_query_track_surface_height(&g_race_context, x - dx, z + dz, 0x64000, &index);
    back = race_query_track_surface_height(&g_race_context, x + dx, z - dz, 0x64000, &index);
    left = race_query_track_surface_height(&g_race_context, x - dz, z - dx, 0x64000, &index);
    right = race_query_track_surface_height(&g_race_context, x + dz, z + dx, 0x64000, &index);
    if (h == 0x7fffffff)
        return 0;
    if (front == 0x7fffffff && back == 0x7fffffff)
        return 0;
    if (left == 0x7fffffff && right == 0x7fffffff)
        return 0;
    *height = h;
    if (front == 0x7fffffff)
        *pitch = rotation_atan2_i32(h - back, 2048);
    else if (back == 0x7fffffff)
        *pitch = rotation_atan2_i32(front - h, 2048);
    else
        *pitch = rotation_atan2_i32(front - back, 4096);
    if (left == 0x7fffffff)
        *bank = rotation_atan2_i32(h - right, 2048);
    else if (right == 0x7fffffff)
        *bank = rotation_atan2_i32(left - h, 2048);
    else
        *bank = rotation_atan2_i32(left - right, 4096);
    return 1;
}

static int race_find_surface_from_course_line_sectors(unsigned int *out_sector, int x, int z, int *out_y)
{
    struct CourseLineEntry {
        char pad[16];
        short sector;
        char rest[22];
    };
    struct CourseLine {
        int count;
        struct CourseLineEntry entries[1];
    };
    struct CourseLines {
        int pad[2];
        struct CourseLine *lines[1];
    };
    int index = race_select_available_course_line(6);
    struct CourseLine *line;
    struct CourseLineEntry *entry;
    int i, count, y;
    unsigned int sector;

    if (index == -1)
        return 0;
    line = ((struct CourseLines *)g_race_course_lines)->lines[index];
    count = line->count;
    entry = line->entries;
    for (i = 0; i < count; i++) {
        sector = entry[i].sector;
        y = race_query_track_surface_height(&g_race_context, x, z, 0x64000, &sector);
        if (y != 0x7fffffff) {
            *out_y = y;
            *out_sector = sector;
            return 1;
        }
    }
    return 0;
}

extern int g_race_course_sector_info;

int race_setup_course_section20(unsigned int arg1)
{
    struct Vec3 { int x, y, z, pad; } pos;
    struct Course { int pad[4]; int *nodes; };
    struct Point {
        int type, x, z, height;
        short sector;
        unsigned char surface0, surface1;
        int distance, radius, pitch, bank, angle;
    };
    struct Line { int count; struct Point points[1]; };
    struct Lines { int size, pad; struct Line *lines[7]; };
    unsigned int sector;
    int y, height, pitch, bank, surface0, surface1, flags;
    struct Race { char pad[0xb534]; struct Course course; };
    struct Race *race = (struct Race *)&g_race_context;
    struct Course *course = &race->course;
    int length = *course->nodes;
    int half;
    int i, j, mode, count;
    struct Point *points, *p;

    g_race_course_lines = (int *)arg1;
    half = length / 2;
    i = 0;
    do {
        if (i < 7) {
            mode = race_course_line_setup_order[i];
            j = (int)((struct Lines *)g_race_course_lines)->lines[mode];
            if (!j)
                goto next;
            if (*g_race_course_lines > 0)
                ((struct Lines *)g_race_course_lines)->lines[mode] = (struct Line *)((char *)g_race_course_lines + j);
            points = ((struct Lines *)g_race_course_lines)->lines[mode]->points;
            count = ((struct Lines *)g_race_course_lines)->lines[mode]->count;
            {
                struct Race *entries = (struct Race *)&g_race_context;
                struct Course *track = &entries->course;
                sector = find_nearest_track_sector(track->nodes, (char *)track + 88);
            }
            j = 0;
            do {
                if (j < count) {
                    p = &points[j];
                    pos.x = p->x << 4;
                    pos.y = 0;
                    pos.z = p->z << 4;
                    if (mode != 4) {
                        if (!j)
                            sector = race_resolve_track_sector(&g_race_context, sector, &pos);
                        else
                            sector = race_trace_course_line_segment_sector((struct CourseLineEntry *)points, j, sector, mode);
                    } else
                        race_find_surface_from_course_line_sectors(&sector, p->x, p->z, &y);
                    p->sector = sector;
                    p->distance = race_interpolate_distance_along_track(&g_race_context, sector, &pos);
                    p->height = 0;
                    p->pitch = 0;
                    p->bank = 0;
                    p->surface0 = 0;
                    p->surface1 = 0;
                    if (mode != 5 && race_sample_course_line_surface(&height, &pitch, &bank, &surface0, &surface1, &flags,
                                                     p->x, p->z, p->angle, sector)) {
                        p->height = height;
                        p->pitch = pitch;
                        p->bank = bank;
                        p->surface0 = surface0;
                        p->surface1 = surface1;
                    }
                    if (mode == 4 && p->distance < half)
                        p->distance += length;
                } else break;
                j++;
            } while (1);
        } else break;
next:
        i++;
    } while (1);
    if (*g_race_course_lines > 0)
        *g_race_course_lines = -*g_race_course_lines;
    return 1;
}

static int race_compute_car_placement_at_distance(int *out_value, int *out_x, int *out_y, int *out_dx,
                  int *out_dy, int distance)
{
    struct CourseInfo {
        char pad[16];
        int *course_length;
        char pad2[16];
        int sector_count;
        int sector_dist[16];
    };
    struct RaceEntriesBlock {
        char pad[0x5d30];
        unsigned char course_id;
        char rest[0xb534 - 0x5d31];
        struct CourseInfo course;
    };
    struct CourseLineEntry {
        char pad[16];
        short value;
        short pad2;
        int dist;
        char pad3[16];
    };
    struct CourseLine {
        int count;
        struct CourseLineEntry entries[1];
    };
    struct CourseLines {
        int pad[2];
        struct CourseLine *lines[6];
    };
    struct RaceEntriesBlock *race = (struct RaceEntriesBlock *)&g_race_context;
    struct CourseInfo *course = &race->course;
    int length = *course->course_length;
    int line_idx = race_select_available_course_line(6);
    int dist = distance << 16;
    struct CourseLine *line;
    struct CourseLineEntry *entries;
    int count, min, max;
    int value, index, i;
    int x, y, next_x, next_y;

    if (line_idx == -1) {
        return 0;
    }
    line = ((struct CourseLines *)g_race_course_lines)->lines[line_idx];
    count = line->count;
    entries = line->entries;
    if (*(unsigned short *)(get_course_entry(race->course_id) + 8) & 32) {
        int *sectors;
        int last;

        min = entries[count - 1].dist - length;
        if (dist < min) {
            dist = min;
        }
        sectors = course->sector_dist;
        last = course->sector_count - 1;
        max = sectors[last] - (20 << 16);
        if (dist > max) {
            dist = max;
        }
    } else {
        max = length - (20 << 16);
        if (dist < -max) {
            dist = -max;
        } else if (dist > max) {
            dist = max;
        }
    }
    while (dist < 0) {
        dist += length;
    }
    while (dist >= length) {
        dist -= length;
    }
    value = entries[count - 1].value;
    index = count - 1;
    for (i = 0; i < count; i++) {
        if (entries[i].dist >= dist) {
            index = i;
            value = entries[index].value;
            break;
        }
    }
    race_interpolate_course_line_position(line_idx, index, dist, &x, &y);
    race_interpolate_course_line_position(line_idx, index, dist + (10 << 16), &next_x, &next_y);
    *out_value = value;
    *out_x = x;
    *out_y = y;
    *out_dx = next_x - x;
    *out_dy = next_y - y;
    return distance;
}

static unsigned int race_initial_car_reverse_index(unsigned int arg1)
{
    if (*(void * *)(24 + (char *)*(void * *)&g_race_course_lines) == 0) {
        return 0;
    }
    return 8 - arg1;
}

int race_drive_speed_difference_gain_q12(int arg1)
{
    if (arg1 < 0)
        arg1 = -arg1;
    arg1 -= 34133;
    if (arg1 < 0)
        arg1 = 0;
    arg1 = fixed_mul_q12_floor64(arg1, 30) + 4096;
    if (arg1 >= 4608)
        arg1 = 4608;
    return arg1;
}

static int race_engine_speed_from_driven_axles(struct RaceCarMotion *car)
{
    struct GearRatiosView {
        char pad[0x370];
        unsigned char drive_type;
        char pad1[3];
        short torque_split;
        char pad2[0x2e];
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

static void race_update_engine_rpm_clamped(struct RaceCarMotion *car)
{
    int minimum = car->data.engine.min_rpm - 1;
    int rpm = fixed_mul_q12_floor64(car->engine_speed, 60);

    if (rpm < minimum)
        rpm = minimum;
    car->rpm = rpm;
}

static void race_update_single_gear_drive_state(struct RaceFlagState *state, int index)
{
    if (state->value == 0)
        state->flag = 0;
    else
        state->flag = 1;
}

static void race_car_compute_longitudinal_slip_ratios(unsigned int arg1, int arg2)
{
    struct Slip {
        char pad[16];
        char reference;
        char pad1;
        char direction;
        char pad2;
        short ratio;
        short pad3;
        short x, z;
    };
    struct Scratch {
        struct Slip wheel[4];
        char pad[32];
    };
    struct Wheel {
        char pad[24];
        int speed;
        char pad1[14];
        short scale;
        int x, z;
        char pad2[16];
        short ratio;
        char pad3[34];
    };
#if GT2_LOCALE_JP
    enum { slip_threshold = 568 };
#else
    enum { slip_threshold = 70 };
#endif
    unsigned int i;
    struct Slip *slip, *base;

    i = 0;
    base = ((struct Scratch *)0x1f800004)[arg2].wheel;
    for (;;) {
        struct Wheel *wheel;
        int velocity, speed;
        if (i >= 4)
            break;
        wheel = (struct Wheel *)(arg1 + 1120) + i;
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

static void race_evaluate_tire_slip_curves(void *arg1, int count)
{
    struct TireAxle {
        char pad0[44];
        char curve1[64];
        char curve2[108];
    };
    struct TireData {
        char pad0[404];
        struct TireAxle axles[2];
        char pad344[1120 - 404 - 2 * 216];
    };
    struct TireWheel {
        char pad0[58];
        short slip_magnitude;
        char pad3c[10];
        short slip_curve_output_2;
        char pad48[32];
    };
    struct TireCar {
        struct TireData data;
        struct TireWheel wheels[4];
    };
    struct TireEntry {
        char pad0[44];
        struct TireCar car;
        char pad_end[2880 - 44 - 1120 - 4 * 104];
    };
    struct ScratchWheel {
        char pad0[20];
        short signed_slip;
        short slip_curve_output_1;
        char pad18[4];
    };
    struct ScratchCar {
        struct ScratchWheel wheels[4];
        char pad70[32];
    };
    struct ScratchWheelView {
        int pad;
        struct ScratchWheel wheel;
    };
    struct TireEntry *entries = (struct TireEntry *)arg1;
    int i;
    unsigned int j;
    unsigned int scratch;

    i = 0;
    scratch = 0x1f800000;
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
            struct ScratchCar *scratch_car;
            unsigned int car_offset;
            int val;

            if (j >= 4)
                break;
            car_offset = sizeof(int) + i * sizeof(struct ScratchCar);
            view = (struct ScratchWheelView *)(j * sizeof(struct ScratchWheel) +
                                               i * sizeof(struct ScratchCar) + scratch);
            scratch_car = (struct ScratchCar *)(car_offset + scratch);
            axle = &data->axles[j >> 1];
            race_interpolate_curve_pair(axle->curve1, axle->curve2,
                          view->wheel.signed_slip,
                          &scratch_car->wheels[j].slip_curve_output_1,
                          &car->wheels[j].slip_curve_output_2);
            val = view->wheel.signed_slip;
            if (val < 0)
                val = -val;
            car->wheels[j].slip_magnitude = val;
        }
    }
}

static void race_apply_next_gear(struct RaceCarMotion *car, int index)
{
    struct Scratch {
        char pad[0x364];
        signed char flags[4][4];
    } *scratch = (struct Scratch *)0x1f800000;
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
    struct Scratch {
        char pad[0x364];
        signed char flags[4][4];
    } *scratch = (struct Scratch *)0x1f800000;
    int gear = car->gear;
    int next = -1;

    if (!scratch->flags[index][0]) {
        if (car->speed > 1138 || car->field_708) {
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

void race_update_tire_wear_and_grip(void *arg1, int count)
{
    struct TireParams {
        char pad[144];
        char load_curve[44];
        char angle_curve[28];
    };
    struct WearWheel {
        char pad[8];
        int load;
        char pad_c[8];
        unsigned char surface;
        char pad_15[31];
        int grip;
        short factor;
        char pad_3a[5];
        char indicator;
        char pad_40[36];
        int wear;
    };
    struct WearData {
        char pad[404];
        struct TireParams tire[2];
        char pad_344[4];
        short surface_factor[16];
        short camber[2];
        char pad_36c[244];
    };
    struct WearCar {
        struct WearData data;
        struct WearWheel wheels[4];
        char pad_600[70];
        short angle;
        char pad_648[174];
        short previous_angle;
        char pad_6f8[149];
        unsigned char flags;
        char pad_78e[902];
    };
    struct WearEntry {
        char pad[44];
        struct WearCar car;
    };
    struct WearEntry *entries = arg1;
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

void race_update_wheel_slip_angles_and_weights(void *arg1, int count)
{
    struct SlipWheel {
        char pad0[44];
        int vx;
        int vy;
        char pad34[28];
        short slip_angle;
        short slip_weight;
        char pad54[20];
    };
    struct SlipCar {
        char pad0[1120];
        struct SlipWheel wheels[4];
    };
    struct SlipEntry {
        char pad0[44];
        struct SlipCar car;
        char pad_end[2880 - 44 - 1120 - 4 * 104];
    };
    struct SlipEntry *entries = (struct SlipEntry *)arg1;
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
    char pad0[8];
    int load;
    short angle;
    char pad0e[6];
    unsigned char surface;
    char pad15[3];
    int speed;
    char pad1c[6];
    unsigned char field_22;
    char pad23[7];
    short scale;
    int previous_speed;
    int field_30;
    int field_34;
    short field_38;
    short slip;
    short lateral_slip;
    unsigned char wear_delta;
    char pad3f[7];
    short limit;
    char pad48[8];
    short direction;
    short gain;
    int lateral;
    int drive;
    int brake;
    short input;
    char pad62;
    unsigned char flags;
    int wear;
};

struct DriveGears {
    char pad0[2];
    unsigned char count;
    char pad3[33];
    unsigned short limit;
    char pad26[118];
    int field_9c;
};

struct DriveData {
    char pad0[12];
    short axle[2];
    char pad10[8];
    short track[2];
    char pad1c[12];
    short mass, inverse_mass;
    char pad2c[8];
    short field_34;
    char pad36[50];
    int inverse_inertia;
    char pad6c[16];
    EngineCurve engine;
    char pad_engine[404 - 124 - sizeof(EngineCurve)];
    char curves[2][216];
    char pad344[44];
    struct DriveGears gears;
    short wheel_mass[2];
    int scales[2];
    int rear_scale;
    char pad41c[20];
    int base_load[2];
    char pad43c[12];
    short lateral_wear[2], slip_wear[2];
    char pad450[13];
    signed char field_45d;
    char pad45e[2];
};

struct DriveBody {
    struct DriveData data;
    struct DriveWheel wheels[4];
    char pad600[10];
    short gain;
    char pad60c[6];
    short field_612;
    short rear_input;
    char pad616[2];
    unsigned char gear, active;
    char pad61a[2];
    unsigned char timer;
    char pad61d[7];
    int engine_speed;
    int velocity[3];
    char pad634[22];
    short field_64a;
    int yaw_rate;
    short field_650, field_652;
    char pad654[20];
    short forward[4], side[4];
    char pad678[44];
    int speed, acceleration;
    short rpm;
    char pad6ae[3];
    signed char field_6b1;
    char pad6b2[76];
    short dt;
    char pad700[8];
    short throttle;
    char pad70a[14];
    unsigned char field_718;
    char pad719;
    short field_71a;
    char pad71c[8];
    int longitudinal_accel, lateral_accel;
    int field_72c, field_730, force;
    char pad738[64];
    int impulse[2];
    char pad780[6];
    unsigned char field_786;
    char pad787[5];
    union {
        unsigned int word;
        struct {
            unsigned char low, flags;
            unsigned short timer;
        } parts;
    } status;
};

struct DriveEntry {
    char pad[44];
    struct DriveBody body;
    char tail[2880 - 44 - sizeof(struct DriveBody)];
};

struct DriveSlip {
    int input, drive, brake;
    char pad0c[4];
    signed char reference;
    char pad11;
    signed char direction;
    char pad13;
    short ratio, force, x, z;
};

struct DriveScratchCar {
    struct DriveSlip wheels[4];
    char pad70[8];
    int previous_speed, target_speed, inverse_mass, resistance, scale;
    char pad8c[4];
};

struct DriveScratch {
    int dt;
    struct DriveScratchCar cars[6];
};

static inline void drive_engine_update(struct DriveBody *car, int i, struct DriveScratch *scratch)
{
    struct DriveData *data = &car->data;
    struct DriveGears *gears = &data->gears;
    EngineCurve *engine = &data->engine;

    if (!car->active) {
        int minimum = (engine->min_rpm << 12) / 60;
        int torque = race_compute_engine_output((struct RaceCarMotion *)car, car->throttle);
        car->engine_speed += fixed_mul_q16_trunc(fixed_mul_q12_trunc(torque, gears->field_9c), scratch->dt);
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
            if (car->active == 2 && car->field_612 == 4096 &&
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

void race_update_drivetrains_and_tire_forces(void *cars, int count)
{
    struct DriveScratch *work = (struct DriveScratch *)0x1f800000;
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
            ((struct DriveScratch *)0x1f800000)->dt = car->dt;
            ((struct DriveScratch *)0x1f800000)->cars[i].target_speed = 0;
            ((struct DriveScratch *)0x1f800000)->cars[i].previous_speed = 0;
            if (car->data.gears.count == 1) {
                race_update_single_gear_drive_state((struct RaceFlagState *)car, i);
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
                        ((struct DriveScratch *)0x1f800000)->cars[i].target_speed = race_engine_speed_from_driven_axles((struct RaceCarMotion *)car);
                    break;
                }
                if (car->active == 2 || car->active == 3) {
                    ((struct DriveScratch *)0x1f800000)->cars[i].previous_speed = car->engine_speed;
                    ((struct DriveScratch *)0x1f800000)->cars[i].target_speed = race_engine_speed_from_driven_axles((struct RaceCarMotion *)car);
                    if (car->active == 3) {
                        if (((struct DriveScratch *)0x1f800000)->cars[i].target_speed < ((struct DriveScratch *)0x1f800000)->cars[i].previous_speed)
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
                    ((struct DriveScratch *)0x1f800000)->cars[i].wheels[j].input = car->wheels[j].input * data->scales[axle] >> 12;
                }
                rear = car->rear_input * data->rear_scale >> 12;

                for (j = 2; ; j++) {
                    int input;
                    if (j >= 4)
                        break;
                    input = ((struct DriveScratch *)0x1f800000)->cars[i].wheels[j].input + rear;
                    ((struct DriveScratch *)0x1f800000)->cars[i].wheels[j].input = input;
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
                    flags = ((struct DriveScratch *)0x1f800000)->cars[i].wheels[j].input ? 2 : 0;
                    if (!wheel->load)
                        flags |= 1;
                    wheel->flags = flags;
                }
            }
        }
    }

    {
        int i = 0;
        struct DriveScratch *scratch = (struct DriveScratch *)0x1f800000;

        for (; ; i++) {
            struct DriveBody *car;
            int load, k;
            if (i >= count)
                break;
            car = &((struct DriveEntry *)cars)[i].body;
            load = 0;
            car->field_72c = 0;
            car->force = 0;
            car->field_730 = 0;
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
        struct DriveScratch *scratch = (struct DriveScratch *)0x1f800000;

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
                    force = fixed_mul_q12_floor64(slip->force, car->wheels[j].field_34);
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
                            wheel->lateral = fixed_mul_q12_low32_trunc(wheel->field_34, force);
                        } else {
                            int angle = angle_delta(wheel->angle + 2048, direction);
                            int force = fixed_mul_q12_trunc(wheel->gain, race_evaluate_lateral_force_curve(data->curves[j / 2], angle));
                            if (force > wheel->limit)
                                force = wheel->limit;
                            else if (force < -wheel->limit)
                                force = -wheel->limit;
                            wheel->lateral_slip = __builtin_abs(force);
                            wheel->lateral = -fixed_mul_q12_low32_trunc(wheel->field_34, force);
                        }
                    }
                    speed = wheel->speed;
                    delta = car->speed - speed;
                    if (speed > -5690 && speed < 5690 && delta > -1138 && delta < 1138) {
                        int wheel_speed;
                        int v = fixed_mul_q12_trunc(gt_cos_tbl[wheel->angle & 4095], wheel->field_30)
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
                    value = fixed_mul_q12_low32_trunc(((struct DriveScratch *)0x1f800000)->cars[i].wheels[j].z, car->wheels[j].drive);
                    drive_force += value;
                }
            }
            car->force += drive_force;
            car->force += ((struct DriveScratch *)0x1f800000)->cars[i].resistance;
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
                ((struct DriveScratch *)0x1f800000)->cars[i].inverse_mass = 0x1000000 / (mass + car->data.mass);
            else
                ((struct DriveScratch *)0x1f800000)->cars[i].inverse_mass = car->data.inverse_mass;
            car->longitudinal_accel += fixed_mul_q12_trunc(car->force + car->field_72c + car->field_71a,
                                                    ((struct DriveScratch *)0x1f800000)->cars[i].inverse_mass);
            car->speed += fixed_mul_q16_trunc(car->longitudinal_accel, ((struct DriveScratch *)0x1f800000)->dt);
            if (car->speed) {
                int speed, force, accel;
                force = 0;
                {
                    unsigned int j;

                    for (j = 0; ; j++) {
                        int value;
                        if (j >= 4)
                            break;
                        value = fixed_mul_q12_low32_trunc(((struct DriveScratch *)0x1f800000)->cars[i].wheels[j].z, car->wheels[j].brake);
                        force += value;
                        force -= fixed_mul_q12_low32_trunc(((struct DriveScratch *)0x1f800000)->cars[i].wheels[j].x, car->wheels[0].lateral);
                    }
                }
                accel = fixed_mul_q12_low32_trunc(((struct DriveScratch *)0x1f800000)->cars[i].inverse_mass, force);
                speed = car->speed + fixed_mul_q16_trunc(accel, ((struct DriveScratch *)0x1f800000)->dt);
                if ((car->speed ^ speed) >= 0) {
                    car->force += force;
                    car->longitudinal_accel += accel;
                } else {
                    speed = 0;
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
            if (car->field_6b1) {
                car->lateral_accel = 0;
                car->field_64a = 0;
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
            car->lateral_accel = fixed_mul_q12_trunc(total - car->field_730, data->inverse_mass);
            car->field_64a = fixed_mul_q12_trunc(car->lateral_accel, data->field_34);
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
            if (car->field_718 || car->status.parts.timer || car->field_786 == 7) {
                car->force = 0;
                car->yaw_rate = 0;
                car->velocity[0] = 0;
                car->velocity[1] = 0;
                if (!car->status.parts.timer) {
                    car->field_650 = 0;
                    car->field_652 = 0;
                    car->velocity[2] = 0;
                }
                continue;
            }
            if (!car->field_6b1) {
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
                    car->field_64a = 0;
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
        struct DriveScratch *scratch = (struct DriveScratch *)0x1f800000;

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
                    if (wheel->wear >= 0 && wheel->field_38 < race_drivetrain_tire_force_scale_q12) {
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
                    if (wheel->field_22) {
                        flag = 1;
                        break;
                    }
                }
            }
            if (flag == 1) {
                car->status.parts.flags |= 4;
                if (car->data.field_45d)
                    car->status.parts.flags |= 8;
            }
        }
    }
}

static int race_find_peak_front_lateral_force_angle(void *arg1)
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
        force = race_evaluate_lateral_force_curve((unsigned char *)arg1 + 404, angle - base);
        val = fixed_mul_q12_trunc(gt_cos_tbl[angle & 0xfff], force);

        if (val > max_val) {
            max_val = val;
            best_deg = deg;
        }
    }
    return (best_deg << 12) / 360;
}

static void race_apply_extended_setup_preset(unsigned int arg1)
{
    struct CarSetupExt {
        unsigned char pad[29];
        unsigned char field_1d;
        unsigned char field_1e;
        unsigned char field_1f;
        unsigned char field_20;
        unsigned char field_21;
        unsigned char field_22;
        unsigned char field_23;
    };

    switch (arg1) {
    case 1:
        ((struct CarSetupExt *)&g_race_options)->field_20 = 2;
        ((struct CarSetupExt *)&g_race_options)->field_22 = 16;
        ((struct CarSetupExt *)&g_race_options)->field_1d = 20;
        ((struct CarSetupExt *)&g_race_options)->field_21 = 10;
        ((struct CarSetupExt *)&g_race_options)->field_1f = 13;
        ((struct CarSetupExt *)&g_race_options)->field_23 = 15;
        ((struct CarSetupExt *)&g_race_options)->field_1e = 25;
        break;
    case 2:
        ((struct CarSetupExt *)&g_race_options)->field_20 = 1;
        ((struct CarSetupExt *)&g_race_options)->field_22 = 8;
        ((struct CarSetupExt *)&g_race_options)->field_1d = 10;
        ((struct CarSetupExt *)&g_race_options)->field_21 = 10;
        ((struct CarSetupExt *)&g_race_options)->field_1f = 13;
        ((struct CarSetupExt *)&g_race_options)->field_23 = 15;
        ((struct CarSetupExt *)&g_race_options)->field_1e = 25;
        break;
    default:
        ((struct CarSetupExt *)&g_race_options)->field_20 = 0;
        ((struct CarSetupExt *)&g_race_options)->field_22 = 0;
        ((struct CarSetupExt *)&g_race_options)->field_1d = 0;
        ((struct CarSetupExt *)&g_race_options)->field_21 = 0;
        ((struct CarSetupExt *)&g_race_options)->field_1f = 100;
        ((struct CarSetupExt *)&g_race_options)->field_23 = 0;
        ((struct CarSetupExt *)&g_race_options)->field_1e = 0;
        break;
    }
}

static unsigned int race_apply_setup_triplet_preset(unsigned int arg1)
{
    struct CarSetupFields {
        unsigned char pad[26];
        unsigned char field_1a;
        unsigned char field_1b;
        unsigned char field_1c;
    };
    unsigned int ret = 0;

    switch (arg1) {
    case 1:
        ret = 1;
        ((struct CarSetupFields *)&g_race_options)->field_1a = 15;
        ((struct CarSetupFields *)&g_race_options)->field_1b = 20;
        ((struct CarSetupFields *)&g_race_options)->field_1c = 100;
        break;
    case 2:
        ret = 1;
        ((struct CarSetupFields *)&g_race_options)->field_1a = 20;
        ((struct CarSetupFields *)&g_race_options)->field_1b = 10;
        ((struct CarSetupFields *)&g_race_options)->field_1c = 20;
        break;
    default:
        ((struct CarSetupFields *)&g_race_options)->field_1a = 0;
        ((struct CarSetupFields *)&g_race_options)->field_1b = 0;
        ((struct CarSetupFields *)&g_race_options)->field_1c = 0;
        break;
    }
    return ret;
}

static void race_load_feedback_parameters(void)
{
    /* The setup reader indexes the feedback and input rates as one parameter block. */
    struct RaceParamTable {
        struct FeedbackTable feedback;
        unsigned char rates[17];
        unsigned char fc5, fc6, fc7;
    };
    struct CurveHeader {
        short count;
        short pad;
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

    race_feedback_curve_point_count = g_race_feedback_table.f0b;
    for (i = 0; i < race_feedback_curve_point_count; i++) {
        race_feedback_speed_breakpoints[i] = g_race_feedback_table.f0c[i] * 2276;
        race_feedback_response_q12[i] = ((int)g_race_feedback_table.feedback_response_thousandths[i] << 12) / 1000;
    }

    for (i = 0; i < 8; i++) {
        race_surface_wave_amplitude[i] = ((int)g_race_feedback_table.f1c[i] << 12) / 1000;
    }

    for (i = 0; i < 8; i++) {
        race_surface_resistance_scale_q12[i] = ((int)g_race_feedback_table.surface_resistance_tenths[i] << 12) / 10;
    }

    for (i = 0; i < 8; i++) {
        race_surface_wave_frequency[i] = ((int)g_race_feedback_table.f2c[i] << 8) / 10;
    }

    for (i = 0; i < 8; i++) {
        race_surface_wave_scale_flags[i] = g_race_feedback_table.surface_wave_scale_flags[i];
    }

    race_steer_error_gain = (int)((struct RaceParamTable *)&g_race_feedback_table)->fc5 << 12;
    race_steer_velocity_damping = ((int)((struct RaceParamTable *)&g_race_feedback_table)->fc6 << 12) / 10;
    race_steer_centering_gain = (int)((struct RaceParamTable *)&g_race_feedback_table)->fc7 << 12;
    ((struct CurveHeader *)&g_race_resistance_curve)->x = race_feedback_speed_breakpoints;
    ((struct CurveHeader *)&g_race_resistance_curve)->y = race_feedback_response_q12;
    ((struct CurveHeader *)&g_race_resistance_curve)->count = race_feedback_curve_point_count;
}

extern unsigned char g_race_render_options[];
extern int fixed_div_shift(int, int, int);

static void race_initialize_simulation_parameters(int arg1)
{
    struct TireParams {
        short f00, f02;
        int f04;
        short f08, f0a, f0c, f0e;
        int f10, f14;
        short f18, f1a, f1c, f1e;
        int f20;
        short f24, f26;
    };
    struct Setup {
        unsigned char pad[12];
        unsigned char scale[4], rate[4];
        unsigned char pad14[9];
        unsigned char f1d, f1e, f1f, f20, f21, f22, f23;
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
        params->f08 = (src[3] << 12) / 100;
        params->f10 = src[7] << 16;
        params->f14 = src[8] << 16;
        params->f0e = fixed_div_shift(4096, src[6] * 2276, 0);
        params->f00 = 409600 / src[0];
        params->f02 = (src[1] << 12) / 100;
        params->f04 = (src[2] - 100) * 1138;
        params->f0a = (src[4] << 12) / 100;
        params->f0c = (src[5] << 12) / 100;
        params->f24 = (src[14] << 12) / 100;
        params->f18 = (src[9] << 12) / 100;
        params->f1a = (src[10] << 12) / 100;
        params->f1c = (src[11] << 12) / 10;
        params->f1e = (src[12] << 12) / 100;
        params->f20 = (src[13] << 12) / 10;
    }

    for (i = 0; ; i++) {
        struct TireParams *params;
        struct Setup *setup;
        int scale, rate;
        if (i >= 4)
            break;
        params = (struct TireParams *)&g_race_tire_slip_params[i];
        setup = (struct Setup *)&g_race_options;
        scale = setup->scale[i];
        if (scale == 0)
            scale = 100;
        if (scale > 100)
            scale = 100;
        params->f26 = (scale << 12) / 100;
        rate = setup->rate[i];
        if (rate == 0)
            rate = 100;
        if (rate > 100)
            rate = 100;
        params->f00 = (params->f00 * 100) / rate;
    }

    g_race_tire_wear_enabled = 0;
    race_tire_max_wear_grip_reduction_q12 = 0;
    race_drivetrain_tire_force_scale_q12 = 0;
    race_initial_tire_condition = 0;
    *(int *)&race_tire_reset_reduction_q12[0] = 0;
    race_tire_wear_breakpoint = 0;
    race_tire_breakpoint_grip_reduction_q12 = 0;
    {
        struct Setup *setup = (struct Setup *)&g_race_options;
        if (setup->f1d && !(*(unsigned short *)(get_course_entry(*(unsigned char *)&g_race_course_id) + 8) & 4) &&
            setup->f22 < setup->f1d && setup->f23 < setup->f1e && setup->f1f < setup->f1e) {
            g_race_tire_wear_enabled = setup->f1d * 10000;
            race_tire_max_wear_grip_reduction_q12 = (setup->f1e << 12) / 100;
            race_drivetrain_tire_force_scale_q12 = ((100 - setup->f1f) << 12) / 100;
            race_initial_tire_condition = -setup->f20 * 10000;
            *(int *)&race_tire_reset_reduction_q12[0] = (setup->f21 << 12) / 100;
            race_tire_wear_breakpoint = setup->f22 * 10000;
            race_tire_breakpoint_grip_reduction_q12 = (setup->f23 << 12) / 100;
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

static void race_reset_clock_and_sector_timing(void);

extern void race_set_scale_percent(int);

unsigned int race_initialize_simulation_session(void)
{
    struct RaceModeBlock {
        unsigned char pad0[3];
        unsigned char field_03;
        unsigned char pad4[3];
        signed char field_07;
        unsigned char pad8[2];
        unsigned char mode;
        unsigned char rest[0xbf7c - 11];
    };
    int enable;
    int setup_mode;
    int idx = 1;

#if GT2_EARLY_JP_ARCADE_LAYOUT
    race_set_scale_percent(100);
#endif
    enable = 0;
    setup_mode = 0;

    switch (((struct RaceModeBlock *)&g_race_block_base)[idx].mode) {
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
        struct RaceModeBlock *base = (struct RaceModeBlock *)&g_race_block_base;
        int idx2 = 1;
        struct RaceModeBlock *b = &base[idx2];
        enable = race_apply_setup_triplet_preset(b->field_07);
        setup_mode = b->field_03;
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

void race_initialize_car_collision_state(void)
{
    struct RaceCollisionInitView {
        unsigned char pad0[0x188];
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

void race_read_car_input_by_mode(void *arg1, void *arg2)
{
    struct RaceCarInputArgs {
        unsigned char pad[0x18];
        short mode;
    };
    struct RaceCarInputState {
        unsigned char field_00;
        unsigned char field_01;
        unsigned short input_playback_count;
    };
    struct RaceCarInputArgs *in = arg2;
    struct RaceCarInputState *state;

    memset(arg1, 0, 12);
    switch (in->mode) {
    case 2:
        race_update_primary_input_and_replay_cursor((unsigned int)in, (unsigned int)arg1);
        break;
    case 3:
        race_update_secondary_pad_input(in, arg1);
        break;
    case 1:
        state = race_get_session_state();
        if (state->field_01 != 1 && (state->field_00 == 3 || race_session_has_ended())) {
            memset(arg1, 0, 12);
        } else {
            state->input_playback_count++;
            race_play_input_stream_controls(in, arg1);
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
    int temp;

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
        temp = x;
        x = y;
        y = temp;
    }
    if (x < z) {
        temp = x;
        x = z;
        z = temp;
    }
    return x + ((y + z) >> 2);
}

static int sector_crossing_times[4][6];
static short sector_leader_laps[4];
static signed char sector_crossing_counts[4];
static signed char sector_processed_crossing_counts[4];

struct RaceModeBlock_c3f4 {
    unsigned char pad0[8];
    unsigned char rate, pad9;
    unsigned char mode;
    unsigned char pad11[4];
    unsigned char laps;
};

static inline struct RaceModeBlock_c3f4 *race_get_mode_settings(unsigned char *base)
{
    return (struct RaceModeBlock_c3f4 *)(base + 0xbf7c);
}

static void race_reset_clock_and_sector_timing(void)
{
    int i, j;

    g_race_elapsed_time = 0;
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 6; j++) {
            sector_crossing_times[i][j] = 0x157529ff;
        }
        sector_leader_laps[i] = -1;
        sector_crossing_counts[i] = 0;
        sector_processed_crossing_counts[i] = 0;
    }

    g_race_lap_split_crossing_state = 0;
    if (race_is_recorded_car_enabled()) {
        g_race_lap_split_crossing_state = 1;
    }

    g_race_finish_check_state = 0;
    switch (race_get_mode_settings(&g_race_block_base)->mode) {
    case 2:
    case 4:
    case 12:
        if (race_get_mode_settings(&g_race_block_base)->laps == 99) {
            g_race_finish_check_state = 1;
        }
        break;
    }
}

static signed char sector_crossing_car_indices[4][6];
extern void race_hook_noop(int, int);

static void race_record_sector_crossing(int arg1, int lap, int sector, unsigned int time, int elapsed_lap_time, int car)
{
    int pos, i;
    int best = sector_leader_laps[sector];

    if (lap > best) {
        sector_leader_laps[sector] = lap;
        sector_crossing_counts[sector] = 1;
        sector_processed_crossing_counts[sector] = 0;
        sector_crossing_times[sector][0] = time;
        sector_crossing_car_indices[sector][0] = car;
    } else if (lap == best) {
        if (sector_crossing_counts[sector] == sector_processed_crossing_counts[sector]) {
            pos = sector_processed_crossing_counts[sector];
        } else {
            pos = sector_crossing_counts[sector];
            for (i = pos; i > sector_processed_crossing_counts[sector]; i--) {
                if (time >= (unsigned int)sector_crossing_times[sector][i - 1])
                    break;
                pos = i - 1;
            }
            for (i = sector_crossing_counts[sector]; i > pos; i--)
                sector_crossing_times[sector][i] = sector_crossing_times[sector][i - 1];
        }
        sector_crossing_times[sector][pos] = time;
        sector_crossing_car_indices[sector][pos] = car;
        sector_crossing_counts[sector]++;
    } else {
        race_hook_noop(car, best - lap);
    }
}

static inline unsigned char *race_course_data(unsigned char *base)
{
    return base + 0xb534;
}

static inline unsigned char *race_split_data(unsigned char *base)
{
    return base + 0xb558;
}

struct LapCar {
    char pad[1118];
    unsigned char mode;
    char pad1[421];
    int distance;
    short lap;
    char pad2[164];
    unsigned short count;
    unsigned char split;
    char pad3[71];
    unsigned short lap_count;
    unsigned char flag, flag2, finished;
    char pad4[131];
    unsigned int start;
    char pad5[9];
    unsigned char flags;
};

static int race_process_car_lap_and_split_crossings(struct LapCar *car, int old, int index)
{
    struct Course {
        char pad[16];
        int *length;
        char gap[16];
        int splits;
    };
    struct Marks {
        int pad;
        int distance[1];
    };
    enum { tick_fast = GT2_LAP_TIME_SCALE_HALF, tick_slow = GT2_LAP_TIME_SCALE_NUM };
#if GT2_LOCALE_JP
    enum { check_split_lap = 0 };
#else
    enum { check_split_lap = 1 };
#endif
    int result = 0;
    int pos = car->distance;
    int length = *((struct Course *)race_course_data((unsigned char *)&g_race_context))->length;
    int mark, last, lap, fraction, rest, finish, update;

    if (pos >= old) {
        if (old + length / 2 < pos) {
            car->flags |= 2;
            result = 1;
        } else {
            if (!car->finished) {
                int drag_mark = 0;
                switch (race_get_mode_settings(&g_race_block_base)->mode) {
                case 7: drag_mark = 400 << 16; break;
                case 8: drag_mark = 1000 << 16; break;
                }
                if (drag_mark && !(car->flags & 2) && old < drag_mark && pos >= drag_mark) {
                    int dist, span, part;
                    unsigned int raw, time;
                    dist = drag_mark - old;
                    span = pos - old;
                    part = (race_get_mode_settings(&g_race_block_base)->rate == 1 ?
                            dist * tick_fast : dist * tick_slow) / span;
                    raw = g_race_elapsed_time + part;
                    time = raw / 3;
                    race_hook_lap_time(index, 1, time, time - car->start, car->lap_count, car->flag);
                }
            }
            {
                struct Marks *marks = (struct Marks *)(race_course_data((unsigned char *)&g_race_context) + 0x24);
                mark = marks->distance[car->split];
            }
            if (!(car->flags & 2) && (!check_split_lap || car->lap) && old < mark && pos >= mark) {
                if (!car->finished) {
                    int dist, span, part;
                    unsigned int raw, time, elapsed;
                    dist = mark - old;
                    span = pos - old;
                    part = (race_get_mode_settings(&g_race_block_base)->rate == 1 ?
                            dist * tick_fast : dist * tick_slow) / span;
                    raw = g_race_elapsed_time + part;
                    time = raw / 3;
                    if (race_is_recorded_car_enabled() && car->mode == 2)
                        elapsed = (raw + ((int *)race_get_timing_record_pair())[48]) / 3 - car->start;
                    else
                        elapsed = time - car->start;
                    race_record_sector_crossing((int)car, car->lap - 1, car->split, time, elapsed, index);
                    if (race_get_mode_settings(&g_race_block_base)->mode == 3) {
                        car_record_sector_time(car, index, car->lap, car->split, elapsed);
                    } else {
                        struct Race { unsigned char pad[0x5d30], id; } *race = (struct Race *)&g_race_context;
                        finish = (((unsigned short *)get_course_entry(race->id))[4] & 0x20) &&
                            (car->split == ((struct Course *)race_course_data((unsigned char *)race))->splits - 1);
                        if (finish) {
                            race_hook_lap_time(index, 1, time, elapsed, car->lap_count, car->flag);
                            car->lap = 2;
                            race_apply_post_finish_driving_mode(car);
#if GT2_EARLY_JP_ARCADE_LAYOUT
                            car->start = time;
                            if (race_is_recorded_car_enabled())
                                race_process_car_finish_time(car, raw, 0, 0, car->flag, 0);
#else
                            if (race_is_recorded_car_enabled())
                                race_process_car_finish_time(car, raw, 0, 0, car->flag, 0);
                            car->start = time;
#endif
                        } else {
                            race_hook_split_time(index, car->split, elapsed, car->flag);
                        }
                    }
                }
                car->split++;
            }
        }
    } else if (pos + length / 2 < old) {
        if (car->flags & 2) {
            car->flags &= ~2;
#if GT2_LOCALE_JP
            if (!car->lap)
                car->lap++;
#endif
        } else if (!car->lap && !g_race_lap_split_crossing_state) {
            car->lap++;
        } else {
            int dist, span, part;
            unsigned int raw, time, elapsed;
            dist = length - old;
            span = dist + pos;
            part = (race_get_mode_settings(&g_race_block_base)->rate == 1 ?
                    dist * tick_fast : dist * tick_slow) / span;
            last = car->split;
            car->split = 0;
            if (!car->finished) {
                raw = g_race_elapsed_time + part;
                time = raw / 3;
                if (race_is_recorded_car_enabled() && car->mode == 2)
                    elapsed = (raw + ((int *)race_get_timing_record_pair())[48]) / 3 - car->start;
                else
                    elapsed = time - car->start;
                rest = (race_get_mode_settings(&g_race_block_base)->rate == 1 ? tick_fast : tick_slow) - part;
                lap = car->lap;
                car->lap++;
                fraction = (dist << 12) / span;
                if (!lap) {
                    if (race_is_recorded_car_enabled())
                        race_process_car_finish_time(car, 0x405f7dfd, fraction, rest, 0, 1);
                } else {
                    race_record_sector_crossing((int)car, lap - 1, last, time, elapsed, index);
                    if (race_get_mode_settings(&g_race_block_base)->mode == 3) {
                        car_record_lap_time(car, index, lap, time, elapsed, car->lap_count);
                    } else {
                        race_hook_lap_time(index, lap, time, elapsed, car->lap_count, car->flag);
                        if (race_is_recorded_car_enabled())
                            race_process_car_finish_time(car, raw, fraction, rest, car->flag, 1);
                        if (race_get_mode_settings(&g_race_block_base)->mode != 9) {
                            car->lap_count = car->count;
                            car->flag2 = car->flag = 0;
                        }
                    }
                }
                if (race_get_mode_settings(&g_race_block_base)->mode != 3)
                    car->start = time;
            }
        }
    } else {
        result = 1;
    }
    update = 0;
    if (race_is_recorded_car_enabled())
        update = !g_race_context.pad_00[28];
    if (update)
        race_update_car_record_snapshots((unsigned int)car);
    return result;
}

static void race_update_car_track_progress(struct PlaceCar *car, int index)
{
    struct PlaceVec3 pos;
    int old = car->track_dist;
    struct RaceEntries *race = &g_race_context;
    int x, z, speed;

    pos.x = car->pos_x << 4;
    pos.y = car->pos_y << 4;
    pos.z = car->pos_z << 4;
    car->track_dist = race_interpolate_distance_along_track(race, car->sector, &pos);
    if (race->field_20)
        return;
    if (race_process_car_lap_and_split_crossings(car, old, index) == 1) {
        car->f78d |= 1;
        x = car->longitudinal_velocity;
        speed = fixed_mul_q12_floor64(x, x);
        z = car->lateral_velocity;
        speed += fixed_mul_q12_floor64(z, z);
        if (speed >= 7905) {
            if (!car->collision_flags && ((signed char *)car)[1117] != 2 && !car->driving_mode)
                car_set_timed_notice(car, 1, 0);
        } else if (speed < 2845) {
            car_set_timed_notice(car, 0, 0);
        }
    } else {
        car->f78d &= ~1;
        car_set_timed_notice(car, 0, 0);
    }
    race_update_pit_stop_state(car, car->track_dist, old);
}

extern signed char g_race_car_rank_order[];

void race_update_car_progress_and_sector_gaps(unsigned int arg1, int arg2)
{
    struct RaceCarEntry {
        unsigned char pad0[44];
        unsigned char data[2880 - 44];
    };
    struct CourseSectorInfo {
        unsigned char pad[36];
        int count;
    };
    int i;
    int j;

    for (i = 0; ; i++) {
        int idx;
        if (i >= arg2)
            break;
        idx = g_race_car_rank_order[i];
        race_update_car_track_progress(((struct RaceCarEntry *)arg1)[idx].data, idx);
    }

    for (i = 0; ; i++) {
        struct CourseSectorInfo *course = (struct CourseSectorInfo *)&g_race_course_sector_info;
        if (i >= course->count + 1)
            break;
        if (sector_processed_crossing_counts[i] != sector_crossing_counts[i]) {
            for (j = sector_processed_crossing_counts[i]; ; j++) {
                int car;
                if (j >= sector_crossing_counts[i])
                    break;
                car = sector_crossing_car_indices[i][j];
                if (j != 0) {
                    race_hook_time_gap(car, sector_crossing_times[i][j] - sector_crossing_times[i][0]);
                }
            }
            sector_processed_crossing_counts[i] = sector_crossing_counts[i];
        }
    }
}

int race_check_finish_condition(void)
{
    return g_race_finish_check_state && (unsigned int)g_race_elapsed_time > 0x1499700;
}

void race_advance_elapsed_time(void)
{
    struct RaceClockState {
        unsigned char pad0[0x20];
        unsigned short paused;
        unsigned char pad22[0x7bc - 0x22];
        short timer;
    };
    struct RaceModeBlock {
        unsigned char pad0[8];
        unsigned char rate;
        unsigned char pad9;
        unsigned char mode;
    };
    struct RaceClockState *race = (struct RaceClockState *)&g_race_context;
    struct RaceModeBlock *block;
    int off = 0xbf7c;
    int blocked;

    if (race->paused != 0)
        return;

    block = (struct RaceModeBlock *)(&g_race_block_base + off);
    blocked = (block->mode == 6 && race->timer == 0);
    if (blocked)
        return;

    g_race_elapsed_time = (block->rate == 1) ? g_race_elapsed_time + GT2_LAP_TIME_SCALE_HALF : g_race_elapsed_time + GT2_LAP_TIME_SCALE_NUM;
}

int race_get_car_display_lap(RaceCarStateView *car)
{
    int value = car->current_lap;
    struct RaceStateBlock {
        char pad[10];
        unsigned char mode;
        char rest[0xbf7c - 11];
    };
    int i = 1;

    if (value <= 0 || (((struct RaceStateBlock *)&g_race_block_base)[i].mode == 3 && g_race_timing_mode == 5))
        value = 1;
    return value;
}

static void race_reset_car_timing_fields(unsigned char *p)
{
    p[0x751] = 0;
    p[0x756] = 0;
    *(unsigned int *)(0x75c + p) = 0x157529ff;
}
