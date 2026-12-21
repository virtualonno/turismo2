#ifndef BASE_MENU_H
#define BASE_MENU_H
#include "menu_draw.h"
#include "gt2_config.h"
#include "gt2_timing.h"

#include "psx_view_loop_double_buffer.h"

#define MENU_TRANS_FRAMES GT2_FADE_OUT_FRAMES

struct MenuOtLayer {
    short id;
    short count;
    void *extra;
    unsigned int *ot;
    void *reserved;
};

struct BaseMenuPad {
    unsigned char raw0[12];
    unsigned char state[88];
};

struct BaseMenuPadOut {
    unsigned int words[4];
};

struct BaseMenuPage {
    void (*on_enter)(int mode);
    int (*on_tick)(int active);
    void (*on_draw)(MenuOtLayer *layer);
    unsigned int banner_color;
    const char *title;
};

struct TitleFontSlot {
    unsigned char *ptr0;
    unsigned char *ptr1;
    unsigned char attr0;
    unsigned char attr1;
    unsigned char _unk_0x0a[2];
};

struct TitleTextCtx {
    unsigned int font_and_flags[4];
    unsigned int *ot;
    unsigned int color;
    unsigned int pad1;
    unsigned char flag;
    unsigned char pad2[3];
};

struct MenuGradQuad {
    unsigned int top_left_color;
    short x0;
    short y0;
    unsigned int top_right_color;
    short x1;
    short y1;
    unsigned int bottom_left_color;
    short x2;
    short y2;
    unsigned int bottom_right_color;
    short x3;
    short y3;
};

class BaseMenu : public psxViewLoopDoubleBuffer {
public:
    BaseMenu();
    virtual ~BaseMenu();
    virtual void on_start();
    virtual void on_end();
    virtual void on_pre_update();
    virtual int on_update();
    virtual void on_draw();

    void draw_page(BaseMenuPage *page, MenuOtLayer *layer, int alpha);
    void set_root_page(BaseMenuPage *page);
    void calc_page_rects(ViewRect *cur_rect, ViewRect *prev_rect);
    void push_page(BaseMenuPage *page);
    int pop_page();
    int set_callback(int (*cb)(void *, int, int), void *arg);
    void cancel_callback();
    void set_mode_flag();

    signed char m_cb_active;
    int (*m_cb)(void *, int, int);
    void *m_cb_arg;
    MenuOtLayer m_ot_layer[6];
    BaseMenuPad m_pad[2];
    BaseMenuPadOut m_pad_out[2];
    BaseMenuPage *m_cur_page;
    BaseMenuPage *m_prev_page;
    BaseMenuPage *m_page_stack[16];
    signed char m_page_sp;
    signed char m_trans_dir;
    short m_trans_timer;
    unsigned int m_last_frame_cnt;
    int m_update_cnt;
    unsigned char _unk_0x218[4];
    signed char m_flag_21c;
};

extern "C" {
void base_menu_stop_cd_stream(int param);

extern TitleTextCtx g_title_text_ctx;
extern TitleFontSlot g_title_font_0;
extern TitleFontSlot g_title_font_1;
extern TitleFontSlot g_title_font_2;
extern TitleFontSlot g_title_font_3;
extern unsigned char g_title_prim_mem[];
extern unsigned char g_title_ot_mem[];
extern unsigned int g_title_font_pack[];
extern unsigned char g_title_pad_table[];
struct TitleOverlayHead;
extern struct TitleOverlayHead g_title_overlay_head;
extern unsigned char g_title_ctx_state[];
extern void *g_title_ctx_ptr;
extern BaseMenu *g_title_menu_ptr;
extern unsigned char *g_title_font_end;
extern unsigned char g_title_ctx_buf[];
extern unsigned int g_title_frame_cnt;

void movie_pad_init(void *pad, int port, void *table);
void movie_pad_close(void *pad);
void movie_pad_poll(void *state, void *out);
void pad_source_reset_buttons(void *pad);

void ot_layer_set_rect(MenuOtLayer *layer, ViewRect *rect);
MenuGradQuad *menu_alloc_grad_quad(unsigned int *ot);
void menu_add_tpage(unsigned int *ot, int tpage);
void title_text_set_font(TitleTextCtx *ctx, TitleFontSlot *font);
void title_text_init(TitleTextCtx *ctx, int height);
int title_text_width(TitleTextCtx *ctx, const char *str, int scale);
void title_text_draw(TitleTextCtx *ctx, const char *str, int x, int y, int scale);
int title_font_load(unsigned int *dst, int id);
void title_ctx_init(void *state);
void title_ctx_tick(void *state);
void title_ctx_setup(void *buf, int w, int x, int y, int h, int w2, int h2);
void title_ctx_pre_update(void *ctx);
void view_loop_set_flag(BaseMenu *self, int flag);
void sound_play_menu_se(int param);
}

#endif
