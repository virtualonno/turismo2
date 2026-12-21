#ifndef RACE_VIEW_SETUP_H
#define RACE_VIEW_SETUP_H

#include <sys/types.h>
#include <libgte.h>
#include "gt2_config.h"
#include "gt2_text_layout.h"

struct ViewOtLayer;

struct RaceViewSources {
    unsigned char _unk_0x00[156];
    unsigned int *mirror_ot;
    unsigned char _unk_0xa0[12];
    unsigned int *main_ot;
};

struct RaceRecord {
    unsigned char data[GT2_RACE_TEXT_RECORD_BYTES];
};

struct RaceCarPaletteConfig {
    unsigned char _unk_0x00[8];
    unsigned short variant_flags;
    unsigned char _unk_0x0a[2];
    unsigned short palette_scale_input_0;
    unsigned short palette_value_0;
    unsigned short palette_scale_input_2;
    unsigned short palette_value_2;
    unsigned short palette_scale_input_1;
    unsigned short palette_value_1;
};

struct VolumeKeyPair {
    unsigned int key;
    unsigned short entry_index;
    unsigned short flags;
};

struct RaceMapPoint {
    int x, y;
};

struct RaceMapSprite {
    unsigned short tpage;
    unsigned char _unk_0x02[6];
    short x, y;
    unsigned char u, v;
    unsigned short clut;
    short w, h;
};

struct RaceViewCam {
    unsigned char _unk_0x00[259];
    unsigned char active;
    unsigned char _unk_0x104[1];
    unsigned char mode;
    unsigned char _unk_0x106[6];
    unsigned char index;
    unsigned char _unk_0x10d[3];
};

struct RaceSplitCamView {
    unsigned char _unk_0x00[196];
    struct RaceViewCam cam[2];
    unsigned char _unk_0x2e4[5];
    unsigned char paused;
    unsigned char split;
    unsigned char second_pass;
};

struct RaceViewRect {
    short x, y, w, h;
};

struct RaceScenePassSources {
    unsigned char _unk_0x00[156];
    unsigned int mirror_scene_base;
    unsigned char _unk_0xa0[28];
    unsigned int main_scene_source;
};

struct RaceMirrorCamera {
    short x, y, w, h;
    unsigned char _unk_0x08[156];
    MATRIX matrix;
    unsigned char _unk_0xc4[60];
    unsigned char _unk_0x100[3];
    unsigned char active;
    unsigned char _unk_0x104[5];
    unsigned char mirror;
    unsigned char _unk_0x10a[6];
};

struct SplitRaceView {
    void (**methods)(struct SplitRaceView *);
    unsigned char _unk_0x04[743];
    unsigned char second_pass;
};

struct RaceStreamView {
    unsigned char _unk_0x00[112];
    unsigned int seed;
    unsigned char _unk_0x74[745 - 116];
    unsigned char paused;
    unsigned char _unk_0x2ea[2];
    signed char current;
    unsigned char loop;
    signed char requested;
    unsigned char default_track;
    signed char queued;
    unsigned char mode;
};

extern char g_car_resource_workspace[];
extern unsigned char g_race_car_resource_table[];

extern void volume_read_file(int volume_id, unsigned char *dst);
extern struct VolumeKeyPair *volume_find_pair_by_key(unsigned int key);
extern unsigned int set_palette_entry_from_rgb555(char *model_buf, int palette_index, unsigned int rgb555);
extern void load_and_relocate_car_model(unsigned int resource_index, char *model_buf, unsigned int texture_slot);
extern void load_car_model_companion_file(unsigned int resource_index, char *workspace);
extern unsigned int load_wheel_file_by_code(unsigned int wheel_code, char *dst);
extern unsigned int find_character_index_with_modulo_fallback(char *resource_bank, unsigned int palette_id);
extern void transfer_texture_page_clut_bank(char *palette_workspace, unsigned int texture_slot, unsigned int palette_index);
extern void transfer_texture_page_pixels(char *pixel_src, unsigned int texture_slot);
extern unsigned int place_tim_on_texture_page(char *tim_buf, unsigned int texture_slot, unsigned int offset);
extern void blend_masked_clut_256(char *dst, char *src, unsigned int scale, unsigned int value);
extern unsigned int rgb555_to_rgb888(unsigned int rgb555);
extern unsigned int crt_memcpy(char *dst, char *src, unsigned int len);
extern struct RaceMapSprite *menu_alloc_textured_sprite(unsigned int *ot, unsigned int color);
extern void camera_setup_render_target(char *camera, char *matrix, unsigned int *ot, int flags);
extern void ot_layer_set_clip(struct ViewOtLayer *layer, struct RaceViewRect *rect);
extern void matrix_rotate_local_euler(MATRIX *m, int x, int y, int z);
extern void projection_set_bounds(struct RaceMirrorCamera *camera, int left, int right, int top, int bottom, int near_plane, int far_plane);
extern void DrawColoredBox(unsigned int *ot, int color, struct RaceViewRect *rect);
extern int cd_stream_play_track(int index, int loop);
extern int crt_strcmp(const char *lhs, const char *rhs);
extern unsigned int next_seeded_random(unsigned int *seed);
extern unsigned int cd_stream_get_track_duration_seconds(int index);

void race_load_selected_record(void);
void race_prepare_car_render_resources(char *race);
void race_draw_minimap(char *simulation_state, unsigned int *ordering_table, int x, int y, int player_car_index);
void race_render_frame(struct RaceSplitCamView *view);
void race_cd_stream_init_and_adjust_countdown(struct RaceStreamView *state);
void race_music_update_stream(struct RaceStreamView *state);
void race_music_request_default_loop(struct RaceStreamView *state);
void race_music_request_mode_track(struct RaceStreamView *state);

#endif
