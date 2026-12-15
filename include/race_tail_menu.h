#ifndef RACE_TAIL_MENU_H
#define RACE_TAIL_MENU_H

#include "race_key_text.h"

typedef struct {
    int pad[2];
    unsigned long *draw;
} TailPage;

typedef struct {
    int raw0;
    unsigned int buttons;
} TailPadInput;
typedef struct TailMenu {
    char pad[424];
    TailPadInput input;
    char pad_1b0[100];
    KeyText text;
} TailMenu;
extern TailMenu *g_race_tail_menu;

/* Returns the current race tail menu without changing its state. */
static inline TailMenu *quick_menu(void)
{
    return g_race_tail_menu;
}

#endif
