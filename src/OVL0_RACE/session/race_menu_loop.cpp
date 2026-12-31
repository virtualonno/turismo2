#include "gt2_config.h"
#include "gt2_timing.h"
#include "race_ui/race_menu_loop.h"

#define RACE_FPS GT2_REFRESH_HZ

static inline RaceContext *get_race_ctx()
{
    return &g_race_context;
}

static inline RaceSessionConfig *get_race_cfg()
{
    return g_game_state.get_config();
}

RaceViewLoop::RaceViewLoop()
{
    m_initialized = 0;
    m_start_tick = disp_wait_vsync(0) + g_race_tick_offset;
    m_flag_2e7 = 0;
}

RaceViewLoop::~RaceViewLoop()
{
}

void RaceViewLoop::run_race(int mode)
{
    g_current_race_view_loop = this;
    m_race_mode = mode;
    exec();
}

void RaceViewLoop::on_start()
{
    RaceContext *ctx = get_race_ctx();
    RaceSessionConfig *cfg;
    RaceSimState *sim;
    RaceOtLayer *l1;
    RaceOtLayer *l2;
    RaceOtLayer *l3;
    RaceOtLayer *l4;
    RaceViewport *player_viewport;
    RaceViewport *opponent_viewport;
    int second_layer_ot_count;
    int countdown;

    psxViewLoop::on_start();
    setup_display(1);
    race_ctx_bind_view(ctx, this);
    second_layer_ot_count = 4256;
    m_ot_layer[0].set(256, 1);
    l1 = &m_ot_layer[1];
    l1->set(512, 3);
    cfg = get_race_cfg();
    sim = &ctx->sim;
    if (cfg->race_type == 0) {
        second_layer_ot_count = 1;
    }
    l2 = &m_ot_layer[2];
    l2->set(768, second_layer_ot_count);
    l3 = &m_ot_layer[3];
    l3->set(1024, 4256);
    l4 = &m_ot_layer[4];
    l4->set(1280, 2);
    ot_pool_add_layer(&m_ot_pool, l1);
    ot_pool_add_layer(&m_ot_pool, l2);
    ot_pool_add_layer(&m_ot_pool, l3);
    ot_pool_add_layer(&m_ot_pool, l4);

    sim->replay_flag = (m_race_mode != 0);
    if (m_initialized == 0) {
        m_initialized = 1;
        race_sim_init_once((struct RaceInitState *)sim, m_race_mode != 0);
    }
    race_set_course_index_from_second_block_id(ctx);
    race_init_row_reveal_task();

    countdown = (cfg->race_type == 3) ? (RACE_FPS * 2) : (RACE_FPS * 3);
    if (cfg->has_countdown == 0) {
        countdown = 0;
    }
    sim->countdown_total = countdown;
    sim->elapsed_frames = 0;
    {
        int cur = sim->countdown_total;
        sim->countdown_cur = cur;
    }
    race_cd_stream_init_and_adjust_countdown((struct RaceStreamView *)this);
    sim->step_scale = ((m_frame_interval * 85) << 18) / RACE_FPS;
    race_sim_start((struct RaceContextPayload *)sim);
    race_ctx_setup_cars(ctx);
    race_load_course_assets_once((char *)ctx);
    race_replay_reset(&ctx->sim.replay_data);
    race_sim_post_start((char *)sim);
    player_viewport = &m_viewport[0];
    camera_init_viewport((struct CameraView *)player_viewport, 0);
    opponent_viewport = &m_viewport[1];
    camera_init_viewport((struct CameraView *)opponent_viewport, 1);
    race_pause_menu_reset(this);
    race_hud_init((unsigned char *)this);
    race_remove_row_reveal_task();
    m_frame_count = 0;
    m_pause_player = 0;
    race_pad_open((struct RaceRecordBinding *)&ctx->sim.pads[0], 0);
    race_pad_open((struct RaceRecordBinding *)&ctx->sim.pads[1], 1);
    player_viewport->set_pad(&ctx->sim.pads[0]);
    opponent_viewport->set_pad(&ctx->sim.pads[1]);
    ctx->sim.replay_frame_reset = 0;
    sim->hud_visible = 1;
    m_frame_interval = cfg->frame_interval;
    g_race_quit_flag = 0;
    camera_update_viewport((struct CameraView *)player_viewport);
    camera_update_viewport((struct CameraView *)opponent_viewport);
    m_split_screen = 0;
    m_swap_buf = 0;
    if (cfg->race_type == 0) {
        m_split_screen = 1;
        m_swap_buf = 1;
        player_viewport->set_split(1);
        opponent_viewport->set_split(1);
    }
}

