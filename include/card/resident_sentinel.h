#ifndef RESIDENT_SENTINEL_H
#define RESIDENT_SENTINEL_H
#include "menu/event_panel.h"

struct CardMenuChoiceListConfig;
extern struct CardMenuChoiceListConfig g_mc_choice_list_config;
extern unsigned int g_mc_slot_set_template[14];
extern short g_mc_menu_list[26];

void apply_single_screen_transition(void);

unsigned int card_menu_idle_handler(void);
unsigned int card_menu_enter_state(int index);
void prepare_race_replay_card_entry(void);
void prepare_single_car_replay_card_entry(void);
void card_menu_init_controls(void);

typedef struct CardMenuChoiceList {
    unsigned char keyboard_state[28];
    short text_length;
    short max_characters, width;
    unsigned char *buffer;
} CardMenuChoiceList;

extern struct MenuDrawStyle g_mc_list_panel_draw_style;
extern char *g_transitionGaugeLabelNames[2];

#endif
