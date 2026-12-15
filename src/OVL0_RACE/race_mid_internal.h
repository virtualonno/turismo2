#ifndef RACE_MID_INTERNAL_H
#define RACE_MID_INTERNAL_H

#include "menu_draw.h"
#include "crt_string.h"
#include "gt2_config.h"
#include "gt2_text_layout.h"
#include "race_menu_text.h"
#include "car_update_time_step.h"
#include "gt2_timing.h"
#include "gt2_units.h"
#include "arcade_tt_option_handler.h"
#include "race_late_hooks.h"
#include "race_mid_hooks.h"

#define RACE_FPS GT2_REFRESH_HZ

typedef struct { long vx, vy, vz; } Vec3;
extern Vec3 g_race_font_large, g_race_font_body;

struct TailMenu {
    unsigned char pad_00[424];
    unsigned int inputState;
    unsigned char pad_1ac[28];
    short *currentPage;
};

struct RacePrizeState {
    unsigned char pad_00[1100];
    char nameField;
    unsigned char pad_44d[139];
    char *licenseTitle;
    unsigned char pad_4dc[972];
    char field_8a8;
};

typedef struct {
    unsigned char pad_0x0[16];
    unsigned int field_0x10;
    unsigned int field_0x14;
} RaceSplitTextContext;

struct RaceChoice { char *text; signed char result, action; };
struct RaceColorChoice { unsigned int color; char *text; signed char enabled, action; };

extern struct RacePrizeState *g_race_result_state;
extern struct TailMenu *g_race_tail_menu;
extern int g_race_double_byte_font;
extern int g_race_message_auxiliary_state;

extern int g_race_result_fade_base_color;
extern char *g_race_results_rank_labels[10];
extern int g_race_results_rank_colors[10];
extern int g_race_centered_panel_template[7];
extern RaceTextBox g_race_centered_label_style;
extern int g_race_value_panel_template[7];
extern RaceTextBox g_race_value_label_style;
extern int g_race_value_panel_fade_color;
extern struct RaceNotice g_race_notice;

extern unsigned char g_race_block_base;
extern int g_race_font_medium;
extern int g_race_hundredths_unit_text;
extern struct RaceRecord g_race_text_table;
extern void applyFontStyle(void *, void *);
extern void drawTextWithFixedWidthDigitsRightAligned(void *, const char *, int, int, int, int, int);
extern void drawNumericText(void *, const char *, int, int, int, int, int, int);
extern int measureNumericText(void *, const char *, int, int, int);
extern int format_lap_record_time(char *, unsigned int);
extern int measureSpacedText(void *, const char *, int);
extern void updateTextSlotTimer(void *);
extern void menu_advance_gauge_transition(void *);

void race_advance_strip_fade_timer(void *);
void race_draw_fading_strip(void *, unsigned long *, int, int);
void race_draw_value_panel(void *, unsigned int *, int, int, void *);
void race_draw_split_time_row(unsigned int, unsigned int, void *, int, int, int);
void race_animate_preview_view(unsigned int, int);

#endif
