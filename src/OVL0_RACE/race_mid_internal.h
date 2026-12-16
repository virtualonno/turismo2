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
    unsigned char fontAndDrawState[16];
    unsigned int drawLayer;
    unsigned int textColor;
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
extern struct RaceRecord g_selected_race_text_record;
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

typedef struct RaceResultStripState { unsigned int targetColor; short width; short fadeFrames; } RaceResultStripState;

typedef struct RaceResultGauge { short width, height; short style; short pad_06; unsigned int colors[4]; short transitionFrame; short pad_1a; } RaceResultGauge;

typedef struct RaceCenteredLabelPanel { RaceResultGauge gauge; unsigned int labelSlot[10]; } RaceCenteredLabelPanel;

typedef struct RaceResultValuePanel { RaceResultGauge gauge; unsigned int labelSlot[10]; int value; unsigned int tint; short frame; unsigned short flags; } RaceResultValuePanel;

typedef struct RaceResultValueConfig { unsigned int gaugeColors[2]; char *labelText; int labelValue; int value; unsigned int tint; unsigned short flags; short pad_1a; short width, style; } RaceResultValueConfig;

typedef struct RaceNumberedTime { int lapTime; short number; } RaceNumberedTime;

typedef struct RaceNumberedTimeStyle { unsigned int timeColor, numberColor; short digitWidth, separatorWidth; short numberOffset, digitSpacing; void *font; } RaceNumberedTimeStyle;

typedef struct RaceLicenseChoiceItem { int listState; unsigned long *ot; int unused; short x, y, value; } RaceLicenseChoiceItem;

typedef struct RaceValuePanelConfig { unsigned int gaugeColor0, gaugeColor1; char *labelText; unsigned int labelColor; int value; unsigned int tint; unsigned short flags; unsigned char pad_1a[2]; short width, style; } RaceValuePanelConfig;

typedef struct RaceSplitTextDrawFlags { unsigned int low:21, mode:2, high:9; } RaceSplitTextDrawFlags;

typedef struct RaceOptionalNumberTimeItem { int name; short value; } RaceOptionalNumberTimeItem;

typedef struct RaceValueGaugePanel { short width, height, style, field_6; int x, y; int secondaryGaugeColors[2]; short transitionFrame, field_1a; } RaceValueGaugePanel;

typedef struct RaceValueLabelStyleView { short field_0, style; } RaceValueLabelStyleView;

typedef struct LicenseResultMode { int pad, mode; } LicenseResultMode;

typedef struct RaceLicenseCarInfoEntry { char name[64]; short power, type; } RaceLicenseCarInfoEntry;

typedef struct RaceLicenseChoiceArgs { int listState; unsigned long *ot; int unused; short x, y, value; } RaceLicenseChoiceArgs;

typedef struct RaceLicenseRankBorderPolyline { unsigned int color; short x0, y0, x1, y1, x2, y2, x3, y3, x4, y4; } RaceLicenseRankBorderPolyline;

typedef struct RaceLicenseInstructionRecord { unsigned short main; short count; unsigned short lines[8]; } RaceLicenseInstructionRecord;

typedef struct RaceLicenseRankSlot { char attempts, icon; char data[162]; } RaceLicenseRankSlot;

typedef struct RaceLicenseRankSprite { unsigned int xy, uv, size; } RaceLicenseRankSprite;

typedef struct RaceLicenseTestInfo { short type; int values[3]; char name[32]; char label[32]; } RaceLicenseTestInfo;

typedef struct LicenseCarDisplayEntry { char name[64]; short power, type; } LicenseCarDisplayEntry;

typedef struct LicenseInstructionOffsetRecord { unsigned short main; short count; unsigned short lines[8]; } LicenseInstructionOffsetRecord;

typedef struct LicenseChoiceDrawArgs { int listState; unsigned long *ot; int unused; short x, y, value; } LicenseChoiceDrawArgs;

typedef struct LicenseResultModeView { int pad, mode; } LicenseResultModeView;

typedef struct RaceNumberedTimeItem { int name; short value; } RaceNumberedTimeItem;

typedef struct RaceTextBlendFlags { unsigned int low:21, mode:2, high:9; } RaceTextBlendFlags;

typedef struct LicenseTestTextOffsets { unsigned short main; short count; unsigned short lines[8]; } LicenseTestTextOffsets;

typedef struct LicenseInstructionLinesView { char pad[1244]; char *label[8]; short count; } LicenseInstructionLinesView;

typedef struct LicenseChoiceItemView { int listState; unsigned long *ot; int unused; short x, y, value; } LicenseChoiceItemView;

typedef struct LicenseResultEligibilityView { int pad, mode; } LicenseResultEligibilityView;

typedef struct LicenseRankSlotView { char attempts, icon; char data[162]; } LicenseRankSlotView;

typedef struct LicenseRankSpritePayload { unsigned int xy, uv, size; } LicenseRankSpritePayload;

typedef struct RacePreviewScreenTransform { int words[26]; } RacePreviewScreenTransform;

typedef struct RaceValueGauge { short width, height, style, field_6; int x, y; int secondaryGaugeColors[2]; short transitionFrame, field_1a; } RaceValueGauge;

typedef struct RaceTimeNumberItem { int name; short value; } RaceTimeNumberItem;

typedef struct RaceTimeNumberStyle { int label; int number; short x, y, width, height; void *font; } RaceTimeNumberStyle;

typedef struct RaceTextBlendBits { unsigned int low:21, mode:2, high:9; } RaceTextBlendBits;

#endif
