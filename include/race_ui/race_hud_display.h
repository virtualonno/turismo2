#ifndef RACE_HUD_DISPLAY_H
#define RACE_HUD_DISPLAY_H

#include "arcade/arcade_entry.h"
#include "car/car_prep_entry.h"
#include "car/race_car_data.h"
#include "race_ui/race_key_text.h"
#include "render/resident_render_api.h"
#include "render/sprite_entry.h"
#include "render/textured_quad.h"
#include "render/color_rect.h"

struct RaceHudView {
    struct PsxViewLoopDoubleBufferFields view;
    int start_tick;
    ViewOtLayer primary_layer;
    short hud_id, hud_count;
    unsigned char *hud_extra;
    unsigned long *draw;
};

struct RaceHudCamera {
    struct DrawArea area;
    unsigned char *pad_ptr;
    unsigned int camera_flags;
    MATRIX matrix;
    MATRIX view_matrix;
    SVECTOR forward;
    SVECTOR right;
    SVECTOR up;
    int range;
    unsigned char cam_state[3];
    unsigned char active;
    unsigned char cam_view_mode;
    unsigned char mode;
    unsigned char cam_hud_flags;
    unsigned char hud_mode;
};

struct RaceHudBannerImage {
    unsigned char u, v;
    unsigned short clut, w, h, tpage;
};



struct RaceHudSetupCarEntry {
    int car_id;
    int value;
    CarRecord rec;
    unsigned int entry_flags;
    char name[64];
};

struct RaceHudSpriteImage {
    unsigned int uv;
    unsigned int size;
    unsigned short page;
    unsigned short sprite_flags;
};

struct RaceHudSpriteDimImage {
    unsigned int uv;
    unsigned short w, h, page;
};

struct RaceHudLapLogEntry {
    int time;
    int splits[3];
    short split_index;
    short lap_flags;
};

struct RaceHudLapLog {
    short head;
    short laps;
    short count;
    struct RaceHudLapLogEntry entries[12];
    int total;
};

struct RaceHudWheelValues {
    int v[4];
};

struct RaceHudTimBlock {
    unsigned int size;
    short x, y, w, h;
};

struct SpriteList {
    int value_step;
    int decay_rate[2];
    int pos_step;
    short phase;
    short first;
    short free_index;
    short sprite_flags;
};

struct SpriteView {
    MATRIX transform;
    int x, y, z;
    short horizontal[3][3], pad_horizontal, vertical[3][3];
    int center_x, center_y;
    short focal, width, height, half_focal;
    unsigned int *ot;
};

struct SpriteViewInput {
    RECT rect;
    struct SpriteView view;
};

void race_hud_start_finish_display(short *value);
void race_hud_draw_single_view(struct RaceHudView *view, struct RaceSimulationCarEntry *car, struct RaceHudCamera *camera);
void race_hud_draw_replay_car_name(struct RaceHudView *view, int index);
void race_hud_draw_split_view(struct RaceHudView *view, struct RaceSimulationCarEntry *car, struct RaceHudCamera *cam);
void race_load_sprite_texture_pair(unsigned char *draw, unsigned int *pack);
void race_draw_projected_sprites(struct SpriteList *list, const struct SpriteViewInput *input);

#endif
