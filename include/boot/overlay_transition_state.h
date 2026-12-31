#ifndef OVERLAY_TRANSITION_STATE_H
#define OVERLAY_TRANSITION_STATE_H

struct OverlayTransitionState {
    char ready;
    char mode;
    char flag;
    char choice;
    unsigned char transition_flags;
    char action;
    unsigned char transition_work[8];
    short count;
    char cycle;
};

#endif
