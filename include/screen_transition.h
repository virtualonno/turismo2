#ifndef SCREEN_TRANSITION_H
#define SCREEN_TRANSITION_H

typedef struct {
    unsigned char _unk_0x00[4];
    unsigned short duration;
    unsigned char pad_0x6[18];
    short timer;
    unsigned char pad_0x1a[2];
} ScreenCursor;

typedef struct {
    unsigned char data[148];
    short choice;
    unsigned char pad_0x96[2];
} ScreenSlot;

typedef struct {
    short x, y, step, height;
    int segments;
    int color_mode;
    int total;
    unsigned char _unk_0x14[32];
    short state;
} ScreenProgressMeter;

typedef struct {
    char metadata[82];
    short sector_count;
    int data_size;
    unsigned char _unk_0x58[4];
} ScreenReplayDirEntry;

typedef struct {
    unsigned char header[512];
    signed char entry_count;
    unsigned char sector_map[1927];
    ScreenReplayDirEntry entries[32];
    unsigned int checksum;
} ScreenReplayDirectory;

typedef struct {
    short mode;
    short index;
    unsigned int (*handler)();
    unsigned int textureState, cardSlotStatusTable;
    short cardSlotIndex;
    unsigned char replayMenuTimer[2];
    unsigned int buttonsPressed;
    unsigned int buttonsHeld;
    unsigned int buttonsRepeat;
    unsigned char replayKeyChordActive;
    unsigned char _unk_0x21[3];
    unsigned int singleMessage;
    unsigned int messageLine1;
    unsigned int messageLine2;
    short textStyle;
    short delayTimer;
    ScreenCursor cursor;
    ScreenSlot slots[11];
    unsigned char list[120];
    short list_choice;
    unsigned char choiceListBuffer[0x100];
    short sliderChoice;
    short replayListChoice;
    ScreenProgressMeter meter;
    unsigned char _unk_0x890[160];
    short selectedReplayIndex;
    short replayListDirty;
    unsigned char _unk_0x934[4];
    ScreenReplayDirectory replayDir;
    unsigned char _unk_0x1e44[128];
    unsigned char replayEntryMeta[92];
    unsigned short replayBlockMap[962];
    unsigned char work[0x8000];
    unsigned int replayDataSize;
    void *work_ptr;
} ScreenTransitionState;

extern ScreenTransitionState *g_screen_transition_state;


void apply_paired_screen_transition(void);
void apply_single_screen_transition(void);
#endif
