#ifndef RACE_MID_HOOKS_H
#define RACE_MID_HOOKS_H

#include "race_game_state.h"

#define RACE_BSS __attribute__((section(".bss")))

struct RacePreviewCtx;
struct RacePreviewModel;
struct RacePreviewView;

typedef struct {
    unsigned short rank;
    unsigned char pad_0x2[2];
    unsigned int entry;
    unsigned int colors;
    unsigned int colorSlot1;
    unsigned int colorSlot2;
    unsigned int colorSlot3;
    unsigned int colorSlot4;
    unsigned int colorSlot5;
} RaceSplitTimeRow;

typedef struct {
    unsigned int colorSlot0;
    unsigned int colorSlot1;
    unsigned int colorSlot2;
    unsigned int colorSlot3;
    unsigned int colorSlot4;
    unsigned int colorSlot5;
} RaceSplitRowColors;

typedef struct {
    unsigned int field_0x0;
    unsigned char pad_0x4[156];
    unsigned int positionX;
    unsigned int positionY;
    unsigned int positionZ;
    unsigned short rotationX;
    unsigned short rotationY;
    unsigned short rotationZ;
    unsigned char pad_0xb2[2];
    unsigned int field_0xb4;
    unsigned int field_0xb8;
    unsigned int field_0xbc;
    unsigned short field_0xc0;
    unsigned short field_0xc2;
    unsigned short screenWidth;
    unsigned short screenHeight;
    unsigned short clipLeft;
    unsigned short clipRight;
    unsigned short clipMaxY;
    unsigned short clipMinY;
    unsigned short clipNear;
    unsigned short clipFar;
    unsigned char ringEnabled;
    unsigned char ringMode;
    unsigned char pad_0xd6[2];
    unsigned int tint;
} RacePreviewViewState;

extern int g_license_split_row_box_color;
extern int g_license_main_panel_template[7];

int race_draw_model_preview(struct RacePreviewModel *model, struct RacePreviewCtx *ctx, void *arg3, struct RacePreviewView *view, int arg5);
void race_init_centered_label_panel(void *state, int arg);
void race_draw_centered_label_panel(void *state, unsigned long *ot, int x, int y, int text);
void race_init_value_panel(void *state, void *config);
void race_update_value_panel(void *state);
void race_draw_time_with_optional_number(void *arg1, unsigned int arg2, void *arg3, int arg4, int arg5, void *arg6, int arg7);
void race_advance_text_animation_timer(unsigned int arg1);
void race_draw_animated_time_or_speed(short *timer, int layer, unsigned int *ctx, int value, int x, int y, int mode, short *style, int alt, int center);
void race_init_split_time_row(RaceSplitTimeRow *dst, int type, unsigned int value, RaceSplitRowColors *src);
void race_init_preview_view(RacePreviewViewState *obj, int width, int height);
void race_draw_double_byte_text(unsigned int ot, unsigned char *text, int x, int y, int alpha, unsigned int color, int center);
struct RaceSessionConfig *race_configure_license_test_session(const char *name);
void race_load_license_test_info(void *dest, unsigned int maker, int value);
void race_draw_license_test_number(unsigned long *draw, int x, int y, int type, int index, int fade, int arrows);
void race_draw_license_title_glyphs(unsigned int arg1, unsigned int arg2, unsigned int arg3, unsigned int arg4);
void race_draw_license_title_text(void *draw, int x, int y, int shade);
void race_draw_license_instruction_glyphs(void *draw, int left, int y, int shade);
void race_draw_license_instruction_text(void *draw, int x, int y, int shade);
struct RaceLicenseChoiceArgs;
int race_license_choice_handler(int action, struct RaceLicenseChoiceArgs *itemArgs, int index);
unsigned int race_draw_license_car_and_targets(unsigned int draw, void *data, int x, int fade, int group, int index);
void race_draw_license_rank_strip(unsigned int draw, int x, int y, unsigned int step, int page, int selected);

#endif
