#ifndef TITLE_H
#define TITLE_H

struct TitleTask {
    unsigned char _unk_0x00[20];
    int state;
    int param;
};

struct TitleEntryContext {
    unsigned char _unk_0x00[220];
    unsigned char players[2][100];
    unsigned char input[32];
    struct TitleTask *task;
    unsigned char _unk_0x1c8[84];
    unsigned char replay_ready;
};

#endif
