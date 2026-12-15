#ifndef CAR_CONTROL_H
#define CAR_CONTROL_H

struct CarControl;
struct CarFactors;
struct CarInput;
struct CarMotion;
struct CarScaleEntry;
struct CarSpinSlot;

void car_update_speed_based_engagement(struct CarControl *car);
void car_process_control_input(struct CarControl *car, struct CarInput *input, unsigned char *out, int rate_idx);
void car_set_timed_notice(struct CarControl *car, int notice, int timer);
void car_prepare_weighted_motion_factors(struct CarScaleEntry *entries, int count);
void car_compute_scaled_motion_delta(struct CarFactors *car, int *out, int value);
void car_update_local_and_wheel_velocities(struct CarMotion *car);
void car_update_wheel_spin_and_axle_speeds(struct CarSpinSlot *cars, int count);

#endif
