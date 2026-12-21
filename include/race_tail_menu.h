#ifndef RACE_TAIL_MENU_H
#define RACE_TAIL_MENU_H

#include "race_key_text.h"

typedef struct TailPage {
    unsigned char _unk_0x00[8];
    unsigned long *draw;
} TailPage;

typedef struct {
    int raw0;
    unsigned int buttons;
} TailPadInput;
typedef struct {
    unsigned char _unk_0x00[20];
    short countdown;
    short mode;
    short sub_mode;
    short pending_action;
} LatePageState;

typedef struct TailMenu {
    unsigned char _unk_0x00[124];
    signed char choice;
    unsigned char _unk_0x7d[67];
    unsigned char preview_ctx_a[16];
    unsigned char preview_ctx_b[16];
    unsigned char _unk_0xe0[200];
    TailPadInput input;
    unsigned char _unk_0x1b0[24];
    short *currentPage;
    unsigned char _unk_0x1cc[72];
    KeyText text;
    int menu_animation_value;
    unsigned char _unk_0x238[8];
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
