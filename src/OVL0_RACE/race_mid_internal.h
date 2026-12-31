#ifndef RACE_MID_INTERNAL_H
#define RACE_MID_INTERNAL_H

#include "cd/volume_directory.h"
#include "car/table_hook.h"
#include "menu/menu_draw.h"
#include "gt2_crt.h"
#include "gt2_config.h"
#include "gt2_text_layout.h"
#include "race_ui/race_menu_text.h"
#include "race/race_block.h"
#include "car/car_update_time_step.h"
#include "gt2_timing.h"
#include "gt2_units.h"
#include "race_ui/arcade_tt_option_handler.h"
#include "race_ui/race_tail_menu.h"
#include "race/race_late_hooks.h"
#include "race_ui/race_choice.h"
#include "race/race_mid_hooks.h"
#include "render/polyline_box.h"
#include "race_ui/arcade_tt_name.h"
#include "routine_api.h"
#include "render/resident_render_api.h"

struct RankingList;
struct RankingTable;
struct SlotMenu;
struct KeyEntry;
struct CarModelResource;

#define RACE_FPS GT2_REFRESH_HZ

extern MenuDataPair g_race_font_body;

struct RacePrizeState {
    unsigned char result_panels_state[1100];
    char nameField;
    unsigned char license_header_state[139];
    char *licenseTitle;
    unsigned char license_page_state[972];
    char preview_ready;
};

typedef struct RaceSplitTextContext {
    unsigned char fontAndDrawState[16];
    unsigned int drawLayer;
    unsigned int textColor;
} RaceSplitTextContext;

struct RaceColorChoice { unsigned int color; char *text; signed char enabled, action; };

struct ArcadeTTSessionFlags {
    unsigned char session_header[6];
    signed char retry;
};

struct ArcadeTTLapResultHeader {
    char finish_place;
    char best_lap_updated;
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
            unsigned char lap_details[12];
            unsigned short top_speed;
        } info;
    } current;
    unsigned char summary_gap[20];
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
    struct CarModelResource *value;
    char flag, mode;
};

struct ArcadeTTSpritePrim {
    short x, y;
    unsigned char u, v;
    short clut, w, h;
};

struct ArcadeTTDrawContext {
    unsigned char context_header[8];
    unsigned int draw;
};

