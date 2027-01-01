#ifndef RACE_LATE_INTERNAL_H
#define RACE_LATE_INTERNAL_H

#include "cd/volume_directory.h"
#include "menu/icon.h"
#include "menu/menu_draw.h"
#include "gt2_config.h"
#include "gt2_volume_ids.h"
#include "gt2_text_layout.h"
#include "race_ui/race_menu_text.h"
#include "gt2_timing.h"
#include "gt2_units.h"
#include "race/race_block.h"
#include "car/race_car_data.h"
#include "race_ui/race_result_state.h"
#include "car/car_parts.h"
#include "race_ui/race_prize_state.h"
#include "race/race_entries.h"
#include "race_ui/race_tail_menu.h"
#include "car/engine_curve.h"
#include "car/table_hook.h"
#include "race_ui/arcade_tt_option_types.h"
#include "audio/sound_driver.h"
#include "race/input_stream.h"
#include <strings.h>
#include "race_ui/race_settings_and_setup_menus.h"
#include "race/race_late_hooks.h"
#include "race_ui/race_choice.h"
#include "race/race_mid_hooks.h"
#include "race_ui/arcade_tt_name.h"
#include "routine_api.h"
#include "render/resident_render_api.h"

struct SlotButton;
struct UiList;
struct MenuDialogState;
struct RankingList;
struct RankingTable;
struct CarModelResource;
struct RaceSplitTimeRowView;
struct RaceSplitTextContext;
typedef struct KeyEntry KeyEntry;
typedef struct PartData PartData;
typedef struct PartRefs PartRefs;

struct MapRect {
    short x, y, w, h;
};

struct RaceLateHookContext {
    unsigned char context_header[8];
    unsigned int draw;
};

struct RaceMessage {
    unsigned int state[3];
    Vec3 *fonts[3];
    int count;
};

typedef ArcadeTTNameEntryField LateNameField;

extern RaceNameInput g_race_name_input_layout[];
struct KeyboardLayoutWords;
extern void initMenuChoiceList(KeyEntry *keyboard, struct KeyboardLayoutWords *layoutConfig);

extern unsigned char g_race_block_base[88672];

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
extern MenuDataPair g_race_font_small;
extern MenuDataPair g_race_font_medium;
extern MenuDataPair g_race_font_body;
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

extern int PlayMenuSound(int);
extern void play_menu_sfx(int index);
extern void call_cd_stream_stop(void);
extern void call_cd_stream_play_track(int track);
extern void push_page__9QuickMenuP12BaseMenuPage(TailMenu *menu, RacePage *page);
extern void openTextEntryKeyboard(KeyEntry *);
extern int handleMenuChoiceListInput(KeyEntry *, unsigned int *);
extern void closeTextEntryKeyboard(KeyEntry *);
struct UiAnimEvent;
extern void initMenuList(struct UiAnimState *state_ptr, int (*callback)(int, struct UiAnimEvent *, int), int arg);
extern void resetEngineGraphAnimation(unsigned short *p);
extern int getMenuListFadeLevel(struct UiAnimState *);
extern void menu_draw_transition_gauge(short *gaugeData, unsigned long *draw, int x, int top);
extern unsigned int menu_get_transition_level(short *p);
extern void menu_advance_transition_timer(short *timer);
extern void menu_clamp_selection(short *menu, int low, int high);
extern void update_progress_flags_and_count(unsigned char *, int, int);
extern int race_get_logged_lap_time(struct LapLog *, int);
struct MenuDialog;
struct MenuDialogConfig;
extern void initMenuDialog(struct MenuDialog *, struct MenuDialogConfig *);
extern unsigned int openMenuDialog(unsigned int dialogAddress);
extern void startMenuDialogClose(struct MenuDialogState *);
extern int updateMenuDialog(struct MenuDialogState *, const unsigned int *);
extern void slot_button_draw(struct SlotButton *, unsigned long *, KeyText *);
extern void race_draw_value_panel(RaceValuePanel *, unsigned int *, int, int, KeyText *);
extern void draw_ui_list(struct UiList *, unsigned long *);
struct NameSlots;
extern void set_name_slot_text(struct NameSlots *, unsigned int, char *);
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

