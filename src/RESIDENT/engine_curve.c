#include "engine_curve.h"

extern int resolve_drivetrain_settings(unsigned char *, unsigned char *, unsigned char *, short *, short *);
extern short calculate_tire_dimensions_q12(unsigned char *, int, short *, short *, short *);
extern int fixed_mul_q12_trunc(int, int);
static unsigned char gear_step_table[3][6] = {
    { 0x9b, 0xa5, 0xbc, 0xbe, 0xbe, 0xc8 },
    { 0xa5, 0xaf, 0xbe, 0xc0, 0xbe, 0xc8 },
    { 0xaa, 0xb4, 0xc0, 0xc2, 0xbe, 0xc8 },
};

struct GearRatioCalculationSpec {
    unsigned char pad_00[40];
    short final_drive_ratio;
    unsigned char gear_count;
    unsigned char pad_2b[7];
    unsigned char max_rpm;
};

unsigned int calculateGearRatios(void *data, unsigned int target_speed, unsigned int gear_ratios_address)
{
    struct GearRatioCalculationSpec *spec = (struct GearRatioCalculationSpec *)(data);
    int speed = target_speed;
    unsigned char mode, use_rear_tire;
    short amount, limit, radius, width, sidewall;
    int gear_count, index, speed_interp_weight, finalDrive, ratio, gear_ratio_step, step_multiplier, first_gear_multiplier, base, reverse_ratio;
    unsigned char *gear_step_row;
    resolve_drivetrain_settings(spec, &mode, &use_rear_tire, &amount, &limit);
    calculate_tire_dimensions_q12(spec, use_rear_tire, &radius, &width, &sidewall);
    gear_count = spec->gear_count;
    index = gear_count;
    if (index < 5)
        index = 5;
    gear_step_row = gear_step_table[index - 5];
    speed *= 1138;
    speed_interp_weight = (((int)target_speed - 150) << 12) / 250;
    finalDrive = (spec->final_drive_ratio << 12) / 1000;
    base = ((radius * 25736) >> 12) * 100;
    base = fixed_div_shift(spec->max_rpm * base, speed, 0);
    ratio = fixed_div_shift(base / 60, finalDrive, 0);
    base = 819200 / gear_step_row[1];
    gear_ratio_step = base + fixed_mul_q12_trunc(speed_interp_weight, 819200 / gear_step_row[0] - base);
    base = 819200 / gear_step_row[3];
    step_multiplier = base + fixed_mul_q12_trunc(speed_interp_weight, 819200 / gear_step_row[2] - base);
    base = 819200 / gear_step_row[5];
    first_gear_multiplier = base + fixed_mul_q12_trunc(speed_interp_weight, 819200 / gear_step_row[4] - base);
    for (index = gear_count; index > 0; index--) {
        if (index == 1)
            ratio = fixed_mul_q12_trunc(ratio, first_gear_multiplier);
        ((short *)gear_ratios_address)[index] = fixed_mul_q12_trunc(ratio, 1000);
        ratio = fixed_mul_q12_trunc(ratio, gear_ratio_step);
        gear_ratio_step = fixed_mul_q12_trunc(gear_ratio_step, step_multiplier);
    }
    reverse_ratio = (((short *)gear_ratios_address)[1] * 3 + ((short *)gear_ratios_address)[2]) / 4;
    ((short *)gear_ratios_address)[0] = reverse_ratio;
    return reverse_ratio;
}

unsigned int calculateGearRatioBounds(int count, unsigned int valuesAddress, unsigned int lowerAddress, unsigned int upperAddress)
{
    short *values, *lower, *upper;
    int index, result;
    values = (short *)valuesAddress;
    lower = (short *)lowerAddress;
    upper = (short *)upperAddress;
    upper[1] = values[1] * 9 / 8;
    for (index = 1; index < count; index++) {
        lower[index] = (values[index] * 2 + values[index + 1]) / 3;
        upper[index + 1] = (values[index] + values[index + 1] * 2) / 3;
    }
    lower[count] = values[count] * 7 / 8;
    lower[0] = values[0] * 7 / 8;
    result = values[0] * 9 / 8;
    upper[0] = result;
    return result;
}

