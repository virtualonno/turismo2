#ifndef RACE_MID_HOOKS_H
#define RACE_MID_HOOKS_H

#include "race/race_game_state.h"
#include "render/resident_render_api.h"
#include "race_ui/race_key_text.h"

#define RACE_BSS __attribute__((section(".bss")))

struct RacePreviewCtx;
struct RacePreviewModel;
struct RacePreviewView;

typedef struct {
    unsigned short rank;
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
    unsigned int active_flags;
    struct DrawArea area;
    unsigned int positionX;
    unsigned int positionY;
    unsigned int positionZ;
    short rotationX;
    unsigned short rotationY;
    short rotationZ;
    unsigned int offsetX;
    unsigned int offsetY;
    unsigned int offsetZ;
    unsigned short screenOffsetX;
    unsigned short screenOffsetY;
    unsigned short screenWidth;
    unsigned short screenHeight;
    short clipLeft;
    short clipRight;
    short clipMaxY;
    short clipMinY;
    unsigned short clipNear;
    unsigned short clipFar;
    unsigned char ringEnabled;
    unsigned char ringMode;
    unsigned int tint;
} RacePreviewViewState;

extern int g_license_split_row_box_color;
extern int g_license_main_panel_template[7];

struct RaceCenteredLabelPanel;
struct RaceValuePanel;
struct RaceValuePanelInit;
struct RaceValuePanelConfig;
struct RaceNumberedTimeItem;
struct RaceNumberedTimeStyle;
void race_draw_model_preview(struct RacePreviewModel *model, struct RacePreviewCtx *ctx, char *unusedContext, struct RacePreviewView *view, int usePartRenderer);
void race_init_centered_label_panel(struct RaceCenteredLabelPanel *state, unsigned char *labelText, KeyText *unused_font);
void race_draw_centered_label_panel(struct RaceCenteredLabelPanel *state, unsigned long *ot, int x, int y, int text);
void race_init_value_panel(struct RaceValuePanelInit *p, struct RaceValuePanelConfig *src);
void race_update_value_panel(struct RaceValuePanel *state);
void race_draw_time_with_optional_number(struct RaceNumberedTimeItem *item, unsigned int drawLayer, RaceBitfieldKeyText *text, int rightX, int baselineY, struct RaceNumberedTimeStyle *style, int blendMode);
void race_advance_text_animation_timer(unsigned int arg1);
void race_draw_animated_time_or_speed(short *timer, int layer, unsigned int *ctx, int value, int x, int y, int mode, short *style, int alt, int center);
void race_init_split_time_row(RaceSplitTimeRow *dst, int type, unsigned int value, RaceSplitRowColors *src);
void race_init_preview_view(RacePreviewViewState *obj, int width, int height);
void race_draw_double_byte_text(unsigned int ot, unsigned char *text, int x, int y, int alpha, unsigned int color, int center);
struct RaceSessionConfig *race_configure_license_test_session(const char *name);
struct RaceLicenseTestInfo;
void race_load_license_test_info(struct RaceLicenseTestInfo *dest, unsigned int maker, int value);
void race_draw_license_test_number(unsigned long *draw, int x, int y, int type, int index, int fade, int arrows);
void race_draw_license_title_glyphs(unsigned int arg1, unsigned int arg2, unsigned int arg3, unsigned int arg4);
void race_draw_license_title_text(unsigned long *draw, int x, int y, int shade);
void race_draw_license_instruction_glyphs(unsigned long *draw, int left, int y, int shade);
void race_draw_license_instruction_text(unsigned long *draw, int x, int y, int shade);
struct RaceMenuListEvent;
struct RaceLicenseTargetInfo;
int race_license_choice_handler(int action, void *context, int index);
void race_draw_license_car_and_targets(unsigned int draw, struct RaceLicenseTargetInfo *testInfo, int x, int fade, int group, int index);
void race_draw_license_rank_strip(unsigned int draw, int x, int y, unsigned int step, int page, int selected);

#endif
