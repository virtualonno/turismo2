#include "psx_scratchpad.h"
#include "ovl0_sim_internal.h"

static void car_update_rate_based_engagement(struct RaceCarMotion *car, struct RaceCarInputSample *input, unsigned char *out, int flag)
{
    struct RaceCarData *config = &car->data;
    if (car->countdown_active || car->ai_delay || car->driving_mode == CAR_DRIVING_MODE_STOPPED ||
        (car->data.gears.driven_axle_mode == 1 && car->handbrake_input == 4096)) {
        car->clutch_engagement = 0;
    } else if (!car->drive_active) {
        car->clutch_engagement = 0;
        if (car->brake_input != 4096)
            car->clutch_engagement = 4096;
    } else {
        car->clutch_engagement = 4096;
        if (car->rpm < config->engine.min_rpm)
            car->clutch_engagement = 0;
    }
}

void car_update_speed_based_engagement(struct RaceCarMotion *car)
{
    if (car->countdown_active || car->ai_delay || car->driving_mode == CAR_DRIVING_MODE_STOPPED) {
        car->clutch_engagement = 0;
    } else if (!car->drive_active) {
        car->clutch_engagement = 0;
        if (!car->brake_input)
            car->clutch_engagement = 4096;
    } else {
        car->clutch_engagement = 4096;
        if (car->brake_input && car->longitudinal_velocity < 1138 && car->longitudinal_velocity >= -1137)
            car->clutch_engagement = 0;
    }
}

static void car_apply_low_speed_throttle_assist(struct RaceCarMotion *car, struct RaceCarInputSample *input, unsigned char *launch_output)
{
    int v;

    if (car->clutch_engagement == 0)
        return;
    v = car->longitudinal_velocity;
    if (car->gear == 0)
        v = -v;
    if (v >= -1138) {
        int speed_deficit = 13656 - v;
        if (speed_deficit > 0) {
            v = car->throttle_input + (speed_deficit << 12) / 109248;
            if (v > 4096)
                v = 4096;
            car->throttle_input = v;
        }
    }
    if (input->throttle != 0)
        return;
    if (input->launch != 0)
        return;
    if (car->longitudinal_velocity < -1138)
        *launch_output = 1;
}

/* Converts raw controller inputs into speed-limited steering, throttle, and
 * brake commands using Q12 slip-angle bounds and rate-clamped engagement curves. */