int engine_calc_turbo_boost(EngineCurve *eng, short rpm0, short rpm1)
{
    short rpm[2];
    int i, total = 0;
    rpm[0] = rpm0;
    rpm[1] = rpm1;
    for (i = 0; ; i++) {
        int peak;
        if (i >= 2)
            return total + 4096;
        peak = eng->boost_peak[i];
        if (peak) {
            int turbo_rpm = rpm[i];
            int peak_rpm = eng->boost_rpm[i];
            int delta, boost = 0;
            if (turbo_rpm < peak_rpm) {
                switch (eng->boost_mode[i]) {
                case 0:
                    delta = turbo_rpm - peak_rpm;
                    boost = peak - ((eng->boost_falloff[i] * ((delta * delta) >> 12)) >> 12);
                    break;
                case 1:
                    boost = (eng->boost_falloff[i] * ((turbo_rpm * turbo_rpm) >> 12)) >> 12;
                    break;
                case 2:
                    boost = peak * turbo_rpm / peak_rpm;
                    break;
                }
            } else if (turbo_rpm < peak_rpm * 3) {
                delta = turbo_rpm - peak_rpm;
                boost = peak - (((eng->boost_falloff[i] / 4) * ((delta * delta) >> 12)) >> 12);
            }
            total += boost;
        }
    }
}

int eval_turbo_boost_clamped(EngineCurve *eng, short rpm0, short rpm1)
{
    int boost = engine_calc_turbo_boost(eng, rpm0, rpm1);
    int limit = eng->boost_limit + 4096;

    if (limit < boost) {
        boost = limit;
    }
    return boost;
}

void engine_init_turbo_curve(TurboCarSpec *car, EngineCurve *eng)
{
    if (car->boost_limit == 0) {
        eng->boost_limit = 0;
    } else {
        eng->boost_limit = (car->boost_limit * 4096) / 10;
        if (car->primary_boost_rpm == 0 || car->primary_boost_peak == 0 || car->primary_boost_response == 0) {
            eng->boost_limit = 0;
        }
    }

    if (eng->boost_limit == 0) {
        eng->boost_mode[0] = 0;
        eng->boost_peak[0] = 0;
        eng->boost_spool_rate[0] = 0;
        eng->boost_falloff[0] = 0;
        eng->boost_rpm[0] = 0;
        eng->boost_mode[1] = 0;
        eng->boost_peak[1] = 0;
        eng->boost_spool_rate[1] = 0;
        eng->boost_falloff[1] = 0;
        eng->boost_rpm[1] = 0;
        return;
    }

    eng->boost_mode[0] = car->primary_boost_mode;
    if (eng->boost_mode[0] >= 3) {
        eng->boost_mode[0] = 0;
    }
    eng->boost_peak[0] = (car->primary_boost_peak * 4096) / 10;
    eng->boost_spool_rate[0] = (car->primary_boost_response * 4096) / 10;
    {
        short center = car->primary_boost_rpm * 100;
        int prod = (int)center * (int)center;
        eng->boost_rpm[0] = center;
        eng->boost_falloff[0] = fixed_div_shift(eng->boost_peak[0], prod >> 12, 0);
    }

    eng->boost_mode[1] = 0;
    eng->boost_peak[1] = 0;
    eng->boost_spool_rate[1] = 0;
    eng->boost_rpm[1] = 0;
    eng->boost_falloff[1] = 0;

    if ((car->secondary_boost_peak + car->secondary_boost_response + car->secondary_boost_rpm) != 0 &&
        car->secondary_boost_peak != 0 && car->secondary_boost_rpm != 0 && car->secondary_boost_response != 0) {
        short center;
        int prod;
        eng->boost_mode[1] = car->secondary_boost_mode;
        if (eng->boost_mode[1] >= 3) {
            eng->boost_mode[1] = 0;
        }
        eng->boost_peak[1] = (car->secondary_boost_peak * 4096) / 10;
        eng->boost_spool_rate[1] = (car->secondary_boost_response * 4096) / 10;
        center = car->secondary_boost_rpm * 100;
        prod = (int)center * (int)center;
        eng->boost_rpm[1] = center;
        eng->boost_falloff[1] = fixed_div_shift(eng->boost_peak[1], prod >> 12, 0);
    }
}

