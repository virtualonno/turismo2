#ifndef CARD_MANAGER_H
#define CARD_MANAGER_H

typedef int (*CardHandler)(int status, int *arg0, int *arg1);

struct CardSlotState {
    CardHandler handler;
    int count;
    unsigned char _unk_0x08[4];
    unsigned char entries[15][32];
    int words[20];
    unsigned char block_state[15];
    unsigned char free_blocks[15];
    unsigned char free_block_count;
    unsigned char chan;
    unsigned char hold_port;
    unsigned char type;
    unsigned char formatted;
    unsigned char directory_loaded;
    unsigned char op_locked;
    unsigned char state;
    unsigned char status;
    unsigned char retry;
};

struct CardManagerState;

struct CardVsyncHook {
    void *prev;
    void *next;
    void (*callback)(struct CardManagerState *);
    unsigned int priority;
};

struct CardManagerState {
    unsigned char _unk_0x00[4];
    long events[9];
    struct CardVsyncHook hook;
    unsigned short busy_flag;
    unsigned char port;
    unsigned char _unk_0x3b[1];
    int arg0;
    int arg1;
    struct CardSlotState slots[2];
    unsigned int buf[32];
};

extern struct CardManagerState g_card_manager_state;

#endif
