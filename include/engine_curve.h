#ifndef ENGINE_CURVE_H
#define ENGINE_CURVE_H

typedef struct {
    unsigned char rpm;
    unsigned char peak;
    unsigned char spool_rate;
} CarSpecBoost;

typedef struct {
    unsigned char spec_prefix[45];
    unsigned char boost_limit;
    unsigned char spec_before_boost_curves[330];
    unsigned char primary_boost_rpm;
    unsigned char primary_boost_peak;
    unsigned char primary_boost_response;
    unsigned char secondary_boost_rpm;
    unsigned char secondary_boost_peak;
    unsigned char secondary_boost_response;
    unsigned char spec_before_boost_modes[30];
    unsigned char primary_boost_mode;
    unsigned char secondary_boost_mode;
} TurboCarSpec;

typedef struct {
    short count;
    signed char extrap_lo;
    signed char extrap_hi;
    int *x_ptr;
    int *y_ptr;
    int xs[16];
    int ys[16];
    unsigned short max_rpm;
    unsigned short min_rpm;
    int engine_brake_slope;
    short boost_rpm[2];
    short boost_peak[2];
    int boost_spool_rate[2];
    int boost_falloff[2];
    short boost_limit;
    unsigned char boost_mode[2];
} EngineCurve;

typedef struct {
    unsigned short max_power, power_rpm;
    unsigned short max_torque, torque_rpm;
    unsigned short redline;
    unsigned short count;
    short rpm[16], power[16], torque[16];
} DynoCurve;

int engine_calc_turbo_boost(EngineCurve *eng, short rpm0, short rpm1);
int eval_turbo_boost_clamped(EngineCurve *eng, short rpm0, short rpm1);
void engine_init_turbo_curve(TurboCarSpec *car, EngineCurve *eng);
void build_engine_curve(void *spec, EngineCurve *eng, void *extra);
void compute_dyno_curve(EngineCurve *eng, unsigned short *dyno);
unsigned short compute_car_max_power(void *spec, unsigned short *dyno);
int fixed_div_shift(int a, int b, int shift);


unsigned int calculateGearRatioBounds(int count, unsigned int valuesAddress, unsigned int lowerAddress, unsigned int upperAddress);

extern unsigned int calculateGearRatios(void *data, unsigned int target_speed, unsigned int gear_ratios_address);
extern short calculate_tire_dimensions_q12(unsigned char *spec, int rear, short *radius, short *width, short *sidewall);
extern int fixed_mul_q16_trunc(int a, int b);
extern int resolve_drivetrain_settings(unsigned char *spec, unsigned char *mode, unsigned char *use_rear_tire, short *amount, short *limit);

#endif
