#ifndef ARCADE_RACE_LOOP_H
#define ARCADE_RACE_LOOP_H

#include <memory.h>
#include "race_ui/race_menu_loop.h"
#include "base_menu.h"
#include "race_ui/session_name.h"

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
    void set_menu(BaseMenuPage *desc);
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
extern void *g_arcade_dispatch_ctx;
extern signed char g_race_exit_reason;
extern signed char g_race_next_overlay;
extern struct RacePage g_race_results_menu_page;
extern struct RacePage g_menu_arc_result;
extern struct RacePage g_menu_arc_tt;
extern struct RacePage g_menu_arc_rally;
extern struct RacePage g_gt_post_race_prize_entry_page;
extern struct RaceResultPage g_race_result_page;
extern struct RacePage g_race_result_menu_dispatch_page;
extern struct RacePage g_gt_alternate_result_prize_entry_page;
extern struct RacePage g_gt_result_prize_entry_page;
extern short g_rally_intro_archive_indices[];
extern QuickMenu *g_race_tail_menu;
extern BaseMenuPage g_race_champion_page;
extern const char *g_license_test_key_formats[];
extern void *g_race_ctx_ptr;
extern unsigned char g_race_message_auxiliary_state[];
extern unsigned int g_arcade_frame_counter;
extern const char g_race_decimal_format[];

struct SessionCourse;
void set_session_course_by_key(struct SessionCourse *cfg, int course);
void loadFontTexturePage(unsigned int page);
void rank_record_values_descending(char *data, char *order);
void update_best_record_nibble(void *career, int value, int rank);
void volume_read_file(unsigned int file_id, void *dest);
struct PackedTableDirectory *load_mode3_combined_table_directory(void *, int);
int run_gran_turismo_race_loop(int mode);
void race_load_selected_record(void);
struct RaceSoundBankStartState;
void race_start_sound_bank_once(struct RaceSoundBankStartState *, int);
unsigned int restore_sequence_buffer_state(unsigned int entry_addr);
void overlay_switch_to_default_entry(int);
void race_setup_car_sound_banks(struct RaceSoundBankStartState *);
void race_prepare_car_render_resources(char *);
void car_model_post_relocation_noop(void *, int);
void call_cd_stream_play_track(int);
void call_cd_stream_stop(void);
int crt_sprintf_gtos_alias(char *, const char *, ...);
struct RaceSessionConfig *race_configure_license_test_session(const char *);
int cd_stream_play_track(int arg, int flag);
int race_uses_first_quick_menu_image(void);
int race_uses_second_quick_menu_image(void);
void update_input_slot_codes(short *);

int race_run_arcade(int mode);
int race_load_arc_data(int id, unsigned int buffer);
void *race_init_arc_heap(void *mem, unsigned int size);
void arcade_tt_prepare(int first_race);
unsigned int arcade_tt_should_retry(void);
void license_test_set_result_processing_enabled(unsigned char processResult);
}

#endif
