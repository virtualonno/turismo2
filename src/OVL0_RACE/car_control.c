#include "psx_scratchpad.h"
#include "gt2_config.h"
#include "gt2_units.h"
#include "car_control.h"
#include "car_update_time_step.h"

struct CarControl {
    struct CarConfig {
        char pad0[58];
        short steer_rate_limit;
        char steer_curve[36];
        short max_steer;
        short steer_rate;
        char pad64[166];
        unsigned short limit;
        char pad10c[614];
        unsigned char transmission;
        unsigned char type;
    } config;
    char pad374[316];
    short slip_a;
    char pad4b2[102];
    short slip_b;
    char pad51a[240];
    short engagement;
    short steer_angle;
    short steer_vel;
    short throttle;
    short brake_pressure;
    short handbrake_pressure;
    char pad616[2];
    unsigned char gear;
    unsigned char mode;
    char pad61a[40];
    unsigned char field_642;
    char pad643[97];
    int value;
    char pad6a8[4];
    short rate;
    char pad6ae[82];
    short countersteer;
    char pad702[8];
    short steer_limit_left;
    short steer_limit_right;
    char pad70e[10];
    unsigned char flag;
    char pad719[75];
    unsigned char notice;
    unsigned char notice_timer;
    char pad766[32];
    unsigned char state;
    char pad787[7];
    unsigned short timer;
};

struct CarInput {
    unsigned short flags;
    short steer;
    short brake;
    short accel;
    unsigned char shift;
    signed char launch;
    signed char handbrake;
};

static void car_update_rate_based_engagement(struct CarControl *car, struct CarInput *input, unsigned char *out, int flag)
{
    struct CarConfig *config = &car->config;
    if (car->flag || car->timer || car->state == 7 ||
        (car->config.type == 1 && car->handbrake_pressure == 4096)) {
        car->engagement = 0;
    } else if (!car->mode) {
        car->engagement = 0;
        if (car->brake_pressure != 4096)
            car->engagement = 4096;
    } else {
        car->engagement = 4096;
        if (car->rate < config->limit)
            car->engagement = 0;
    }
}

void car_update_speed_based_engagement(struct CarControl *car)
{
    if (car->flag || car->timer || car->state == 7) {
        car->engagement = 0;
    } else if (!car->mode) {
        car->engagement = 0;
        if (!car->brake_pressure)
            car->engagement = 4096;
    } else {
        car->engagement = 4096;
        if (car->brake_pressure && car->value < 1138 && car->value >= -1137)
            car->engagement = 0;
    }
}

struct CarFactors {
    char pad[1576];
    int factors[3];
    char gap[24];
    int scale;
    char gap2[174];
    short weight;
};
struct CarScaleEntry {
    char pad0[44];
    struct CarFactors car;
    char pad_tail[2880 - 44 - sizeof(struct CarFactors)];
};
extern struct RaceCurve race_analog_steer_curve;
extern short race_throttle_rise_rates[2];
extern short race_throttle_fall_rates[2];
extern short race_brake_rise_rates[2];
extern short race_brake_fall_rates[2];
extern short race_handbrake_rise_rates[2];
extern short race_handbrake_fall_rates[2];
extern int race_steer_error_gain;
extern int race_steer_velocity_damping;
extern int race_steer_centering_gain;
int fixed_mul_q12_low32_trunc(int, int);
int fixed_mul_q16_low32_trunc(int, int);
int fixed_mul_q12_trunc(int, int);
int fixed_mul_q16_trunc_shift(int, int, int);
typedef struct {
    unsigned char pad_0x0[6];
    unsigned short accel;
    unsigned char pad_0x8;
    unsigned char launch;
} CarThrottleAssistInput;

static void car_apply_low_speed_throttle_assist(unsigned int car_addr, CarThrottleAssistInput *assist_input, unsigned int launch_output_addr)
{
    struct CarControl *car = (struct CarControl *)car_addr;
    struct CarInput *input = (struct CarInput *)assist_input;
    int v;

    if (car->engagement == 0)
        return;
    v = car->value;
    if (car->gear == 0)
        v = -v;
    if (v >= -1138) {
        int speed_deficit = 13656 - v;
        if (speed_deficit > 0) {
            v = car->throttle + (speed_deficit << 12) / 109248;
            if (v > 4096)
                v = 4096;
            car->throttle = v;
        }
    }
    if (input->accel != 0)
        return;
    if (input->launch != 0)
        return;
    if (car->value < -1138)
        *(unsigned char *)launch_output_addr = 1;
}

