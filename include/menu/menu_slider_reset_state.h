#ifndef MENU_SLIDER_RESET_STATE_H
#define MENU_SLIDER_RESET_STATE_H

typedef struct MenuSliderResetState {
    short x, y;
    short currentValue;
    short minimumValue;
    short maximumValue;
    unsigned int color;
    unsigned char *font;
    short height, spacing, style, changeSoundMode;
    short blinkTimer;
} MenuSliderResetState;

#endif
