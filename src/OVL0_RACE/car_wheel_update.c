#include "psx_scratchpad.h"
#include "car_wheel_update.h"
#include "race_car_simulation.h"

extern int fixed_mul_q12_trunc(int a, int b);

extern int fixed_mul_q12_floor64(int, int);

struct WheelState {
    char before[24];
    int sign;
    char rest[76];
};
struct WheelCar {
    char before[44];
    struct WheelBody {
        char before[880];
        struct WheelSettings {
            char before[116];
            short scale[2];
        } settings;
        char gap[120];
        struct WheelState wheels[4];
        char gap2[254];
        short value;
    } body;
    char rest[1044];
};
struct RatioBody {
    char before[880];
    struct RatioSettings {
        char before[40];
        unsigned short limit;
        char gap[18];
        int minimum;
    } settings;
    char gap[172];
    unsigned char index;
    char pad[443];
    unsigned short mode;
    char gap2[4];
    short previous;
    char gap3[4];
    int speed;
    char gap4[224];
    short input;
};

/* Adjusts the Q12 drive ratio toward the speed-limited target, stores it in drive scratch state and scales throttle output. */
static int race_compute_variable_ratio_engine_output(struct RatioBody *car)
{
    struct RatioSettings *settings = &car->settings;
    int ratio = 4096;
    int input, output;
    if (car->mode == 257) {
        int target;
        int limit, speed;
        ratio = ((long long)car->speed << 12) / DRIVE_SCRATCH->cars[car->index].target_speed;
        if (ratio > 4096) ratio = 4096;
        else if (ratio < settings->minimum) ratio = settings->minimum;
        limit = (settings->limit << 12) / 60;
        speed = DRIVE_SCRATCH->cars[car->index].target_speed;
        target = 4096;
        if (limit < speed) {
            target = ((long long)limit << 12) / speed;
            if (target < settings->minimum) target = settings->minimum;
        }
        if (target != ratio) {
            int step = (short)(DRIVE_SCRATCH->dt >> 7);
            step = (step * car->input) >> 12;
            if (ratio < target) {
                ratio += step;
                if (ratio > target) ratio = target;
            } else {
                ratio -= step;
                if (ratio < target) ratio = target;
            }
        }
    }
    DRIVE_SCRATCH->cars[car->index].scale = ratio;
    input = car->input;
    output = race_compute_throttle_output(car, input);
    car->previous = input;
    return fixed_mul_q12_trunc(ratio, output);
}

struct EngineSettings {
    char pad0[3];
    unsigned char index;
    char pad4[34];
    unsigned short limit;
    char pad28[12];
    int ratio[26];
    int torque;
};
struct EngineCar {
    char pad0[880];
    struct EngineSettings settings;
    char pad410[506];
    short active;
    char pad60c[6];
    short engaged;
    char pad614[4];
    unsigned char gear;
    char pad619[5];
    short throttle;
    char pad620[4];
    int boost;
    char pad628[12];
    int rpm[28];
    int speed;
    char pad6a8[96];
    short load;
    char pad70a[6];
    int target;
    char pad714[50];
    short sound;
    char pad748[15];
    unsigned char level;
    unsigned char pitch;
    unsigned char flags;
};
extern int fixed_mul_q16_trunc(int a, int b);

