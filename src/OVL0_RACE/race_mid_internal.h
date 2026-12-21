#ifndef RACE_MID_INTERNAL_H
#define RACE_MID_INTERNAL_H

#include "menu_draw.h"
#include "crt_string.h"
#include "gt2_config.h"
#include "gt2_text_layout.h"
#include "race_menu_text.h"
#include "race_block.h"
#include "car_update_time_step.h"
#include "gt2_timing.h"
#include "gt2_units.h"
#include "arcade_tt_option_handler.h"
#include "race_tail_menu.h"
#include "race_late_hooks.h"
#include "race_mid_hooks.h"

#define RACE_FPS GT2_REFRESH_HZ

extern Vec3 g_race_font_body;

struct RacePrizeState {
    unsigned char _unk_0x00[1100];
    char nameField;
    unsigned char _unk_0x44d[139];
    char *licenseTitle;
    unsigned char _unk_0x4dc[972];
    char preview_ready;
};

typedef struct {
    unsigned char fontAndDrawState[16];
    unsigned int drawLayer;
    unsigned int textColor;
} RaceSplitTextContext;

struct RaceChoice { char *text; signed char result, action; };
struct RaceColorChoice { unsigned int color; char *text; signed char enabled, action; };

struct ArcadeTTSessionFlags {
    unsigned char _unk_0x00[6];
    signed char retry;
};

struct ArcadeTTLapResultHeader {
    char finish_place;
    char best_lap_updated;
};

struct ArcadeTTNameEntryField {
    unsigned char _unk_0x00[28];
    short cursor, length, scale;
    char *text;
};

struct ArcadeTTLapResults {
    short rank;
    short total;
    short count;
    short selected;
    unsigned char entries[10][20];
    union {
        unsigned char bytes[20];
        struct {
            unsigned int best_time;
            unsigned char _unk_0x04[12];
            unsigned short top_speed;
        } info;
    } current;
    unsigned char _unk_0xe4[20];
    unsigned int total_time;
};

struct SizedRaceLabel {
    unsigned int layout, flags;
    char *label;
    unsigned int color;
    const char *suffix;
    unsigned int background;
    int index;
    short width, height;
};

struct ArcadeTTResultsFooter {
    int data[4];
    short duration, index;
};

struct RacePreviewIcon {
    short kind, count;
    void *value;
    char flag, mode;
};

struct ArcadeTTSpritePrim {
    short x, y;
    unsigned char u, v;
    short clut, w, h;
};

struct ArcadeTTDrawContext {
    unsigned char _unk_0x00[8];
    unsigned int draw;
};

struct ArcadeTimeTrialState {
    int show_results_mode;
    RaceCenteredLabelPanel header_panel;
    unsigned char _unk_0x48[240];
    short split_count;
    unsigned char _unk_0x13a[2];
    RaceSplitTimeRow rows[10];
    RaceSplitTimeRow player_row;
    RaceTransitionGauge player_gauge;
    RaceValuePanel player_panel;
    RaceSplitTimeRow record_row;
    RaceTransitionGauge record_gauge;
    RaceValuePanel record_panel;
    short detail_label_x;
    unsigned char _unk_0x396[2];
    RaceValuePanel record_car_panel;
    RaceValuePanel record_name_panel;
    struct ArcadeTTResultsFooter footer;
    unsigned char name_entry_work[120];
    struct RacePreviewIcon icon;
    unsigned char ring_geometry[312];
    RacePreviewViewState preview_view;
    RaceCenteredLabelPanel choice_header;
    ArcadeTimeTrialChoiceLabel labels[16];
    RaceTransitionGauge panels[16];
};

struct ArcadeResultPageState {
    ArcadeTimeTrialChoiceLabel labels[8];
    RaceTransitionGauge panels[8];
    struct RacePreviewIcon icon;
    unsigned char ring_geometry[312];
    RacePreviewViewState preview_view;
    RaceCenteredLabelPanel header;
    RaceValuePanel rank_panel;
    RaceValuePanel first_time_panel;
    RaceValuePanel second_time_panel;
    RaceValuePanel mode0_first_panel;
    RaceValuePanel mode0_second_panel;
    char mode0_first_text[32];
    char mode0_second_text[32];
    char slot_menu[148];
};

