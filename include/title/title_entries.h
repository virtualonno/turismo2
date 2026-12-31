#ifndef TITLE_ENTRIES_H
#define TITLE_ENTRIES_H

struct TitleChoiceMenu;

typedef struct {
    unsigned char pad_0x0[2];
    short slot;
    unsigned char pad_0x4[64];
    unsigned short rangeGaugeInverse;
    unsigned char pad_0x46[26];
    unsigned short firstPairGaugeInverse;
    unsigned char pad_0x62[26];
    unsigned short secondPairGaugeInverse;
} TitleEntryGroup;

void title_choice_menu_init(TitleEntryGroup *arg0, int arg1);
void title_choice_menu_reset(TitleEntryGroup *arg1);
void title_choice_menu_invert_gauges(char *p);
void title_choice_menu_close(unsigned int arg1);
int title_choice_menu_open(struct TitleChoiceMenu *menu);
int title_choice_menu_handle_input(struct TitleChoiceMenu *menu, unsigned int *inputState);

#endif
