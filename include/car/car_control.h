#ifndef CAR_CONTROL_H
#define CAR_CONTROL_H

struct RaceCarInputSample;
struct RaceCarMotion;
struct RaceSimulationCarEntry;

void car_update_speed_based_engagement(struct RaceCarMotion *car);
void car_process_control_input(struct RaceCarMotion *car, struct RaceCarInputSample *input, unsigned char *out, int rate_idx);
void car_set_timed_notice(struct RaceCarMotion *car, int notice, int timer);
void car_prepare_weighted_motion_factors(struct RaceSimulationCarEntry *entries, int count);
void car_compute_scaled_motion_delta(struct RaceCarMotion *car, int *out, int value);
void car_update_local_and_wheel_velocities(struct RaceCarMotion *car);
void car_update_wheel_spin_and_axle_speeds(struct RaceSimulationCarEntry *cars, int count);

#endif
