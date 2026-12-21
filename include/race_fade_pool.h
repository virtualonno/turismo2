#ifndef RACE_FADE_POOL_H
#define RACE_FADE_POOL_H

typedef struct RaceFadeEntry {
    short kind;
    short next;
    short pos;
    short life;
    short position_xor;
    short decay;
    int world_x;
    int value;
    int world_z;
} RaceFadeEntry;

struct RaceFadePool {
    int value_step;
    int decay_rate[2];
    int pos_step;
    short phase;
    short active;
    short free;
    unsigned char _unk_0x16[2];
    RaceFadeEntry entries[1];
};

#ifdef __cplusplus
extern "C" {
#endif
RaceFadeEntry *race_fade_pool_alloc_entry(struct RaceFadePool *pool, int kind);
#ifdef __cplusplus
}
#endif

#endif