struct BaseMenuPage;
struct ArcadeTimeTrialChoiceArgs;

extern struct RacePrizeState *g_race_result_state;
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
extern unsigned char g_arcade_tt_choice_4_enabled;
extern unsigned char g_race_type_selection;
extern void *g_race_preview_icon_data[];
extern int g_arcade_tt_show_results;
extern char g_arcade_tt_settings_opened;
extern unsigned int g_arcade_tt_transition_handle;
extern short g_arcade_tt_option_timer;
extern int g_arcade_tt_fade_base_color;
extern int g_arcade_tt_split_heading_color;
extern int g_arcade_tt_record_detail_color;
extern char g_arcade_tt_split_heading_format[];
extern char g_arcade_tt_final_column_heading[];
extern char *g_arcade_tt_option_labels[];
extern short g_arcade_tt_split_list[];
extern short g_arcade_tt_choice_list[];
extern short g_arcade_tt_option_list[];
extern struct SizedRaceLabel g_arcade_tt_record_car_panel_config[];
extern struct SizedRaceLabel g_arcade_tt_record_name_panel_config[];
extern RacePageLabel g_arcade_tt_player_panel_config[];
extern RacePageLabel g_arcade_tt_record_panel_config[];
extern char g_arcade_tt_record_detail_labels[];
extern RaceTransitionGauge g_arcade_tt_split_panel_template;
extern struct ArcadeTTResultsFooter g_arcade_tt_footer_template;
extern RaceNameInput g_arcade_tt_name_field_config[];
extern RaceTextBox g_arcade_tt_choice_label_style;
extern int g_arcade_tt_choice_panel_template[7];
extern struct RaceColorChoice g_arcade_tt_choices[];
extern RacePage g_arcade_tt_name_entry_page;
extern RacePage g_arcade_tt_split_results_page;
extern RacePage g_arcade_tt_choice_page;
extern RacePage g_arcade_tt_exit_page;
extern RacePage g_race_settings_menu_page;
extern RacePage g_race_shared_message_page;
extern RacePage g_race_time_trial_message_page;
extern RacePage g_race_transition_message_page;
extern RacePage g_race_champion_next_page[1];
extern RacePage g_arcade_result_choice_page;
extern RaceTextBox g_arcade_result_choice_label_style;
extern int g_arcade_result_choice_panel_template[7];
extern short g_arcade_result_choice_list[26];
extern struct RaceNotice g_race_result_slot_notice[];
extern char g_race_result_slot_notice_first_choice[];
extern char g_race_result_slot_notice_second_choice[];
extern char g_arcade_series_result_title[];
extern char g_race_single_round_result_title[];
extern char g_arcade_single_race_value_format[];
extern char g_arcade_result_unranked_text[];

