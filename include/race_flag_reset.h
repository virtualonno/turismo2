#ifndef RACE_FLAG_RESET_H
#define RACE_FLAG_RESET_H

#include "race_key_text.h"

struct RaceChoiceInput {
    unsigned int raw;
    unsigned int buttons;
};

struct RaceChoicePad {
    unsigned char _unk_0x00[104];
    struct RaceChoiceInput input;
};

struct RaceChoicePage {
    unsigned char _unk_0x00[140];
    unsigned long *draw;
};

struct RaceChoiceRect {
    unsigned int color;
    short x, y, w, h;
};

struct RaceSplitCamView;

extern unsigned char g_race_quit_flag;
extern char race_pause_resume_label[];
extern char race_pause_quit_label[];
extern Vec3 race_pause_font_style;

extern void drawSpacedTextCentered(KeyText *font, const char *s, int x, int y, int spacing);
extern void DrawRoundedEndBox(unsigned long *ot, struct RaceChoiceRect *rect, int radius);
extern unsigned long *gpu_alloc_draw_mode(unsigned long *ot, int mode);

void race_pause_menu_reset(void);
int race_pause_menu_update(struct RaceSplitCamView *view, struct RaceChoicePad *pad);
void race_pause_menu_draw(struct RaceChoicePage *page);

#endif
