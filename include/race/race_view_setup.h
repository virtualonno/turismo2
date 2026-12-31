#ifndef RACE_VIEW_SETUP_H
#define RACE_VIEW_SETUP_H

#include <sys/types.h>
#include <libgte.h>
#include "arcade/arcade_entry.h"
#include "gt2_config.h"
#include "gt2_text_layout.h"
#include "render/view_clip.h"
#include "render/view_buffers.h"
#include "render/resident_render_api.h"


struct RaceViewSources {
    struct PsxViewLoopDoubleBufferFields view;
    int start_tick;
    ViewOtLayer ot_layers[2];
    short mirror_id, mirror_count;
    unsigned char *mirror_extra;
    unsigned int *mirror_ot;
    unsigned char *mirror_reserved;
    short main_id, main_count;
    unsigned char *main_extra;
    unsigned int *main_ot;
};

struct RaceRecord {
    unsigned char data[GT2_RACE_TEXT_RECORD_BYTES];
};

struct RaceCarPaletteConfig {
    unsigned int palette_header[2];
    unsigned short variant_flags;
    unsigned short variant_mask;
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
    unsigned short draw_mode_cmd;
    unsigned int color_code;
    short x, y;
    unsigned char u, v;
    unsigned short clut;
    short w, h;
};

struct RaceViewCam {
    struct DrawArea area;
    unsigned char *pad_ptr;
    unsigned int camera_flags;
    MATRIX matrix;
    MATRIX view_matrix;
    SVECTOR axes[3];
    int range;
    unsigned char cam_state[3];
    unsigned char active;
    unsigned char cam_view_mode;
    unsigned char mode;
    unsigned char cam_hud_flags[6];
    unsigned char index;
    unsigned char cam_tail[3];
};

struct RaceSplitCamView {
    struct PsxViewLoopDoubleBufferFields view;
    int start_tick;
    ViewOtLayer ot_layers[5];
    struct RaceViewCam cam[2];
    unsigned short frame_count;
    unsigned char initialized;
    unsigned char view_flags;
    unsigned char race_mode;
    unsigned char paused;
    unsigned char split;
    unsigned char second_pass;
};

struct RaceViewRect {
    short x, y, w, h;
};

struct RaceScenePassSources {
    struct PsxViewLoopDoubleBufferFields view;
    int start_tick;
    ViewOtLayer ot_layers[2];
    short mirror_id, mirror_count;
    unsigned char *mirror_extra;
    unsigned int mirror_scene_base;
    unsigned char *mirror_reserved;
    ViewOtLayer main_ot_layer;
    short overlay_id, overlay_count;
    unsigned char *overlay_extra;
    unsigned int main_scene_source;
};

struct RaceMirrorCamera {
    short x, y, w, h;
    MATRIX transform;
    long eye[3];
    short horizontal[3][3], pad_horizontal, vertical[3][3];
    int center_x, center_y;
    short focal, width, height, half_focal;
    u_long *base, *cursor, *ot;
    int scale;
    struct ViewSettings view;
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
    unsigned char hide_player_car;
    unsigned char mirror;
    unsigned char wide;
    unsigned char inside;
    unsigned char player;
    unsigned char cam_tail[3];
};

struct SplitRaceView {
    void (**methods)(struct SplitRaceView *);
    unsigned char *prev_loop;
    struct VsyncHook vsync_hook;
    int frame_interval;
    unsigned char init_frames;
    unsigned char cur_buf;
    unsigned char num_buffers;
    unsigned char mode_dirty;
    unsigned char vsync_wait;
    unsigned char async_draw;
    unsigned char interlaced;
    unsigned char disp_mode;
    unsigned char disp_enabled;
    ViewRect draw_rect;
    ViewRect disp_rect;
    ViewOtPool ot_pool;
    ViewPrimBuf prim_buf;
    int frame_time_start;
    int frame_time_end;
    short buf_y[2];
    int start_tick;
    ViewOtLayer ot_layers[5];
    struct RaceViewCam cam[2];
    unsigned short frame_count;
    unsigned char initialized;
    unsigned char view_flags;
    unsigned char race_mode;
    unsigned char paused;
    unsigned char split;
    unsigned char second_pass;
};

struct RaceStreamView {
    struct PsxViewLoopDoubleBufferFields view;
    unsigned int seed;
    ViewOtLayer ot_layers[5];
    struct RaceViewCam cam[2];
    unsigned short frame_count;
    unsigned char initialized;
    unsigned char view_flags;
    unsigned char race_mode;
    unsigned char paused;
    unsigned char split;
    unsigned char second_pass;
    signed char current;
    unsigned char loop;
    signed char requested;
    unsigned char default_track;
    signed char queued;
    unsigned char mode;
};

extern char g_car_resource_workspace[];
extern unsigned char g_race_car_resource_table[];

extern void volume_read_file(unsigned int file_id, void *dest);
extern unsigned int *volume_find_pair_by_key(unsigned int key);
extern unsigned int set_palette_entry_from_rgb555(unsigned int *palette, int index, unsigned int color);
extern void load_and_relocate_car_model(unsigned int model_file_index, unsigned int model_buffer, unsigned int texture_page);
extern void load_car_model_companion_file(unsigned int model_file_index, unsigned int destination);
extern unsigned int load_wheel_file_by_code(unsigned int packed_wheel_code, unsigned int destination);
struct char_table;
extern unsigned int find_character_index_with_modulo_fallback(struct char_table *character_table, unsigned int target_char);
extern void transfer_texture_page_clut_bank(unsigned int clut_data, unsigned int texture_page, unsigned int clut_bank_index);
extern void transfer_texture_page_pixels(unsigned int pixel_data, unsigned int texture_page);
extern unsigned int place_tim_on_texture_page(unsigned int tim_address, unsigned int texture_page, unsigned int upload_clut);
extern void blend_masked_clut_256(unsigned short *dst, unsigned short *src, unsigned int target_rgb, unsigned int blend_weight);
extern unsigned int rgb555_to_rgb888(unsigned short rgb555);
extern unsigned int crt_memcpy(void *dst, const void *src, unsigned int size);
extern void camera_setup_render_target(struct DrawArea *camera, MATRIX *matrix, u_long *ot, int flags);

extern MATRIX *matrix_rotate_local_euler(MATRIX *m, int x, int y, int z);
struct ProjectionBounds;
extern void projection_set_bounds(struct ProjectionBounds *camera, int left, int right, int bottom, int top, int distance, ...);
extern void DrawColoredBox(unsigned long *ot, int color, ViewRect *rect);
extern int cd_stream_play_track(int index, int loop);
extern unsigned int crt_strcmp(const char *lhs, const char *rhs);
extern unsigned next_seeded_random(unsigned *state);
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