extern int eval_engine_curve_clamped(EngineCurve *curve, int x);
int fixed_mul_q12_trunc(int a, int b);

typedef struct {
    unsigned char pad00[19];
    unsigned char min_rpm;
    unsigned char pad14[24];
    unsigned char engine_brake_torque;
    unsigned char pad2d[4];
    unsigned char shift_rpm_hi;
    unsigned char max_rpm;
    unsigned char pad33;
    unsigned char curve_rpm[16];
    unsigned char pad44[18];
    unsigned char curve_points;
    unsigned char pad57[231];
    unsigned short curve_torque[16];
    unsigned char pad15e[78];
    unsigned char torque_scale_lo;
    unsigned char pad1ad;
    unsigned short torque_mult;
    unsigned short torque_scale_hi;
} EngineCarSpec;

void build_engine_curve(void *spec, EngineCurve *eng, void *extra)
{
    EngineCarSpec *car = (EngineCarSpec *)spec;
    int i;
    int lo_scale, hi_scale;

    eng->min_rpm = car->min_rpm * 10;
    eng->max_rpm = (car->max_rpm ? car->max_rpm : car->curve_rpm[car->curve_points - 1]) * 100;
    if (eng->max_rpm < car->shift_rpm_hi * 100 + 500)
        eng->max_rpm = car->shift_rpm_hi * 100 + 500;
    if (car->curve_torque[car->curve_points - 1] == 0)
        car->curve_torque[car->curve_points - 1] = car->curve_torque[car->curve_points - 2];

    lo_scale = car->torque_scale_lo;
    if (lo_scale == 0)
        lo_scale = 100;
    lo_scale *= 10;
    hi_scale = car->torque_scale_hi;
    if (hi_scale == 0)
        hi_scale = 1000;

    {
        int points = car->curve_points;
        int rpm_lo = car->curve_rpm[0];
        int rpm_hi = car->curve_rpm[points - 1];
        for (i = 0; ; i++) {
            int mult, rpm, interp, scale;
            if (i >= points)
                break;
            mult = car->torque_mult;
            if (mult == 0)
                mult = 1000;
            if (mult < 256)
                mult *= 10;
            rpm = car->curve_rpm[i];
            interp = (hi_scale - lo_scale) * (rpm - rpm_lo) / (rpm_hi - rpm_lo);
            eng->xs[i] = ((rpm * 100) << 12) / 60;
            scale = mult * (lo_scale + interp);
            eng->ys[i] = ((long long)((car->curve_torque[i] * 160564) / 4096) * scale) / 100000000;
        }
    }

    eng->count = car->curve_points;
    eng->x_ptr = eng->xs;
    eng->y_ptr = eng->ys;

    eng->engine_brake_slope = fixed_div_shift((car->engine_brake_torque * 160564) / 4096, eng->xs[car->curve_points - 1], 0);

    ((void (*)(void *, EngineCurve *, void *))engine_init_turbo_curve)(car, eng, extra);

    for (i = 0; ; i++) {
        short rpm;
        int clamped, boost, ratio;
        if (i >= eng->count)
            break;
        rpm = car->curve_rpm[i] * 100;
        clamped = eval_turbo_boost_clamped(eng, rpm, rpm);
        boost = engine_calc_turbo_boost(eng, rpm, rpm);
        ratio = fixed_div_shift(clamped, boost, 0);
        eng->ys[i] = fixed_mul_q12_trunc(ratio, eng->ys[i]);
    }
}

typedef struct {
    unsigned short max_power, power_rpm;
    unsigned short max_torque, torque_rpm;
    unsigned short redline;
    short count;
    short rpm[16], power[16], torque[16];
} DynoCurve;

