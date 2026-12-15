#include "gt2_config.h"
#include "gt2_timing.h"
#include "gt2_hud_layout.h"
#include "gt2_race_config.h"
#include "psx_movie_loop.h"

#define MOVIE_TIMEOUT_FRAMES GT2_MOVIE_TIMEOUT_FRAMES
#define OPENING_MOVIE_OFF_Y GT2_OPENING_MOVIE_OFF_Y
#define ENDING_MOVIE_0_OFF_Y GT2_ENDING_MOVIE_0_OFF_Y
#define ENDING_MOVIE_1_OFF_Y GT2_ENDING_MOVIE_1_OFF_Y

#define MOVIE_RING_SLOTS GT2_MOVIE_RING_SLOTS
#define MOVIE_RING_FRAME_BYTES GT2_MOVIE_RING_FRAME_BYTES

static unsigned char g_movie_ring_mem[MOVIE_RING_SLOTS][MOVIE_RING_FRAME_BYTES];
static unsigned long g_movie_rl_buf0[32768];
static unsigned long g_movie_rl_buf1[32768];
static unsigned char g_movie_slice_buf[24576];
static unsigned long *g_movie_ring_frames[MOVIE_RING_SLOTS];
extern unsigned char g_movie_pad_table;
MovieFbCoord g_movie_fb_16[2] = { { 0, 0 }, { 0, 256 } };
MovieFbCoord g_movie_fb_24[3] = { { 0, 0 }, { 320, 0 }, { 0, 256 } };
extern unsigned char g_view_loop_last_buf;
extern psxViewLoop *g_current_view_loop;

void movie_init_ring_ptrs(void)
{
    int i;

    for (i = MOVIE_RING_SLOTS - 1; i >= 0; i--) {
        g_movie_ring_frames[i] = (unsigned long *)g_movie_ring_mem[i];
    }
}

void movie_disp_blank(void)
{
    disp_wait_vsync(-1);
    gpu_set_display_disable(1);
    disp_wait_vsync(3);
}

void movie_clear_vram(void)
{
    unsigned char zero[15360];
    int y;

    movie_disp_blank();
    memset(zero, 0, sizeof(zero));
    for (y = 0; y < 512; y += 8) {
        ViewRect r;
        r.x = 0;
        r.y = y;
        r.w = 960;
        r.h = 8;
        gpu_load_image(&r, zero, 0);
        gpu_dma_sync();
    }
}

void psx_movie_frame_done_cb(void)
{
    ((psxMovieLoop *)g_current_view_loop)->on_frame_done();
}

psxMovieLoop::psxMovieLoop(int track, int is24)
{
    movie_pad_init(&m_pad, 0, &g_movie_pad_table);
    m_unskippable = 0;
    m_is24 = 1;
    m_track = track;
    m_prebuf = is24 ? 2 : 0;
    g_view_loop_last_buf = 0;
    m_num_buffers = is24 ? 3 : 2;
    m_vsync_tick = 0;
    m_fb_table = is24 ? g_movie_fb_24 : g_movie_fb_16;
    m_off_x = 0;
    m_off_y = 0;
}

psxMovieLoop::~psxMovieLoop()
{
    movie_pad_close(&m_pad);
}

void psxMovieLoop::on_start()
{
    MoviePlayer *player;

    psxViewLoop::on_start();
    m_ready_frames = 0;
    m_mode_dirty = 1;
    m_cur_buf = 0;
    m_decode_buf = 0;
    movie_init_ring_ptrs();
    player = &m_player;
    movie_player_init(player, m_is24);
    player->frame_done_cb = psx_movie_frame_done_cb;
    movie_player_set_ring(player, MOVIE_RING_SLOTS, g_movie_ring_frames);
    movie_player_set_rl_buffers(player, g_movie_rl_buf0, g_movie_rl_buf1);
    movie_player_set_slice_buffers(player, (int)g_movie_slice_buf, (int)(g_movie_slice_buf + 12288));
    movie_player_set_track(player, m_track);
    movie_player_start(player);
}

static inline short movie_loop_ring_count(const volatile psxMovieLoop *loop)
{
    return loop->m_player.ring.count;
}

