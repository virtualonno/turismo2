#ifndef MENU_SLIDER_RESET_STATE_H
#define MENU_SLIDER_RESET_STATE_H

typedef struct MenuSliderResetState {
    char pad0[4];
    short currentValue;
    short minimumValue;
    char pad8[0x14];
    short blinkTimer;
} MenuSliderResetState;

#endif