struct ArcadeTimeTrialState {
    int show_results_mode;
    RaceCenteredLabelPanel header_panel;
    unsigned char result_header_state[240];
    short split_count;
    unsigned char split_count_reserved[2];
    RaceSplitTimeRow rows[10];
    RaceSplitTimeRow player_row;
    RaceTransitionGauge player_gauge;
    RaceValuePanel player_panel;
    RaceSplitTimeRow record_row;
    RaceTransitionGauge record_gauge;
    RaceValuePanel record_panel;
    short detail_label_x;
    unsigned char detail_label_reserved[2];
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

extern unsigned char g_race_block_base[88672];
extern MenuDataPair g_race_font_medium;
extern int g_race_hundredths_unit_text;
extern struct RaceRecord g_selected_race_text_record;
extern unsigned char g_arcade_tt_choice_4_enabled;
extern unsigned char g_race_type_selection;
extern struct CarModelResource *g_race_preview_icon_data[];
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

struct SlotItem;
struct SlotStyle;
extern void startTextSlotReveal(struct SlotItem *, int);
extern void startTextSlotFadeOut(struct SlotItem *slotData);
extern void showTextSlotImmediately(char *);
extern void drawTextWithFixedWidthDigitsRightAligned(KeyText *font, char *s, int x, int y, int spacing, int digitXOffset, int mode);
extern int drawNumericText(int font, char *s, int x, int y, int normalAdvance, int separatorAdvance, int addSignPadding, int decimalPointXOffset);
extern int measureNumericText(int unused, char *s, int normalAdvance, int separatorAdvance, int addSignPadding);
extern int format_lap_record_time(char *, unsigned int);
extern int measureSpacedText(KeyText *font, char *s, int spacing);
extern void updateTextSlotTimer(struct SlotItem *);
extern void menu_advance_gauge_transition(short *p);
extern void call_cd_stream_play_track(int);
extern void call_cd_stream_stop(void);
extern void push_page__9QuickMenuP12BaseMenuPage(TailMenu *, RacePage *);
struct KeyEntry;
struct KeyboardLayoutWords;
struct UiAnimEvent;
extern void initMenuChoiceList(struct KeyEntry *keyboard, struct KeyboardLayoutWords *layoutConfig);
extern void openTextEntryKeyboard(struct KeyEntry *);
extern void closeTextEntryKeyboard(struct KeyEntry *);
extern int handleMenuChoiceListInput(struct KeyEntry *, unsigned int *);
extern void play_menu_sfx(int index);
extern void drawSpacedTextCentered(KeyText *, const char *, int, int, int);
extern unsigned long *gpu_alloc_flat_polyline5(unsigned long *, unsigned int);
extern void initMenuList(struct UiAnimState *state_ptr, int (*callback)(int, struct UiAnimEvent *, int), int arg);
extern void startMenuListOpen(struct UiAnimState *);
extern void startMenuListClose(struct UiAnimState *);
extern int handleMenuListInput(struct UiAnimState *list, unsigned int *input);
extern void menu_clamp_selection(short *menu, int low, int high);
extern void menu_advance_rect_transition(short *p);
extern void menu_draw_centered_transition_rect(short *p, unsigned long *ot);
extern int menu_get_gauge_transition_level(short *);
struct ArcadeRing;
extern void initArcadeRingGeometry(struct ArcadeRing *ring, int unused_scale);
extern unsigned long *ot_alloc_sprite(unsigned long *ot, unsigned long rgb);
extern unsigned long *gpu_alloc_draw_mode(unsigned long *ot, int mode);
struct SlotMenuSource;
extern void slot_menu_init(struct SlotMenu *, struct SlotMenuSource *, int);
extern void slot_menu_open(struct SlotMenu *);
struct MenuSlotSet;
extern int slot_menu_update(struct MenuSlotSet *, unsigned int *);
extern void slot_menu_draw(struct SlotMenu *, unsigned long *, KeyText *);
extern void draw_ui_list(struct UiList *, unsigned long *);
extern void drawTextSlot(struct SlotItem *, unsigned long *, int, int, struct DrawFont *);
extern void initTextSlot(struct SlotItem *, struct SlotStyle *, char *);
extern void menu_draw_transition_gauge(short *gaugeData, unsigned long *draw, int x, int top);
struct SlotSet;
extern int get_lap_record_split_time(struct SlotSet *, int);
extern void format_clamped_hundredths(char *, unsigned int);
extern char *crt_strcat(char *dest, const char *src);
extern int crt_sprintf_gtos_alias(char *, const char *, ...);
extern char *strcpy(char *, const char *);

struct RaceStripFadeTimer;
struct RaceSplitTimeRowView;

void race_advance_strip_fade_timer(struct RaceStripFadeTimer *);
void race_draw_fading_strip(struct RaceStripFadeTimer *, unsigned long *, int, int);
void race_draw_value_panel(RaceValuePanel *, unsigned int *, int, int, KeyText *);
void race_draw_split_time_row(struct RaceSplitTimeRowView *, unsigned int, struct RaceSplitTextContext *, int, int, int);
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
    unsigned short clut;
    unsigned short texture_page;
    unsigned char texture_reserved[2];
    unsigned int modelData;
} RacePreviewDrawInfo;

struct RacePreviewScratch {
    struct RacePreviewTransformBlock block;
    unsigned int *next, *end;
    int x, y;
    unsigned char geometry_workspace[800];
    signed char state, mask;
    unsigned int a, b, tri, quad;
    unsigned short u, v;
};

struct RacePreviewModel {
    unsigned short x, y;
    int id;
    unsigned char model_reserved[1];
    unsigned char type;
};

struct RacePreviewCtx {
    unsigned char context_header[8];
    char *data;
};

