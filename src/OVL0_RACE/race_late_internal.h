#ifndef RACE_LATE_INTERNAL_H
#define RACE_LATE_INTERNAL_H

#include "menu_draw.h"
#include "gt2_config.h"
#include "gt2_volume_ids.h"
#include "gt2_text_layout.h"
#include "race_menu_text.h"
#include "gt2_timing.h"
#include "gt2_units.h"
#include "race_prize_state.h"
#include "race_entries.h"
#include "race_tail_menu.h"
#include "sound_driver.h"
#include "input_stream.h"
#include <strings.h>
#include "race_late_hooks.h"
#include "race_mid_hooks.h"

unsigned int race_init_message_buffer(unsigned int arg1);
unsigned int race_init_message_buffer_with_next_page(unsigned int arg1, unsigned int arg2);

struct MapRect {
    short x, y, w, h;
};

struct Icon {
    unsigned int uv;
    union { unsigned int size; struct { short w, h; } dim; } extent;
    unsigned short page;
};

struct RaceLateHookContext {
    unsigned char pad_00[8];
    unsigned int field_08;
    unsigned char pad_0c[6];
    short field_12;
    unsigned char pad_14[148];
    unsigned int field_a8;
    unsigned char pad_ac[2];
    unsigned short field_ae;
};

struct RaceMessage {
    unsigned int state[3];
    void *fonts[3];
    int count;
};

typedef struct {
    unsigned char pad_0x0[10];
    unsigned short slide;
    unsigned char pad_0xc[2];
    unsigned short active;
    unsigned char pad_0x10[28];
    unsigned short panel_timer;
} RaceSettingsOpenState;

typedef struct {
    unsigned char pad_0x0[14];
    unsigned short active;
    unsigned char pad_10[4];
    unsigned short panel_start;
    unsigned char pad_16[2];
    unsigned short panel_duration;
    unsigned char pad_0x1a[18];
    unsigned short panel_timer;
} RaceSettingsCloseState;

typedef struct {
    char pad_00[28];
    short textLength;
    short length;
    short scale;
    char *text;
} LateNameField;

extern RaceNameInput g_race_name_input_layout[];
extern unsigned int initMenuChoiceList(unsigned int, void *);

typedef struct {
    char pad[20];
    short countdown;
    short mode;
} LatePageState;

/* C view of QuickMenu for pages which use its per-page state. */
typedef struct {
    char pad[124];
    signed char choice;
    char pad_7d[299];
    TailPadInput input;
    char pad_1b0[24];
    LatePageState *state;
    char pad_1cc[116];
    unsigned char flag_240;
} LateMenu;

extern unsigned char g_race_block_base;

/* Returns the race setup block within the shared race data area. */
static __inline__ unsigned char *get_race_setup_block(void)
{
    unsigned char *base = &g_race_block_base;
    return base + 0xbf7c;
}

/* Reads the current race mode from the race setup block. */
static __inline__ int get_race_mode(void)
{
    return get_race_setup_block()[10];
}

/* Returns the active QuickMenu through the view used by pages with per-page state. */
static inline LateMenu *late_menu(void)
{
    return (LateMenu *)quick_menu();
}

extern struct TailMenu *g_race_tail_menu;
extern struct RaceMessage g_race_message_context;
extern int g_race_double_byte_font;
extern int g_race_message_auxiliary_state;
extern const char g_race_number_dot_format[];
extern const char g_license_empty_prefix[];
extern int g_race_font_small;
extern int g_race_font_medium;
extern Vec3 g_race_font_body;
extern int g_race_record_next_page;
extern short g_race_settings_category_index, g_race_settings_row_index;
extern signed char g_race_settings_power_preview_enabled;
extern int g_race_settings_menu_active;
extern int g_race_settings_category_description;
extern int g_race_settings_selection_description;
extern unsigned short g_race_setup_category_index;
extern unsigned short g_race_setup_row_index;
extern unsigned short g_race_setup_slider_count;
extern int g_race_setup_menu_active;
extern int g_race_setup_category_description;
extern int g_race_setup_item_description;
extern int g_race_settings_menu_work_base;
extern char g_race_result_settings_visited;

