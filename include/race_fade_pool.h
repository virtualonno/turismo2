#ifndef RACE_FADE_POOL_H
#define RACE_FADE_POOL_H

typedef struct RaceFadeEntry {
    short kind;
    short next;
    short pos;
    short life;
    short position_xor;
    short decay;
    short pad_0c[2];
    int value;
    int pad_14;
} RaceFadeEntry;

struct RaceFadePool {
    int value_step;
    int decay_rate[2];
    int pos_step;
    short phase;
    short active;
    short free;
    short pad_16;
    RaceFadeEntry entries[1];
};

#endif
