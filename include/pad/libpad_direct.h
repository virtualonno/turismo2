#ifndef LIBPAD_DIRECT_H
#define LIBPAD_DIRECT_H

typedef struct PadDir PadInfo;

typedef struct PadComb {
    unsigned char len;
    unsigned char *data;
} PadComb;

struct PadDir {
    unsigned short *info;
    unsigned char (*act)[5];
    PadComb *modes;
    PadInfo *sub;
    PadInfo *self;
    void (*send)(PadInfo *);
    int (*recv)(PadInfo *);
    int command_word;
    unsigned char *align_data;
    unsigned char command_param[4];
    unsigned char *tx, *param, *output;
    unsigned char txlen, outlen, paramlen, cmd, prev;
    unsigned char mtapFlag, unused[2];
    unsigned char *rx;
    unsigned char *buffer;
    unsigned char len, pos, step, index, comb_remaining, state, retry, sio_status_flags;
    int failures;
    unsigned char flag, gap[6], enable[6], map[6], data[128];
    unsigned char mode_count, current_mode, mode_detail;
    unsigned short engine;
    unsigned char type, count, comb_count, query_substate;
    unsigned short size, previous;
};

extern PadInfo *(*_padFuncPort2Info)(int);
extern struct PadDir *_padInfoDir;

#endif
