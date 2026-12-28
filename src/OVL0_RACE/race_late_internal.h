#ifndef RACE_LATE_INTERNAL_H
#define RACE_LATE_INTERNAL_H

#include "volume_directory.h"
#include "menu_draw.h"
#include "gt2_config.h"
#include "gt2_volume_ids.h"
#include "gt2_text_layout.h"
#include "race_menu_text.h"
#include "gt2_timing.h"
#include "gt2_units.h"
#include "race_block.h"
#include "race_car_data.h"
#include "race_prize_state.h"
#include "race_entries.h"
#include "race_tail_menu.h"
#include "engine_curve.h"
#include "arcade_tt_option_types.h"
#include "sound_driver.h"
#include "input_stream.h"
#include <strings.h>
#include "race_late_hooks.h"
#include "race_mid_hooks.h"
#include "race_settings_and_setup_menus.h"

struct MapRect {
    short x, y, w, h;
};

struct Icon {
    unsigned int uv;
    union { unsigned int size; struct { short w, h; } dim; } extent;
    unsigned short page;
};

struct RaceLateHookContext {
    unsigned char _unk_0x00[8];
    unsigned int draw;
};

struct RaceMessage {
    unsigned int state[3];
    void *fonts[3];
    int count;
};

typedef struct {
    unsigned char _unk_0x00[28];
    short textLength;
    short length;
    short scale;
    char *text;
} LateNameField;

extern RaceNameInput g_race_name_input_layout[];
extern unsigned int initMenuChoiceList(unsigned int, void *);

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

