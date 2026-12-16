#ifndef CAR_SUSPENSION_AND_GEARS_H
#define CAR_SUSPENSION_AND_GEARS_H

struct RaceCarMotion;
struct SuspCarSlot;

void update_car_suspensions(struct SuspCarSlot *cars, int count);
int select_gear_for_speed(struct RaceCarMotion *car, int speed);
int determine_next_gear(struct RaceCarMotion *car, signed char *control_flags_arg);

#endif
