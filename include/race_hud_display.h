#ifndef RACE_HUD_DISPLAY_H
#define RACE_HUD_DISPLAY_H

#include "race_car_data.h"
#include "race_key_text.h"

struct RaceHudView {
    unsigned char _unk_0x00[140];
    unsigned long *draw;
};

struct RaceHudCamera {
    unsigned char _unk_0x00[263];
    unsigned char hud_mode;
};

struct RaceHudBannerImage {
    unsigned char u, v;
    unsigned short clut, w, h, tpage;
};

struct RaceHudTexturedQuad {
    unsigned int color;
    short x0, y0;
    unsigned char u0, v0;
    unsigned short clut;
    short x1, y1;
    unsigned char u1, v1;
    unsigned short tpage;
    short x2, y2;
    unsigned char u2, v2;
    unsigned char _unk_0x1e[2];
    short x3, y3;
    unsigned char u3, v3;
    unsigned char _unk_0x2a[2];
};

struct RaceHudRowRect {
    unsigned int color;
    short x, y, w, h;
};

struct RaceHudSetupCarEntry {
    unsigned char _unk_0x00[144];
    char name[64];
};

struct RaceHudSpriteImage {
    unsigned int uv;
    unsigned int size;
    unsigned short page;
    unsigned char _unk_0x0a[2];
};

struct RaceHudSpriteDimImage {
    unsigned int uv;
    unsigned short w, h, page;
    unsigned char _unk_0x0a[2];
};

struct RaceHudLapLogEntry {
    int time;
    unsigned char _unk_0x04[16];
};

struct RaceHudLapLog {
    unsigned char _unk_0x00[4];
    short count;
    unsigned char _unk_0x06[2];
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

struct SpriteEntry {
    short kind, next, size, brightness, angle;
    int x, y, z;
};

struct SpriteList {
    unsigned char _unk_0x00[18];
    short first;
    unsigned char _unk_0x14[4];
};

struct SpriteView {
    unsigned char _unk_0x00[32];
    int x, y, z;
    unsigned char _unk_0x2c[56];
    unsigned int *ot;
};

struct SpriteViewInput {
    unsigned char _unk_0x00[8];
    struct SpriteView view;
};

void race_hud_start_finish_display(short *value);
void race_hud_draw_single_view(struct RaceHudView *view, struct RaceSimulationCarEntry *car, struct RaceHudCamera *camera);
void race_hud_draw_replay_car_name(struct RaceHudView *view, int index);
void race_hud_draw_split_view(struct RaceHudView *view, struct RaceSimulationCarEntry *car, struct RaceHudCamera *cam);
void race_load_sprite_texture_pair(unsigned char *draw, unsigned int *pack);
void race_draw_projected_sprites(struct SpriteList *list, const struct SpriteViewInput *input);

#endif