extern void startTextSlotReveal(void *, int);
extern void startTextSlotFadeOut(void *arg);
extern void showTextSlotImmediately(void *);
extern void drawTextWithFixedWidthDigitsRightAligned(void *, const char *, int, int, int, int, int);
extern void drawNumericText(void *, const char *, int, int, int, int, int, int);
extern int measureNumericText(void *, const char *, int, int, int);
extern int format_lap_record_time(char *, unsigned int);
extern int measureSpacedText(void *, const char *, int);
extern void updateTextSlotTimer(void *);
extern void menu_advance_gauge_transition(void *);
extern void call_cd_stream_play_track(int);
extern void call_cd_stream_stop(void);
extern void push_page__9QuickMenuP12BaseMenuPage(struct TailMenu *, void *);
extern int drawTransitionScreenDetail(unsigned int, unsigned int, unsigned int, unsigned int);
extern unsigned int initMenuChoiceList(unsigned int, void *);
extern void openTextEntryKeyboard(void *);
extern void closeTextEntryKeyboard(void *);
extern int handleMenuChoiceListInput(void *, void *);
extern void play_menu_sfx(int index);
extern ArcadeTimeTrialCourseRecord *get_current_course_record(void);
extern void drawSpacedTextCentered(void *, const char *, int, int, int);
extern void drawSpacedTextRightAligned(void *, const char *, int, int, int);
extern void *gpu_alloc_flat_polyline5(void *, unsigned int);
extern int initMenuList(void *list, void *callback, int arg);
extern void startMenuListOpen(void *);
extern void startMenuListClose(void *);
extern int handleMenuListInput(void *, void *);
extern void menu_clamp_selection(void *, int, int);
extern void menu_advance_rect_transition(void *);
extern void menu_draw_centered_transition_rect(void *, unsigned int);
extern int menu_get_gauge_transition_level(void *);
extern int initArcadeRingGeometry(void *, ...);
extern void *ot_alloc_sprite(void *, unsigned int);
extern unsigned long *gpu_alloc_draw_mode(unsigned long *ot, int mode);
extern void slot_menu_init(void *, void *, int);
extern void slot_menu_open(void *);
extern int slot_menu_update(void *, void *);
extern void slot_menu_draw(void *, unsigned long *, void *);
extern void draw_ui_list(void *, unsigned long *);
extern void ot_layer_set_clip(void *, void *);
extern void drawTextSlot(void *, unsigned long *, int, int, void *);
extern void initTextSlot(void *, void *, char *);
extern void menu_draw_transition_gauge(void *, unsigned long *, int, int);
extern int get_lap_record_split_time(void *, int);
extern void format_clamped_hundredths(char *, unsigned int);
extern char *crt_strcat(char *, char *);
extern int crt_sprintf_gtos_alias(char *, const char *, ...);
extern char *strcpy(char *, const char *);

void race_advance_strip_fade_timer(void *);
void race_draw_fading_strip(void *, unsigned long *, int, int);
void race_draw_value_panel(void *, unsigned int *, int, int, void *);
void race_draw_split_time_row(unsigned int, unsigned int, void *, int, int, int);
void race_animate_preview_view(unsigned int, int);

struct RacePreviewTransformBlock {
    int words[26];
};

typedef struct RacePreviewDrawInfo {
    unsigned char lod_override;
    unsigned char material_variant;
    unsigned char brake_lights;
    unsigned char draw_shadow;
    unsigned char gloss_intensity;
    unsigned char _unk_0x05[1];
    unsigned short clut;
    unsigned short texture_page;
    unsigned char _unk_0x0a[2];
    unsigned int modelData;
} RacePreviewDrawInfo;

struct RacePreviewScratch {
    struct RacePreviewTransformBlock block;
    unsigned int *next, *end;
    int x, y;
    unsigned char _unk_0x78[800];
    signed char state, mask;
    unsigned int a, b, tri, quad;
    unsigned short u, v;
};

struct RacePreviewModel {
    unsigned short x, y;
    int id;
    unsigned char _unk_0x08[1];
    unsigned char type;
};

struct RacePreviewCtx {
    unsigned char _unk_0x00[8];
    char *data;
};

struct RacePreviewView {
    unsigned char _unk_0x00[4];
    short screen[78];
    struct { int x, y, z; } pos;
    short rot[3];
    unsigned char _unk_0xb2[14];
    short params[10];
    char enabled, flag;
    int value;
};

struct RacePreviewModelParams {
    RacePreviewDrawInfo info;
    long transform[8];
    long work[16];
    long extra[8];
};

struct RaceStripFadeTimer {
    int targetColor;
    short width;
    short fadeFrames;
};

struct RaceTiledQuad {
    unsigned int top_left_color;
    short x0, y0;
    unsigned char u0, v0;
    unsigned short clut;
    unsigned int top_right_color;
    short x1, y1;
    unsigned char u1, v1;
    unsigned short tpage;
    unsigned int bottom_left_color;
    short x2, y2;
    unsigned char u2, v2;
    unsigned short bottom_left_pad;
    unsigned int bottom_right_color;
    short x3, y3;
    unsigned char u3, v3;
    unsigned short bottom_right_pad;
};