/* Regulates throttle against a speed-dependent target, advances engine state and returns drive torque after rotational losses. */
static int race_compute_speed_regulated_drive_torque(struct EngineCar *car)
{
    const struct EngineSettings *settings = &car->settings;
    int drive, torque, loss, load, power, throttle, output;
    int level, pitch;
    drive = fixed_mul_q12_trunc(car->rpm[settings->index], (settings->ratio[car->gear] * 652) >> 12);
    if (car->gear == 0) drive = -drive;
    torque = fixed_mul_q12_floor64(car->load, 1176);
    loss = drive * 784 / 341333;
    load = 0;
    if (car->gear == 1) load = car->load;
    power = 0;
    if (car->speed >= 3414) {
        if (car->speed < 11380) power = 0x10aaa;
        else if (car->speed > 147940) power = (settings->limit << 12) / 60;
        else power = (long long)(car->speed - 11380) * (((settings->limit - 1000) << 12) / 60) / 0x21570 + 0x10aaa;
    }
    power = (load * power) >> 12;
    if (power <= 0x10a66) power = 0;
    throttle = fixed_mul_q12_floor64(power - car->boost, 245);
    if (throttle > 4096) throttle = 4096;
    else if (throttle < 0) throttle = 0;
    output = race_compute_throttle_output(car, throttle);
    car->throttle = throttle;
    car->boost += fixed_mul_q16_trunc(DRIVE_SCRATCH->dt,
        fixed_mul_q12_trunc(output, settings->torque));
    if (power == 0 && car->boost <= 0x8554) car->boost /= 2;
    if (car->boost > 0x10aaa && drive > 0x8555) {
        output = car->target - output;
        torque += fixed_mul_q12_floor64(load, output) * car->boost / drive;
    }
    pitch = 0;
    level = 0;
    if (car->boost >= 6827) {
        level = (car->throttle * 3 + 4096) >> 7;
        pitch = (car->boost << 6) / 273066;
    }
    car->pitch = level;
    car->level = pitch;
    car->flags = 0;
    car->sound = 0;
    if (car->active && car->engaged) {
        car->flags = 64;
        if (drive < 0) drive = -drive;
        car->sound = fixed_mul_q12_floor64(drive, 60);
    }
    return torque - loss;
}

/* Computes each wheel's reaction torque from axle-scaled drive and brake terms, opposing wheel rotation with the input torque. */
void race_compute_wheel_reaction_torques(struct WheelCar *cars, int count)
{
    int i = 0, j;
    unsigned long base = PSX_SCRATCHPAD_BASE;
    unsigned offset = sizeof(DRIVE_SCRATCH->dt);
    for (; ; offset += sizeof(struct DriveScratchCar), i++) {
        struct DriveSlip *first;
        struct WheelBody *body;
        struct WheelSettings *settings;
        if (i >= count) break;
        body = &cars[i].body;
        settings = &body->settings;
        DRIVE_SCRATCH->dt = body->value;
        first = (struct DriveSlip *)(offset + base);
        for (j = 0; ; j++) {
            struct DriveSlip *w;
            struct WheelState *state;
            int sign;
            if (j >= 4) break;
            w = &first[j];
            w->result = -fixed_mul_q12_trunc(settings->scale[j >> 1], w->drive + w->brake);
            state = &body->wheels[j];
            sign = state->sign;
            if (sign) {
                if (sign > 0) w->result -= w->input;
                else w->result += w->input;
            }
        }
    }
}

struct WheelLimitState {
    char pad0[884];
    short scale, enabled;
    char pad378[666];
    short boost;
    char pad614[4];
    union { unsigned short word; unsigned char bytes[2]; } mode;
    char pad61a[26];
    int left, right;
    char pad63c[14];
    short angle;
};

