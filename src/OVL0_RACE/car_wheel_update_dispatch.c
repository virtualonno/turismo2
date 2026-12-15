#include "car_wheel_update_dispatch.h"
#include "car_wheel_update.h"


void race_update_car_wheels(unsigned int arg1, unsigned int arg2)
{
    race_compute_wheel_reaction_torques(arg1, arg2);
    race_apply_steering_biased_lsd_torque(arg1, arg2);
    race_update_axle_drive_torques_and_speeds(arg1, arg2);
    race_update_differential_wheel_speeds(arg1, arg2);
}
