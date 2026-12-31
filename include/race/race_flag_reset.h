#ifndef RACE_FLAG_RESET_H
#define RACE_FLAG_RESET_H

#include "arcade/arcade_entry.h"
#include "race_ui/race_key_text.h"
#include "render/color_rect.h"
#include "render/rounded_end_box.h"
#include "render/resident_render_api.h"

struct RaceChoiceInput {
    unsigned int raw;
    unsigned int buttons;
};

struct RaceChoicePad {
    short id;
    short type;
    unsigned char *mappings;
    unsigned char *previous_source;
    unsigned char hw[60];
    unsigned short raw_mask;
    unsigned short raw_axes[8];
    short vibration[4];
    unsigned char *table;
    struct RaceChoiceInput input;
};

struct RaceChoicePage {
    struct PsxViewLoopDoubleBufferFields view;
    int start_tick;
    ViewOtLayer primary_layer;
    short pause_id, pause_count;
    unsigned char *pause_extra;
    unsigned long *draw;
    unsigned char *pause_reserved;
    ViewOtLayer trailing_layers[3];
};


struct RaceSplitCamView;

extern unsigned char g_race_quit_flag;
extern char race_pause_resume_label[];
extern char race_pause_quit_label[];
extern Vec3 race_pause_font_style;

extern void drawSpacedTextCentered(KeyText *font, const char *s, int x, int y, int spacing);

extern unsigned long *gpu_alloc_draw_mode(unsigned long *ot, int mode);

struct RaceViewLoop;
void race_pause_menu_reset(struct RaceViewLoop *view);
int race_pause_menu_update(struct RaceSplitCamView *view, struct RaceChoicePad *pad);
void race_pause_menu_draw(struct RaceChoicePage *page);

#endif
