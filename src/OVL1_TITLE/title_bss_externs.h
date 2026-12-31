#ifndef OVL1_TITLE_BSS_EXTERNS_H
#define OVL1_TITLE_BSS_EXTERNS_H

#include "title_internal.h"
#include "menu/screen_transition.h"

/* Extern declarations for TITLE_BSS / TITLE_BSS8 globals; omitted by defining TUs. */
extern TitleMenuItem g_title_car_purchase_confirm_dialog;
extern ScreenTransitionState *g_screen_transition_state;
extern unsigned char *g_title_transition_mode1_state;
extern unsigned char *g_title_transition_mode2_state;
extern int g_title_third_hook_controls_state;
extern int g_title_selected_option_index;
extern short g_title_options_open_delay;
extern struct TitleSelection g_title_player1_selection;
extern struct TitleSelection g_title_player2_selection;
extern const unsigned char *g_title_choice_prompt;
extern struct TitleChoice g_title_slot_choices[16];
extern short g_title_range_raw_input;
extern short g_title_first_pair_raw_input;
extern short g_title_second_pair_raw_input;
extern int g_title_range_first_limit;
extern char g_title_slot_cursor_state[8];
extern char g_title_choice_menu_p1[128];
extern char g_title_choice_menu_p2[128];

#endif
