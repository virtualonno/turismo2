#ifndef CAR_GEAR_RATIOS_H
#define CAR_GEAR_RATIOS_H

struct State;

void calculate_selected_car_gear_ratios(void *state, unsigned short *ratios);
int check_gear_ratio_settings(struct State *state, int index);

#endif