struct LsdSettings {
    char pad[10];
    unsigned char mode[2];
    int torque[2];
};
struct LsdBody {
    char pad[880];
    struct LsdSettings settings;
    char gap[220];
    struct LsdWheel { char pad[24]; int speed; char rest[76]; } wheels[4];
    char gap2[12];
    short steer;
    char gap3[150];
    int speed;
    char gap4[86];
    short value;
};
struct LsdCar {
    char pad[44];
    struct LsdBody body;
    char rest[1044];
};
/* For differential modes 6 and 7, redistributes wheel torque from yaw deficit using a steering-biased mean wheel speed. */
void race_apply_steering_biased_lsd_torque(struct LsdCar *cars, int count)
{
    int i = 0, j;
    unsigned long base = PSX_SCRATCHPAD_BASE;
    unsigned offset = sizeof(DRIVE_SCRATCH->dt);
    for (; ; offset += sizeof(struct DriveScratchCar), i++) {
        struct DriveSlip *first;
        struct LsdBody *body;
        struct LsdSettings *settings;
        if (i >= count) break;
        body = &cars[i].body;
        settings = &body->settings;
        ((struct DriveScratch *)base)->dt = body->value;
        first = (struct DriveSlip *)(offset + base);
        for (j = 0; ; j++) {
            struct DriveSlip *a, *b;
            struct LsdWheel *left, *right;
            int steer, amount, average, shift, small, large, speed;
            if (j >= 2) break;
            switch (settings->mode[j]) {
            case 0:
            case 1:
            case 2:
            case 3:
            case 4:
            case 5:
                continue;
            case 6:
            case 7:
                break;
            default:
                continue;
            }
            if (body->speed < 11380) continue;
            amount = (((struct DriveScratch *)base)->cars[i].yaw_deficit * settings->torque[j]) >> 12;
            if (amount == 0) continue;
            left = &body->wheels[j * 2];
            right = &body->wheels[j * 2 + 1];
            a = first + j * 2;
            b = first + (j * 2 + 1);
            average = (left->speed + right->speed) / 2;
            steer = body->steer;
            shift = average / 8;
            if (steer > 0) average += shift;
            else if (steer < 0) average -= shift;
            small = amount * 7 / 16;
            large = amount * 9 / 16;
            speed = right->speed;
            if (speed < average) {
                b->result += small;
                a->result -= large;
            } else if (average < speed) {
                b->result -= large;
                a->result += small;
            }
        }
    }
}

/* Returns an angle-scaled Q12 axle transfer limit from the speed difference, or INT_MAX for unrestricted coupling. */
static int race_compute_axle_torque_transfer_limit_q12(struct WheelLimitState *state, int speed, int unused, int delta)
{
    int angle = state->angle;
    int scale;
    int value, left, right;
    if (angle < 0) angle = -angle;
    if (angle <= 1024) scale = 4096;
    else if (angle > 4095) scale = 1024;
    else scale = 1024 + (4096 - angle);
    if (state->enabled) {
        if (state->mode.word == 256 || !state->mode.bytes[1]) return 0x7fffffff;
        if (scale == 4096 && (state->mode.bytes[1] == 2 || state->boost > 3072 ||
            (speed > 0 && speed + delta > 0) || (speed < 0 && speed + delta < 0))) return 0x7fffffff;
    }
    left = state->left;
    right = state->right;
    value = right - left;
    if (value < 0) value = -value;
    value = fixed_mul_q12_floor64(scale, fixed_mul_q12_floor64(state->scale, value));
    if (value >= 4096) value = state->enabled ? 0x7fffffff : 4096;
    return value;
}

int fixed_mul_q12_trunc_shift(int a, int b, int shift);

struct DiffWheel {
    char pad[22];
    short previous;
    int speed;
    char rest[76];
};
struct DiffSettings {
    char pad[10];
    unsigned char mode[2];
    int minimum[2], accel[2], brake[2];
    char gap[80];
    short scale[2];
    char gap2[16];
    int factor[2];
};
struct DiffBody {
    char pad[880];
    struct DiffSettings settings;
    char gap[96];
    struct DiffWheel wheels[4];
    char gap2[26];
    unsigned char locked[2];
    char gap3[24];
    int speed[2];
    char gap4[194];
    short value;
};
struct DiffCar {
    char pad[44];
    struct DiffBody body;
    char rest[1044];
};