void RaceViewLoop::on_end()
{
    RaceContext *ctx = get_race_ctx();

    psxViewLoopDoubleBuffer::on_end();
    cd_stream_stop();
    race_sim_end((char *)&ctx->sim);
    movie_pad_close(&ctx->sim.pads[0]);
    movie_pad_close(&ctx->sim.pads[1]);
}

int RaceViewLoop::on_update()
{
    RaceContext *ctx = get_race_ctx();
    RacePadState *player_pad = &ctx->sim.pads[0];
    RacePadState *opponent_pad = &ctx->sim.pads[1];
    RaceSimState *sim;

    race_pad_update(player_pad);
    race_pad_update(opponent_pad);
    m_frame_count++;
    sim = &ctx->sim;
    if (m_pause_player == 0) {
#if !GT2_PAD_TRACKS_CONNECTION
        RacePadInput *p0_in = &player_pad->input;
        if (p0_in->buttons & 0x20000) {
            sim->hud_visible = (sim->hud_visible == 0);
        }
        if (p0_in->buttons & 0x10000) {
            if (ctx->exit_flag != 0) {
                return 0;
            }
            if (ctx->sim.replay_data.pause_lock < 0) {
                m_pause_player = 1;
            }
        }
#else
        int pause_req = 0;
        int pauser = 1;
        RacePadInput *p0_in = &player_pad->input;
        RacePadInput *p1_in = &opponent_pad->input;
        RaceSessionConfig *cfg = get_race_cfg();
        int is_2p = (cfg->race_type == 0);

        if (sim->replay_flag == 0) {
            int conn = (player_pad->connected != 0);
            if (!conn) {
                pause_req = 1;
            }
            if (is_2p && opponent_pad->connected == 0) {
                pause_req = 1;
                pauser = 2;
            }
        }
        if (p0_in->buttons & 0x20000) {
            sim->hud_visible = (sim->hud_visible == 0);
        }
        if (pause_req == 0) {
            if (p0_in->buttons & 0x10000) {
                pause_req = 1;
            }
            if (is_2p && (p1_in->buttons & 0x10000)) {
                pause_req = 1;
                pauser = 2;
            }
        }
        if (pause_req != 0) {
            if (ctx->exit_flag != 0) {
                return 0;
            }
            if (g_race_pause_lock < 0) {
                m_pause_player = pauser;
            }
        }
#endif
        if (m_pause_player != 0) {
            race_suspend_car_audio((char *)sim);
        }
        {
            RaceSessionConfig *race_config = get_race_cfg();
            int v = sim->countdown_cur;
            int step = race_config->frame_interval;
            v -= step;
            if (v < 0) {
                v = 0;
            }
            sim->countdown_cur = v;
            v = sim->elapsed_frames;
            if (v != 0) {
                v += step;
            }
            sim->elapsed_frames = v;
            race_replay_step(&sim->replay_data);
            {
                RaceContext *race_context = get_race_ctx();
                if (g_race_reset_request != 0) {
                    g_race_reset_request = 0;
                    race_reset_recorded_car_playback((struct RaceCarMotion *)race_context->sim.sound_state);
                }
            }
            race_simulation_step();
            camera_update_viewport((struct CameraView *)&m_viewport[0]);
            if (race_config->race_type == 0) {
                camera_update_viewport((struct CameraView *)&m_viewport[1]);
            }
        }
        if ((race_hud_update((unsigned char *)this, (int *)p0_in) ^ 1) != 0) {
            return 0;
        }
    } else {
        unsigned int p = (unsigned int)(m_pause_player - 1);
        if ((race_pause_menu_update((struct RaceSplitCamView *)this, (struct RaceChoicePad *)&sim->pads[p]) ^ 1) != 0) {
            race_resume_car_audio((char *)sim);
            m_pause_player = 0;
        }
    }
    if (g_race_quit_flag != 0) {
        return 0;
    }
    race_music_update_stream((struct RaceStreamView *)this);
    if (m_pause_player == 0) {
        if (m_split_screen == 0) {
            race_update_car_audio_1p(sim, &m_viewport[0]);
        } else {
            race_update_car_audio_2p(sim, &m_viewport[0]);
        }
    }
    return 1;
}