extern void PlayMenuSound(int);
extern void play_menu_sfx(int index);
extern void call_cd_stream_stop(void);
extern void push_page__9QuickMenuP12BaseMenuPage(void *menu, void *page);
extern void openTextEntryKeyboard(void *);
extern int handleMenuChoiceListInput(void *, void *);
extern void closeTextEntryKeyboard(void *);
extern int initMenuList(void *, void *, int);
extern void resetEngineGraphAnimation(void *);
extern int getMenuListFadeLevel(void *);
extern void menu_draw_transition_gauge(void *, void *, int, int);
extern unsigned int menu_get_transition_level(short *p);
extern short g_race_results_third_panel_timing[], g_race_results_third_panel_timing_steps[];
extern RacePage g_race_champion_next_page[];
extern RacePage g_race_settings_menu_page;
extern char g_race_empty_record_text[];

int get_license_test_volume_index(unsigned int, unsigned int, ...);
int drawTransitionScreenDetail(void *, ...);
int startScreenTransitionMode0(void);
int drawScreenTransitionLabelsAndItems(void *);
int card_menu_update(void *);
int startScreenTransitionMode0Alternate(void);
int startScreenTransitionMode3(void);
int startScreenTransitionMode4WithBuffer(void *);
int card_menu_bind_transition_state(void *);
int initArcadeRingGeometry(void *, ...);
int disp_wait_vsync(int);
unsigned next_seeded_random(unsigned *);
int insert_ranked_record_if_better(void *, void *, int);
int texture_loader_rasterize_glyph_codes(void *, const void *);
void resetTextureGlyphCache(void *);
int apply_car_part_selection(void *, int, int);
int has_suspension_upgrade_entries(void *);
int has_turbo_upgrade_entries(void *);
int drawSpacedTextCentered(void *, const char *, int, int, int);
int drawTextWithFixedWidthDigits(void *, const char *, int, int, int, int, int);
void drawOpaqueGradientRect(void *, void *);
unsigned long *gpu_alloc_draw_mode(void *, int);
int gpu_alloc_flat_polyline5(void *, unsigned int);
int crt_sprintf_gtos_alias(char *, const char *, ...);

typedef struct RaceResultMenuItem { int listState; unsigned long *ot; int unused; short x, y, value; } RaceResultMenuItem;

typedef struct RaceResultMenuEntry { char *text; signed char result, mode; char tail[2]; } RaceResultMenuEntry;

typedef struct RaceResultEventConfig { char pad[10]; unsigned char type; char gap[1405]; unsigned flags; } RaceResultEventConfig;

typedef struct RaceResultMenuLabel { int pad[3]; unsigned short flags, unused; int field, color, rest[2]; char value, tail[7]; } RaceResultMenuLabel;

typedef struct RacePrizeTimBlock { unsigned size; short x, y, w, h; } RacePrizeTimBlock;

typedef struct RaceRankedRecordBox { unsigned color; short x, y, w, h; } RaceRankedRecordBox;

typedef struct RaceResultMenuItemArgs { int listState; unsigned long *ot; int unused; short x, y, value; } RaceResultMenuItemArgs;

typedef struct RaceResultMenuPageState { short pad[10], timer, offset, mode; } RaceResultMenuPageState;

typedef struct RacePostRacePrizeFlags { char pad[0x580]; signed char flag; } RacePostRacePrizeFlags;

typedef struct RaceRankedRecordRow { int id; int recordData[4]; } RaceRankedRecordRow;

typedef struct RaceRankedRecordTable { int count; struct RaceRankedRecordRow rows[8]; } RaceRankedRecordTable;

typedef struct RaceSetupSliderEventContext {
    struct RaceSetupSliderList *list;
    void *draw;
    TailPadInput *input;
    short x, y, alpha;
} RaceSetupSliderEventContext;