struct DriveSettings {
    unsigned char type, pad1, mode, index;
    short balance, slip, preload;
    unsigned char axle[2];
    char pad12[40];
    int ratio[20];
    short torque[2];
    char pad136[8];
    int inertia[2];
    int factor;
    int engine;
};
struct DriveWheel {
    char pad[22];
    short previous;
    char gap[75];
    unsigned char flags;
    char rest[4];
};
struct DriveBody {
    char pad[880];
    struct DriveSettings settings;
    char gap[80];
    struct DriveWheel wheels[4];
    char gap2[18];
    short boost;
    char gap3[4];
    union { unsigned short word; unsigned char bytes[2]; } gear;
    char gap4[10];
    int revs;
    char gap5[12];
    int speed[2];
    unsigned char locked;
    char gap6[193];
    short value;
    char gap7[8];
    short throttle;
    char tail[1034];
};
struct DriveCar {
    char pad[44];
    struct DriveBody body;
};
extern char g_race_car_resource_table[];
struct RaceCarMotion;

/* Distributes engine torque across front and rear axles by drivetrain layout,
 * applying center-differential transfer limits and updating wheel angular speeds. */
void race_update_axle_drive_torques_and_speeds(struct DriveCar *cars, int count)
{
    int i;
    unsigned char *cfg = (unsigned char *)g_race_car_resource_table;
    for (i = 0; ; i++) {
        struct DriveBody *body;
        struct DriveSettings *settings;
        int drive, force, limit, extra, state, crossing, j;
        int sum[2], inertia[2];
        if (i >= count) break;
        drive = 0;
        body = &cars[i].body;
        settings = &body->settings;
        DRIVE_SCRATCH->dt = body->value;
        if (body->gear.bytes[1]) {
            switch (settings->type) {
            case 0: case 4: case 5:
                body->wheels[2].flags |= 8;
                body->wheels[3].flags |= 8;
                break;
            case 1:
                body->wheels[0].flags |= 8;
                body->wheels[1].flags |= 8;
                break;
            case 2:
                body->wheels[0].flags |= 8;
                body->wheels[1].flags |= 8;
                body->wheels[2].flags |= 4;
                body->wheels[3].flags |= 4;
                break;
            case 3:
                body->wheels[0].flags |= 4;
                body->wheels[1].flags |= 4;
                body->wheels[2].flags |= 8;
                body->wheels[3].flags |= 8;
                break;
            case 6:
                body->wheels[0].flags |= 4;
                body->wheels[1].flags |= 4;
                body->wheels[2].flags |= 8;
                body->wheels[3].flags |= 8;
                break;
            }
        }
        if (settings->mode == 1) {
            drive = race_compute_speed_regulated_drive_torque((struct EngineCar *)body);
            if (!body->gear.bytes[1]) drive = 0;
        } else if (body->gear.bytes[1]) {
            int engine;
            if (settings->mode == 2) engine = race_compute_variable_ratio_engine_output((struct RatioBody *)body);
            else engine = race_compute_engine_output((struct RaceCarMotion *)body, body->throttle);
            if (body->gear.bytes[1] == 1) drive = engine;
            else {
                if (body->gear.bytes[1] == 3) drive = settings->torque[0];
                else if (engine > 0) drive = fixed_mul_q12_floor64(race_drive_speed_difference_gain_q12(DRIVE_SCRATCH->cars[i].previous_speed - DRIVE_SCRATCH->cars[i].target_speed), engine);
                else drive = settings->torque[1];
                if (DRIVE_SCRATCH->cars[i].previous_speed < DRIVE_SCRATCH->cars[i].target_speed) drive = -drive;
                body->revs += fixed_mul_q16_trunc(DRIVE_SCRATCH->dt, fixed_mul_q12_trunc(engine - drive, settings->engine));
            }
        }
        if (body->gear.bytes[0] == 0) drive = -drive;
        drive = fixed_mul_q12_trunc(drive, settings->ratio[body->gear.bytes[0]]);
        sum[0] = DRIVE_SCRATCH->cars[i].wheels[0].result + DRIVE_SCRATCH->cars[i].wheels[1].result;
        sum[1] = DRIVE_SCRATCH->cars[i].wheels[2].result + DRIVE_SCRATCH->cars[i].wheels[3].result;
        force = 0;
        state = 0;
        switch (settings->type) {
        case 0:
        case 1:
            break;
        case 2:
            state = 1;
            break;
        case 3:
            state = 2;
            break;
        case 4: case 5: case 6:
            force = 0;
            if (settings->type == 6) limit = fixed_mul_q12_trunc(settings->balance, drive);
            else if (settings->type == 4) {
                if (settings->balance == 4096 || drive <= 0 || body->gear.word == 256) limit = 0x7fffffff;
                else limit = fixed_mul_q12_floor64(settings->balance, drive);
            } else {
                limit = race_compute_axle_torque_transfer_limit_q12((struct WheelLimitState *)body, drive, sum[0], sum[1]);
                if (limit != 0x7fffffff) limit = (int)fixed_mul_q12_floor64(limit, drive) / 2;
            }
            if (body->locked) {
                if (limit == 0x7fffffff) state = 3;
                else {
                    int slip = sum[0] - sum[1] - drive;
                    if (slip < 0) slip = -slip;
                    if (slip > settings->slip) body->locked = 0;
                    else state = 3;
                }
            }
            if (!body->locked) {
                if (limit == 0x7fffffff) {
                    limit = settings->slip;
                    if (body->speed[1] - body->speed[0] < 0) limit = -limit;
                }
                force = limit;
                if (force) state = 1;
            }
            if (state) {
                body->wheels[0].flags |= 4;
                body->wheels[1].flags |= 4;
            }
            break;
        }
        extra = 0;
        if (settings->mode != 1 && body->gear.bytes[1] == 1) {
            extra = (settings->preload * settings->ratio[body->gear.bytes[0]]) >> 12;
            if (settings->mode == 2) extra = (DRIVE_SCRATCH->cars[i].scale * extra) >> 12;
        }
        if (state == 3) {
            int previous, accel;
            accel = fixed_mul_q16_trunc(DRIVE_SCRATCH->dt,
                ((long long)(drive + sum[0] + sum[1]) << 16) / (settings->inertia[0] + settings->inertia[1] + extra));
            previous = body->speed[0];
            if (cfg[10] == state && settings->type == 5 && body->boost > 3072)
                body->speed[0] = previous + accel;
            else
                body->speed[0] += (body->wheels[1].previous + accel) / 2;
            if (DRIVE_SCRATCH->cars[i].wheels[0].input + DRIVE_SCRATCH->cars[i].wheels[1].input + DRIVE_SCRATCH->cars[i].wheels[2].input + DRIVE_SCRATCH->cars[i].wheels[3].input) {
                if ((int)fixed_mul_q12_floor64(body->speed[0], previous) < 0 || previous == 0) {
                    body->speed[0] = 0;
                    accel = 0;
                }
            }
            body->wheels[3].previous = accel;
            body->wheels[1].previous = accel;
            body->speed[1] = body->speed[0];
            DRIVE_SCRATCH->cars[i].torque[0] = drive / 2;
            DRIVE_SCRATCH->cars[i].torque[1] = drive / 2;
        } else if (state == 2) {
            int mean, previous, accel, split, half, spin;
            mean = (body->speed[0] + body->speed[1]) / 2;
            accel = fixed_mul_q16_trunc(((long long)(drive + sum[0] + sum[1]) << 16) / (settings->inertia[0] + settings->inertia[1] + extra),
                DRIVE_SCRATCH->dt);
            previous = mean;
            mean += (body->wheels[1].previous + accel) / 2;
            if (DRIVE_SCRATCH->cars[i].wheels[0].input + DRIVE_SCRATCH->cars[i].wheels[1].input + DRIVE_SCRATCH->cars[i].wheels[2].input + DRIVE_SCRATCH->cars[i].wheels[3].input) {
                if (fixed_mul_q12_floor64(mean, previous) < 0 || !previous) {
                    mean = 0;
                    accel = mean;
                }
            }
            body->wheels[1].previous = accel;
            split = body->speed[0] - body->speed[1];
            spin = fixed_mul_q16_trunc(fixed_mul_q12_trunc_shift(sum[0] - sum[1] - fixed_mul_q12_trunc(body->settings.balance, split), settings->factor, -4),
                DRIVE_SCRATCH->dt);
            split /= 2;
            half = split;
            split += (body->wheels[3].previous + spin) / 2;
            if (half * split < 0) {
                split = 0;
                spin = -half;
            }
            body->speed[0] = mean + split;
            body->speed[1] = mean - split;
            body->wheels[3].previous = spin;
            DRIVE_SCRATCH->cars[i].torque[0] = drive / 2;
            DRIVE_SCRATCH->cars[i].torque[1] = drive / 2;
        } else {
            crossing = 0;
            switch (settings->type) {
            case 1:
                inertia[0] = settings->inertia[0] + extra;
                inertia[1] = 0;
                DRIVE_SCRATCH->cars[i].torque[0] = drive;
                DRIVE_SCRATCH->cars[i].torque[1] = 0;
                break;
            case 2: {
                int transfer;
                inertia[0] = settings->inertia[0] + extra;
                inertia[1] = settings->inertia[1];
                transfer = fixed_mul_q12_trunc(body->settings.balance, body->speed[0] - body->speed[1]);
                DRIVE_SCRATCH->cars[i].torque[0] = drive - transfer;
                DRIVE_SCRATCH->cars[i].torque[1] = transfer;
                break;
            }
            case 3:
                break;
            case 0:
                inertia[0] = 0;
                inertia[1] = settings->inertia[1] + extra;
                DRIVE_SCRATCH->cars[i].torque[0] = 0;
                DRIVE_SCRATCH->cars[i].torque[1] = drive;
                break;
            case 4: case 5: case 6:
                inertia[0] = settings->inertia[0];
                inertia[1] = settings->inertia[1] + extra;
                DRIVE_SCRATCH->cars[i].torque[0] = force;
                DRIVE_SCRATCH->cars[i].torque[1] = drive - force;
                break;
            }
            if (state == 1) crossing = body->speed[0] - body->speed[1];
            for (j = 0; ; j++) {
                int accel, previous, axle;
                if (j >= 2) break;
                if (settings->axle[j]) {
                    accel = 0;
                    previous = body->speed[j];
                    axle = j * 2;
                    if (inertia[j])
                        accel = fixed_mul_q16_trunc(((long long)(DRIVE_SCRATCH->cars[i].torque[j] + sum[j]) << 16) / inertia[j], DRIVE_SCRATCH->dt);
                    body->speed[j] += (body->wheels[axle + 1].previous + accel) / 2;
                    if (DRIVE_SCRATCH->cars[i].wheels[axle].input + DRIVE_SCRATCH->cars[i].wheels[axle + 1].input) {
                        if ((int)fixed_mul_q12_floor64(body->speed[j], previous) < 0) {
                            body->speed[j] = 0;
                            accel = 0;
                        } else if (previous == 0) {
                            body->speed[j] = previous;
                            accel = 0;
                        }
                    }
                    body->wheels[axle + 1].previous = accel;
                }
            }
            if (state == 1) {
                int split = body->speed[0] - body->speed[1];
                if ((crossing > 0 && split <= 0) || (crossing < 0 && split >= 0)) {
                    body->speed[1 - settings->index] = body->speed[settings->index];
                    if ((unsigned)(settings->type - 4) < 2) body->locked = 1;
                }
            }
        }
    }
}

