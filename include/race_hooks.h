#ifndef RACE_HOOKS_H
#define RACE_HOOKS_H

struct SoundCar;
struct RaceRenderView;

unsigned int race_start_car_voice(struct SoundCar *car);
void race_stop_car_voice_from_state(char *state);
void race_render_cars_and_sprites(char *sim, struct RaceRenderView *view, int replay);
void race_hook_split_time(int index, int i, int value, int flag);
void race_hook_lap_time(int index, int lap, int last, unsigned int time, unsigned short count, int flag);
void race_hook_time_gap(int index, int value);
void race_set_timed_car_state(int index, int state);
void race_hook_timing_event(int index, int unused, int mode, int value, unsigned short count);

#endif