struct RaceValueTextSlot {
    int attempts[5];
    int value;
    unsigned char _unk_0x18[16];
};

struct RaceValuePanelInit {
    RaceTransitionGauge panel;
    struct RaceValueTextSlot slot;
    int x, y;
    short timer;
    unsigned short flags;
};

struct RaceValuePanelConfig {
    int x, y;
    int text, value;
    int slot_x, slot_y;
    unsigned short flags;
    unsigned char _unk_0x1a[2];
    short width, style;
};

struct RaceValueLabelStyle {
    short header, style;
};

struct RaceNumberedTimeItem {
    int name;
    short value;
};

struct RaceNumberedTimeStyle {
    int label;
    int number;
    short x, y, width, height;
    void *font;
};

struct RaceSplitTimeRowView {
    short rank;
    unsigned int *entry;
    unsigned int colors[6];
};

struct RaceTextBlendFlags {
    unsigned int low:21, mode:2, high:9;
};

struct RaceLicenseTestInfo {
    short type;
    int values[3];
    char name[32];
    char label[32];
};

struct RaceLicenseInstructionRecord {
    unsigned short main;
    short count;
    unsigned short lines[8];
};

struct RaceLicenseInstructionBank {
    unsigned char _unk_0x00[8];
    struct RaceLicenseInstructionRecord records[1][10];
};

struct RaceLicenseChoiceState {
    unsigned char _unk_0x00[504];
    ArcadeTimeTrialChoiceLabel labels[8];
    RaceTransitionGauge panels[8];
};

struct RaceLicenseTargetRect {
    short x, y, w, h;
    unsigned int color;
};

struct RaceLicenseCarEntry {
    char name[64];
    short power, type;
};

struct RaceLicenseTargetInfo {
    unsigned short speed;
    const char *label[3];
};

struct RaceLicenseRankSlot {
    char attempts, icon;
    char data[162];
};

struct RaceLicenseRankIcon {
    unsigned int uv;
    unsigned int size;
    unsigned short page;
};

struct RaceLicenseRankIconSize {
    unsigned short w, h;
};

struct RaceLicenseBorderLine {
    unsigned int color;
    short x0, y0, x1, y1, x2, y2, x3, y3, x4, y4;
};

struct RaceLicenseRankSprite {
    unsigned int xy, uv, size;
};

struct RaceLicensePrizeRect {
    short x, y, w, h;
};

struct RaceResultModeHeader {
    unsigned char _unk_0x00[4];
    int mode;
};

struct RaceLicenseAwardFlags {
    char first;
    unsigned char _unk_0x01[43];
    char second;
};

struct PackedTableDirectory;
struct TableDirectory;
struct StrideTable;
struct CarSpec;
struct CarSetup;
struct RaceEntries;

extern unsigned long *g_prim_buf_ptr;
extern unsigned int *g_prim_buf_end;
extern const char g_race_decimal_format[];
extern struct PackedTableDirectory *g_license_test_table_directory;
extern struct TableDirectory *override_table_directory;
extern int table_directory_mode;
extern unsigned char g_five_character_decode_table[];
extern struct CarSetup g_race_options;
extern const char *g_license_test_prefixes[6];
extern const char *g_license_test_key_formats[6];
extern int g_license_fade_base_color;
extern int g_license_test_number_color;
extern char g_license_test_number_format_s[];
extern char g_license_test_number_format_ia[];
extern char g_license_test_number_format_ib[];
extern char g_license_test_number_format_ic[];
extern char g_license_test_number_format_a[];
extern char g_license_test_number_format_b[];
extern char *g_license_test_number_formats[6];
extern struct RaceEntries g_race_context;
extern int g_license_instruction_color;
extern int g_license_target_time_color;
extern int g_license_instruction_rule_color;
extern RaceTextBox g_license_choice_label_style;
extern int g_license_choice_panel_template[7];
extern struct RaceChoice g_license_menu_choices[];
extern int g_license_car_info_color;
extern char g_license_car_info_strings[];
extern char g_license_rank_icons[60];
extern int g_license_selected_rank_border_color;
extern int g_license_process_test_result;
extern const char *g_license_prize_model_keys[];
extern int g_license_prize_texture_buffer;
extern RacePage g_license_result_menu_page[];
extern RacePage g_license_record_name_entry_page;

