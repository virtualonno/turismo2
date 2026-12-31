#ifndef RACE_MENU_LOOP_H
#define RACE_MENU_LOOP_H

#include "render/psx_view_loop_double_buffer.h"
#include "race/camera_path.h"
#include "car/race_car_data.h"
#include "race/race_game_state.h"
#include "race/race_ot_layer.h"
#include "render/resident_render_api.h"

struct RaceViewport {
    struct DrawArea area;
    void *pad_ptr;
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
    unsigned char viewport_tail[3];

    void set_pad(void *p) { pad_ptr = p; }
    void set_split(unsigned char s) { split_flag = s; }
};

struct RacePadInput {
    unsigned int raw0;
    unsigned int buttons;
    unsigned int raw_tail[2];
    unsigned short analog_mask;
    unsigned short analog_axes[8];
    unsigned int out_btn[4];
    unsigned short out_analog_mask;
    unsigned short out_analog_axes[9];
};

struct RacePadState {
    short id;
    unsigned char pad_type;
    unsigned char connected;
    unsigned char *mappings;
    unsigned char *previous_source;
    unsigned char hw[60];
    unsigned short raw_mask;
    unsigned short raw_axes[8];
    short vibration[4];
    unsigned char *table;
    RacePadInput input;
};

struct RaceSimState {
    int sim_header[3];
    int *course_length;
    int sim_reserved[2];
    unsigned char replay_flag;
    unsigned short countdown_total;
    unsigned short countdown_cur;
    unsigned short elapsed_frames;
    struct CourseRecord *course_entry;
    RacePadState pads[2];
    struct RaceSimulationCarEntry *first_car_next;
    int first_car_header[2];
    short first_car_slot_index;
    unsigned char first_car_active;
    unsigned char first_car_reset_flag;
    unsigned char first_car_is_turbo;
    int first_car_track_node_copy;
    short first_car_input_mode;
    struct InputStream *first_car_input_stream;
    signed char first_car_replay_record_index;
    signed char first_car_replay_index_delta;
    int first_car_hidden;
    int first_car_reserved;
    struct RaceCarMotion sound_state[1];
    struct RaceSimulationCarEntry other_cars[5];
    int replay_frame_reset;
    struct {
        /* opaque-witness: race fade sprite pool and replay frame staging buffer. */
        unsigned char fade_and_replay_pool[6170];
        short pause_lock;
        unsigned char tail[4];
    } replay_data;
    int step_scale;
    unsigned char course_id;
    unsigned char car_count;
    unsigned char hud_visible;
    unsigned char sim_flags;
};

struct RaceContext {
    unsigned char exit_flag;
    RaceSimState sim;
    /* opaque-witness: inflated sky mesh and horizon binary archive loaded at runtime into g_race_context + 0x5d34. */
    unsigned char sky_data_buffer[0x5800];
    CourseState course;
    /* opaque-witness: dynamically relocated course pack geometry and texture arena loaded at g_race_context + 0xb534. */
    unsigned char course_pack_arena[0xb6394 - 0xb534 - sizeof(CourseState)];
    /* opaque-witness: four 20 KiB vehicle model relocation buffers populated by load_and_relocate_car_model. */
    unsigned char car_model_slots[4][0x5000];
    unsigned char car_tail_prefix[3];
    unsigned char arc_data_end;
    /* opaque-witness: extra car resource staging and rally intro binary archive buffer. */
    unsigned char car_resource_tail_arena[0xd4394 - 0xca398];
    unsigned char sound_bank[12];
    /* opaque-witness: streamed sequence/bank DMA buffer for race audio. */
    unsigned char sound_bank_buffer[1280];
    unsigned char sound_bank_slots[4][12];
    /* opaque-witness: race audio bank relocation workspace. */
    unsigned char sound_bank_workspace[1024];
    /* opaque-witness: PlayStation GPU ordering-table memory pool passed to ot_pool_init. */
    unsigned char ot_pool_arena[0x10a30];
    /* opaque-witness: PlayStation GPU primitive packet arena passed to prim_buf_init. */
    unsigned char prim_pool_arena[0x38000];
    unsigned char course_assets_loaded;
    unsigned char retry_reset_flag;
    unsigned char sound_bank_started;

