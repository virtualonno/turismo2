#ifndef RACE_CAR_DIMENSIONS_H
#define RACE_CAR_DIMENSIONS_H

struct RaceCarVoiceState;

void race_init_car_dimensions(void *arg0, void *arg1);
void race_setup_car_wheels(void *arg0);
void race_play_stereo_sound_pair(int index);
unsigned int race_draw_sky(void *ordering_table, void *view, void *sky_mesh, int skip_polygons);


struct RaceCarVoiceState;

unsigned int race_init_car_voice(unsigned char *voice, int *banks, int mode);
void race_update_car_voice(struct RaceCarVoiceState *p);
void race_stop_car_voice(struct RaceCarVoiceState *p);
void race_play_car_sound_effect(struct RaceCarVoiceState *voice, int effect_index, int pan, int level);
#endif
