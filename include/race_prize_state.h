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
    char row1[80];
    char label[40];
    char row2[80];
    char row3[80];
    char item1[148];
    char item2[60];
    int active;
    short timer;
    unsigned char _unk_0x20e[2];
    char panel[324];
    char detail[356];
    short value;
};

extern struct RacePrizeState *g_race_result_state;

#endif
