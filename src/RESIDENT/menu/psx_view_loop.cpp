#include "render/psx_view_loop.h"
#include "pad/pad_ports.h"
#include "render/display_state.h"

struct ViewPadPacket {
    unsigned char status;
    unsigned char id;
    unsigned char lo;
    unsigned char hi;

    int buttons()
    {
        return lo | (hi << 8);
    }
};

struct ViewPadState {
    unsigned char reserved[74];
    ViewPadPacket second_port;
};

unsigned char g_view_loop_last_buf = 0;
static unsigned char g_view_loop_disp_mode = 0xff;
psxViewLoop *g_current_view_loop = 0;
static unsigned short g_view_loop_widths[5] = { 0x0100, 0x0140, 0x0200, 0x0280, 0x0160 };

void psx_view_loop_vsync_cb(void)
{
    g_current_view_loop->on_vsync();
}

psxViewLoop::psxViewLoop()
{
    m_vsync_hook.set(psx_view_loop_vsync_cb, 0);
    m_frame_interval = 1;
    m_init_frames = 3;
    m_cur_buf = 0;
    m_num_buffers = 1;
    m_async_draw = 0;
    m_interlaced = 0;
    m_disp_enabled = 0;
}

psxViewLoop::~psxViewLoop()
{
}

void psxViewLoop::setup_display(int mode)
{
    int idx = (mode & 0x40) ? 4 : (mode & 3);
    int h;

    m_disp_mode = mode;
    m_draw_rect.x = 0;
    m_draw_rect.y = 0;
    m_draw_rect.w = g_view_loop_widths[idx];
    h = VIEW_SCREEN_HEIGHT_480;
    if (!(mode & 4)) {
        h = VIEW_SCREEN_HEIGHT_240;
    }
    m_draw_rect.h = h;
    m_disp_rect = m_draw_rect;
    if (g_view_loop_disp_mode != mode) {
        g_view_loop_disp_mode = mode;
        m_interlaced = ((unsigned int)mode >> 2) & 1;
        disp_wait_vsync(-1);
        gpu_set_display_disable(1);
        disp_set_video_mode(mode);
    }
}

void psxViewLoop::on_start()
{
    unsigned char last;
    int cur;

    m_prev_loop = g_current_view_loop;
    g_current_view_loop = this;
    last = g_view_loop_last_buf;
    cur = (last < m_num_buffers) ? last : 0;
    m_init_frames = 3;
    m_cur_buf = cur;
    m_mode_dirty = 0;
    m_vsync_wait = 0;
    vsync_list_add(&g_display_vsync_state.list, &m_vsync_hook);
    m_ot_pool.active_count = 0;
}

int psxViewLoop::should_continue()
{
    int res = 0;
    ViewPadState *pad = (ViewPadState *)&g_pad_ports_state;
    ViewPadPacket *pkt = &pad->second_port;

    if (pad->second_port.status == 0) {
        res = (pkt->buttons() == 0xef79);
    }
    frame_timer_begin();
    on_pre_update();
    begin_draw();
    if (!res) {
        res = on_update();
    }
    on_draw();
    end_draw();
    return res;
}

void psxViewLoop::on_step()
{
    int next_buf;
    int saved;

    m_frame_time_start = frame_timer_read();
    if (!m_async_draw) {
        gpu_dma_sync();
    }
    next_buf = m_cur_buf + 1;
    if (next_buf >= m_num_buffers) {
        next_buf = 0;
    }
    m_cur_buf = next_buf;
    m_vsync_wait = m_frame_interval;
    if (m_init_frames != 0) {
        if (--m_init_frames == 0) {
            m_mode_dirty = 1;
        }
    }
    disp_wait_vsync(m_frame_interval);
    if (m_async_draw) {
        gpu_wait_idle();
    }
    saved = irq_critical_lock(0);
    if (m_vsync_wait != 0) {
        m_vsync_wait = 0;
        apply_disp_offset();
        if (m_mode_dirty != 0) {
            m_mode_dirty = 0;
            apply_display_mode();
        }
    }
    irq_critical_lock(saved);
    if (m_interlaced) {
        disp_sync_interlace();
    }
    m_frame_time_end = frame_timer_read();
}

void psxViewLoop::on_end()
{
    vsync_list_remove(&g_display_vsync_state.list, &m_vsync_hook);
    gpu_dma_sync();
    g_view_loop_last_buf = m_cur_buf;
    g_current_view_loop = m_prev_loop;
}

void psxViewLoop::on_pre_update()
{
}

int psxViewLoop::on_update()
{
    return 1;
}

void psxViewLoop::begin_draw()
{
    ot_pool_end(&m_ot_pool);
    ot_pool_swap((struct OtPool *)&m_ot_pool);
    ot_pool_clear_half((struct OtPool *)&m_ot_pool);
    prim_buf_reset(&m_prim_buf);
    ot_pool_begin(&m_ot_pool, &m_draw_rect);
    gpu_frame_reset();
}

void psxViewLoop::on_draw()
{
}

void psxViewLoop::end_draw()
{
    ot_pool_finalize(&m_ot_pool);
}

void psxViewLoop::render_frame()
{
    begin_draw();
    on_draw();
    end_draw();
    on_step();
}

void psxViewLoop::apply_disp_offset()
{
    m_vsync_wait = 0;
}

void psxViewLoop::apply_display_mode()
{
    m_interlaced = (m_disp_mode >> 2) & 1;
    disp_set_video_mode(m_disp_mode);
    disp_set_h_range(m_disp_rect.x, m_disp_rect.w);
    disp_set_v_range(m_disp_rect.y, m_disp_rect.h);
    gpu_set_display_disable(m_disp_enabled);
}

void psxViewLoop::on_vsync()
{
    int cnt = g_display_vsync_state.count;
    unsigned char wait = m_vsync_wait;
    int dirty = m_mode_dirty;

    if (wait != 0 && cnt >= wait) {
        m_vsync_wait = 0;
        apply_disp_offset();
        if (dirty != 0) {
            m_mode_dirty = 0;
            apply_display_mode();
        }
    }
}
