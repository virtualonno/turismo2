#ifndef RACE_PRIZE_STATE_H
#define RACE_PRIZE_STATE_H

struct RacePrizeState {
    short phase;
    signed char hold;
    signed char done;
    char rank_index_bytes[4];
    unsigned int number[2];
    int extra;
    int ready;
    unsigned int tally;
    short fade[2];
    char auxiliary_panel[80];
    char label[40];
    char heading_panel[80];
    char text_panel[80];
    char notice_menu[148];
    char prompt_dialog[60];
    int active;
    short timer;
    char panel[324] __attribute__((aligned(4)));
    char detail[356];
    short value;
};

extern struct RacePrizeState *g_race_result_state;

#endif