/* Integrates independent, locked or differential wheel speeds and applies torque-sensitive or speed-sensitive coupling according to axle mode. */
void race_update_differential_wheel_speeds(struct DiffCar *cars, int count)
{
    int i, k;
    struct DriveScratch *work;
    for (i = 0; ; i++) {
        struct DiffBody *body;
        struct DiffSettings *settings;
        int j;
        struct DriveSlip *first;
        unsigned long base, offset;
        if (i >= count) break;
        body = &cars[i].body;
        DRIVE_SCRATCH->dt = body->value;
        base = i * sizeof(struct DriveScratchCar);
        for (j = 0; ; j++) {
            struct DriveSlip *pair[2];
            struct DriveSlip *left, *right;
            int difference, amount, lock, mode;
            int axle;
            settings = &body->settings;
            work = DRIVE_SCRATCH;
            offset = base + sizeof(int);
            first = (struct DriveSlip *)(offset + (unsigned long)work);
            if (j >= 2) break;
            axle = j * 2;
            left = pair[0] = first + j * 2;
            right = pair[1] = first + (j * 2 + 1);
            difference = body->wheels[j * 2].speed - body->wheels[j * 2 + 1].speed;
            lock = 0;
            switch (settings->mode[j]) {
            case 1:
                lock = 1;
                break;
            case 3:
            case 4: {
                int torque = *(int *)((base + j * sizeof(int)) + (unsigned long)work->cars[0].torque);
                int force;
                if (torque >= 0) force = fixed_mul_q12_floor64(settings->accel[j], torque);
                else force = fixed_mul_q12_floor64(settings->brake[j], -torque);
                amount = settings->minimum[j];
                if (force < amount) force = amount;
                if (body->locked[j]) {
                    int delta = left->result - right->result;
                    int limit = force * 2;
                    if (delta > limit || delta < -limit) body->locked[j] = 0;
                    else { lock = 1; break; }
                }
                if (difference > 0) { left->result -= force; right->result += force; }
                else if (difference < 0) { left->result += force; right->result -= force; }
                break;
            }
            case 5: {
                int drag;
                amount = fixed_mul_q12_floor64(difference, difference);
                if (amount > settings->minimum[j]) amount = settings->minimum[j];
                drag = fixed_mul_q12_floor64(settings->accel[j], amount);
                if (difference > 0) { left->result -= drag; right->result += drag; }
                else if (difference < 0) { left->result += drag; right->result -= drag; }
                break;
            }
            case 0: case 2: case 6: case 7: break;
            }
            mode = settings->mode[j];
            if (lock) mode = 1;
            switch (mode) {
            case 0:
                k = 0;
                for (;;) {
                    struct DiffWheel *wheel;
                    int a, b, v;
                    if (k >= 2) break;
                    wheel = &body->wheels[axle + k];
                    a = fixed_mul_q12_trunc_shift(pair[k]->result, settings->factor[j], -4);
                    b = fixed_mul_q16_trunc(DRIVE_SCRATCH->dt, a);
                    v = wheel->speed + (b + wheel->previous) / 2;
                    if (pair[k]->input) {
                        if (wheel->speed > 0) { if (v < 0) b = v = 0; }
                        else if (wheel->speed < 0) { if (v > 0) b = v = 0; }
                        else b = v = 0;
                    }
                    wheel->previous = b;
                    wheel->speed = v;
                    k++;
                }
                break;
            case 1:
                body->wheels[j * 2].speed = body->wheels[j * 2 + 1].speed = fixed_mul_q12_trunc(settings->scale[j], body->speed[j]);
                body->wheels[j * 2].previous = 0;
                break;
            default: {
                int a = fixed_mul_q12_trunc_shift(pair[0]->result - pair[1]->result, settings->factor[j], -3);
                int b = fixed_mul_q16_trunc(a, DRIVE_SCRATCH->dt);
                int v = difference / 2;
                v += (body->wheels[j * 2].previous + b) / 2;
                if (difference * v < 0) {
                    b = v = 0;
                    if (mode == 3 || mode == 4) body->locked[j] = 1;
                }
                body->wheels[j * 2].previous = b;
                {
                    int mean = fixed_mul_q12_trunc(settings->scale[j], body->speed[j]);
                    body->wheels[j * 2].speed = mean + v;
                    body->wheels[j * 2 + 1].speed = mean - v;
                }
            }
            }
        }
    }
}
