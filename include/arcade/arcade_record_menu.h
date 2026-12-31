#ifndef ARCADE_RECORD_MENU_H
#define ARCADE_RECORD_MENU_H

#include "menu/menu_display.h"
#include "arcade/record_view_entry.h"

typedef union {
    TitleMenuItem menu;
    struct {
        unsigned char body[148];
        short choice;
    } slot;
} RecordViewItem;

struct RecordView {
    short pageIndex;
    unsigned int (*handler)();
    struct TextureState *data;
    short *context;
    short selectedPort;
    unsigned char timer_reserved[2];
    unsigned int buttonsPressed;
    unsigned int buttonsHeld;
    unsigned int buttonsRepeat;
    unsigned char keyChordActive;
    unsigned char key_chord_align[3];
    unsigned char *errorMessage;
    unsigned char *promptLine0;
    unsigned char *promptLine1;
    unsigned short font;
    TitleMenuStyle style;
    RecordViewItem items[5];
    TitleMenuLayout layout;
    unsigned char *saveBuffer;
    unsigned char saveStorage[0x8000];
};

struct RecordViewConfig {
    struct RecordView *view;
    struct TextureState *data;
    short *context;
    struct RecordViewEntry *first, *second, *third;
    unsigned short font;
};

typedef struct {
    int head;
    void (*draw)(int, unsigned long *);
    struct TextureState *texture_state;
    short *card_status_table;
    short gaugeLabelIndex;
    unsigned char timer_reserved[2];
    unsigned int buttons_pressed;
    unsigned int buttons_held;
    unsigned int buttons_repeat;
    unsigned char key_chord_active;
    unsigned char key_chord_align[3];
    unsigned char *error_message;
    char *line0;
    char *line1;
    short font;
    short delay_timer;
    unsigned char gauge[28];
    unsigned char items[5][152];
} ArcadeTitleScreen;

struct RecordView *arcade_record_menu_configure(struct RecordViewConfig *config);
void arcade_record_menu_init(void);
int arcade_record_menu_update(unsigned int *input);
void arcade_record_menu_draw(unsigned long *ot);

#endif
