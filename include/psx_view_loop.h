#ifndef PSX_VIEW_LOOP_H
#define PSX_VIEW_LOOP_H
#include "gt2_config.h"

#include "screen_view_loop.h"

#if GT2_LOCALE_EU
#define VIEW_SCREEN_HEIGHT_240 256
#define VIEW_SCREEN_HEIGHT_480 512
#else
#define VIEW_SCREEN_HEIGHT_240 240
#define VIEW_SCREEN_HEIGHT_480 480
#endif

struct ViewRect {
    short x;
    short y;
    short w;
    short h;
};

struct ViewVsyncHook {
    void *next;
    void *prev;
    void (*callback)(void);
    void *arg;

    void set(void (*cb)(void), void *a)
    {
        callback = cb;
        arg = a;
    }
};

struct ViewOtLayer {
    short min_ot;
    short max_ot;
    ViewOtLayer *next;
    void *ot;
    unsigned int *clip_packet;
};

struct ViewOtPool {
    unsigned int reserved0;
    unsigned int *ot_buf;
    unsigned int active_count;
    unsigned int *ot_head;
    unsigned int *ot_tail;
    unsigned short ot_total;
    unsigned short ot_offset;
    unsigned int extra[2];
};

struct ViewPrimBuf {
    unsigned int *base;
    unsigned int size_words;
    unsigned int offset;
};

class psxViewLoop : public ScreenViewLoop {
public:
    psxViewLoop();
    virtual ~psxViewLoop();
    virtual void on_start();
    virtual int should_continue();
    virtual void on_step();
    virtual void on_end();
    virtual void on_pre_update();
    virtual int on_update();
    virtual void begin_draw();
    virtual void on_draw();
    virtual void end_draw();
    virtual void render_frame();
    virtual void apply_disp_offset();
    virtual void apply_display_mode();
    virtual void on_vsync();

    void setup_display(int mode);

    psxViewLoop *m_prev_loop;
    ViewVsyncHook m_vsync_hook;
    int m_frame_interval;
    unsigned char m_init_frames;
    unsigned char m_cur_buf;
    unsigned char m_num_buffers;
    unsigned char m_mode_dirty;
    unsigned char m_vsync_wait;
    unsigned char m_async_draw;
    unsigned char m_interlaced;
    unsigned char m_disp_mode;
    unsigned char m_disp_enabled;
    unsigned char m_pad_25;
    ViewRect m_draw_rect;
    ViewRect m_disp_rect;
    unsigned short m_pad_36;
    ViewOtPool m_ot_pool;
    ViewPrimBuf m_prim_buf;
    int m_frame_time_start;
    int m_frame_time_end;
};

extern "C" {
void psx_view_loop_vsync_cb(void);
void disp_set_video_mode(int mode);
void disp_set_h_range(int x, int w);
void disp_set_v_range(int y, int h);
void disp_sync_interlace(void);
int disp_wait_vsync(int count);
void gpu_set_display_disable(int disable);
void disp_set_origin(int x, int y);
void gpu_dma_sync(void);
void gpu_frame_reset(void);
void gpu_wait_idle(void);
void frame_timer_begin(void);
int frame_timer_read(void);
int irq_critical_lock(int state);
void vsync_list_add(void *list, ViewVsyncHook *hook);
void vsync_list_remove(void *list, ViewVsyncHook *hook);
void ot_pool_init(ViewOtPool *pool, void *buf, int size);
void ot_pool_add_layer(ViewOtPool *pool, void *layer);
void ot_pool_reset(ViewOtPool *pool);
void ot_pool_begin(ViewOtPool *pool, ViewRect *rect);
void ot_pool_finalize(ViewOtPool *pool);
void ot_pool_end(ViewOtPool *pool);
void ot_pool_swap(ViewOtPool *pool);
void ot_pool_clear_half(ViewOtPool *pool);
void prim_buf_init(ViewPrimBuf *buf, void *mem, int size);
void prim_buf_reset(ViewPrimBuf *buf);
}

#endif
