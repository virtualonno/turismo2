#ifndef RACE_MENU_LOOP_H
#define RACE_MENU_LOOP_H

#include "psx_view_loop_double_buffer.h"
#include "race_game_state.h"

struct RaceOtLayer {
    unsigned short id;
    unsigned short count;
    unsigned int words[3];

    void set(int i, int c)
    {
        id = i;
        count = c;
    }
};

struct RaceViewport {
    unsigned char pad_00[156];
    void *pad_ptr;
    unsigned char pad_a0[99];
    unsigned char split_flag;
    unsigned char pad_104[12];

    void set_pad(void *p) { pad_ptr = p; }
    void set_split(unsigned char s) { split_flag = s; }
};

struct RacePadInput {
    unsigned int raw0;
    unsigned int buttons;
    unsigned char pad_08[64];
};

struct RacePadState {
    unsigned char pad_00[3];
    unsigned char connected;
    unsigned char pad_04[100];
    RacePadInput input;
};

struct RaceSimState {
    unsigned char pad_00[24];
    unsigned char replay_flag;
    unsigned char _unk_0x19[1];
    unsigned short countdown_total;
    unsigned short countdown_cur;
    unsigned short elapsed_frames;
    unsigned char _unk_0x20[4];
    RacePadState pads[2];
    unsigned char _unk_0x184[44];
    unsigned char sound_state[17236];
    int replay_frame_reset;
    struct {
        unsigned char _unk_0x00[6170];
        short pause_lock;
        unsigned char tail[4];
    } replay_data;
    int step_scale;
    unsigned char _unk_0x5d2c[2];
    unsigned char hud_visible;
    unsigned char _unk_0x5d2f[1];
};

struct RaceContext {
    unsigned char exit_flag;
    unsigned char _unk_0x01[3];
    RaceSimState sim;
    unsigned char _unk_0x5d34[0xb6394 - 0x5d34];
    unsigned char car_model_slots[4][0x5000];
    unsigned char _unk_0xca394[3];
    unsigned char arc_data_end;
    unsigned char _unk_0xca398[0x11d700 - 0xca398];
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
    unsigned char _unk_0x2ec[8];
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

void movie_pad_close(void *pad);
void race_ctx_bind_view(RaceContext *ctx, RaceViewLoop *view);
void race_sim_init_once(RaceSimState *sim, int replay);
void race_set_course_index_from_second_block_id(RaceContext *ctx);
void race_init_row_reveal_task(void);
void race_cd_stream_init_and_adjust_countdown(RaceViewLoop *view);
void race_sim_start(RaceSimState *sim);
void race_ctx_setup_cars(RaceContext *ctx);
void race_load_course_assets_once(RaceContext *ctx);
void race_replay_reset(void *replay);
void race_sim_post_start(RaceSimState *sim);
void camera_init_viewport(RaceViewport *vp, int index);
void race_pause_menu_reset(RaceViewLoop *view);
void race_hud_init(RaceViewLoop *view);
void race_remove_row_reveal_task(void);
void race_pad_open(RacePadState *pad, int port);
void camera_update_viewport(RaceViewport *vp);
void cd_stream_stop(void);
void race_sim_end(RaceSimState *sim);
void race_pad_update(RacePadState *pad);
void race_suspend_car_audio(RaceSimState *sim);
void race_replay_step(void *replay);
void race_reset_recorded_car_playback(void *car);
void race_simulation_step(void);
bool race_hud_update(RaceViewLoop *view, RacePadInput *input);
bool race_pause_menu_update(RaceViewLoop *view, RacePadState *pad);
void race_resume_car_audio(RaceSimState *sim);
void race_music_update_stream(RaceViewLoop *view);
void race_update_car_audio_1p(RaceSimState *sim, RaceViewport *vp);
void race_update_car_audio_2p(RaceSimState *sim, RaceViewport *vp);
void race_render_frame(void);
}

#endif
