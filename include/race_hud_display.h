#ifndef RACE_HUD_DISPLAY_H
#define RACE_HUD_DISPLAY_H

struct ViewCam;

void race_hud_start_finish_display(short *value);
void race_hud_draw_single_view(void *view, void *car, void *arg3);
void race_hud_draw_replay_car_name(void *view, int index);
void race_hud_draw_split_view(void *view, void *car, struct ViewCam *cam);
void race_load_sprite_texture_pair(void *draw, unsigned int *pack);

#endif