unsigned int get_license_test_volume_index(unsigned int, unsigned int);
int startScreenTransitionMode0(void);
void drawScreenTransitionLabelsAndItems(unsigned long *ot);
int card_menu_update(unsigned int *input);
int startScreenTransitionMode0Alternate(void);
int startScreenTransitionMode3(void);
void startScreenTransitionMode4WithBuffer(unsigned char *buffer);
struct TransitionSetup;
unsigned char *card_menu_bind_transition_state(struct TransitionSetup *setup);
struct ArcadeRing;
void initArcadeRingGeometry(struct ArcadeRing *ring, int unused_scale);
int disp_wait_vsync(int);
unsigned next_seeded_random(unsigned *);
struct Ranking;
struct Record;
int insert_ranked_record_if_better(struct Ranking *, struct Record *, int);
void texture_loader_rasterize_glyph_codes(struct TextureState *, const unsigned char *);
void resetTextureGlyphCache(struct TextureState *);
unsigned int has_suspension_upgrade_entries(unsigned char *car_state);
unsigned int has_turbo_upgrade_entries(unsigned char *car_state);
void drawSpacedTextCentered(KeyText *font, const char *s, int x, int y, int spacing);
int drawTextWithFixedWidthDigits(KeyText *font, char *s, int x, int y, int spacing, int offset, int mode);
void apply_car_part_selection(CarSource *, int, int);
void drawOpaqueGradientRect(unsigned long *, struct GradientRect *);
unsigned long *gpu_alloc_draw_mode(unsigned long *ot, int mode);
unsigned long *gpu_alloc_flat_polyline5(unsigned long *ot, unsigned int color);
int crt_sprintf_gtos_alias(char *, const char *, ...);

struct RaceLapListAnimation {
    unsigned char gauge_state[28];
    short delay;
    unsigned char transition_state[8];
    short phase;
};

struct RaceResultsLapListState {
    short dual;
    short entry_count;
    int result_header_flags;
    int total[2];
    int best[2];
    int left[10], right[10];
    short labels[20], count, delay;
    short prize_icon_kind;
    short prize_icon_count;
    unsigned int prize_icon_value;
    unsigned char prize_icon_flag;
    unsigned char prize_icon_mode;
    ArcadeRing prize_ring;
    RacePreviewViewState view;
    RaceCenteredLabelPanel top_panel;
    RaceValuePanel first_panel;
    char result_label[20];
    int result_label_color;
    unsigned int result_label_tail[4];
    RaceTransitionGauge left_panel;
    RaceValuePanel second_panel;
    RaceTransitionGauge right_panel;
    RaceValuePanel third_panel;
    RaceTransitionGauge middle_panel;
    RaceValuePanel fourth_panel;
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
    unsigned char sector_split_data[16];
};

struct RaceResultsPlayerLog {
    short rank;
    short total_laps;
    short lap_count;
    unsigned short lap_flags;
    struct RaceResultsLoggedLap laps[10];
    int best_lap;
    unsigned char lap_summary_reserved[12];
    unsigned short peak_speed;
    unsigned char speed_summary_reserved[22];
    int total_time;
};

struct RaceResultsTimingLabel {
    short height, offset;
};

struct RaceDetailedResultsState {
    short dual;
    short count;
    unsigned char header_flags[4];
    int total[2];
    int best[2];
    int left[10];
    int right[10];
    short labels[10];
    short secondary_labels[10];
    short limit;
    short delay;
    unsigned char icon_state[324];
    RacePreviewViewState view;
    RaceCenteredLabelPanel top;
    RaceValuePanel first;
    char label[20];
    int label_color;
    unsigned char label_tail[16];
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
    unsigned char row_layout[8];
    char *text;
};

typedef struct RacePostRaceIcon {
    short kind, count;
    struct CarModelResource *value;
    unsigned char flag, mode;
} RacePostRaceIcon;

