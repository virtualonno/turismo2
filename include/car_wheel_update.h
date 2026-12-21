#ifndef CAR_WHEEL_UPDATE_H
#define CAR_WHEEL_UPDATE_H

struct RaceSimulationCarEntry;

void race_compute_wheel_reaction_torques(struct RaceSimulationCarEntry *cars, int count);
void race_apply_steering_biased_lsd_torque(struct RaceSimulationCarEntry *cars, int count);
void race_update_axle_drive_torques_and_speeds(struct RaceSimulationCarEntry *cars, int count);
void race_update_differential_wheel_speeds(struct RaceSimulationCarEntry *cars, int count);

#endif
