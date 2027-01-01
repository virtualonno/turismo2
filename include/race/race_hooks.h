#ifndef RACE_HOOKS_H
#define RACE_HOOKS_H

#include <sys/types.h>
#include <libgte.h>
#include "gt2_config.h"
#include "car/race_car_data.h"
#include "race/race_ot_layer.h"
#include "race/camera_path.h"
#include "render/resident_render_api.h"

struct CourseRecord;
struct RaceContextPayload;
struct RaceSimState;
struct RaceViewport;
struct RaceViewLoop;

struct RaceInitState {
    int sim_header[3];
    int *course_length;
    int sim_reserved[2];
    unsigned char mode;
    unsigned short countdown_total;
    unsigned short paused;
    unsigned short music;
    struct CourseRecord *entry;
    unsigned char pads[2][176];
    struct RaceSimulationCarEntry cars[6];
    struct RaceSimulationCarEntry *sorted;
    /* opaque-witness: race fade sprite pool and replay frame staging buffer. */
    unsigned char fade_and_replay_pool[0x5d20 - 0x4508];
    short countdown_frames;
    short finish_frames;
    short finish_banner_frames;
    int doppler_reference_speed;
    unsigned char course_id;
    unsigned char car_count;
    unsigned char enabled;
    unsigned char sim_flags;
};

struct RaceRecordBinding {
    short id;
    short type;
    unsigned char *mappings;
    unsigned char *previous_source;
    char hw[60];
    unsigned short raw_mask;
    unsigned short raw_axes[8];
    short vibration[4];
    unsigned char *record;
};

struct RaceRenderView {
    struct DrawArea area;
    unsigned char *pad_ptr;
    unsigned int camera_flags;
    MATRIX matrix;
    MATRIX view_matrix;
    SVECTOR axes[3];
    int range;
    unsigned char cam_state[8];
    unsigned char hide_player_car;
    unsigned char mirror_flags[3];
    unsigned char player;
    unsigned char view_tail[3];
};

struct VehicleWheelRenderPose {
    union RaceWheelVec pos;
    short x, y, z;
};

struct VehicleRenderParams {
    unsigned char lod_override;
    unsigned char material_variant;
    unsigned char brake_lights;
    unsigned char draw_shadow;
    unsigned char gloss_intensity;
    short clut;
    short texture_page;
    struct CarModelView *model_data;
    struct RaceRenderMatrix matrix;
    struct VehicleWheelRenderPose wheels[4];
    struct RaceRenderMatrix prev_matrix;
};

struct VoiceView {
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
    unsigned char split_flag;
    unsigned char cam_view_mode;
    unsigned char mode;
    unsigned char cam_hud_flags;
    unsigned char hud_mode;
    unsigned char hide_player_car;
    unsigned char mirror;
    unsigned char wide;
    unsigned char inside;
    unsigned char player;
};

struct RacePadAnalog {
    unsigned short mask;
    unsigned short axes[8];
};

struct RacePadOutAnalog {
    unsigned short mask;
    unsigned short axes[11];
};

struct RacePadState {
    short id;
#if !GT2_PAD_TRACKS_CONNECTION
    short type;
#else
    unsigned char type;
    unsigned char connected;
#endif
    unsigned char *mappings;
    unsigned char *previous_source;
    char hw[60];
    struct RacePadAnalog raw_analog;
    short vibration[4];
    unsigned char *table;
    unsigned int raw_btn[4];
    struct RacePadAnalog analog;
    unsigned int out_btn[4];
    struct RacePadOutAnalog out_analog;
};

struct RaceTrackMeta {
    unsigned int id;
    unsigned int code;
    unsigned short flags;
};

struct RaceCarSetupBlock {
    /* opaque-witness: 448-byte packed car setup record copied with 1-byte alignment at offset 0x14fda + i * 448 in g_race_block_base. */
    unsigned char bytes[448];
};

extern unsigned char g_movie_pad_table;
extern unsigned char g_race_type_selection;
extern int g_race_player_voice_params;
extern int g_race_slot_voice_params;
extern int race_simulation_fps;
extern int g_race_reset_request;
extern int race_simulation_step_q16;
extern struct RaceViewLoop *g_current_race_view_loop;

struct PadVibSource;
extern struct CourseRecord *get_current_course_record(void);
extern void pad_port_push_source(struct PadVibSource *src, int port, unsigned char *table);
extern int render_vehicle_model_lod(unsigned char *view, unsigned char *vehicle, int flag);
extern unsigned int normalize_scaled_vector(unsigned int normalizedVector, unsigned int sourceVector);
extern int gte_svector_dot_q12(SVECTOR *a, SVECTOR *b);
extern void movie_pad_poll(char *hw, unsigned int *raw_btn);
extern void race_reset_lap_log(unsigned int log_addr);
extern unsigned int init_three_word_record_with_sentinel(unsigned int record_addr);
extern unsigned int pad_source_reset_buttons(unsigned int pad_source_addr);
struct LapLog;
extern void race_record_completed_lap(struct LapLog *log, int lap, int time, unsigned short count, int invalid);

unsigned int race_start_car_voice(struct RaceSimulationCarEntry *car);
void race_stop_car_voice_from_state(struct RaceSimulationCarEntry *car);
void race_pad_open(struct RaceRecordBinding *binding, int index);
void race_pad_update(struct RacePadState *pad);
void race_sim_init_once(struct RaceInitState *state, int mode);
void race_update_car_audio_1p(struct RaceSimState *sim, struct RaceViewport *vp);
void race_update_car_audio_2p(struct RaceSimState *sim, struct RaceViewport *vp);
void race_suspend_car_audio(char *sim);
void race_resume_car_audio(char *sim);
void race_sim_start(struct RaceContextPayload *sim);
void race_sim_post_start(char *sim);
void race_sim_end(char *sim);
void race_render_cars_and_sprites(char *sim, struct RaceRenderView *view, int replay);
void race_hook_split_time(int index, int i, int value, int flag);
void race_hook_lap_time(int index, int lap, int last, unsigned int time, unsigned short count, int flag);
void race_hook_time_gap(int index, int value);
void race_hook_noop(int car, int laps_behind);
void race_set_timed_car_state(int index, int state);
void race_hook_timing_event(int index, int unused, int mode, int value, unsigned short count);

#endif
