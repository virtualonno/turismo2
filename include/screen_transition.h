#ifndef SCREEN_TRANSITION_H
#define SCREEN_TRANSITION_H

typedef struct {
    short pad_0x0[2];
    unsigned short field_0x4;
    unsigned char pad_0x6[18];
    short field_0x18;
    unsigned char pad_0x1a[2];
} ScreenCursor;

typedef struct {
    unsigned char data[148];
    short choice;
    unsigned char pad_0x96[2];
} ScreenSlot;

typedef struct {
    short mode;
    short index;
    unsigned int (*handler)();
    unsigned int field_0x8, cardSlotStatusTable;
    short cardSlotIndex;
    unsigned char replayMenuTimer[2];
    unsigned int field_0x14;
    unsigned int field_0x18;
    unsigned int field_0x1c;
    unsigned char replayKeyChordActive;
    unsigned char pad_0x21[3];
    unsigned int singleMessage;
    unsigned int messageLine1;
    unsigned int messageLine2;
    short textStyle;
    unsigned char pad_0x32[2];
    ScreenCursor cursor;
    ScreenSlot slots[11];
    unsigned char list[120];
    short list_choice;
    unsigned char choiceListBuffer[0x100];
    short sliderChoice;
    short replayListChoice;
    unsigned char pad_0x856[0x1e4e];
    unsigned char work[0x8000];
    unsigned int replayDataSize;
    void *work_ptr;
} ScreenTransitionState;

extern ScreenTransitionState *g_screen_transition_state;


void apply_paired_screen_transition(void);
void apply_single_screen_transition(void);
#endif