/* Returns the active QuickMenu through the canonical TailMenu view. */
static inline TailMenu *late_menu(void)
{
    return quick_menu();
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
extern void call_cd_stream_play_track(int track);
extern void push_page__9QuickMenuP12BaseMenuPage(TailMenu *menu, RacePage *page);
extern void openTextEntryKeyboard(void *);
extern int handleMenuChoiceListInput(void *, void *);
extern void closeTextEntryKeyboard(void *);
extern int initMenuList(void *, void *, int);
extern void resetEngineGraphAnimation(void *);
extern int getMenuListFadeLevel(void *);
extern void menu_draw_transition_gauge(short *, unsigned long *, int, int);
extern unsigned int menu_get_transition_level(short *p);
extern void menu_advance_transition_timer(void *);
extern void menu_clamp_selection(void *, int, int);
extern void update_progress_flags_and_count(unsigned char *, int, int);
extern int race_get_logged_lap_time(void *, int);
extern void initMenuDialog(void *, void *);
extern void openMenuDialog(void *);
extern void startMenuDialogClose(void *);
extern int updateMenuDialog(void *, TailPadInput *);
extern void slot_button_draw(void *, unsigned long *, void *);
extern void race_draw_value_panel(void *, unsigned int *, int, int, void *);
extern void draw_ui_list(void *, unsigned long *);
extern void ot_layer_set_clip(void *, void *);
extern void set_name_slot_text(void *, unsigned int, char *);
extern char g_race_vs_winner_messages[];
extern char g_race_detailed_results_shared_panel_text[];
extern char g_race_compact_results_unranked_text[];
extern char g_race_compact_results_second_panel_text[];
extern char *g_race_results_rank_labels[];
extern int g_race_results_rank_colors[];
extern short g_race_results_shared_panel_timing[];
extern short g_race_results_second_panel_timing[];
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

struct RaceLapListAnimation {
    unsigned char _unk_0x00[28];
    short delay;
    unsigned char _unk_0x1e[8];
    short phase;
};

struct RaceResultsLapListState {
    short dual;
    unsigned char _unk_0x02[22];
    int left[10], right[10];
    short labels[20], count, delay;
    unsigned char _unk_0x94[1056];
    struct RaceResultsPanel panel;
};

struct RaceResultsLapListItem {
    struct RaceLapListAnimation *anim;
    int *ot;
    int listState;
    short x, y, brightness;
};

struct RaceResultsKeyText {
    int data[7];
    char flag;
};

struct RaceResultsLapEntry {
    int value;
    short label;
};

struct RaceResultsPrizeIcon {
    short kind;
    short count;
    unsigned int value;
    unsigned char flag, mode;
};

struct RaceResultsRecordCandidate {
    int car_id;
    int amount;
    char name[16];
};

struct RaceResultsLoggedLap {
    int time;
    unsigned char _unk_0x04[16];
};

struct RaceResultsPlayerLog {
    short rank;
    short total_laps;
    short lap_count;
    unsigned char _unk_0x06[2];
    struct RaceResultsLoggedLap laps[10];
    int best_lap;
    unsigned char _unk_0xd4[12];
    unsigned short peak_speed;
    unsigned char _unk_0xe2[22];
    int total_time;
};

struct RaceResultsTimingLabel {
    short height, offset;
};

struct RaceDetailedResultsState {
    short dual;
    short count;
    unsigned char _unk_0x04[4];
    int total[2];
    int best[2];
    int left[10];
    int right[10];
    short labels[10];
    short labels2[10];
    short limit;
    short delay;
    unsigned char icon_state[324];
    RacePreviewViewState view;
    RaceCenteredLabelPanel top;
    RaceValuePanel first;
    char label[20];
    int label_color;
    unsigned char _unk_0x35c[16];
    RaceTransitionGauge left_panel;
    RaceValuePanel second;
    RaceTransitionGauge right_panel;
    RaceValuePanel third;
    RaceTransitionGauge middle_panel;
    RaceValuePanel fourth;
    RaceCenteredLabelPanel bottom;
    char choice[148];
    char confirm[60];
};

struct RaceResultsValueRowConfig {
    unsigned char _unk_0x00[8];
    char *text;
};

typedef struct RacePostRaceIcon {
    short kind, count;
    void *value;
    unsigned char flag, mode;
} RacePostRaceIcon;

typedef struct RacePostRaceSlotMenu {
    short x, y;
    unsigned char _unk_0x04[121];
    char selection;
    unsigned char _unk_0x7e[22];
} RacePostRaceSlotMenu;

typedef struct RacePostRaceMenuState {
    ArcadeTimeTrialChoiceLabel labels[8];
    RaceTransitionGauge panels[8];
    RacePostRaceIcon icon;
    unsigned char ring_geometry[312];
    RacePreviewViewState preview_view;
    RaceCenteredLabelPanel header;
    RacePostRaceSlotMenu replay_slot_menu;
    RacePostRaceSlotMenu exit_slot_menu;
    char round_title[64];
    unsigned char work[4];
} RacePostRaceMenuState;

typedef struct RaceResultMenuEntry {
    char *text;
    signed char result;
    signed char action;
} RaceResultMenuEntry;

typedef struct RaceResultMenuOptionCopy {
    int a, b;
} RaceResultMenuOptionCopy;

typedef struct RaceResultEventSetup {
    unsigned char _unk_0x00[10];
    unsigned char type;
    unsigned char license_group;
    unsigned char license_test;
    unsigned char _unk_0x0d[1391];
    short record_selector;
    unsigned char _unk_0x57e[2];
    signed char flag_580;
    unsigned char _unk_0x581[7];
    unsigned int flags;
} RaceResultEventSetup;

typedef struct RaceRankedRecordBox {
    unsigned color;
    short x, y, w, h;
} RaceRankedRecordBox;

typedef struct RaceRankedRecordRow {
    int id;
    int recordData[4];
} RaceRankedRecordRow;

typedef struct RaceRankedRecordTable {
    int count;
    RaceRankedRecordRow rows[8];
} RaceRankedRecordTable;

typedef struct RacePrizeEntry {
    unsigned char data[164];
} RacePrizeEntry;

typedef struct RacePrizeSchedule {
    int overallPrizeCredits;
    int ids[6];
    signed char count;
    unsigned char _unk_0x1d[3];
    RacePrizeEntry entries[4];
} RacePrizeSchedule;

typedef struct RacePrizeTimBlock {
    unsigned size;
    short x, y, w, h;
} RacePrizeTimBlock;

typedef struct RaceChoiceEntry {
    char *text;
    signed char result, action;
} RaceChoiceEntry;

typedef struct LicenseTestBriefingState {
    unsigned char _unk_0x00[236];
    short notice_x, notice_y;
    unsigned char _unk_0xf0[808];
    RaceValuePanel row[2];
    short item;
    unsigned char _unk_0x4ba[2];
    RaceTransitionGauge panel;
    unsigned char _unk_0x4d8[40];
    RaceTransitionGauge panel2;
    short timer;
} LicenseTestBriefingState;

typedef struct LicenseRecordsPageState {
    unsigned char _unk_0x00[1208];
    short value;
    unsigned char _unk_0x4ba[102];
    RaceTransitionGauge panel;
    unsigned char _unk_0x53c[162];
    short index;
    unsigned char _unk_0x5e0[164];
    short fade;
} LicenseRecordsPageState;

typedef struct LicenseRecordsInput {
    int held, buttons;
    unsigned char _unk_0x08[4];
    int repeat;
} LicenseRecordsInput;

typedef struct LicenseRankTimeEntry {
    int value;
    unsigned char _unk_0x04[16];
} LicenseRankTimeEntry;

typedef struct LicenseTestRankRecord {
    int header;
    LicenseRankTimeEntry entries[5];
    char labels[5][12];
} LicenseTestRankRecord;

typedef struct RaceSettingsPartChoice {
    char *label;
    unsigned char *desc;
    short flag;
} RaceSettingsPartChoice;

typedef struct RaceSettingsRow {
    char *label;
    int recordData;
    RaceSettingsPartChoice *choices;
    short id;
    signed char icon;
    unsigned char flags;
} RaceSettingsRow;

typedef struct RaceSettingsPage {
    char *title;
    unsigned char *desc;
    unsigned int color;
    signed char icon;
    unsigned char _unk_0x0d[3];
    RaceSettingsRow rows[8];
} RaceSettingsPage;

typedef struct RaceSettingsStatMaxima {
    int max_rpm;
    int max_power_ps;
    int max_torque;
} RaceSettingsStatMaxima;

typedef struct RaceSettingsListHeader {
    short count, a, b, sel;
} RaceSettingsListHeader;

typedef struct RaceSettingsPreviewSpecs {
    unsigned char _unk_0x00[12];
    unsigned short a, b, c, d;
} RaceSettingsPreviewSpecs;

typedef struct RaceSetupGradientBox {
    short x, y, w, h;
    unsigned dark, light;
} RaceSetupGradientBox;

typedef struct RaceSetupValueRange {
    short value, min, max, extra;
} RaceSetupValueRange;

typedef struct RaceSetupSlider {
    char *name;
    char *unit;
    signed char format;
    unsigned char _unk_0x09[1];
    union {
        RaceSetupValueRange bounds;
        short vals[4];
    } range;
    short state;
    short timer;
} RaceSetupSlider;

typedef struct RaceSetupRatioTable {
    unsigned char _unk_0x00[60];
    unsigned short values[9];
} RaceSetupRatioTable;

typedef struct RaceSetupMenuState {
    short x, y;
    signed char mode;
    signed char cat_sel;
    signed char item_sel;
    unsigned char _unk_0x07[1];
    short cat_count;
    short active;
    short slide;
    short blink1;
    short blink2;
    RaceSetupValueRange ranges[16];
    signed char avail[16];
    unsigned char _unk_0xa2[2];
    RaceSetupSlider sliders[16];
    short panel[14];
    int colors[2];
} RaceSetupMenuState;

typedef struct RaceSettingsMenuState {
    short x, y;
    signed char mode, cat_sel, item_sel;
    unsigned char _unk_0x07[1];
    short cat_count, slide, blink1, active, blink2;
    unsigned char _unk_0x12[2];
    short panel[14];
    int colors[2];
    char loader[10780];
    struct { short id, idx; } keys[16];
} RaceSettingsMenuState;

typedef struct RaceCarPartsTable {
    short data[224];
} RaceCarPartsTable;

typedef struct RaceCarSettingsInput {
    int data[50];
    RaceCarPartsTable parts;
} RaceCarSettingsInput;

typedef struct RaceCarPerformanceSummary {
    unsigned short a, b, c;
    unsigned char d;
} RaceCarPerformanceSummary;

typedef struct RaceCarSettingsRecord {
    int data[33];
} RaceCarSettingsRecord;

typedef struct RaceCarSettingsWork {
    RaceCarSettingsRecord record;
    unsigned char _unk_0x84[5988];
} RaceCarSettingsWork;

typedef struct RaceCarListEntry {
    unsigned char _unk_0x00[8];
    RaceCarSettingsRecord record;
    unsigned char _unk_0x8c[8];
    unsigned short a, c, b;
    unsigned char _unk_0x9a[10];
} RaceCarListEntry;

typedef struct RaceCarEntryList {
    int count;
    RaceCarListEntry entries[100];
} RaceCarEntryList;

typedef struct RaceSettingsPreviewKeyBytes {
    char bytes[4];
} RaceSettingsPreviewKeyBytes;

typedef struct RaceSettingsPreviewEntry {
    union {
        RaceSettingsPreviewKeyBytes key;
        struct { short id, variant; } part;
    } header;
    char data[654];
    unsigned short power;
    char curves[416];
} RaceSettingsPreviewEntry;

typedef struct RaceSettingsPreviewLoader {
    unsigned value;
    RaceSettingsPreviewEntry *entries;
    unsigned char index, count, flags[1];
} RaceSettingsPreviewLoader;

struct BaseMenuPage;

extern short g_race_settings_bar_layout[], g_race_setup_bar_layout[];
extern struct Icon g_race_menu_icons[9];
extern int g_race_setup_color_slate_blue, g_race_setup_color_navy, g_race_setup_color_gray_94;
extern char g_race_setup_gear_slider_left_label[], g_race_setup_slider_endpoint_labels[];
extern unsigned int g_race_settings_color_black, g_race_settings_banner_color_black, g_race_settings_color_light_gray, g_race_settings_color_dark_gray;
extern unsigned int g_race_settings_color_dark_red, g_race_settings_color_brown, g_race_settings_color_gray, g_race_settings_color_dark_teal_a, g_race_settings_color_dark_teal_b;
extern char g_race_settings_spec_formats[];
extern char g_race_settings_left_arrow_text[];
extern char g_race_settings_power_limit_format[];
extern unsigned int g_race_setup_banner_color_brown;
extern char g_race_final_drive_label[], g_race_setup_front_label[];
extern int g_race_setup_color_gray_96, g_race_setup_color_gray_128;
extern char g_race_setup_right_arrow_text[];

extern void menu_draw_fading_horizontal_arrow(void *, void *, int, int, int, int, int);
extern void *ot_alloc_sprite(void *, unsigned int);
extern int get_car_part_group_value(void *parts, int kind, int index);
extern void drawTextWithFixedWidthDigitsRightAligned(void *, char *, int, int, int, int, int);
extern void drawEngineGraphCurve(void *graph, unsigned int draw, void *curve, int series, int level);
extern void drawEngineGraphAxes(void *graph, unsigned int draw);
extern unsigned int GetCarPartOwnershipStatus(void *, int);
extern void startEngineGraphAnimation(void *);
extern void startEngineGraphFadeOut(void *);
extern void advanceEngineGraphAnimation(void *);
extern int get_car_setting_values_and_bounds(void *, unsigned int, void *);
extern int is_suspension_last_byte_zero(void *);
extern unsigned int has_fully_adjustable_suspension(unsigned int parts);
extern unsigned int has_brake_balance_controller(unsigned int parts);
extern unsigned int has_fully_adjustable_transmission(unsigned int parts);
extern unsigned int get_installed_gear_count(void *);
extern int has_adjustable_differential_settings(void *);
extern unsigned int has_type_five_differential(unsigned int parts);
extern unsigned int has_setting_14_controller(unsigned int parts);
extern unsigned int has_setting_15_controller(unsigned int parts);
extern void reset_car_setting_to_defaults(void *, int);
extern void apply_car_setting_values(void *, int, void *, int);
extern void build_selected_car_part_refs(void *, void *);
extern void compute_car_performance_summary(void *settings, unsigned char *summary);
extern void replace_page__9QuickMenuP12BaseMenuPage(TailMenu *, RacePage *);
extern void ResamplePairedRpmCurves(int, void *, void *, void *, void *, void *);
extern void build_car_part_refs_with_override(void *, void *, int, int);

extern int g_race_result_text_layout[];
extern RaceTextBox g_race_result_body_text_box;
extern RaceMenuLink g_race_result_menu_links[], g_race_retry_menu_links[];
extern char g_race_result_menu_item_offsets[], g_race_retry_menu_item_offsets[];
extern unsigned int g_race_result_menu_layout[], g_race_retry_menu_layout[];
extern RacePage g_race_result_menu_page, g_race_retry_menu_page;
extern char g_race_mode_10_result_title[], g_race_single_round_result_title[], g_race_result_round_title_format[];
extern struct RaceNotice g_race_result_slot_notice[1];
extern void *g_race_preview_icon_data[];
extern RacePage g_race_shared_message_page;
extern RacePage g_race_late_menu_page;
extern int g_race_result_color_black, g_race_result_color_brown, g_race_result_color_olive, g_race_result_color_dark_gray, g_race_result_color_navy, g_race_result_color_blue;
extern char *g_race_type_labels[];
extern const char g_race_page_empty_text[];
extern const char g_race_gt_prize_key[];
extern int g_race_hundredths_unit_text;
extern RacePage g_gt_result_prize_page, g_gt_post_race_prize_page, g_gt_alternate_result_prize_page;
extern int g_race_prize_tally_total;
extern RacePageLabel g_race_prize_auxiliary_label, g_race_prize_heading_label, g_race_prize_text_label;
extern RaceTextBox g_race_prize_text_box;
extern struct RaceNotice g_race_prize_notice;
extern struct RacePrompt g_race_prize_prompt;
extern const char *g_license_test_key_formats[];
extern int g_license_prize_texture_buffer;
extern RacePage g_license_result_menu_page[], g_license_prize_notice_page[];
extern RaceTextBox g_license_prize_group_text_box[], g_license_prize_gauge_caption_box[];
extern struct RaceNotice g_license_prize_slot_notice[1];
extern char g_race_prize_gauge_caption[];
extern char *g_license_prize_group_texts[6];
extern struct RaceChoiceEntry g_license_menu_choices[];
extern RacePageLabel g_license_upper_value_panel_label[], g_license_lower_value_panel_label[];
extern short g_license_choice_list[26];
extern int g_license_instruction_panel_template[7];
extern unsigned char g_license_notice_default_choice;
extern RacePage g_license_action_transition_page[], g_license_test_load_page[], g_license_records_page[];
extern int g_license_fade_base_color, g_license_instruction_rule_color;
extern int g_license_header_rule_base_color, g_license_header_rule_color, g_license_instruction_color;
extern char g_license_selection_header_text[];
extern int g_license_split_row_number_color, g_license_split_row_label_color;
#if GT2_HAS_WIDE_MENU_TEXT
#define RACE_RETRY_DEFAULT_OPTION_TEXT g_race_us_arcade_retry_default_option_text
#define RACE_RETRY_MODE_7_LABEL g_race_us_arcade_retry_mode_7_label
#define RACE_RETRY_MODE_8_LABEL g_race_us_arcade_retry_mode_8_label
#define RACE_RETRY_DEFAULT_MODE_LABEL g_race_us_arcade_retry_default_mode_label
#else
#define RACE_RETRY_DEFAULT_OPTION_TEXT g_race_retry_default_option_text
#define RACE_RETRY_MODE_7_LABEL g_race_retry_mode_7_label
#define RACE_RETRY_MODE_8_LABEL g_race_retry_mode_8_label
#define RACE_RETRY_DEFAULT_MODE_LABEL g_race_retry_default_mode_label
#endif
extern char RACE_RETRY_DEFAULT_OPTION_TEXT[], RACE_RETRY_MODE_7_LABEL[], RACE_RETRY_MODE_8_LABEL[], RACE_RETRY_DEFAULT_MODE_LABEL[];

extern void showTextSlotImmediately(char *);
extern void drawTextSlot(char *, unsigned long *, int, int, KeyText *);
extern void initTextSlot(char *, void *, char *);
extern void startTextSlotReveal(char *, int);
extern void startTextSlotFadeOut(char *arg);
extern void updateTextSlotTimer(void *);
extern void startMenuListOpen(void *);
extern void startMenuListClose(void *);
extern int handleMenuListInput(void *, void *);
extern void setMenuListCursor(void *, int);
extern void menu_advance_gauge_transition(void *);
extern int menu_get_gauge_transition_level(void *);
extern void slot_menu_init(void *, void *, int);
extern void slot_menu_open(void *arg);
extern void slot_menu_begin_close(void *);
extern int slot_menu_update(void *, TailPadInput *);
extern void slot_menu_draw(char *, unsigned long *, KeyText *);
extern void race_animate_preview_view(unsigned int, int);
extern void format_clamped_hundredths(char *, unsigned int);
extern int crt_strcat(char *, const char *);
extern int format_lap_record_time(char *, unsigned int);
extern int drawNumericTextRightAligned(void *, const char *, int, int, int, int, int, int);
extern int drawSpacedTextRightAligned(void *, const char *, int, int, int);
extern void DrawRoundedEndBox(void *, void *, int);
extern int *LookupKeyedRowValues(void *, int);
extern void record_race_finish_position(void *, int);
extern void add_split_credits(void *, int);
extern void update_best_record_nibble(void *, int, int);
extern void adjust_clamped_eight_digit_total(void *, int);
extern void race_init_prize_result_state(int, int, int);
extern int append_ranking_table(void *, void *);
extern void volume_read_file(int, void *);
extern void volume_read_entry(int, void *);
extern void *gpu_upload_tim_block_to_rect(void *, void *);
extern void gpu_dma_sync(void);
extern int processTextureRect(void *, void *, int);
extern int encode_five_character_code(const char *);
extern int volume_find_pair_by_key(int);
extern int relocate_car_model_and_set_texture_page(void *, int);
extern int blend_masked_clut_256(void *, void *, int, int);
extern int transfer_texture_page_clut_bank(void *, int, int);
extern void copy_second_replay_slot_to_first_player_record(void *);
extern int crt_memcpy(void *, const void *, unsigned int);
extern void insert_named_rank_entry(void *, void *, void *);
extern void race_prepare_license_test_text(unsigned int group, int item);
extern void race_draw_split_time_row(unsigned, unsigned, void *, int, int, int);
extern void race_license_action_transition_init(void);
extern int race_license_action_transition_update(void);

#endif
