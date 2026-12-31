#ifndef RACE_CONTEXT_H
#define RACE_CONTEXT_H

#include "car/race_car_data.h"

struct RaceContextPayload {
    int sim_header[3];
    int *course_length;
    int sim_state_words[2];
    unsigned char replay_flag;
    unsigned short countdown_total;
    unsigned short paused;
    unsigned short music;
    int checkpoints[32];
    unsigned char pad_buffers_tail[0x184 - 0xa0];
    struct RaceSimulationCarEntry cars[6];
    struct RaceSimulationCarEntry *sorted;
    /* opaque-witness: race fade sprite pool and replay frame staging buffer. */
    unsigned char fade_and_replay_pool[0x5d20 - 0x4508];
    short countdown_frames;
    short finish_frames;
    short finish_banner_frames;
    int doppler_reference_speed;
    unsigned char id;
    unsigned char car_count;
    unsigned char enabled;
    unsigned char sim_flags;
    /* opaque-witness: inflated sky mesh and horizon binary archive loaded at g_race_context + 0x5d34. */
    unsigned char sky_data_buffer[0xb530 - 0x5d30];
};

struct RaceContext {
    int header;
    struct RaceContextPayload payload;
};

#endif
