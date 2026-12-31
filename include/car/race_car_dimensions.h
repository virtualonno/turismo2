#ifndef RACE_CAR_DIMENSIONS_H
#define RACE_CAR_DIMENSIONS_H

#include "car/race_car_data.h"
#include "race/race_prim.h"
#include "car/wheel_geometry.h"

void race_init_car_dimensions(struct RaceSimulationCarEntry *car, struct RaceCarSpec *slot);
void race_setup_car_wheels(struct RaceSimulationCarEntry *car);
void race_play_stereo_sound_pair(int index);
void race_draw_sky(unsigned int *ordering_table, RaceSkyView *view, RaceSkyMeshHeader *sky_mesh, int skip_polygons);

unsigned int race_init_car_voice(struct RaceCarVoiceState *voice, int *banks, int mode);
void race_update_car_voice(struct RaceCarVoiceState *p);
void race_stop_car_voice(struct RaceCarVoiceState *p);
void race_play_car_sound_effect(struct RaceCarVoiceState *voice, int effect_index, int pan, int level);

extern short race_wheel_offsets_by_car_flags[];
extern unsigned char race_car_effect_sample_ids[6];
extern int race_shared_effect_sound_bank;
extern int race_car_voice_volume_scale;
extern int sound_buffer_state;
extern unsigned short race_first_car_sound_bank_id;
extern unsigned char race_stereo_sample_pairs[4];
extern unsigned char race_row_reveal_block_flags[];
extern int race_sky_primitive_buffer_index;
extern void draw_task_remove(unsigned int task);
extern void get_default_wheel_geometry_params(CarModelWheelDimensions *dimensions, WheelGeometryParams *front_params, WheelGeometryParams *rear_params);
extern void build_front_and_rear_wheel_geometry(unsigned int geometry_base, short *front, short *rear);
extern unsigned long *gpu_alloc_flat_quad(unsigned long *ot, unsigned long color);
extern unsigned long *gpu_alloc_flat_triangle(unsigned long *ot, long color);

#endif