typedef struct RaceSetupSliderList {
    short pad[3], selected;
    short gap[6], duration;
    short reserved[7], frame, state;
    int extra;
    struct RaceSetupSliderPanel *panel;
} RaceSetupSliderList;

typedef struct RaceSettingsChoiceList { short pad0[3]; short selected; short pad1[5]; short base_y; short fade_max; short pad2[7]; short fade; short state; int pad3; char *extra; } RaceSettingsChoiceList;

typedef struct RaceResultMenuItemContext { int listState; unsigned long *ot; int unused; short x, y, value; } RaceResultMenuItemContext;

typedef struct RacePostRaceMenuEntry { char *text; signed char result, mode; char tail[2]; } RacePostRaceMenuEntry;

typedef struct RacePostRaceEventSettings { char pad[10]; unsigned char type; char gap[1405]; unsigned flags; } RacePostRaceEventSettings;

typedef struct RaceSettingsChoiceListState { short pad0[3]; short selected; short pad1[5]; short base_y; short fade_max; short pad2[7]; short fade; short state; int pad3; char *extra; } RaceSettingsChoiceListState;

typedef struct RaceSettingsMenuState { short x, y; signed char mode, cat_sel, item_sel; signed char pad_7; short cat_count, slide, blink1, active, blink2; short pad_12; short panel[14]; int colors[2]; char loader[10780]; struct { short id, idx; } keys[16]; } RaceSettingsMenuState;

typedef struct RaceResultMenuLink { char *text; signed char result; signed char mode; } RaceResultMenuLink;

typedef struct RaceResultEventSettings { char pad[10]; unsigned char type; char gap[1405]; unsigned flags; } RaceResultEventSettings;

typedef struct RaceResultRowLabel { int pad[3]; unsigned short flags, unused; int field, color, rest[2]; char value, tail[7]; } RaceResultRowLabel;

typedef struct RaceRankedRecordEntry { int id; int recordData[4]; } RaceRankedRecordEntry;

typedef struct RaceEventRankedRecordTable { int count; struct RaceRankedRecordEntry rows[8]; } RaceEventRankedRecordTable;

typedef struct RaceSettingsPreviewMenuState { short x, y; signed char mode, cat_sel, item_sel, pad_7; short cat_count, slide, blink1, active, blink2, pad_12; char panel[36]; char loader[10780]; struct { short id; short idx; } keys[16]; } RaceSettingsPreviewMenuState;

typedef struct RaceSetupCategoryDescriptor { char *title; unsigned char *desc; int listState; char icon, reserved[3]; struct { char **label; int value; } choices[1]; } RaceSetupCategoryDescriptor;

typedef struct RaceResultEventSetupView { char pad[10]; unsigned char type; char gap[1405]; unsigned flags; } RaceResultEventSetupView;

typedef struct RaceResultMenuTextSlot { int pad[3]; unsigned short flags, unused; int field, color, rest[2]; char value, tail[7]; } RaceResultMenuTextSlot;

typedef struct RaceRankedRecordRowBox { unsigned color; short x, y, w, h; } RaceRankedRecordRowBox;

typedef struct RaceRankedRecordDisplayRow { int id; int recordData[4]; } RaceRankedRecordDisplayRow;

typedef struct RaceRankedRecordDisplayTable { int count; struct RaceRankedRecordDisplayRow rows[8]; } RaceRankedRecordDisplayTable;

typedef struct LicenseRecordRowBox { unsigned color; short x, y, w, h; } LicenseRecordRowBox;

typedef struct LicenseRecordsInput { int held, buttons, pad, repeat; } LicenseRecordsInput;

typedef struct LicenseBriefingValueRow { short recordData[2], height, rest[9], offset, gap[1], text[24], end, extra; } LicenseBriefingValueRow;

typedef struct LicenseRankTimeEntry { int value; int rest[4]; } LicenseRankTimeEntry;

typedef struct LicenseTestRankTable { int header; LicenseRankTimeEntry entries[5]; char labels[5][12]; } LicenseTestRankTable;

#endif