/* Converts raw controller inputs into speed-limited steering, throttle, and
 * brake commands using Q12 slip-angle bounds and rate-clamped engagement curves. */
void car_process_control_input(struct CarControl *car, struct CarInput *input, unsigned char *out, int rate_idx)
{
    struct CarConfig *config = &car->config;
    short slip_angle;
    int absolute_speed;
    int steer_curve_speed;
    short max_steer;
    short slip_threshold;
    int flag_a3;

    slip_angle = (car->slip_a + car->slip_b) / 2;
    absolute_speed = car->value;
    if (absolute_speed < 0) absolute_speed = -absolute_speed;
    steer_curve_speed = (absolute_speed * 461) >> 12;
    if (steer_curve_speed > 32767) steer_curve_speed = 32767;

    max_steer = ((short (*)(void *, short))race_interpolate_curve)(car->config.steer_curve, (short)steer_curve_speed);
    slip_threshold = car->config.max_steer;
    if (max_steer < slip_threshold) {
        slip_threshold = max_steer;
    }

    if (car->value <= 0x855b || (-slip_threshold <= slip_angle && slip_threshold >= slip_angle)) {
        car->steer_limit_right = max_steer;
        car->steer_limit_left = -max_steer;
        car->countersteer = 0;
    } else if (slip_angle > 0) {
        car->steer_limit_right = slip_angle;
        if (slip_angle > config->steer_rate_limit) {
            car->steer_limit_right = config->steer_rate_limit;
        }
        car->steer_limit_left = -max_steer;
        car->countersteer = car->steer_limit_right;
    } else if (slip_angle < 0) {
        car->steer_limit_right = max_steer;
        car->steer_limit_left = slip_angle;
        if (slip_angle < -config->steer_rate_limit) {
            car->steer_limit_left = -config->steer_rate_limit;
        }
        car->countersteer = car->steer_limit_left;
    }

    if ((input->flags & 1) == 0) {
        short digital_steer_target;
        int steer_acceleration;
        int limited_steer_velocity;
        int next_steer;

        if (input->steer > 0) {
            digital_steer_target = car->steer_limit_right;
        } else if (input->steer < 0) {
            digital_steer_target = car->steer_limit_left;
        } else {
            digital_steer_target = 0;
        }

        steer_acceleration = fixed_mul_q12_low32_trunc(digital_steer_target - car->steer_angle, race_steer_error_gain) -
              fixed_mul_q12_low32_trunc(car->steer_vel, race_steer_velocity_damping);
        if (digital_steer_target == 0) {
            steer_acceleration -= fixed_mul_q12_low32_trunc(car->steer_angle, race_steer_centering_gain);
        }
        car->steer_vel += fixed_mul_q16_low32_trunc(steer_acceleration, DRIVE_SCRATCH->dt);
        limited_steer_velocity = car->steer_vel;
        if (limited_steer_velocity > config->steer_rate) {
            limited_steer_velocity = config->steer_rate;
        } else if (limited_steer_velocity < -config->steer_rate) {
            limited_steer_velocity = -config->steer_rate;
        }
        next_steer = car->steer_angle + fixed_mul_q16_low32_trunc(limited_steer_velocity, DRIVE_SCRATCH->dt);
        if (digital_steer_target > 0 && next_steer > digital_steer_target) {
            car->steer_angle = digital_steer_target;
            car->steer_vel = 0;
        } else if (digital_steer_target < 0 && next_steer < digital_steer_target) {
            car->steer_angle = digital_steer_target;
            car->steer_vel = 0;
        } else if (car->steer_angle < digital_steer_target && next_steer >= digital_steer_target) {
            car->steer_angle = digital_steer_target;
            car->steer_vel = 0;
        } else if (car->steer_angle > digital_steer_target && next_steer <= digital_steer_target) {
            car->steer_angle = digital_steer_target;
            car->steer_vel = 0;
        } else {
            car->steer_angle = next_steer;
        }
    } else {
        int shaped_steer_input;
        short analog_steer_target;
        int current_steer_angle;
        int analog_steer_step;

        if (input->flags & 8) {
            shaped_steer_input = input->steer;
            if (shaped_steer_input < 0) shaped_steer_input = -shaped_steer_input;
            shaped_steer_input = (short)race_interpolate_curve(&race_analog_steer_curve, (short)shaped_steer_input);
            if (input->steer < 0) shaped_steer_input = -shaped_steer_input;
        } else {
            shaped_steer_input = (input->steer * input->steer) >> 12;
            if (input->steer < 0) shaped_steer_input = -shaped_steer_input;
        }
        if (shaped_steer_input >= 0) {
            analog_steer_target = (unsigned int)(car->steer_limit_right * shaped_steer_input) >> 12;
        } else {
            analog_steer_target = -((car->steer_limit_left * shaped_steer_input) >> 12);
        }
        analog_steer_step = (DRIVE_SCRATCH->dt * 1479) >> 16;
        current_steer_angle = car->steer_angle;
        if (current_steer_angle < analog_steer_target) {
            current_steer_angle += analog_steer_step;
            if (current_steer_angle > analog_steer_target) current_steer_angle = analog_steer_target;
        } else if (current_steer_angle > analog_steer_target) {
            current_steer_angle -= analog_steer_step;
            if (current_steer_angle < analog_steer_target) current_steer_angle = analog_steer_target;
        }
        car->steer_angle = current_steer_angle;
    }

    if (car->countersteer != 0) {
        car->countersteer = (car->steer_angle << 12) / car->countersteer;
        if (car->countersteer < 0) {
            car->countersteer = 0;
        } else if (car->countersteer > 4096) {
            car->countersteer = 4096;
        }
    }

    flag_a3 = (car->state == 0) ? car->field_642 : 0;

    if ((input->flags & 2) == 0) {
        short throttle_rise = race_throttle_rise_rates[rate_idx];
        short throttle_delta = -race_throttle_fall_rates[rate_idx];
        short next_throttle;
        if (input->launch != 0 && car->timer == 0) {
            out[0] = 1;
            throttle_delta = throttle_rise;
        } else {
            out[0] = 0;
            if (input->accel != 0) {
                throttle_delta = throttle_rise;
            }
        }
        next_throttle = car->throttle + throttle_delta;
        if (next_throttle > 4096) next_throttle = 4096;
        else if (next_throttle < 0) next_throttle = 0;
        car->throttle = next_throttle;
    } else {
        if (input->launch != 0) {
            out[0] = 1;
            car->throttle = 4096;
        } else {
            out[0] = 0;
            car->throttle = input->accel;
        }
        if (car->throttle != 0) {
            car->throttle = ((car->throttle * 7) >> 3) + 512;
        }
    }

    if ((input->flags & 4) == 0) {
        if (input->brake != 0) {
            car->brake_pressure += race_brake_rise_rates[rate_idx];
            if (car->brake_pressure > 4096) car->brake_pressure = 4096;
        } else {
            car->brake_pressure -= race_brake_fall_rates[rate_idx];
            if (car->brake_pressure < 0) car->brake_pressure = 0;
        }
    } else {
        car->brake_pressure = input->brake;
        if (car->brake_pressure != 0) {
            car->brake_pressure = ((car->brake_pressure * 7) >> 3) + 512;
        }
    }

    if (car->timer == 0) {
        out[1] = input->shift;
    } else {
        out[1] = 0;
    }

    if (input->handbrake != 0) {
        car->handbrake_pressure += race_handbrake_rise_rates[rate_idx];
        if (car->handbrake_pressure > 4096) car->handbrake_pressure = 4096;
    } else {
        car->handbrake_pressure -= race_handbrake_fall_rates[rate_idx];
        if (car->handbrake_pressure < 0) car->handbrake_pressure = 0;
    }

    if (car->config.transmission == 1) {
        car_update_speed_based_engagement(car);
        car_apply_low_speed_throttle_assist((unsigned int)car, (CarThrottleAssistInput *)input, (unsigned int)out);
    } else {
        car_update_rate_based_engagement(car, input, out, flag_a3);
        if (car->config.transmission == 2) {
            int v = car->value;
            if (car->gear == 0) v = -v;
            if (v >= -1138) {
                int speed_deficit = 11380 - v;
                if (speed_deficit > 0) {
                    v = car->throttle + (speed_deficit << 12) / 22760;
                    if (v > 4096) v = 4096;
                    car->throttle = v;
                }
                if (input->accel == 0 && input->launch == 0 && car->gear == 0) {
                    out[0] = 1;
                }
            }
        }
    }
}

