#ifndef RACE_CAR_PERFORMANCE_H
#define RACE_CAR_PERFORMANCE_H

#include "gt2_config.h"
#include "car/race_car_data.h"

#if GT2_HAS_RACE_TIME_SCALE
extern int g_race_scale_q12;
#endif
extern int race_surface_resistance_scale_q12[8];
extern int g_race_resistance_curve[4];

void race_car_estimate_top_speed(struct RaceCarData *car);
short race_adjust_low_spec_f5a(short value);
int race_clamp_scaled_spec_f57(int value);
int race_clamp_scaled_spec_f59(int value);

extern void race_set_scale_percent(int percent);

#endif
