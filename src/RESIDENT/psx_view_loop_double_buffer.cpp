#include "psx_view_loop_double_buffer.h"

extern "C" ViewRect g_draw_bounds;

psxViewLoopDoubleBuffer::psxViewLoopDoubleBuffer()
{
    m_num_buffers = 2;
}

psxViewLoopDoubleBuffer::~psxViewLoopDoubleBuffer()
{
}

void psxViewLoopDoubleBuffer::on_end()
{
    on_step();
    render_frame();
    render_frame();
    ot_pool_end(&m_ot_pool);
    gpu_dma_sync();
    psxViewLoop::on_end();
}

void psxViewLoopDoubleBuffer::setup_display(int mode)
{
    m_buf_y[0] = 0;
    if (!(mode & 4)) {
        m_buf_y[1] = VIEW_SCREEN_HEIGHT_240;
    } else {
        m_buf_y[1] = 0;
    }
    psxViewLoop::setup_display(mode);
}

void psxViewLoopDoubleBuffer::begin_draw()
{
    int cur = m_cur_buf;
    int x = m_draw_rect.x;
    int y = m_draw_rect.y;
    int w = m_draw_rect.w;
    int h = m_draw_rect.h;
    int by = m_buf_y[cur];

    g_draw_bounds.x = x;
    g_draw_bounds.w = w;
    g_draw_bounds.h = h;
    g_draw_bounds.y = y + by;
    psxViewLoop::begin_draw();
}

void psxViewLoopDoubleBuffer::apply_disp_offset()
{
    disp_set_origin(0, m_buf_y[m_cur_buf]);
}
