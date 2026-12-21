#ifndef ARCADE_RECORD_MENU_H
#define ARCADE_RECORD_MENU_H

#include "menu_display.h"
#include "record_view_entry.h"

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
    void *data;
    void *context;
    unsigned char _unk_0x10[24];
    void *promptLine0;
    void *promptLine1;
    unsigned short font;
    TitleMenuStyle style;
    RecordViewItem items[5];
    TitleMenuLayout layout;
    void *saveBuffer;
    unsigned char saveStorage[0x8000];
};

struct RecordViewConfig {
    struct RecordView *view;
    void *data;
    void *context;
    struct RecordViewEntry *first, *second, *third;
    unsigned short font;
};

typedef struct {
    int head;
    void (*draw)(int, unsigned long *);
    unsigned char _unk_0x08[8];
    short gaugeLabelIndex;
    unsigned char _unk_0x12[22];
    char *line0;
    char *line1;
    short font;
    unsigned char _unk_0x32[2];
    unsigned char gauge[28];
    unsigned char items[5][152];
} ArcadeTitleScreen;

void *arcade_record_menu_configure(struct RecordViewConfig *config);
void arcade_record_menu_init(void);
int arcade_record_menu_update(unsigned int *input);
void arcade_record_menu_draw(unsigned long *ot);

#endif
