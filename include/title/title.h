#ifndef TITLE_H
#define TITLE_H

#include "arcade/arcade_entry.h"

struct TitleTask {
    void (*on_enter)(int);
    int (*on_tick)(int);
    void (*on_draw)(void *);
    unsigned int banner_color;
    const char *title;
    int state;
    int param;
};

struct TitleEntryContext {
    struct PsxViewLoopDoubleBufferFields view;
    signed char cb_active;
    int (*cb)(void *, int, int);
    void *cb_arg;
    ViewOtLayer ot_layer[6];
    unsigned char players[2][100];
    unsigned char input[32];
    struct TitleTask *task;
    struct TitleTask *prev_page;
    struct TitleTask *page_stack[16];
    signed char page_sp;
    signed char trans_dir;
    short trans_timer;
    unsigned int last_frame_cnt;
    int update_cnt;
    int page_frames;
    unsigned char replay_ready;
};

#endif
