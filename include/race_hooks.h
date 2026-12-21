#ifndef RACE_HOOKS_H
#define RACE_HOOKS_H

#include <sys/types.h>
#include <libgte.h>
#include "gt2_config.h"
#include "race_car_data.h"

struct CourseRecord;
struct RaceContextPayload;
struct RaceSimState;
struct RaceViewport;
struct RaceViewLoop;

struct RaceOtLayer {
    unsigned short id;
    unsigned short count;
    unsigned int words[3];
};

struct RaceInitState {
    unsigned char _unk_0x00[24];
    unsigned char mode;
    unsigned char _unk_0x19[7];
    struct CourseRecord *entry;
    unsigned char _unk_0x24[0x5d30 - 36];
};

struct RaceRecordBinding {
    unsigned char _unk_0x00[100];
    unsigned char *record;
};

struct RaceRenderView {
    unsigned char _unk_0x00[164];
    MATRIX matrix;
    unsigned char _unk_0xc4[68];
    unsigned char hide_player_car;
    unsigned char _unk_0x109[3];
    unsigned char player;
};

struct VehicleWheelRenderPose {
    union RaceWheelVec pos;
    short x, y, z;
    unsigned char _unk_0x0e[2];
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
    unsigned char _unk_0x00[228];
    SVECTOR forward;
    SVECTOR right;
    SVECTOR up;
    int range;
    unsigned char _unk_0x100[10];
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
    unsigned char _unk_0x00[2];
#if !GT2_PAD_TRACKS_CONNECTION
    short type;
    unsigned char _unk_0x04[8];
#else
    unsigned char type;
    unsigned char _unk_0x03[9];
#endif
    char hw[60];
    struct RacePadAnalog raw_analog;
    unsigned char _unk_0x5a[10];
    unsigned char *table;
    unsigned int raw_btn[4];
    struct RacePadAnalog analog;
    unsigned char _unk_0x8a[2];
    unsigned int out_btn[4];
    struct RacePadOutAnalog out_analog;
};

struct RaceTrackMeta {
    unsigned char _unk_0x00[8];
    unsigned short flags;
};

struct RaceCarSetupBlock {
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

extern struct CourseRecord *get_current_course_record(void);
extern void pad_port_push_source(struct RaceRecordBinding *binding, int index, unsigned char *table);
extern void render_vehicle_model_lod(struct RaceRenderView *view, struct VehicleRenderParams *params, int replay);
extern int normalize_scaled_vector(SVECTOR *out, VECTOR *in);
extern int gte_svector_dot_q12(SVECTOR *a, SVECTOR *b);
extern void movie_pad_poll(char *hw, unsigned int *raw_btn);
extern void race_reset_lap_log(unsigned char *log);
extern unsigned int init_three_word_record_with_sentinel(unsigned char *record);
extern unsigned int pad_source_reset_buttons(char *source);
extern void race_record_completed_lap(short *control, int lap, int value, unsigned short count, int flag);

unsigned int race_start_car_voice(struct RaceSimulationCarEntry *car);
void race_stop_car_voice_from_state(struct RaceSimulationCarEntry *car);
void race_pad_open(struct RaceRecordBinding *binding, int index);
void race_pad_update(char *pad);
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
