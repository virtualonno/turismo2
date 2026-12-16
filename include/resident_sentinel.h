#ifndef RESIDENT_SENTINEL_H
#define RESIDENT_SENTINEL_H

extern short g_mc_menu_list[26];

unsigned int card_menu_idle_handler(void);
unsigned int card_menu_enter_state(int index);
void prepare_race_replay_card_entry(void);
void prepare_single_car_replay_card_entry(void);
void card_menu_init_controls(void);

typedef struct CardMenuChoiceList { short pad[15], field_1e, size, pad22; unsigned char *buffer; } CardMenuChoiceList;

#endif
