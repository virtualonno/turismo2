#ifndef MENU_DIALOG_STATE_H
#define MENU_DIALOG_STATE_H

typedef struct MenuDialogState {
    char pad0[0x26];
    short partState;
    char pad28[4];
    unsigned short flags;
    char pad2e[4];
    short blinkTimer;
} MenuDialogState;

#endif
