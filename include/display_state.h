#ifndef DISPLAY_STATE_H
#define DISPLAY_STATE_H

struct VsyncHook;

struct VsyncList {
    struct VsyncHook *head;
};

struct DisplayState {
    int total;
    int count;
    struct VsyncList list;
    void (*callback)(void);
    unsigned mode;
    unsigned dma_count;
    unsigned time;
    unsigned ticks;
    unsigned field_frame;
    unsigned char transfer_active;
    unsigned char busy;
    unsigned char _unk_0x26[2];
};

struct CardOpState {
    void *slot;
    signed char command, chain[15];
    unsigned short *map;
    short step;
    unsigned short sector;
    unsigned char *data;
    unsigned int offset, size, count;
    unsigned char retries, phase, busy;
};

#ifdef __cplusplus
extern "C" {
#endif
extern struct DisplayState g_display_vsync_state;
extern struct CardOpState g_card_op_state;
#ifdef __cplusplus
}
#endif

typedef struct {
    unsigned short magic;
    unsigned char iconFlag;
    unsigned char blockCount;
} CardSaveHeader;

void card_init_save_header(CardSaveHeader *arg1);
void card_set_save_title(unsigned int buffer, unsigned int text);
unsigned int card_begin_file_creation(int port, void *name, unsigned int size);
int card_file_sector_to_physical(const signed char *state, int index);

#endif