void car_process_control_input(struct RaceCarMotion *car, struct RaceCarInputSample *input, unsigned char *out, int rate_idx)
{
    struct RaceCarData *config = &car->data;
    short slip_angle;
    int absolute_speed;
    int steer_curve_speed;
    short max_steer;
    short slip_threshold;
    int flag_a3;

    slip_angle = (car->wheels[0].slip_angle + car->wheels[1].slip_angle) / 2;
    absolute_speed = car->longitudinal_velocity;
    if (absolute_speed < 0) absolute_speed = -absolute_speed;
    steer_curve_speed = (absolute_speed * 461) >> 12;
    if (steer_curve_speed > 32767) steer_curve_speed = 32767;

    max_steer = ((short (*)(struct RaceCurve *, short))race_interpolate_curve)(&car->data.steering_curve, (short)steer_curve_speed);
    slip_threshold = car->data.peak_slip_angle;
    if (max_steer < slip_threshold) {
        slip_threshold = max_steer;
    }

    if (car->longitudinal_velocity <= 0x855b || (-slip_threshold <= slip_angle && slip_threshold >= slip_angle)) {
        car->steer_limit_right = max_steer;
        car->steer_limit_left = -max_steer;
        car->countersteer = 0;
    } else if (slip_angle > 0) {
        car->steer_limit_right = slip_angle;
        if (slip_angle > config->steering_rate_limit) {
            car->steer_limit_right = config->steering_rate_limit;
        }
        car->steer_limit_left = -max_steer;
        car->countersteer = car->steer_limit_right;
    } else if (slip_angle < 0) {
        car->steer_limit_right = max_steer;
        car->steer_limit_left = slip_angle;
        if (slip_angle < -config->steering_rate_limit) {
            car->steer_limit_left = -config->steering_rate_limit;
        }
        car->countersteer = car->steer_limit_left;
    }

    if ((input->flags & CAR_INPUT_ANALOG_STEER) == 0) {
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
              fixed_mul_q12_low32_trunc(car->steer_velocity, race_steer_velocity_damping);
        if (digital_steer_target == 0) {
            steer_acceleration -= fixed_mul_q12_low32_trunc(car->steer_angle, race_steer_centering_gain);
        }
        car->steer_velocity += fixed_mul_q16_low32_trunc(steer_acceleration, DRIVE_SCRATCH->dt);
        limited_steer_velocity = car->steer_velocity;
        if (limited_steer_velocity > config->steering_rate) {
            limited_steer_velocity = config->steering_rate;
        } else if (limited_steer_velocity < -config->steering_rate) {
            limited_steer_velocity = -config->steering_rate;
        }
        next_steer = car->steer_angle + fixed_mul_q16_low32_trunc(limited_steer_velocity, DRIVE_SCRATCH->dt);
        if (digital_steer_target > 0 && next_steer > digital_steer_target) {
            car->steer_angle = digital_steer_target;
            car->steer_velocity = 0;
        } else if (digital_steer_target < 0 && next_steer < digital_steer_target) {
            car->steer_angle = digital_steer_target;
            car->steer_velocity = 0;
        } else if (car->steer_angle < digital_steer_target && next_steer >= digital_steer_target) {
            car->steer_angle = digital_steer_target;
            car->steer_velocity = 0;
        } else if (car->steer_angle > digital_steer_target && next_steer <= digital_steer_target) {
            car->steer_angle = digital_steer_target;
            car->steer_velocity = 0;
        } else {
            car->steer_angle = next_steer;
        }
    } else {
        int shaped_steer_input;
        short analog_steer_target;
        int current_steer_angle;
        int analog_steer_step;

        if (input->flags & CAR_INPUT_STEER_CURVE) {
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

    flag_a3 = (car->driving_mode == CAR_DRIVING_MODE_NORMAL) ? car->control_parameter : 0;

    if ((input->flags & CAR_INPUT_ANALOG_THROTTLE) == 0) {
        short throttle_rise = race_throttle_rise_rates[rate_idx];
        short throttle_delta = -race_throttle_fall_rates[rate_idx];
        short next_throttle;
        if (input->launch != 0 && car->ai_delay == 0) {
            out[0] = 1;
            throttle_delta = throttle_rise;
        } else {
            out[0] = 0;
            if (input->throttle != 0) {
                throttle_delta = throttle_rise;
            }
        }
        next_throttle = car->throttle_input + throttle_delta;
        if (next_throttle > 4096) next_throttle = 4096;
        else if (next_throttle < 0) next_throttle = 0;
        car->throttle_input = next_throttle;
    } else {
        if (input->launch != 0) {
            out[0] = 1;
            car->throttle_input = 4096;
        } else {
            out[0] = 0;
            car->throttle_input = input->throttle;
        }
        if (car->throttle_input != 0) {
            car->throttle_input = ((car->throttle_input * 7) >> 3) + 512;
        }
    }

    if ((input->flags & CAR_INPUT_ANALOG_BRAKE) == 0) {
        if (input->brake != 0) {
            car->brake_input += race_brake_rise_rates[rate_idx];
            if (car->brake_input > 4096) car->brake_input = 4096;
        } else {
            car->brake_input -= race_brake_fall_rates[rate_idx];
            if (car->brake_input < 0) car->brake_input = 0;
        }
    } else {
        car->brake_input = input->brake;
        if (car->brake_input != 0) {
            car->brake_input = ((car->brake_input * 7) >> 3) + 512;
        }
    }

    if (car->ai_delay == 0) {
        out[1] = input->shift;
    } else {
        out[1] = 0;
    }

    if (input->handbrake != 0) {
        car->handbrake_input += race_handbrake_rise_rates[rate_idx];
        if (car->handbrake_input > 4096) car->handbrake_input = 4096;
    } else {
        car->handbrake_input -= race_handbrake_fall_rates[rate_idx];
        if (car->handbrake_input < 0) car->handbrake_input = 0;
    }

    if (car->data.gears.count == 1) {
        car_update_speed_based_engagement(car);
        car_apply_low_speed_throttle_assist(car, input, out);
    } else {
        car_update_rate_based_engagement(car, input, out, flag_a3);
        if (car->data.gears.count == 2) {
            int v = car->longitudinal_velocity;
            if (car->gear == 0) v = -v;
            if (v >= -1138) {
                int speed_deficit = 11380 - v;
                if (speed_deficit > 0) {
                    v = car->throttle_input + (speed_deficit << 12) / 22760;
                    if (v > 4096) v = 4096;
                    car->throttle_input = v;
                }
                if (input->throttle == 0 && input->launch == 0 && car->gear == 0) {
                    out[0] = 1;
                }
            }
        }
    }
}

void car_set_timed_notice(struct RaceCarMotion *car, int notice, int timer)
{
    if (timer != 0 || car->notice_timer == 0) {
        car->notice = notice;
        car->notice_timer = timer;
    }
}

void car_prepare_weighted_motion_factors(struct RaceSimulationCarEntry *entries, int count)
{
    int i = 0;
    unsigned long scratchpad_base = PSX_SCRATCHPAD_BASE;
    int offset = sizeof(CONTACT_SCRATCH->dt) + sizeof(CONTACT_SCRATCH->probes);
    for (;;) {
        struct RaceCarMotion *car;
        int *weighted_factors;
        int j = 0;
        if (i >= count) break;
        weighted_factors = (int *)(offset + scratchpad_base);
        car = &entries[i].motion;
        ((struct ContactScratch *)scratchpad_base)->dt = car->time_step_q16;
        for (;;) {
            int weighted_component;
            if (j >= 3) break;
            weighted_component = fixed_mul_q16_low32_trunc(car->velocity[j], DRIVE_SCRATCH->dt);
            weighted_factors[j] = weighted_component;
            j++;
        }
        weighted_factors[3] = fixed_mul_q16_trunc_shift(car->yaw_velocity, DRIVE_SCRATCH->dt, 7);
        offset += sizeof(CONTACT_SCRATCH->delta[0]);
        i++;
    }
}

void car_compute_scaled_motion_delta(struct RaceCarMotion *car, int *motion_delta, int value)
{
    int i = 0;
    for (;;) {
        int scaled_component;
        if (i >= 3) break;
        scaled_component = fixed_mul_q12_low32_trunc(value, car->velocity[i]);
        motion_delta[i] = fixed_mul_q16_low32_trunc(scaled_component, DRIVE_SCRATCH->dt);
        i++;
    }
    motion_delta[3] = fixed_mul_q16_trunc_shift(fixed_mul_q12_trunc(value, car->yaw_velocity), DRIVE_SCRATCH->dt, 7);
}

void car_update_local_and_wheel_velocities(struct RaceCarMotion *car)
{
    int lateral = 0, forward = 0, i = 0;
    int x[4], y[4], angular_rate;
    unsigned int j;
    struct RaceCarTransform *basis = &car->ground_pose;
    for (;;) {
        int velocity_component;
        if (i >= 3) break;
        velocity_component = car->velocity[i];
        forward += fixed_mul_q12_floor64(basis->axes[0][i], velocity_component);
        lateral += basis->axes[1][i] * velocity_component >> 12;
        i++;
    }
    car->longitudinal_velocity = forward;
    car->lateral_velocity = lateral;

    car->converted_speed = fixed_mul_q12_floor64_shift(car->longitudinal_velocity < 0 ? -car->longitudinal_velocity : car->longitudinal_velocity, GT2_FORWARD_SPEED_SCALE, 12);
    if (car->peak_speed < (unsigned short)car->converted_speed) car->peak_speed = (unsigned short)car->converted_speed;
    angular_rate = fixed_mul_q12_trunc_shift(car->yaw_velocity, 25736, 7);
    x[0] = x[1] = -fixed_mul_q12_low32_trunc(car->data.front_axle_distance, angular_rate);
    x[2] = x[3] = fixed_mul_q12_low32_trunc(car->data.rear_axle_distance, angular_rate);
    y[0] = -fixed_mul_q12_low32_trunc(car->data.front_half_track, angular_rate);
    y[1] = -y[0];
    y[2] = -fixed_mul_q12_low32_trunc(car->data.rear_half_track, angular_rate);
    y[3] = -y[2];
    for (j = 0; ; j++) {
        struct RaceCarWheel *wheel;
        int absolute_wheel_speed, wheel_speed_factor = 4096;
        if (j >= 4) break;
        wheel = &car->wheels[j];
        wheel->velocity_x = car->longitudinal_velocity + y[j];
        wheel->velocity_z = car->lateral_velocity + x[j];
        absolute_wheel_speed = wheel->velocity_x;
        if (absolute_wheel_speed < 0) absolute_wheel_speed = -absolute_wheel_speed;
        if (absolute_wheel_speed <= 0x1bc87) wheel_speed_factor = ((fixed_mul_q12_trunc(absolute_wheel_speed, 147) << 11) >> 12) + 2048;
        wheel->speed_factor = wheel_speed_factor;
    }
}

void car_update_wheel_spin_and_axle_speeds(struct RaceSimulationCarEntry *cars, int count)
{
    int i;

    for (i = 0;; i++) {
        struct RaceCarMotion *car;
        struct RaceCarData *cfg;
        int axle_has_unlocked_wheel[2];
        int j;
        int k;

        if (i >= count) {
            break;
        }
        car = &cars[i].motion;
        cfg = &car->data;
        car_update_local_and_wheel_velocities(car);
        axle_has_unlocked_wheel[1] = 0;
        axle_has_unlocked_wheel[0] = 0;
        for (j = 0;; j++) {
            struct RaceCarWheel *wheel;
            if (j >= 4) {
                break;
            }
            wheel = &car->wheels[j];
            if (wheel->flags == 0) {
                int rolling_speed = fixed_mul_q12_trunc(gt_cos_tbl[(unsigned short)wheel->steer_angle & 0xfff], wheel->velocity_x);
                rolling_speed -= fixed_mul_q12_trunc(gt_sin_tbl[(unsigned short)wheel->steer_angle & 0xfff], wheel->velocity_z);
                wheel->speed = rolling_speed;
                axle_has_unlocked_wheel[j >> 1] = 1;
            }
        }
        for (j = 0;; j++) {
            int mean_wheel_speed;
            if (j >= 2) {
                break;
            }
            if (axle_has_unlocked_wheel[j] != 0 || car->data.gears.differential[j] == 0) {
                mean_wheel_speed = (car->wheels[j * 2].speed + car->wheels[j * 2 + 1].speed) / 2;
                car->axle_speed[j] = fixed_mul_q12_trunc(car->data.gears.inv_wheel_radius_q12[j], mean_wheel_speed);
            }
        }
        for (k = 0;; k++) {
            struct RaceCarWheel *wheel;
            int rolling_distance;
            int spin_angle_delta;
            short next_spin_angle;
            if (k >= 4) {
                break;
            }
            wheel = &car->wheels[k];
            rolling_distance = fixed_mul_q16_floor64(DRIVE_SCRATCH->dt, wheel->speed);
            spin_angle_delta = fixed_mul_q12_low32_trunc((rolling_distance * cfg->gears.inv_wheel_radius_q12[k >> 1]) >> 12, 652);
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
