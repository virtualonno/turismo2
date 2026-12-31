#ifndef CARD_MANAGER_H
#define CARD_MANAGER_H

typedef int (*CardHandler)(int status, int *op_sector_arg, int *op_buffer_arg);

struct CardSlotState {
    CardHandler handler;
    int count;
    int slot_flags;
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
    struct CardVsyncHook *prev;
    struct CardVsyncHook *next;
    void (*callback)(struct CardManagerState *);
    unsigned int priority;
};

struct CardManagerState {
    int manager_flags;
    long events[9];
    struct CardVsyncHook hook;
    unsigned short busy_flag;
    unsigned char port;
    int op_sector_arg;
    int op_buffer_arg;
    struct CardSlotState slots[2];
    unsigned int buf[32];
};

extern struct CardManagerState g_card_manager_state;
long card_event_flag_handlers(void);
void card_vsync_entry(struct CardManagerState *) __asm__("card_manager_vsync_update");

#endif
