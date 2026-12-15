#include "gt2_config.h"
#include "race_car_performance.h"
#include "race_car_data.h"

#if GT2_EARLY_JP_ARCADE_LAYOUT
extern int g_race_scale_q12;

void race_set_scale_percent(int percent)
{
    g_race_scale_q12 = percent * 4096 / 100;
}
#endif

extern int race_surface_resistance_scale_q12[8];
extern int g_race_resistance_curve[4];
struct RaceSlipParam { unsigned char pad0[36]; short f24; short pad26; };
struct RaceSlipParam g_race_tire_slip_params[4];
int fixed_mul_q12_trunc(int a, int b);
int fixed_mul_q12_floor64_shift(int, int, int);
int eval_engine_curve_clamped(void *, int);

void race_car_estimate_top_speed(struct RaceCarData *car)
{
    int speed_limit_kph, gear;
    struct GearTable *gears;
    int speed_kph, speed_step_kph;

    gears = &car->gears;
    if (gears->count == 1) {
        car->top_speed_q12 = 0x32028;
        return;
    }
    speed_limit_kph = fixed_mul_q12_floor64_shift(car->top_speed_q12, 14745, 12);
    speed_step_kph = speed_limit_kph / 500 + 1;
    gear = 1;
    speed_kph = 0;
    for (;;) {
        int engine_rps_q12, engine_torque, drive_force, scaled_speed_squared, drag0, drag1, engine_rpm;

        if (speed_kph >= speed_limit_kph)
            break;
        engine_rps_q12 = fixed_mul_q12_trunc(speed_kph * 1138, gears->ratios[gear]);
        engine_rpm = engine_rps_q12 * 60 / 4096;
        engine_torque = eval_engine_curve_clamped(&car->engine, engine_rps_q12);
        drive_force = fixed_mul_q12_trunc(engine_torque, fixed_mul_q12_trunc(25736, gears->ratios[gear]));
        scaled_speed_squared = speed_kph * 1138 < 0 ? -(speed_kph * 1138) : speed_kph * 1138;
        scaled_speed_squared >>= 5;
        scaled_speed_squared = scaled_speed_squared * scaled_speed_squared >> 12;
        drag0 = car->resistance_load_coefficient_0 * scaled_speed_squared >> 12;
        drag1 = car->resistance_load_coefficient_1 * scaled_speed_squared >> 12;
        if (fixed_mul_q12_trunc(car->base_resistance_load + drag0 + drag1,
                         fixed_mul_q12_trunc(race_surface_resistance_scale_q12[0], eval_engine_curve_clamped(&g_race_resistance_curve, speed_kph * 1138)))
            + (car->aero_drag_coefficient * scaled_speed_squared >> 12) < drive_force)
            car->top_speed_q12 = speed_kph * 1138;
        if (gear < gears->count && engine_rpm > gears->limit)
            gear++;
        speed_kph += speed_step_kph;
    }
}

short race_adjust_low_spec_f5a(short value)
{
    if (value >= 900)
        return value;
    if (value < 750)
        value = 750;
    if (value <= 400)
        return 600;
    return 600 + (value - 400) * 300 / 500;
}

int race_clamp_scaled_spec_f57(int value)
{
    if (value < 12000)
        value = 12000;
    return value;
}

int race_clamp_scaled_spec_f59(int value)
{
    if (value < 12000)
        value = 12000;
    return value;
}
