#ifndef CAMERA_PRESETS_H
#define CAMERA_PRESETS_H

#include "race/camera_path.h"

extern struct CameraPreset g_camera_car_presets[13];
extern int g_camera_chase_y_offsets[2];
extern int g_camera_chase_z_offsets[2];
extern int g_camera_half_height_chase_y_offsets[2];
extern int g_camera_half_height_chase_z_offsets[2];
extern unsigned short g_camera_projection_distances[4];
extern unsigned char g_camera_projection_distance_index;
extern unsigned short g_race_start_countdown_frames;

#endif
