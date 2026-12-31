#ifndef TITLE_FADE_H
#define TITLE_FADE_H

#include "title/title_vec.h"

struct TitleFade {
    short pos[2];
    short current_value, minimum_value, maximum_value, reserved;
    int color;
    TitleVec3 *font;
    short size, style, x, y, timer;
};

struct TitleLabelStyle {
    TitleVec3 *heading;
    short headingSize, headingStyle;
    TitleVec3 *body;
    short bodySize, bodyStyle;
    int color;
    short x, y;
};

typedef struct {
    unsigned int uv_clut;
    unsigned short w, h;
    unsigned short tpage;
} TitleSpriteDef;

struct TitleRowState;
struct TitleRowStyle;

struct TitleSetup;
unsigned int title_setup_menu_controls(struct TitleSetup *config);
void title_start_menu_controls(void);
unsigned int title_update_menu_controls(unsigned int *input);
void title_draw_menu_controls(unsigned long *p);
void title_init_row_from_style(struct TitleRowState *row, struct TitleRowStyle *style);
void title_advance_row_animation(struct TitleRowState *row);
void title_draw_animated_row(struct TitleRowState *row, unsigned long *draw, int arg);

void title_load_refresh_prompt_glyphs(void);
#endif
