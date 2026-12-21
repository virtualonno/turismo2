#ifndef RACE_CONTEXT_H
#define RACE_CONTEXT_H

#include "race_car_data.h"

struct RaceContextPayload {
    unsigned char _unk_0x00[12];
    int *course_length;
    unsigned char _unk_0x10[8];
    unsigned char replay_flag;
    unsigned char _unk_0x19[1];
    unsigned short countdown_total;
    unsigned short paused;
    unsigned short music;
    int checkpoints[32];
    unsigned char _unk_0xa0[0x184 - 0xa0];
    struct RaceSimulationCarEntry cars[6];
    struct RaceSimulationCarEntry *sorted;
    unsigned char _unk_0x4508[0x5d20 - 0x4508];
    short countdown_frames;
    short finish_frames;
    short finish_banner_frames;
    unsigned char _unk_0x5d26[2];
    int doppler_reference_speed;
    unsigned char id;
    unsigned char car_count;
    unsigned char enabled;
    unsigned char _unk_0x5d2f[0xb530 - 0x5d2f];
};

struct RaceContext {
    int header;
    struct RaceContextPayload payload;
};

#endif
