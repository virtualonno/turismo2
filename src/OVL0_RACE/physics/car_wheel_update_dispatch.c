#include "car/car_wheel_update_dispatch.h"
#include "car/car_wheel_update.h"

void race_update_car_wheels(struct RaceSimulationCarEntry *cars, int count)
{
    race_compute_wheel_reaction_torques(cars, count);
    race_apply_steering_biased_lsd_torque(cars, count);
    race_update_axle_drive_torques_and_speeds(cars, count);
    race_update_differential_wheel_speeds(cars, count);
}
