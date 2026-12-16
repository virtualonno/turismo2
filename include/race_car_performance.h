#ifndef RACE_CAR_PERFORMANCE_H
#define RACE_CAR_PERFORMANCE_H

#include "race_car_data.h"

void race_car_estimate_top_speed(struct RaceCarData *car);
short race_adjust_low_spec_f5a(short value);
int race_clamp_scaled_spec_f57(int value);
int race_clamp_scaled_spec_f59(int value);

extern void race_set_scale_percent(int percent);

#endif
