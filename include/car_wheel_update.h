#ifndef CAR_WHEEL_UPDATE_H
#define CAR_WHEEL_UPDATE_H

struct DiffCar;
struct DriveCar;
struct LsdCar;
struct WheelCar;

void race_compute_wheel_reaction_torques(struct WheelCar *cars, int count);
void race_apply_steering_biased_lsd_torque(struct LsdCar *cars, int count);
void race_update_axle_drive_torques_and_speeds(struct DriveCar *cars, int count);
void race_update_differential_wheel_speeds(struct DiffCar *cars, int count);

#endif
