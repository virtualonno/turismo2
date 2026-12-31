#ifndef MENU_DIALOG_STATE_H
#define MENU_DIALOG_STATE_H

typedef struct MenuDialogState {
    unsigned short x, y;
    unsigned char text_slot_prefix[34];
    short partState;
    short part_duration;
    short part_length;
    unsigned short flags;
    short width;
    short height;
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
