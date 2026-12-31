#ifndef PAD_AXES_H
#define PAD_AXES_H

#include "pad/pad_buttons.h"

typedef struct PadAxes {
    union {
        unsigned char pad_axis_state[12];
        struct {
            short port;
            unsigned char pad_button_context[10];
        } analog;
    } input;
    struct PadButtons buttons;
    unsigned short flags;
    short axis[4];
} PadAxes;

#endif
