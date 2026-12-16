#ifndef RACE_CONTEXT_H
#define RACE_CONTEXT_H

struct RaceContext {
    unsigned char _unk_0x00[16];
    int *course_length;
    unsigned char _unk_0x14[12];
    unsigned short paused;
    unsigned char _unk_0x22[2];
    int checkpoints[32];
    unsigned char _unk_0xa4[1816];
    short timer;
    unsigned char _unk_0x7be[21874];
    unsigned char id;
    unsigned char _unk_0x5d31[22531];
};

#endif
