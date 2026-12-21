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

typedef struct MenuDialogConfig {
    unsigned short x, y;
    char *text;
    int partColor, highlightColor, baseColor;
    unsigned char flags;
    signed char textSlotOverride;
    unsigned char textStyleOption;
    int textStyleParameter;
} MenuDialogConfig;

#endif