void car_set_timed_notice(struct CarControl *car, int notice, int timer)
{
    if (timer != 0 || car->notice_timer == 0) {
        car->notice = notice;
        car->notice_timer = timer;
    }
}

void car_prepare_weighted_motion_factors(struct CarScaleEntry *entries, int count)
{
    int i = 0;
    unsigned long scratchpad_base = PSX_SCRATCHPAD_BASE;
    int offset = sizeof(CONTACT_SCRATCH->dt) + sizeof(CONTACT_SCRATCH->probes);
    for (;;) {
        struct CarFactors *car;
        int *weighted_factors;
        int j = 0;
        if (i >= count) break;
        weighted_factors = (int *)(offset + scratchpad_base);
        car = &entries[i].car;
        ((struct ContactScratch *)scratchpad_base)->dt = car->weight;
        for (;;) {
            int weighted_component;
            if (j >= 3) break;
            weighted_component = fixed_mul_q16_low32_trunc(car->factors[j], DRIVE_SCRATCH->dt);
            weighted_factors[j] = weighted_component;
            j++;
        }
        weighted_factors[3] = fixed_mul_q16_trunc_shift(car->scale, DRIVE_SCRATCH->dt, 7);
        offset += sizeof(CONTACT_SCRATCH->delta[0]);
        i++;
    }
}