void RaceViewLoop::begin_draw()
{
    if (m_swap_buf != 0) {
        m_cur_buf ^= 1;
    }
    psxViewLoopDoubleBuffer::begin_draw();
    if (m_swap_buf != 0) {
        m_cur_buf ^= 1;
    }
    g_race_ot_layer = m_ot_layer[1];
}

void RaceViewLoop::on_draw()
{
    race_render_frame((struct RaceSplitCamView *)this);
}

RaceMenuLoop::RaceMenuLoop(RaceViewLoop *view_loop, int mode)
{
    m_view_loop = view_loop;
    m_mode = mode;
}

RaceMenuLoop::~RaceMenuLoop()
{
}

void RaceMenuLoop::exec()
{
    on_start();
    run();
    on_end();
}

/* A zero result repeats the last navigation direction, initially forward. Only backward (2) and forward (3) change that default. */
int RaceMenuLoop::resolve_state(int next)
{
    switch (next) {
    case 0:
        return m_default_action;
    case 2:
    case 3:
        m_default_action = next;
        return next;
    default:
        return next;
    }
}

void RaceMenuLoop::on_start()
{
    m_default_action = 3;
}

/*
 * Actions 13 exit, go back or advance; 47 select intro, pre-race, post-race or results.
 * Actions 810 select normal setup, race or finish; 1113 select the corresponding replay stages.
 */
void RaceMenuLoop::run()
{
    void *prev;
    void *next;
    int res;

s_intro:
    res = step_intro();
    prev = &&s_done;
    next = &&s_pre_race;
    goto dispatch;

s_pre_race:
    res = step_pre_race();
    prev = &&s_intro;
    if (m_mode == 0) {
        next = &&s_setup_normal;
    } else {
        next = &&s_setup_alt;
    }
    goto dispatch;

s_post_race:
    res = step_post_race();
    if (m_mode == 0) {
        prev = &&s_finish_normal;
    } else {
        prev = &&s_finish_alt;
    }
    next = &&s_results;
    goto dispatch;

s_results:
    res = step_results();
    prev = &&s_post_race;
    next = &&s_done;
    goto dispatch;

s_setup_normal:
    res = step_setup_normal();
    prev = &&s_pre_race;
    next = &&s_race_normal;
    goto dispatch;

s_race_normal:
    res = step_race_normal();
    prev = &&s_setup_normal;
    next = &&s_finish_normal;
    goto dispatch;

s_finish_normal:
    res = step_finish_normal();
    prev = &&s_setup_normal;
    next = &&s_post_race;
    goto dispatch;

s_setup_alt:
    res = step_setup_replay();
    prev = &&s_pre_race;
    next = &&s_race_alt;
    goto dispatch;

s_race_alt:
    res = step_race_replay();
    prev = &&s_setup_alt;
    next = &&s_finish_alt;
    goto dispatch;

s_finish_alt:
    res = step_finish_replay();
    prev = &&s_setup_alt;
    next = &&s_post_race;

dispatch:
    switch (resolve_state(res)) {
    case 1:
        goto s_done;
    case 2:
        goto *prev;
    case 3:
        goto *next;
    case 4:
        goto s_intro;
    case 5:
        goto s_pre_race;
    case 6:
        goto s_post_race;
    case 7:
        goto s_results;
    case 8:
        goto s_setup_normal;
    case 9:
        goto s_race_normal;
    case 10:
        goto s_finish_normal;
    case 11:
        goto s_setup_alt;
    case 12:
        goto s_race_alt;
    case 13:
        goto s_finish_alt;
    }
s_done:
    return;
}

void RaceMenuLoop::on_end()
{
}

int RaceMenuLoop::step_intro()
{
    return 0;
}

int RaceMenuLoop::step_pre_race()
{
    return 0;
}

int RaceMenuLoop::step_post_race()
{
    return 0;
}

int RaceMenuLoop::step_results()
{
    return 0;
}

int RaceMenuLoop::step_setup_normal()
{
    return 0;
}

int RaceMenuLoop::step_race_normal()
{
    m_view_loop->run_race(0);
    return 0;
}

int RaceMenuLoop::step_finish_normal()
{
    return 0;
}

int RaceMenuLoop::step_setup_replay()
{
    return 0;
}

int RaceMenuLoop::step_race_replay()
{
    m_view_loop->run_race(1);
    return 0;
}

int RaceMenuLoop::step_finish_replay()
{
    return 0;
}

RaceViewLoop *g_current_race_view_loop = 0;
