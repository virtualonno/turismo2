#ifndef OVERLAY_TRANSITION_STATE_H
#define OVERLAY_TRANSITION_STATE_H

struct OverlayTransitionState {
    char ready;
    char mode;
    char flag;
    char choice;
    unsigned char _unk_0x04[1];
    char action;
    unsigned char _unk_0x06[8];
    short count;
    char cycle;
};

#endif