void compute_dyno_curve(EngineCurve *eng, unsigned short *dyno)
{
    DynoCurve *out = (DynoCurve *)dyno;
    int max_power = 0, max_torque = 0, power_rpm = 0, torque_rpm = 0;
    int count = 0, i, rpm, limit;
    for (i = 0; i < eng->count; i++) {
        rpm = eng->xs[i] * 60 / 4096;
        rpm = (rpm + 50) / 100 * 100;
        if (count <= 0 || out->rpm[count - 1] < rpm)
            out->rpm[count++] = rpm;
    }
    out->count = count;
    limit = out->redline = eng->max_rpm;
    if (limit < out->rpm[count - 1])
        limit = out->rpm[count - 1];
    i = 0;
    for (rpm = out->rpm[0]; ; rpm += 100) {
        int curve_torque, torque, power;
        if (rpm > limit) break;
        curve_torque = eval_engine_curve_clamped(eng, rpm * 4096 / 60);
        torque = curve_torque * 10 / 39;
        power = fixed_div_shift(fixed_mul_q12_trunc(fixed_div_shift(curve_torque, 40141, 0), rpm), 2864, 0);
        if (out->rpm[i] == rpm) {
            out->power[i] = power;
            out->torque[i] = torque;
            i++;
        }
        if (rpm <= out->redline) {
            if (max_torque < torque) {
                max_torque = torque;
                torque_rpm = rpm;
            }
            if (max_power < power) {
                max_power = power;
                power_rpm = rpm;
            }
        }
    }
    if (out) {
        out->max_power = max_power;
        out->power_rpm = power_rpm;
        out->max_torque = max_torque;
        out->torque_rpm = torque_rpm;
    }
}

unsigned short compute_car_max_power(void *spec, unsigned short *dyno)
{
    EngineCurve engine;

    build_engine_curve(spec, &engine, 0);
    compute_dyno_curve(&engine, dyno);
    return *dyno;
}

int fixed_mul_q12_low32_trunc(int a, int b)
{
    int product, bias;
    __asm__ volatile ("mult %0,%1" : : "r"(a), "r"(b) : "hi", "lo");
    bias = ((a ^ b) >> 31) & ((1 << 12) - 1);
    __asm__ volatile ("mflo %0" : "=r"(product) : "r"(a), "r"(b));
    return (product + bias) >> 12;
}

int fixed_mul_q16_low32_trunc(int a, int b)
{
    int product, bias;
    __asm__ volatile ("mult %0,%1" : : "r"(a), "r"(b) : "hi", "lo");
    bias = ((a ^ b) >> 31) & ((1 << 16) - 1);
    __asm__ volatile ("mflo %0" : "=r"(product) : "r"(a), "r"(b));
    return (product + bias) >> 16;
}

int fixed_mul_q8_low32_trunc(int a, int b)
{
    int product, bias;
    __asm__ volatile ("mult %0,%1" : : "r"(a), "r"(b) : "hi", "lo");
    bias = ((a ^ b) >> 31) & ((1 << 8) - 1);
    __asm__ volatile ("mflo %0" : "=r"(product) : "r"(a), "r"(b));
    return (product + bias) >> 8;
}

int fixed_mul_q12_low32_trunc_shift(int a, int b, int shift)
{
    int product, bias, mask;
    __asm__ volatile ("mult %0,%1" : : "r"(a), "r"(b) : "hi", "lo");
    shift += 12;
    mask = (1 << shift) - 1;
    bias = ((a ^ b) >> 31) & mask;
    __asm__ volatile ("mflo %0" : "=r"(product) : "r"(a), "r"(b));
    return (product + bias) >> shift;
}

int fixed_mul_q16_low32_trunc_shift(int a, int b, int shift)
{
    int product, bias, mask;
    __asm__ volatile ("mult %0,%1" : : "r"(a), "r"(b) : "hi", "lo");
    shift += 16;
    mask = (1 << shift) - 1;
    bias = ((a ^ b) >> 31) & mask;
    __asm__ volatile ("mflo %0" : "=r"(product) : "r"(a), "r"(b));
    return (product + bias) >> shift;
}

int fixed_mul_q8_low32_trunc_shift(int a, int b, int shift)
{
    int product, bias, mask;
    __asm__ volatile ("mult %0,%1" : : "r"(a), "r"(b) : "hi", "lo");
    shift += 8;
    mask = (1 << shift) - 1;
    bias = ((a ^ b) >> 31) & mask;
    __asm__ volatile ("mflo %0" : "=r"(product) : "r"(a), "r"(b));
    return (product + bias) >> shift;
}

