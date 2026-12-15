#ifndef RACE_TIMING_H
#define RACE_TIMING_H

struct LapCar;
struct TimedCar;

void race_record_split_time(struct TimedCar *car, int i, int value);
void race_handle_lap_completion(struct LapCar *car, int lap, unsigned int time, int last, unsigned short count);

#endif
