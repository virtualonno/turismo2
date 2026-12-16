#ifndef ARCADE_RACE_LOOP_H
#define ARCADE_RACE_LOOP_H

#include "race_menu_loop.h"
#include "base_menu.h"

struct PreQuickMenuReq {
    signed char state;
    signed char issued;
};

class QuickMenu : public psxViewLoopDoubleBuffer {
public:
    QuickMenu();
    virtual ~QuickMenu();
    virtual void on_start();
    virtual void on_end();
    virtual void on_pre_update();
    virtual int on_update();
    virtual void on_draw();
    void draw_page(BaseMenuPage *page, MenuOtLayer *layer, int alpha, int zoom);
    void calc_page_rects(ViewRect *cur_rect, ViewRect *prev_rect);
    void cancel_callback();
    void set_menu(void *desc);
    void replace_page(BaseMenuPage *page);
    void push_page(BaseMenuPage *page);
    int pop_page();

    signed char m_cb_active;
    int (*m_cb)(void *, int, int);
    void *m_cb_arg;
    signed char m_choice;
    MenuOtLayer m_ot_layer[6];
    BaseMenuPad m_pad[2];
    BaseMenuPadOut m_pad_out[2];
    union {
        struct QuickMenuState *m_state;
        BaseMenuPage *m_cur_page;
    };
    BaseMenuPage *m_prev_page;
    BaseMenuPage *m_page_stack[16];
    signed char m_page_sp;
    signed char m_trans_timer;
    signed char m_trans_dir;
    TitleTextCtx m_text_ctx;
    unsigned int m_last_frame_cnt;
    int m_update_cnt;
    int m_frame_cnt_23c;
    unsigned char m_flag_240;
    unsigned char m_flag_241;
    unsigned char pad_242[2];
};

static inline int quick_menu_choice(QuickMenu *menu)
{
    return menu->m_choice;
}

static inline void quick_menu_set_flags(QuickMenu *menu, int v)
{
    menu->m_flag_240 = v;
    menu->m_flag_241 = v;
}

class PreQuickMenuIO : public psxViewLoopDoubleBuffer {
public:
    PreQuickMenuIO();
    virtual ~PreQuickMenuIO();
    virtual void on_start();
    virtual void on_end();
    virtual void on_pre_update();
    virtual int on_update();
    virtual void on_draw();

    MenuOtLayer m_ot_layer;
    PreQuickMenuReq m_req;
    short m_frame_cnt;
    signed char m_step;
    unsigned char m_flag_85;
    unsigned char m_flag_86;
    signed char m_flag_87;
};

class ArcadeRaceLoop : public RaceMenuLoop {
public:
    ArcadeRaceLoop(int mode);
    virtual ~ArcadeRaceLoop();
    virtual int step_intro();
    virtual int step_post_race();
    virtual int step_setup_normal();
    virtual int step_finish_normal();
    virtual int step_finish_replay();

    RaceViewLoop m_race_view;
    PreQuickMenuIO m_pre_quick;
    QuickMenu m_quick_menu;
    signed char m_first_race;
    signed char m_retry_flag;
};

extern "C" {
int race_run_arcade(int mode);
void race_load_arc_data(int id, void *dst);
void *race_init_arc_heap(void *mem, unsigned int size);
void arcade_tt_prepare(int first_race);
signed char arcade_tt_should_retry(void);
void license_test_set_result_processing_enabled(int first_race);
}

#endif