int fixed_mul_q12_trunc(int a, int b)
{
    unsigned int lo;
    unsigned int hi;
    int bias, fraction;
    __asm__ volatile ("mult %0,%1" : : "r"(a), "r"(b) : "hi", "lo");
    bias = ((a ^ b) >> 31) & 0xfff;
    __asm__ volatile ("mflo %0" : "=r"(lo));
    __asm__ volatile ("mfhi %0" : "=r"(a) : "0"(a));
    fraction = lo & 0xfff;
    hi = (unsigned)a << 20;
    lo = (lo >> 12) | hi;
    return lo + ((fraction + bias) >> 12);
}

int fixed_mul_q16_trunc(int a, int b)
{
    unsigned int lo;
    unsigned int hi;
    int bias, fraction;
    __asm__ volatile ("mult %0,%1" : : "r"(a), "r"(b) : "hi", "lo");
    bias = ((a ^ b) >> 31) & 0xffff;
    __asm__ volatile ("mflo %0" : "=r"(lo));
    __asm__ volatile ("mfhi %0" : "=r"(a) : "0"(a));
    fraction = lo & 0xffff;
    hi = (unsigned)a << 16;
    lo = (lo >> 16) | hi;
    return lo + ((fraction + bias) >> 16);
}

int fixed_mul_q8_trunc(int a, int b)
{
    unsigned int lo;
    unsigned int hi;
    int bias, fraction;
    __asm__ volatile ("mult %0,%1" : : "r"(a), "r"(b) : "hi", "lo");
    bias = ((a ^ b) >> 31) & 0xff;
    __asm__ volatile ("mflo %0" : "=r"(lo));
    __asm__ volatile ("mfhi %0" : "=r"(a) : "0"(a));
    fraction = lo & 0xff;
    hi = (unsigned)a << 24;
    lo = (lo >> 8) | hi;
    return lo + ((fraction + bias) >> 8);
}

int fixed_mul_q12_trunc_shift(int a, int b, int shift)
{
    unsigned int lo, hi;
    unsigned int bias, fraction, mask;
    int high_word_shift;
    __asm__ volatile ("mult %0,%1" : : "r"(a), "r"(b) : "hi", "lo");
    shift += 12;
    high_word_shift = 32 - shift;
    mask = (1U << shift) - 1;
    bias = ((a ^ b) >> 31) & mask;
    __asm__ volatile ("mflo %0" : "=r"(lo));
    __asm__ volatile ("mfhi %0" : "+r"(a));
    fraction = lo & mask;
    hi = (unsigned)a << high_word_shift;
    return ((lo >> shift) | hi) + ((fraction + bias) >> shift);
}

int fixed_mul_q16_trunc_shift(int a, int b, int shift)
{
    unsigned int lo, hi;
    unsigned int bias, fraction, mask;
    int high_word_shift;
    __asm__ volatile ("mult %0,%1" : : "r"(a), "r"(b) : "hi", "lo");
    shift += 16;
    high_word_shift = 32 - shift;
    mask = (1U << shift) - 1;
    bias = ((a ^ b) >> 31) & mask;
    __asm__ volatile ("mflo %0" : "=r"(lo));
    __asm__ volatile ("mfhi %0" : "+r"(a));
    fraction = lo & mask;
    hi = (unsigned)a << high_word_shift;
    return ((lo >> shift) | hi) + ((fraction + bias) >> shift);
}

int fixed_mul_q8_trunc_shift(int a, int b, int shift)
{
    unsigned int lo, hi;
    unsigned int bias, fraction, mask;
    int high_word_shift;
    __asm__ volatile ("mult %0,%1" : : "r"(a), "r"(b) : "hi", "lo");
    shift += 8;
    high_word_shift = 32 - shift;
    mask = (1U << shift) - 1;
    bias = ((a ^ b) >> 31) & mask;
    __asm__ volatile ("mflo %0" : "=r"(lo));
    __asm__ volatile ("mfhi %0" : "+r"(a));
    fraction = lo & mask;
    hi = (unsigned)a << high_word_shift;
    return ((lo >> shift) | hi) + ((fraction + bias) >> shift);
}