extern int cd_stream_cmd(int cmd);
extern void cd_stream_reset(void);
extern int cd_stream_get_status(void);
extern void *matrix_postmultiply_transform(void *, void *);
extern void SetupModelClipParameters(void *, int, int, int);
extern unsigned int TestModelBoundsClip(void *, void *, void *);
extern void render_visible_model_part(void *, void *);
extern void *MultiplyRotationMatrices3x3(void *, void *, void *);
extern long *matrix_set_identity(long *m);
extern void *matrix_rotate_local_y(void *, int);
extern void *matrix_rotate_local_x(void *, int);
extern void *matrix_rotate_local_z(void *, int);
extern void *matrix_translate_local(void *, void *);
extern void projection_set_bounds(void *, int, int, int, int, int, int);
extern void camera_setup_render_target(void *, void *, void *, int);
extern int compute_scaled_front_wheel_height_delta(void *);
extern void initialize_four_wheel_transforms(void *);
extern int render_vehicle_model_lod(void *, void *, int);
extern int drawArcadeRing(void *, unsigned long *, void *, int, unsigned long);
extern unsigned long *ot_alloc_12word_packet(unsigned long *ot);
extern int measureTextSlotWidth(void *, void *);
extern int drawTextWithFixedWidthDigits(void *, char *, int, int, int, int, int);
extern int measureTextWithFixedWidthDigits(void *, char *, int, int);
extern int drawNumericTextRightAligned(void *, char *, int, int, int, int, int, int);
extern unsigned long *enqueueTextureGlyphQuad(void *, unsigned long *, unsigned long, ...);
extern void *findOrAllocateTextureGlyph(void *, int);
extern void cache_texture_glyph_4bpp(short *, unsigned char *);
extern void glyph_rasterize_4bpp(void *, void *);
extern struct CarSpec *packed_directory_find_row_by_name(struct PackedTableDirectory *group, const char *name);
extern signed char *packed_directory_get_name_entry(struct PackedTableDirectory *group, int row);
extern char *stride_table_get_row(struct StrideTable *table, int index);
extern void *resolve_packed_event_row(int model);
extern void build_packed_car_record(void *source, int *paint);
extern void buildCarSettingsFromRecord(int *paint, unsigned char *dst);
extern void copy_string_to_second_16byte_field(struct RaceSessionConfig *config, signed char *text);
extern void set_session_course_by_name(struct RaceSessionConfig *config, signed char *text);
extern int crt_strcmp(const char *, const char *);
extern void menu_draw_fading_horizontal_arrow(void *, void *, int, int, int, int, int);
extern void resetTextureGlyphCache(void *);
extern int texture_loader_rasterize_glyph_codes(void *, const unsigned char *);
extern int menu_draw_gradient_box(unsigned long *, void *, int);
extern unsigned int append_ranking_table(void *, void *);
extern void volume_read_entry_alt(int, void *);
extern void *volume_find_pair_by_key(unsigned int);
extern void gpu_dma_sync(void);
extern int processTextureRect(void *, void *, int);
extern unsigned int encode_five_character_code(void *);
extern void relocate_car_model_and_set_texture_page(void *, unsigned int);
extern void transfer_texture_page_clut_bank(void *, unsigned int, unsigned int);
extern void blend_masked_clut_256(void *, void *, unsigned int, unsigned int);
extern int find_rank_table_insert_index(void *, void *);

#endif
