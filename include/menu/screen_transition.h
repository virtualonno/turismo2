#ifndef SCREEN_TRANSITION_H
#define SCREEN_TRANSITION_H

typedef struct {
    short width;
    short height;
    unsigned short duration;
    unsigned short flags;
    unsigned int colors[4];
    short timer;
    short cursor_flags;
} ScreenCursor;

typedef struct {
    unsigned char data[148];
    short choice;
    short slot_flags;
} ScreenSlot;

typedef struct ScreenProgressMeter {
    short x, y, step, height;
    int segments;
    int color_mode;
    int total;
    signed char bar[32];
    short state;
} ScreenProgressMeter;

typedef struct ScreenReplayDirEntry {
    char metadata[82];
    short sector_count;
    int data_size;
    unsigned int entry_flags;
} ScreenReplayDirEntry;

typedef struct {
    unsigned char header[512];
    signed char entry_count;
    unsigned char sector_map[1927];
    ScreenReplayDirEntry entries[32];
    unsigned int checksum;
} ScreenReplayDirectory;

typedef struct ScreenTransitionState {
    short mode;
    short index;
    unsigned int (*handler)();
    unsigned int textureState, cardSlotStatusTable;
    short cardSlotIndex;
    unsigned char replayMenuTimer[2];
    unsigned int buttonsPressed;
    unsigned int buttonsHeld;
    unsigned int buttonsRepeat;
    char replayKeyChordActive;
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
    unsigned char card_transfer_slots[160];
    short selectedReplayIndex;
    short replayListDirty;
    int replay_dir_flags;
    ScreenReplayDirectory replayDir;
    unsigned char replay_selection_scratch[128];
    unsigned char replayEntryMeta[92];
    unsigned short replayBlockMap[962];
    unsigned char work[0x8000];
    unsigned int replayDataSize;
    void *work_ptr;
} ScreenTransitionState;

extern ScreenTransitionState *g_screen_transition_state;

void apply_paired_screen_transition(void);
void apply_single_screen_transition(void);

void transition_cache_replay_menu_text(void);
void drawTransitionText(unsigned long *ot, const unsigned char *text, int x, int y, int center, unsigned long rgb);

#endif