typedef struct RacePostRaceSlotMenu {
    short x, y;
    unsigned char slot_layout[121];
    char selection;
    unsigned char slot_tail[22];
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

typedef RaceChoice RaceResultMenuEntry;

typedef struct RaceResultMenuOptionCopy {
    int a, b;
} RaceResultMenuOptionCopy;

typedef struct RaceResultEventSetup {
    unsigned char seed_prefix;
    unsigned char event_rule;
    unsigned char seed_options;
    unsigned char extended_setup;
    unsigned char split_screen_rule;
    unsigned char setup_options[2];
    signed char setup_preset;
    unsigned char frame_interval;
    unsigned char mode_dispatch;
    unsigned char type;
    unsigned char license_group;
    unsigned char license_test;
    unsigned char has_countdown;
    unsigned char start_options;
    unsigned char lap_limit;
    char event_name[16];
    char course_name[16];
    char event_options[16];
    int course_id;
    char course_options[22];
    unsigned char car_count;
    unsigned char grid_options;
    struct RaceBlockCar cars[6];
    unsigned char entry_options_head[64];
    short record_selector;
    short entry_options_reserved;
    signed char record_eligible;
    unsigned char entry_options_tail;
    short garage_slots[2];
    short grid_selection;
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
    unsigned char count_reserved[3];
    RacePrizeEntry entries[4];
} RacePrizeSchedule;

typedef struct RacePrizeTimBlock {
    unsigned size;
    short x, y, w, h;
} RacePrizeTimBlock;

typedef struct LicenseTestBriefingState {
    unsigned char result_header_area[236];
    short notice_x, notice_y;
    unsigned char notice_slot_body[144];
    unsigned char briefing_panels_area[664];
    RaceValuePanel row[2];
    short item;
    short item_reserved;
    RaceTransitionGauge panel;
    unsigned char panel_gap[40];
    RaceTransitionGauge instruction_panel;
    short timer;
} LicenseTestBriefingState;

typedef struct LicenseRecordsPageState {
    unsigned char result_header_area[236];
    unsigned char notice_slot_menu[148];
    unsigned char briefing_panels_area[664];
    RaceValuePanel row[2];
    short value;
    unsigned char records_panel_header[102];
    RaceTransitionGauge panel;
    char records_rows[162];
    short index;
    unsigned char records_footer[164];
    short fade;
} LicenseRecordsPageState;

typedef struct LicenseRecordsInput {
    int held, buttons;
    unsigned char input_reserved[4];
    int repeat;
} LicenseRecordsInput;

typedef struct LicenseRankTimeEntry {
    int value;
    unsigned char record_payload[16];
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
    unsigned char header_words[12];
    unsigned short a, b, c, d;
} RaceSettingsPreviewSpecs;

typedef struct RaceSetupGradientBox {
    short x, y, w, h;
    unsigned dark, light;
} RaceSetupGradientBox;


typedef struct RaceSetupSlider {
    char *name;
    char *unit;
    signed char format;
    union {
        RaceSetupValueRange bounds;
        short vals[4];
    } range;
    short state;
    short timer;
} RaceSetupSlider;

typedef struct RaceSetupRatioTable {
    unsigned char header_data[60];
    unsigned short values[9];
} RaceSetupRatioTable;

typedef struct RaceSetupMenuState {
    short x, y;
    signed char mode;
    signed char cat_sel;
    signed char item_sel;
    short cat_count;
    short active;
    short slide;
    short arrow_blink_timer;
    short scroll_hint_timer;
    RaceSetupValueRange ranges[16];
    signed char avail[16];
    RaceSetupSlider sliders[16];
    short panel[14];
    int colors[2];
} RaceSetupMenuState;

typedef struct RaceSettingsMenuState {
    short x, y;
    signed char mode, cat_sel, item_sel;
    short cat_count, slide, arrow_blink_timer, active, scroll_hint_timer;
    unsigned char timer_reserved[2];
    short panel[14];
    int colors[2];
    char loader[10780];
    struct { short id, idx; } keys[16];
} RaceSettingsMenuState;

typedef struct RaceCarPartsTable {
    short part_entries[224];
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
    unsigned char workspace[2308];
    SuspensionPart suspension[4];
    int suspension_id[4];
    BrakePart brakes[2];
    int brakes_id[2];
    BrakeControllerPart brake_controller[2];
    int brake_controller_id[2];
    FrontTirePart front_tire[10];
    int front_tire_id[10];
    TireParams front_tire_params[10];
    TireCurve front_tire_curve[10];
    TirePairData tire_pair[10];
    RearTirePart rear_tire[10];
    int rear_tire_id[10];
    TireParams rear_tire_params[10];
    TireCurve rear_tire_curve[10];
    TransmissionPart transmission[4];
    int transmission_id[4];
    ClutchPart clutch[4];
    int clutch_id[4];
    FlywheelPart flywheel[4];
    int flywheel_id[4];
    DriveshaftPart driveshaft[2];
    int driveshaft_id[2];
    ComputerPart computer[2];
    int computer_id[2];
    PortPolishPart port_polish[2];
    int port_polish_id[2];
    EngineBalancePart engine_balance[2];
    int engine_balance_id[2];
    NaTuningPart na_tuning[4];
    int na_tuning_id[4];
    DisplacementPart displacement[2];
    int displacement_id[2];
    TurboPart turbo[5];
    int turbo_id[5];
    IntercoolerPart intercooler[3];
    int intercooler_id[3];
    MufflerPart muffler[4];
    int muffler_id[4];
    WeightReductionPart weight_reduction[4];
    int weight_reduction_id[4];
    RacingModPart racing_mod[5];
    int racing_mod_id[5];
    AscPart asc[2];
    int asc_id[2];
    TcsPart tcs[2];
    int tcs_id[2];
    LsdPart lsd[6];
    int lsd_id[6];
    BodyPart body;
    int body_id;
    DimensionsPart dimensions;
    int dimensions_id;
    EnginePart engine;
    int engine_id;
    DrivetrainPart drivetrain;
    int drivetrain_id;
    short selected_parts[28];
} RaceCarSettingsWork;

typedef struct RaceCarListEntry {
    unsigned char entry_header[8];
    RaceCarSettingsRecord record;
    unsigned char record_gap[8];
    unsigned short a, c, b;
    unsigned char entry_tail[10];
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
    CarPartRows parts;
    CarSettingsSpec spec;
    DynoCurve dyno;
    short primary_curve[80];
    short secondary_curve[80];
} RaceSettingsPreviewEntry;

typedef struct RaceSettingsPreviewLoader {
    unsigned value;
    RaceSettingsPreviewEntry *entries;
    unsigned char index, count;
    signed char flags[10];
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

extern void menu_draw_fading_horizontal_arrow(unsigned char *, unsigned long *, int, int, int, int, int);
extern unsigned long *ot_alloc_sprite(unsigned long *ot, unsigned long rgb);
extern int get_car_part_group_value(void *parts, int kind, int index);
extern void drawTextWithFixedWidthDigitsRightAligned(KeyText *, char *, int, int, int, int, int);
extern void drawEngineGraphCurve(short *graph, unsigned long *draw, short *samples, int layer, int fade);
struct KeyState;
extern void drawEngineGraphAxes(struct KeyState *graph, unsigned long *draw);
extern void startEngineGraphAnimation(void *);
extern void startEngineGraphFadeOut(short *state);
extern void advanceEngineGraphAnimation(short *state);
extern int get_car_setting_values_and_bounds(unsigned char *, unsigned int, RaceSetupValueRange *);
extern int is_suspension_last_byte_zero(unsigned char *base);
extern unsigned int has_fully_adjustable_suspension(unsigned int parts);
extern unsigned int has_brake_balance_controller(unsigned int parts);
extern unsigned int has_fully_adjustable_transmission(unsigned int parts);
extern unsigned int get_installed_gear_count(unsigned char *base);
extern int has_adjustable_differential_settings(unsigned char *state);
extern unsigned int has_type_five_differential(unsigned int parts);
extern unsigned int has_setting_14_controller(unsigned int parts);
extern unsigned int has_setting_15_controller(unsigned int parts);
extern void reset_car_setting_to_defaults(unsigned char *state, unsigned int setting);
extern void apply_car_setting_values(unsigned char *, unsigned int, RaceSetupValueRange *, int);
struct PartData;
struct PartRefs;
extern void build_selected_car_part_refs(struct PartData *, struct PartRefs *);
extern void compute_car_performance_summary(CarSource *car, CarPerformanceSummary *summary);
extern void replace_page__9QuickMenuP12BaseMenuPage(TailMenu *, RacePage *);
extern void ResamplePairedRpmCurves(int count, short *xs, short *ys, short *zs, short *outY, short *outZ);
extern void build_car_part_refs_with_override(struct PartData *, struct PartRefs *, int, int);

extern int g_race_result_text_layout[];
extern RaceTextBox g_race_result_body_text_box;
extern RaceMenuLink g_race_result_menu_links[], g_race_retry_menu_links[];
extern char g_race_result_menu_item_offsets[], g_race_retry_menu_item_offsets[];
extern unsigned int g_race_result_menu_layout[], g_race_retry_menu_layout[];
extern RacePage g_race_result_menu_page, g_race_retry_menu_page;
extern char g_race_mode_10_result_title[], g_race_single_round_result_title[], g_race_result_round_title_format[];
extern struct RaceNotice g_race_result_slot_notice[1];
extern struct CarModelResource *g_race_preview_icon_data[];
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
extern struct RaceChoice g_license_menu_choices[];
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

struct SlotItem;
struct SlotStyle;
extern void showTextSlotImmediately(struct SlotItem *);
extern void drawTextSlot(struct SlotItem *, unsigned long *, int, int, struct DrawFont *);
extern void initTextSlot(struct SlotItem *, struct SlotStyle *, char *);
extern void startTextSlotReveal(struct SlotItem *, int);
extern void startTextSlotFadeOut(struct SlotItem *slotData);
extern void updateTextSlotTimer(struct SlotItem *);
extern void startMenuListOpen(struct UiAnimState *);
extern void startMenuListClose(struct UiAnimState *);
extern int handleMenuListInput(struct UiAnimState *list, unsigned int *input);
extern void setMenuListCursor(struct UiAnimState *, int);
extern void menu_advance_gauge_transition(short *p);
extern int menu_get_gauge_transition_level(short *);
struct SlotMenuSource;
extern void slot_menu_init(struct SlotMenu *, struct SlotMenuSource *, int);
extern void slot_menu_open(struct SlotMenu *arg);
extern void slot_menu_begin_close(struct SlotSet *);
struct MenuSlotSet;
extern int slot_menu_update(struct MenuSlotSet *, unsigned int *);
extern void slot_menu_draw(struct SlotMenu *, unsigned long *, KeyText *);
extern void race_animate_preview_view(unsigned int, int);
extern void format_clamped_hundredths(char *, unsigned int);
extern char *crt_strcat(char *dest, const char *src);
extern int format_lap_record_time(char *, unsigned int);
extern int *LookupKeyedRowValues(void *, int);
extern unsigned int record_race_finish_position(unsigned int save_addr, unsigned int finish_pos);
extern void add_split_credits(unsigned int save_addr, unsigned int amount);
extern void update_best_record_nibble(void *, int, int);
extern unsigned int adjust_clamped_eight_digit_total(unsigned int save_addr, unsigned int delta);
extern void race_init_prize_result_state(int, int, int);
extern unsigned int append_ranking_table(struct RankingList *listAddress, struct RankingTable *tableAddress);
extern void volume_read_entry(int, void *);
extern void gpu_dma_sync(void);
extern int processTextureRect(RECT *, u_short *, int);
struct CarModelResource;
extern void relocate_car_model_and_set_texture_page(struct CarModelResource *model_address, unsigned int page);
extern void blend_masked_clut_256(unsigned short *dst, unsigned short *src, unsigned int target_rgb, unsigned int blend_weight);
extern void transfer_texture_page_clut_bank(unsigned int clut_data, unsigned int texture_page, unsigned int clut_bank_index);
extern void copy_second_replay_slot_to_first_player_record(void *);
struct RankTable;
struct SlotSet;
extern void insert_named_rank_entry(struct RankTable *table, struct SlotSet *set, char *name);
extern void race_prepare_license_test_text(unsigned int group, int item);
extern void race_draw_split_time_row(struct RaceSplitTimeRowView *row, unsigned int draw, struct RaceSplitTextContext *textContext, int x, int y, int fadeScale);
extern void race_license_action_transition_init(void);
extern int race_license_action_transition_update(void);

#endif
