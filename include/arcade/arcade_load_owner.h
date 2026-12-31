#ifndef ARCADE_LOAD_OWNER_H
#define ARCADE_LOAD_OWNER_H

#include "arcade/arcade_entry.h"

struct ArcadeLoadOwner {
    struct PsxViewLoopDoubleBufferFields view;
    signed char busy;
    int (*callback)(unsigned char *, int, int);
    unsigned char *callback_arg;
    ViewOtLayer layers[6];
    unsigned char pads[2][100];
    unsigned char input[32];
    char *text;
    struct ArcadeCountdown *countdown;
    int previous;
    int entries[16];
    char top;
    short timer;
    char reverse;
    unsigned int frame;
    int update_count;
    int page_frames;
    struct ArcadeLoader loader;
};

#endif
