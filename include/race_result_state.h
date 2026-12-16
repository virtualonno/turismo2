#ifndef RACE_RESULT_STATE_H
#define RACE_RESULT_STATE_H

struct RaceResultState {
    short dual;
    short count_0x2;
    unsigned char _unk_0x04[4];
    int total[2];
    int best[2];
    int left[10];
    int right[10];
    short labels[10];
    short labels2[10];
    short shown_count;
    short delay;
    unsigned char _unk_0x94[1092];
    unsigned char *main;
    unsigned char *label[8];
    short count;
    unsigned char _unk_0x4fe[62];
    char rows[5][32];
    short count_0x5dc;
    short index;
    unsigned char _unk_0x5e0[168];
    int active;
    short timer;
};

typedef struct LicenseChoiceItemArgs { int listState; unsigned long *ot; int unused; short x, y, value; } LicenseChoiceItemArgs;

#endif
