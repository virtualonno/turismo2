#ifndef RACE_TAIL_MENU_H
#define RACE_TAIL_MENU_H

#include "arcade/arcade_entry.h"
#include "race_ui/race_key_text.h"

typedef struct TailPage {
    short id;
    short count;
    unsigned char *extra;
    unsigned long *draw;
} TailPage;

typedef struct {
    int raw0;
    unsigned int buttons;
} TailPadInput;
typedef struct {
    void (*start)();
    int (*update)();
    void (*draw)();
    unsigned int color;
    char *title;
    short countdown;
    short mode;
    short sub_mode;
    short pending_action;
} LatePageState;

typedef struct TailMenu {
    struct PsxViewLoopDoubleBufferFields view;
    signed char cb_active;
    int (*cb)(unsigned char *, int, int);
    unsigned char *cb_arg;
    signed char choice;
    ViewOtLayer ot_layers[4];
    unsigned char preview_ctx_a[16];
    unsigned char preview_ctx_b[16];
    unsigned char pads[2][100];
    TailPadInput input;
    unsigned int primary_pad_tail[2];
    unsigned int secondary_pad_out[4];
    short *currentPage;
    unsigned char *prev_page;
    unsigned char *page_stack[16];
    signed char page_sp;
    signed char trans_timer;
    signed char trans_dir;
    KeyText text;
    int menu_animation_value;
    int update_cnt;
    int frame_cnt_23c;
    unsigned char has_replay_flag;
    unsigned char has_preview_model;
} TailMenu;
extern TailMenu *g_race_tail_menu;

/* Returns the current race tail menu without changing its state. */
static inline TailMenu *quick_menu(void)
{
    return g_race_tail_menu;
}

static inline LatePageState *tail_page_state(TailMenu *menu)
{
    return (LatePageState *)menu->currentPage;
}

#endif