void car_compute_scaled_motion_delta(struct CarFactors *car, int *motion_delta, int value)
{
    int i = 0;
    for (;;) {
        int scaled_component;
        if (i >= 3) break;
        scaled_component = fixed_mul_q12_low32_trunc(value, car->factors[i]);
        motion_delta[i] = fixed_mul_q16_low32_trunc(scaled_component, DRIVE_SCRATCH->dt);
        i++;
    }
    motion_delta[3] = fixed_mul_q16_trunc_shift(fixed_mul_q12_trunc(value, car->scale), DRIVE_SCRATCH->dt, 7);
}

struct WheelMotion {
    char pad[42];
    short factor;
    int forward, lateral;
    char rest[52];
};
struct CarMotion {
    char pad[12];
    short front, rear;
    char gap[8];
    short width[2];
    char body[1092];
    struct WheelMotion wheels[4];
    char gap600[40];
    int velocity[3];
    char gap634[24];
    int turn;
    char gap650[48];
    struct MotionBasis { short pad[6], forward[4], lateral[6]; } basis;
    char gap6a0[4];
    int forward, lateral;
    short rate;
    unsigned short speed;
    char gap6b0[72];
    unsigned short maxSpeed;
};
int fixed_mul_q12_floor64(int, int);
int fixed_mul_q12_floor64_shift(int, int, int);
int fixed_mul_q12_trunc_shift(int, int, int);
void car_update_local_and_wheel_velocities(struct CarMotion *car)
{
    int lateral = 0, forward = 0, i = 0;
    int x[4], y[4], angular_rate;
    unsigned int j;
    struct MotionBasis *basis = &car->basis;
    for (;;) {
        int velocity_component;
        if (i >= 3) break;
        velocity_component = car->velocity[i];
        forward += fixed_mul_q12_floor64(basis->forward[i], velocity_component);
        lateral += basis->lateral[i] * velocity_component >> 12;
        i++;
    }
    car->forward = forward;
    car->lateral = lateral;

    car->speed = fixed_mul_q12_floor64_shift(car->forward < 0 ? -car->forward : car->forward, GT2_FORWARD_SPEED_SCALE, 12);
    if (car->maxSpeed < car->speed) car->maxSpeed = car->speed;
    angular_rate = fixed_mul_q12_trunc_shift(car->turn, 25736, 7);
    x[0] = x[1] = -fixed_mul_q12_low32_trunc(car->front, angular_rate);
    x[2] = x[3] = fixed_mul_q12_low32_trunc(car->rear, angular_rate);
    y[0] = -fixed_mul_q12_low32_trunc(car->width[0], angular_rate);
    y[1] = -y[0];
    y[2] = -fixed_mul_q12_low32_trunc(car->width[1], angular_rate);
    y[3] = -y[2];
    for (j = 0; ; j++) {
        struct WheelMotion *wheel;
        int absolute_wheel_speed, wheel_speed_factor = 4096;
        if (j >= 4) break;
        wheel = &car->wheels[j];
        wheel->forward = car->forward + y[j];
        wheel->lateral = car->lateral + x[j];
        absolute_wheel_speed = wheel->forward;
        if (absolute_wheel_speed < 0) absolute_wheel_speed = -absolute_wheel_speed;
        if (absolute_wheel_speed <= 0x1bc87) wheel_speed_factor = ((fixed_mul_q12_trunc(absolute_wheel_speed,147) << 11) >> 12) + 2048;
        wheel->factor = wheel_speed_factor;
    }
}