struct RacePreviewView {
    unsigned char view_header[4];
    short screen[78];
    struct { int x, y, z; } pos;
    short rot[3];
    unsigned char rotation_reserved[14];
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
    unsigned char slot_tail[16];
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
    unsigned char flags_reserved[2];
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
    Vec3 *font;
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
    unsigned char bank_header[8];
    struct RaceLicenseInstructionRecord records[1][10];
};

struct RaceLicenseChoiceState {
    unsigned char preview_and_result_state[504];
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



struct RaceLicenseRankIconSize {
    unsigned short w, h;
};


struct RaceLicenseRankSprite {
    unsigned int xy, uv, size;
};

struct RaceLicensePrizeRect {
    short x, y, w, h;
};

struct RaceResultModeHeader {
    int header_word;
    int mode;
};

struct RaceLicenseAwardFlags {
    char first;
    unsigned char award_detail_bytes[43];
    char second;
};

struct PackedTableDirectory;
struct TableDirectory;
struct StrideTable;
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
extern MATRIX *matrix_postmultiply_transform(MATRIX *, MATRIX *);
extern void SetupModelClipParameters(struct Frustum *context, unsigned int scale, unsigned int precision, unsigned int shift);
extern unsigned int TestModelBoundsClip(struct Frustum *, SVECTOR *, SVECTOR *);
extern void render_visible_model_part(void *, void *);
extern MatrixRow *MultiplyRotationMatrices3x3(MatrixRow *, MatrixRow *, MatrixRow *);
extern long *matrix_set_identity(long *m);
extern MATRIX *matrix_rotate_local_x(MATRIX *, int);
extern MATRIX *matrix_rotate_local_z(MATRIX *, int);
extern void camera_setup_render_target(struct DrawArea *, MATRIX *, u_long *, int);
struct ArcadeRacingModel;
struct RingModel;
extern void initialize_four_wheel_transforms(struct ArcadeRacingModel *);
extern void drawArcadeRing(void *, unsigned long *, struct RingModel *, int, unsigned long);
extern unsigned long *ot_alloc_12word_packet(unsigned long *ot);
extern int measureTextSlotWidth(void *, void *);
extern int drawTextWithFixedWidthDigits(KeyText *, char *, int, int, int, int, int);
extern int measureTextWithFixedWidthDigits(KeyText *, char *, int, int);
extern unsigned long *enqueueTextureGlyphQuad(struct SpriteTile *, unsigned long *, unsigned long);
struct TextureState;
struct TextureGlyph;
extern struct TextureGlyph *findOrAllocateTextureGlyph(struct TextureState *, int);
extern void cache_texture_glyph_4bpp(short *, unsigned char *);
extern void glyph_rasterize_4bpp(void *, void *);
extern signed char *packed_directory_get_name_entry(struct PackedTableDirectory *group, int row);
extern char *stride_table_get_row(struct StrideTable *table, int index);
extern void build_packed_car_record(unsigned char *source, CarRecord *paint);
extern unsigned int crt_strcmp(const char *lhs, const char *rhs);
extern void menu_draw_fading_horizontal_arrow(unsigned char *, unsigned long *, int, int, int, int, int);
extern void resetTextureGlyphCache(struct TextureState *);
extern void texture_loader_rasterize_glyph_codes(struct TextureState *, const unsigned char *);
extern void menu_draw_gradient_box(unsigned long *, short *, int);
extern unsigned int append_ranking_table(struct RankingList *listAddress, struct RankingTable *tableAddress);
extern void gpu_dma_sync(void);
extern int processTextureRect(RECT *, u_short *, int);
struct CarModelResource;
extern void relocate_car_model_and_set_texture_page(struct CarModelResource *model_address, unsigned int page);
extern void transfer_texture_page_clut_bank(unsigned int clut_data, unsigned int texture_page, unsigned int clut_bank_index);
extern void blend_masked_clut_256(unsigned short *dst, unsigned short *src, unsigned int target_rgb, unsigned int blend_weight);
extern int find_rank_table_insert_index(unsigned int table_addr, unsigned int set_addr);

#endif
