#ifndef RACE_FADE_POOL_H
#define RACE_FADE_POOL_H

#include "render/sprite_entry.h"

struct RaceFadePool {
    int value_step;
    int decay_rate[2];
    int pos_step;
    short phase;
    short active;
    short free;
    SpriteEntry entries[1] __attribute__((aligned(4)));
};

#ifdef __cplusplus
extern "C" {
#endif
SpriteEntry *race_fade_pool_alloc_entry(struct RaceFadePool *pool, int kind);
#ifdef __cplusplus
}
#endif

#endif