extern short gt_sin_tbl[];
extern short gt_cos_tbl[];
extern int fixed_mul_q16_floor64(int, int);

struct WheelSpin {
    char pad_00[12];
    unsigned short steer;
    char pad_0e[10];
    int speed;
    char pad_1c[4];
    short spin_angle;
    char pad_22[10];
    int vel_x;
    int vel_y;
    char pad_34[47];
    unsigned char locked;
    char pad_64[4];
};

struct CarSpinCfg {
    char pad_00[890];
    unsigned char axle_flag[2];
    char pad_37c[108];
    short inv_radius[2];
};

struct CarSpinMotion {
    struct CarSpinCfg cfg;
    char pad_3ec[116];
    struct WheelSpin wheels[4];
    char pad_600[52];
    int axle_speed[2];
    char pad_63c[1240];
};

struct CarSpinSlot {
    char pad_00[44];
    struct CarSpinMotion motion;
};

void car_update_wheel_spin_and_axle_speeds(struct CarSpinSlot *cars, int count)
{
    int i;

    for (i = 0;; i++) {
        struct CarSpinMotion *car;
        struct CarSpinCfg *cfg;
        int axle_has_unlocked_wheel[2];
        int j;
        int k;

        if (i >= count) {
            break;
        }
        car = &cars[i].motion;
        cfg = &car->cfg;
        car_update_local_and_wheel_velocities((struct CarMotion *)car);
        axle_has_unlocked_wheel[1] = 0;
        axle_has_unlocked_wheel[0] = 0;
        for (j = 0;; j++) {
            struct WheelSpin *wheel;
            if (j >= 4) {
                break;
            }
            wheel = &car->wheels[j];
            if (wheel->locked == 0) {
                int rolling_speed = fixed_mul_q12_trunc(gt_cos_tbl[wheel->steer & 0xfff], wheel->vel_x);
                rolling_speed -= fixed_mul_q12_trunc(gt_sin_tbl[wheel->steer & 0xfff], wheel->vel_y);
                wheel->speed = rolling_speed;
                axle_has_unlocked_wheel[j >> 1] = 1;
            }
        }
        for (j = 0;; j++) {
            int mean_wheel_speed;
            if (j >= 2) {
                break;
            }
            if (axle_has_unlocked_wheel[j] != 0 || car->cfg.axle_flag[j] == 0) {
                mean_wheel_speed = (car->wheels[j * 2].speed + car->wheels[j * 2 + 1].speed) / 2;
                car->axle_speed[j] = fixed_mul_q12_trunc(car->cfg.inv_radius[j], mean_wheel_speed);
            }
        }
        for (k = 0;; k++) {
            struct WheelSpin *wheel;
            int rolling_distance;
            int spin_angle_delta;
            short next_spin_angle;
            if (k >= 4) {
                break;
            }
            wheel = &car->wheels[k];
            rolling_distance = fixed_mul_q16_floor64(DRIVE_SCRATCH->dt, wheel->speed);
            spin_angle_delta = fixed_mul_q12_low32_trunc((rolling_distance * cfg->inv_radius[k >> 1]) >> 12, 652);
            next_spin_angle = wheel->spin_angle + spin_angle_delta;
            while (next_spin_angle >= 4096) {
                next_spin_angle -= 4096;
            }
            while (next_spin_angle < 0) {
                next_spin_angle += 4096;
            }
            wheel->spin_angle = next_spin_angle;
        }
    }
}
