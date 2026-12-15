#ifndef CARD_MANAGER_H
#define CARD_MANAGER_H

typedef int (*CardHandler)(int status, int *arg0, int *arg1);

struct InputSlot {
    CardHandler handler;
    int count;
    int unk8;
    unsigned char entries[15][32];
    int words[20];
    unsigned char pad572[31];
    unsigned char chan;
    unsigned char unk604;
    unsigned char type;
    unsigned char unk606;
    unsigned char unk607;
    unsigned char unk608;
    unsigned char state;
    unsigned char status;
    unsigned char retry;
};

struct InputState;

struct CardVsyncHook {
    void *prev;
    void *next;
    void (*callback)(struct InputState *);
    unsigned int priority;
};

struct InputState {
    int unk0;
    long events[9];
    struct CardVsyncHook hook;
    unsigned short pad;
    unsigned char port;
    unsigned char pad59;
    int arg0;
    int arg1;
    struct InputSlot slots[2];
    unsigned int buf[32];
};

extern struct InputState g_card_manager_state;

#endif