    unsigned char *raw_bytes() { return &exit_flag; }
    unsigned char *get_retry_reset_flag() { return &retry_reset_flag; }
};

class RaceViewLoop : public psxViewLoopDoubleBuffer {
public:
    RaceViewLoop();
    virtual ~RaceViewLoop();
    virtual void on_start();
    virtual void on_end();
    virtual int on_update();
    virtual void begin_draw();
    virtual void on_draw();
    virtual void run_race(int mode);

    int m_start_tick;
    RaceOtLayer m_ot_layer[5];
    RaceViewport m_viewport[2];
    unsigned short m_frame_count;
    unsigned char m_initialized;
    unsigned char m_flag_2e7;
    unsigned char m_race_mode;
    unsigned char m_pause_player;
    unsigned char m_split_screen;
    unsigned char m_swap_buf;
    signed char m_stream_current;
    unsigned char m_stream_loop;
    signed char m_stream_requested;
    unsigned char m_stream_default_track;
    signed char m_stream_queued;
    unsigned char m_stream_mode;
    unsigned char m_stream_tail[2];
};

class RaceMenuLoop {
public:
    int m_mode;
    RaceViewLoop *m_view_loop;
    int m_default_action;

    RaceMenuLoop(RaceViewLoop *view_loop, int mode);
    virtual ~RaceMenuLoop();
    void exec();
    int resolve_state(int next);
    virtual void on_start();
    virtual void run();
    virtual void on_end();
    virtual int step_intro();
    virtual int step_pre_race();
    virtual int step_post_race();
    virtual int step_results();
    virtual int step_setup_normal();
    virtual int step_race_normal();
    virtual int step_finish_normal();
    virtual int step_setup_replay();
    virtual int step_race_replay();
    virtual int step_finish_replay();
};

void race_ctx_clear_reset_flags(RaceContext *ctx);

extern "C" {
extern RaceContext g_race_context;
extern RaceGameState g_game_state;
extern int g_race_tick_offset;
extern RaceViewLoop *g_current_race_view_loop;
extern RaceOtLayer g_race_ot_layer;
extern unsigned char g_race_quit_flag;
extern short g_race_pause_lock;
extern int g_race_reset_request;

struct RaceInitState;
struct RaceContextPayload;
struct RaceSplitCamView;
struct RaceChoicePad;
struct RaceCarMotion;
void movie_pad_close(void *pad);
void race_ctx_bind_view(RaceContext *ctx, RaceViewLoop *view);
void race_sim_init_once(struct RaceInitState *sim, int replay);
void race_set_course_index_from_second_block_id(RaceContext *ctx);
void race_init_row_reveal_task(void);
struct RaceStreamView;
void race_cd_stream_init_and_adjust_countdown(struct RaceStreamView *view);
void race_sim_start(struct RaceContextPayload *sim);
void race_ctx_setup_cars(RaceContext *ctx);
void race_load_course_assets_once(char *state);
void race_replay_reset(void *replay);
void race_sim_post_start(char *sim);
struct CameraView;
struct RaceRecordBinding;
void camera_init_viewport(struct CameraView *vp, int index);
void race_pause_menu_reset(struct RaceViewLoop *view);
void race_hud_init(unsigned char *view);
void race_remove_row_reveal_task(void);
void race_pad_open(struct RaceRecordBinding *binding, int index);
void camera_update_viewport(struct CameraView *vp);
void cd_stream_stop(void);
void race_sim_end(char *sim);
void race_pad_update(struct RacePadState *pad);
void race_suspend_car_audio(char *sim);
void race_replay_step(void *replay);
void race_reset_recorded_car_playback(struct RaceCarMotion *car);
void race_simulation_step(void);
int race_hud_update(unsigned char *view, int *input);
int race_pause_menu_update(struct RaceSplitCamView *view, struct RaceChoicePad *pad);
void race_resume_car_audio(char *sim);
void race_music_update_stream(struct RaceStreamView *view);
void race_update_car_audio_1p(struct RaceSimState *sim, struct RaceViewport *vp);
void race_update_car_audio_2p(struct RaceSimState *sim, struct RaceViewport *vp);
void race_render_frame(struct RaceSplitCamView *view);
}

#endif