int psxMovieLoop::on_update()
{
    int start_tick;
    int cur_tick;
    int status;

    start_tick = disp_wait_vsync(0);
    for (;;) {
        cur_tick = disp_wait_vsync(0);
        movie_pad_poll(m_pad.state, &m_pad.pad_result);
        if (m_unskippable == 0 && (m_pad.buttons & 0x10000)) {
            while (movie_player_poll_status(&m_player) == 1) {
            }
            return 0;
        }
        status = movie_player_poll_status(&m_player);
        if (status == 1 && cur_tick - start_tick >= MOVIE_TIMEOUT_FRAMES) {
            start_tick = cur_tick;
            status = 3;
        }
        if (status == 0) {
            if (m_prebuf != 0) {
                if (movie_loop_ring_count(this) < m_prebuf) {
                    continue;
                }
                m_prebuf = 0;
            }
            if (m_ready_frames < (int)m_num_buffers - 1) {
                break;
            }
        }
        if (status == 2) {
            return 0;
        }
        if (status == 3) {
            if (!on_movie_error()) {
                return 0;
            }
        }
    }
    movie_player_decode_then_vlc(
        &m_player,
        m_fb_table[m_decode_buf].x + m_off_x,
        m_fb_table[m_decode_buf].y + m_off_y);
    m_decode_buf++;
    if (m_decode_buf >= m_num_buffers) {
        m_decode_buf = 0;
    }
    return 1;
}

void psxMovieLoop::on_step()
{
}

void psxMovieLoop::on_vsync()
{
    if (++m_vsync_tick < m_frame_interval) {
        return;
    }
    m_vsync_tick = 0;
    if (m_ready_frames <= 0) {
        return;
    }
    m_ready_frames--;
    {
        int x = m_fb_table[m_cur_buf].x;
        int y = m_fb_table[m_cur_buf].y;
        x = (x * 3) >> 1;
        disp_set_origin(x, y);
    }
    m_cur_buf++;
    if (m_cur_buf >= m_num_buffers) {
        m_cur_buf = 0;
    }
    if (m_mode_dirty != 0) {
        m_mode_dirty = 0;
        gpu_set_display_disable(0);
    }
}

void psxMovieLoop::on_end()
{
    movie_player_stop(&m_player);
    movie_player_shutdown(&m_player);
    psxViewLoop::on_end();
}

void psxMovieLoop::begin_draw()
{
}

void psxMovieLoop::on_draw()
{
}

void psxMovieLoop::end_draw()
{
}

void psxMovieLoop::on_movie_idle()
{
}

bool psxMovieLoop::on_movie_error()
{
    movie_player_pause(&m_player);
    return true;
}

void psxMovieLoop::on_frame_done()
{
    m_ready_frames++;
}

static inline void movie_loop_set_offset(psxMovieLoop *loop, int x, int y)
{
    loop->m_off_x = x;
    loop->m_off_y = y;
}

static inline void movie_loop_set_frame_interval(psxMovieLoop *loop, int n)
{
    loop->m_frame_interval = n;
}

static inline void movie_loop_set_unskippable(psxMovieLoop *loop, int v)
{
    loop->m_unskippable = v;
}

void play_opening_movie(void)
{
    psxMovieLoop loop(24, 1);

    movie_clear_vram();
    disp_wait_vsync(-1);
    disp_set_video_mode(49);
    disp_wait_vsync(2);
    movie_loop_set_offset(&loop, 0, OPENING_MOVIE_OFF_Y);
    movie_loop_set_frame_interval(&loop, 2);
    loop.exec();
    movie_disp_blank();
}

void play_ending_movie_0(void)
{
    psxMovieLoop loop(26, 0);

    movie_clear_vram();
    disp_wait_vsync(-1);
    disp_set_video_mode(19);
    disp_wait_vsync(2);
    movie_loop_set_offset(&loop, 0, ENDING_MOVIE_0_OFF_Y);
    movie_loop_set_frame_interval(&loop, 4);
    movie_loop_set_unskippable(&loop, 1);
    loop.exec();
    movie_disp_blank();
}

void play_ending_movie_1(void)
{
    psxMovieLoop loop(25, 0);

    movie_clear_vram();
    disp_wait_vsync(-1);
    disp_set_video_mode(51);
    disp_wait_vsync(2);
    movie_loop_set_offset(&loop, 0, ENDING_MOVIE_1_OFF_Y);
    movie_loop_set_frame_interval(&loop, 4);
    movie_loop_set_unskippable(&loop, 1);
    loop.exec();
    movie_disp_blank();
}

void movie_entry_opening(void)
{
    play_opening_movie();
    overlay_return(1);
}

#if GT2_LOCALE_EU
void movie_entry_ending(void)
{
    play_ending_movie_1();
    overlay_return(1);
}
#else
void movie_entry_ending(int which)
{
    if (which == 0) {
        play_ending_movie_0();
    } else {
        play_ending_movie_1();
    }
    overlay_return(1);
}
#endif