long long fixed_mul_q12_floor64(int a, int b)
{
    return (long long)a * b >> 12;
}

long long fixed_mul_q16_floor64(int a, int b)
{
    return (long long)a * b >> 16;
}

long long fixed_mul_q8_floor64(int a, int b)
{
    return (long long)a * b >> 8;
}

long long fixed_mul_q12_floor64_shift(int a, int b, int shift)
{
    return (long long)a * b >> (shift + 12);
}

long long fixed_mul_q16_floor64_shift(int a, int b, int shift)
{
    return (long long)a * b >> (shift + 16);
}

long long fixed_mul_q8_floor64_shift(int a, int b, int shift)
{
    return (long long)a * b >> (shift + 8);
}

int eval_engine_curve_clamped(EngineCurve *curve, int x)
{
    int *xs = curve->x_ptr;
    int *ys = curve->y_ptr;
    unsigned short last = curve->count - 1;
    unsigned short low, high, mid, i;
    int x0 = xs[0];
    int x1 = xs[last];
    int y0, y1;

    if (x <= x0)
        return ys[0];
    if (x >= x1)
        return ys[last];
    low = 0;
    high = last;
    while (high - low >= 4) {
        mid = (high + low) / 2;
        if (x < xs[mid])
            high = mid;
        else if (x == xs[mid])
            return ys[mid];
        else
            low = mid;
    }
    for (i = low; i < high; i++) {
        if (x < xs[i])
            break;
    }
    x0 = xs[i - 1];
    x1 = xs[i];
    y0 = ys[i - 1];
    y1 = ys[i];
    return y0 + (long long)(y1 - y0) * (x - x0) / (x1 - x0);
}

int fixed_div_shift(int a, int b, int shift)
{
    return (int)(((long long)a << (shift + 12)) / b);
}

long long fixed_sum_products_q12_trunc64_shift(int a, int b, int c, int d, int shift)
{
    long long sum = (long long)a * b + (long long)c * d;

    if (sum < 0)
        sum += (1 << (shift + 12)) - 1;
    return sum >> (shift + 12);
}

short calculate_tire_dimensions_q12(unsigned char *spec, int rear, short *radius, short *width, short *sidewall)
{
    int width_code, aspect_code, rim_diameter_inches;
    if (!rear) {
        width_code = spec[104];
        aspect_code = spec[106];
        rim_diameter_inches = spec[102];
    } else {
        width_code = spec[105];
        aspect_code = spec[107];
        rim_diameter_inches = spec[103];
    }
    *width = (width_code * 10 + 5) * 4096 / 1000;
    *sidewall = *width * aspect_code / 20;
    *radius = *sidewall + rim_diameter_inches * 254 * 4096 / 20000;
    return *radius;
}

extern unsigned char g_race_course_id;
extern unsigned short *get_course_entry(int arg1);

int resolve_drivetrain_settings(unsigned char *spec, unsigned char *mode, unsigned char *use_rear_tire, short *amount, short *limit)
{
    int awd_type;
    *amount = 0;
    *limit = 0;
    switch (spec[138]) {
    case 0:
    case 3:
    case 4:
        *mode = 0;
        *use_rear_tire = 1;
        break;
    case 1:
        *mode = 1;
        *use_rear_tire = 0;
        break;
    case 2:
        awd_type = spec[81];
        *amount = (spec[281] << 12) / 100;
        *use_rear_tire = 1;
        if (get_course_entry(g_race_course_id)[4] & 4) {
            switch (awd_type) {
            case 0:
            case 1:
                *amount = 2048;
                break;
            case 2:
                break;
            case 3:
                *amount = 2048;
                break;
            }
            awd_type = 4;
        }
        switch (awd_type) {
        case 0:
            *mode = 2;
            *use_rear_tire = 0;
            break;
        case 1:
            *mode = 3;
            break;
        case 2:
            *mode = 4;
            if (spec[281] >= 50)
                *amount = 4096;
            *limit = 3136;
            break;
        case 3:
            *mode = 5;
            *amount = fixed_div_shift(*amount, 11380, 0);
            *limit = 5880;
            break;
        case 4:
            *mode = 6;
            break;
        }
        break;
    }
    return *mode;
}
