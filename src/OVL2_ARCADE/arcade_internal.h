#ifndef OVL2_ARCADE_INTERNAL_H
#define OVL2_ARCADE_INTERNAL_H

#include "table_hook.h"
#include "vector_copy.h"
#include "rect.h"
#include "gradient_rect.h"
#include "menu_draw.h"
#include "menu_display.h"
#include "menu_list_api.h"
#include "race_key_text.h"
#include "record_view_entry.h"
#include "arcade_entry.h"
#include "arcade_record_menu.h"
#include "arcade_car_menu_api.h"
#include "arcade_menu_support.h"
#include "arcade_pair_state.h"
#include "arcade_record_flags.h"
#include "carprep_setup.h"
#include "arcade_cpp_abi.h"

struct ArcadeFontTable;
struct ArcadeCallback;
struct ArcadeFlags;
struct ArcadeLoader;
struct ArcadeSequence;
struct TextureState;
struct SpriteTile;
struct PanelSprite;
struct VolumeKey;
struct BitSet;

typedef struct ArcadeCallbackSlot {
    unsigned char _unk_0x00[0x70];
    char busy;
    int arg0;
    int arg1;
} ArcadeCallbackSlot;

typedef struct {
    unsigned short texturePage;
    unsigned char _unk_0x02[6];
    unsigned short x;
    unsigned short y;
    unsigned char u;
    unsigned char v;
    unsigned short clut;
    unsigned short width;
    unsigned short height;
} ArcadeMovieSprite;

struct ArcadeMovieFlags {
    signed char phase;
    signed char active;
    signed char stopRequested;
    signed char movieInitialized;
    void *movieInitData;
    short movieInitParam;
};

struct ArcadeOutline {
    unsigned long color;
    short x0, y0, x1, y1, x2, y2, x3, y3, x4, y4;
};

typedef struct {
    short first;
    short reserved;
    short second;
} ArcadeRecordPair;

struct ArcadeLapRecord {
    int time, splits[4], car;
    char name[1];
};

struct ArcadeLoadMeter {
    unsigned char _unk_0x00[12];
    int color;
    int size;
};

struct ArcadeRecordMenuPanel {
    unsigned char _unk_0x00[4];
    unsigned short fade_code;
    unsigned char _unk_0x06[18];
    short panelState;
};

struct ArcadeRecordCardMenuSlot {
    /* opaque-witness: slot_menu receives this 153-byte card-page stride as a
     * byte address; no nested field access is present in OVL2 callers. */
    unsigned char opaque_storage[153];
};

struct ArcadeRecordCardTransferSlot {
    /* opaque-witness: card transfer code passes each 181-byte stride through
     * resident card helpers; no nested field access is present in OVL2 callers. */
    unsigned char opaque_storage[181];
};

struct ArcadeRecordCardState {
    unsigned char reserved_prefix[12];
    short *cardPortStatuses;
    short selectedPort;
    unsigned char reserved_selection_context[18];
    unsigned char *errorMessage;
    unsigned char *primaryPrompt;
    unsigned char *secondaryPrompt;
    unsigned char reserved_prompt_context[28];
    short panelState;
    struct ArcadeRecordCardMenuSlot recordMenus[2];
    unsigned char unavailableCardMenu;
    /* opaque-witness: this card-page gap is not read or written by OVL2's
     * compiled callers; its retail stride is fixed by unavailableCardSelection. */
    unsigned char reserved_before_unavailable_selection[147];
    short unavailableCardSelection;
    struct ArcadeRecordCardTransferSlot transferSlots[2];
    void *cardBlock;
};

struct ArcadeEntryAvailabilityFlags {
    unsigned char a : 1, b : 1, c : 1;
};

struct ArcadeEntryModeState {
    unsigned char _unk_0x00[20];
    int mode;
    int flag;
};

struct ArcadeEntryModeContext {
    unsigned char _unk_0x00[228];
    unsigned char _unk_0xe4[228];
    struct ArcadeEntryModeState *entry;
};

struct ArcadeMenuTextStyle {
    Vec3 font;
    unsigned int flags;
    void *draw;
    unsigned int color;
};

struct ArcadeTextRef {
    struct ArcadeMenuTextStyle *text;
};

struct ArcadeMenuPageHeader {
    unsigned char _unk_0x00[8];
    void (*callback)(void *, void *);
    unsigned int color;
    char *title;
};

struct ArcadeMenuPageOwner {
    unsigned char _unk_0x00[226];
    unsigned char _unk_0xe2[226];
    struct ArcadeMenuTextStyle *text;
    struct ArcadeMenuPageHeader *page;
};

struct PairDirectory {
    int count;
    int offsets[1];
};

struct PairSprite {
    short x, y;
    unsigned char u, v;
    unsigned short clut;
    short w, h;
};

struct PairQuad {
    unsigned int color;
    short x0, y0; unsigned char u0, v0; unsigned short clut;
    short x1, y1; unsigned char u1, v1; unsigned short tpage;
    short x2, y2; unsigned char u2, v2; unsigned char _unk_0x1e[2];
    short x3, y3; unsigned char u3, v3; unsigned char _unk_0x26[2];
};

struct ArcadeEntryView {
    unsigned char _unk_0x00[4];
    unsigned short volume_entry;
    unsigned char _unk_0x06[2];
    int id;
    unsigned char _unk_0x0c[1];
    char index;
    char active;
    unsigned char _unk_0x0f[1];
    char loading;
    char loaded;
    int wheel_volume_file_index;
    unsigned char _unk_0x18[6];
    char model_ready;
    char texture_ready;
    char wheel_data_available;
    char changed;
    unsigned char _unk_0x22[2];
    int model_bytes_available;
    int size0;
    int texture_bytes_available;
    int size1;
    int wheel_bytes_available;
    int wheel_file_size;
    unsigned char _unk_0x3c[8];
    unsigned short *entry;
};

struct ArcadeCallback {
    unsigned char _unk_0x00[112];
    char active;
    void (*notify)(void *, int, int);
    void *context;
};

typedef struct {
    unsigned char active;
    unsigned char pending;
} ArcadeMenuLoaderState;

struct ArcadeBufferReadState {
    char active;
    char pending;
};

struct ArcadeCarLoaderBuffers {
    char *palette, *images;
    void *src0, *src1;
    unsigned short *work;
    void *scratch;
};

struct ArcadeCarLoaderScratchSlot {
    /* opaque-witness: each 251-byte decode scratch slot is passed to the
     * loader as a byte buffer; no field access exists in any owning build. */
    unsigned char opaque_data[251];
};

struct ArcadeCarLoaderCtx {
    unsigned char _unk_0x00[12];
    char page;
    unsigned char _unk_0x0d[4];
    char loaded;
    unsigned char _unk_0x12[6];
    char active;
    unsigned char _unk_0x19[1];
    char done;
    char stage;
    unsigned char _unk_0x1c[4];
    char available;
    unsigned char _unk_0x21[3];
    unsigned int count0, size0, count1, size1;
    unsigned char _unk_0x34[8];
    unsigned int offset;
    struct ArcadeCarLoaderBuffers buffers;
    struct ArcadeCarLoaderScratchSlot scratchSlots[4];
    short index;
};

struct ArcadeCarPaletteState {
    unsigned char _unk_0x00[12];
    char texture_page_index;
    char variant_index;
    unsigned char _unk_0x0e[3];
    char has_custom_wheels;
    unsigned char _unk_0x12[50];
    char *texture_buffer;
    unsigned char _unk_0x48[8];
    int wheel_tim;
};

struct ArcadeCarView {
    struct ArcadeEntryView selection;
    unsigned char _unk_0x48[164];
    unsigned char _unk_0xec[164];
    char model[132];
    char display[556];
    int state;
    short phase;
};

struct ArcadePreviewMatrix {
    short m[3][3];
    long t[3];
};

struct ArcadePreviewVector {
    long x, y, z;
};

struct ArcadePreviewModel {
    unsigned char active, flag1, flag2, flag3, flag4;
    unsigned short tpage, clut;
    unsigned char *data;
    struct ArcadePreviewMatrix coord;
    char work[64];
    struct ArcadePreviewMatrix local;
};

struct ArcadePreviewEntry {
    unsigned short tpage, clut;
    char rowMode[10], active;
    unsigned char _unk_0x0f[49];
    unsigned char *data;
    unsigned char _unk_0x44[20];
    char ring[1];
};

struct ArcadePreviewDrawTarget {
    unsigned char _unk_0x00[8];
    char *ot;
};

struct ArcadePreviewSettings {
    unsigned char _unk_0x00[4];
    struct Rect view;
    char work[148];
    struct ArcadePreviewVector position;
    short angle, tilt;
    unsigned char _unk_0xb0[16];
    struct Rect rect;
    short left, right, top, bottom, nearZ, farZ;
    char ring, blend;
    unsigned long color;
};

typedef struct {
    unsigned int model_buffer;
    unsigned int texture_buffer;
    unsigned int compressed_model;
    unsigned int compressed_textures;
    unsigned int wheel_tim;
    unsigned int inflate_scratch;
} ArcadeCarLoadBuffers;

typedef struct {
    int words[33];
} ArcadeGarageCarModel;

typedef struct {
    int reserved, color;
    ArcadeGarageCarModel model;
    int id, unused;
    unsigned short flags, value, code;
    unsigned char _unk_0x9a[10];
} ArcadeGarageCarRecord;

typedef struct {
    int count;
    ArcadeGarageCarRecord records[100];
} ArcadeGarageCarList;

struct ArcadeCourseEntryFlag {
    char rowMode[28];
    char flag;
    char tail[3];
};

struct ArcadeCourseItemDrawCtx {
    int listState;
    void *draw;
    short x, y, level, alternate, index;
    char *owner;
};

struct ArcadeCourseEntryHeader {
    int rowMode;
    char *name;
    short *data;
    unsigned int flags;
    unsigned int id;
    int reserved;
    int value;
};

struct ArcadeStylePanel {
    unsigned char _unk_0x00[4];
    short level;
    unsigned char _unk_0x06[18];
    short state;
};

struct ArcadeRecordMenuInitConfig {
    unsigned int work_buf;
    int title_ctx;
    void *card_ctx;
};

struct ArcadeGroupSaveEntry {
    signed char data[164];
};

struct ArcadeCourseGroupSaveData {
    /* opaque-witness: the preceding save sections are addressed only through
     * the fixed group-table base at 0x1418 by OVL2's compiled callers. */
    unsigned char reserved_prefix[0x1388];
    unsigned char reserved_group_header[144];
    struct ArcadeGroupSaveEntry groups[1][10];
};

struct ArcadeRankFlagBits {
    unsigned char b0 : 1;
    unsigned char b1 : 1;
    unsigned char b2 : 1;
};

struct ArcadeCourseRecordMeta {
    void *ptr;
    unsigned char _unk_0x04[4];
    int kind;
    int idx;
};

struct ArcadeRankFlagsSave {
    unsigned char _unk_0x00[184];
    struct ArcadeRankFlagBits flags[1];
};

struct ArcadeCourseRecordRow {
    char *label;
    char alternate, highlight, marker;
    int color;
    int index;
};

struct ArcadeCourseRecordListState {
    unsigned char _unk_0x00[20];
    short fade_duration;
    unsigned char _unk_0x16[14];
    short fade_timer;
    short fade_state;
    unsigned char _unk_0x28[4];
    unsigned int owner;
};

struct ArcadeCourseRecordListItemCtx {
    struct ArcadeCourseRecordListState *list;
    unsigned int ot;
    int input;
    short x;
    short y;
    short level;
};

struct RecordChoice {
    unsigned char flags, mode;
    short value;
    void *state;
    unsigned int *style, *image;
    int index;
};

struct ArcadeGlyphQuad {
    unsigned int color;
    short x0, y0; unsigned char u0, v0; unsigned short clut;
    short x1, y1; unsigned char u1, v1; unsigned short tpage;
    short x2, y2; unsigned char u2, v2; unsigned char _unk_0x1e[2];
    short x3, y3; unsigned char u3, v3; unsigned char _unk_0x26[2];
};

typedef struct {
    int id;
    short color;
} ArcadeRosterCar;

typedef struct {
    int primary_seed, secondary_seed;
#if GT2_HAS_ROSTER_VARIANT
    short setting;
#endif
    short mode, count;
    char name[64];
    ArcadeRosterCar cars[6];
} ArcadeRoster;

struct ArcadeSetupFlags {
    unsigned int enabled : 1;
    unsigned int mode : 2;
};

struct ArcadeScaledImage {
    unsigned char u, v;
    unsigned short clut;
    short width, height;
    unsigned short page;
};

typedef struct {
    short step;
    unsigned char _unk_0x02[4];
    short w, h, count;
    unsigned short flags;
    unsigned char _unk_0x0e[2];
    unsigned int leftColor;
    unsigned int rightColor;
    unsigned int fadeColor;
} ArcadeLayerElement;

struct ArcadeGradientFade {
    short step;
    unsigned char _unk_0x02[4];
    short w, h, count;
    unsigned short flags;
    unsigned char _unk_0x0e[2];
    unsigned char from0[4], from1[4], to[4];
};

typedef struct {
    unsigned short width;
    unsigned short height;
    unsigned int leftColor;
    unsigned int rightColor;
    unsigned int fadeColor;
    unsigned short duration;
    unsigned short flags;
} ArcadeLayerElementConfig;

struct ArcadeGraphInitParams {
    short x, y;
    signed char bytes[3];
    short shorts[3];
    int values[3];
    int font;
};

struct ArcadeGraphInitEntry {
    signed char state, delay;
    unsigned char _unk_0x02[4];
    short x, y;
    signed char bytes[3];
    unsigned char _unk_0x0d[3];
    int font;
    int values[3];
    short shorts[3];
    unsigned char _unk_0x26[10];
    short frame;
    unsigned char _unk_0x32[16];
    short loopEndFrame;
};

struct ArcadeGraph {
    signed char mode, duration;
    short x, y, w, h;
    signed char label_margin, spacing, size;
    unsigned char _unk_0x0f[3];
    void *font;
    unsigned char left[4], right[4], bottom[4];
    short limit, max_power, max_torque;
    unsigned char _unk_0x26[2];
    short *leftData, *rightData;
    short frame, maxLeft, countLeft, stepLeft, maxRight, countRight, stepRight, count, samples;
    short loopEndFrame;
};

struct ArcadeLineSegment {
    short x0, y0, x1, y1;
};

struct ArcadeGarageRawPage {
    short count;
    unsigned char _unk_0x02[2];
    unsigned char cars[100][164];
};

struct ArcadeGarageRawRecord {
    unsigned int first, second;
    ArcadeGarageCarModel data;
};

typedef struct {
    unsigned int flags;
    unsigned char _unk_0x04[156];
    unsigned int pos_x;
    unsigned int pos_y;
    unsigned int position;
    unsigned short angle;
    unsigned short phase;
    unsigned short roll;
    unsigned int extra0;
    unsigned int extra1;
    unsigned int extra2;
    unsigned short rect_x;
    unsigned short rect_y;
    unsigned short rect_w;
    unsigned short rect_h;
    short proj_left;
    unsigned short proj_right;
    unsigned short proj_top;
    short proj_bottom;
    unsigned short proj_near;
    unsigned short proj_far;
    unsigned char ring;
    unsigned char blend;
    unsigned int color;
} ArcadeCarPreviewState;

typedef struct {
    unsigned int xy;
    unsigned int uv_clut;
    unsigned int wh;
} ArcadeCarIconSpritePayload;

struct ArcadeMenuState {
    unsigned char _unk_0x00[20];
    int delay, mode, current, refresh, timer, wait;
};

struct ArcadeSavedMenuState {
    unsigned char _unk_0x00[20];
    int timer, delay, mode, refresh, wait;
};

struct ArcadePairMenuTimers {
    unsigned char _unk_0x00[20];
    int start, delay, prompt;
};

struct ArcadeCarSelection {
    unsigned char _unk_0x00[8];
    int id;
    char slot_state, index, ready, busy;
    unsigned char _unk_0x10[241];
    unsigned char _unk_0x101[241];
    unsigned char _unk_0x1f2[241];
    unsigned char _unk_0x2e3[241];
    char data[4];
};

struct ArcadeMenuContext {
    char before_input[420];
    int input[2][4];
    void *font;
    struct ArcadeMenuState *state;
    char page_stack[76];
    void *ot;
    char before_loaders[12];
    struct ArcadeCarSelection *sel[2];
    char before_preview[12];
    ArcadePairState preview[2];
};

struct ArcadeColorBox {
    short x, y, w, h;
    int color;
};

struct ArcadeSavedListPanel {
    unsigned char _unk_0x00[6];
    short selected;
    unsigned char _unk_0x08[12];
    short duration;
    unsigned char _unk_0x16[14];
    short timer, phase;
    unsigned char _unk_0x28[4];
    char *menu;
};

struct ArcadeSavedListRow {
    struct ArcadeSavedListPanel *panel;
    char *state;
    int recordData;
    short x, y, level;
    unsigned char _unk_0x12[2];
    char active;
};

struct ArcadeSelectionDialogHandler {
    unsigned char _unk_0x00[8];
    void (*fn)(unsigned int, unsigned int);
    char *state;
};

struct ArcadeCaptionWidget {
    unsigned char _unk_0x00[12];
    short flags;
    unsigned char _unk_0x0e[2];
    short x, y;
    int label;
    unsigned char _unk_0x18[8];
    char *text;
    char rest[8];
};

struct ArcadePairCarSelectionSlot {
    unsigned char _unk_0x00[10];
    short index, count;
    unsigned char _unk_0x0e[2];
    short active;
    short rest[11];
    char *items;
};

typedef struct {
    ArcadePanelListItem first[2];
    char weight_text[64];
    ArcadePanelListItem second[2];
    char power_text[128];
    ArcadePanelListItem third[2];
    char torque_text[128];
    short labelWidth, valueWidth;
    short last;
} ArcadePanelList;

struct ArcadePanelRow {
    short state;
    ArcadePanelListItem item;
    char *text;
};

struct ArcadeCarGraphStyle {
    short fields[8];
    int colors[3];
    void *font;
};

typedef struct {
    unsigned short x;
    unsigned short y;
    unsigned short width;
    unsigned short height;
} ArcadeRatingBarRect;

struct ArcadeCarPerformanceCurve {
    unsigned short power, power_rpm, torque, torque_rpm, scale, count;
    short rpm[16], hp[16], tq[16];
};

struct ArcadeCarSummary {
    unsigned char _unk_0x00[1];
    unsigned char code, rank, flags;
    short x, y, value;
};

struct ArcadeSummaryEntry {
    char data[10];
};

struct ArcadeCarSummaryTable {
    short count;
    short selected;
    void *src;
    struct ArcadeSummaryEntry items[100];
};

struct ArcadeSourceEntry {
    unsigned short data[82];
};

struct ArcadeSourceTable {
    short count;
    unsigned char _unk_0x02[2];
    struct ArcadeSourceEntry entries[100];
};

struct ArcadeTextStyle {
    unsigned char speed;
    unsigned char fadeCharsPerFrame;
    short delay;
    short shadowSpread;
    short hold;
    short fadeFrames;
    signed char spacing;
    unsigned char _unk_0x0b[1];
    unsigned short flags;
    signed char height;
    unsigned char _unk_0x0f[1];
    void *font_mode;
    unsigned int start;
    unsigned int end;
};

struct ArcadeTextItem {
    unsigned char speed;
    unsigned char fadeCharsPerFrame;
    short delay;
    short shadowSpread;
    short hold;
    short fadeFrames;
    signed char spacing;
    signed char height;
    unsigned short flags;
    unsigned char level;
    unsigned char _unk_0x0f[1];
    short x;
    short y;
    unsigned int start;
    unsigned int end;
    void *font_mode;
    const char *text;
    short timer;
    short duration;
    short length;
};

struct ArcadeCaptionDrawState {
    unsigned char speed, fadeCharsPerFrame;
    short delay, shadowSpread, hold, fadeFrames;
    signed char spacing, height;
    unsigned short size;
    unsigned char level;
    unsigned char _unk_0x0f[1];
    short x, y;
    unsigned char start[4], end[4];
    void *font_mode;
    char *text;
    short timer, duration, length;
};

struct ArcadeDrawFont {
    unsigned char _unk_0x00[8];
    unsigned char digit_width;
    unsigned char _unk_0x09[3];
    int mode;
    unsigned long *ot;
    int color;
    int glyph_state;
    unsigned char thick;
};

typedef struct {
    unsigned char _unk_0x00[36];
    unsigned short timer;
    unsigned short duration;
} ArcadeCaptionTimingView;

struct ArcadeChoiceMenuConfig {
    char *title, *options[2];
    unsigned char choice;
    unsigned short flags;
    signed char spacing;
    int font;
};

typedef struct {
    unsigned char _unk_0x00[6];
    unsigned short holdFrames;
    unsigned short effectFrames;
} ArcadeListCaptionTiming;

typedef struct {
    unsigned char _unk_0x00[8];
    unsigned short x;
    unsigned short y;
} ArcadeIconPositionView;

struct ArcadePanelIconStyle {
    unsigned char flags;
    unsigned char _unk_0x01[1];
    unsigned short count, first;
    unsigned char shade, peak;
    short spread;
    unsigned short scale;
};

/* Shared OVL2_ARCADE externs (excluding .bss-defined g_arcade_title_ctx_ptr / g_title_ctx_ptr) */
extern unsigned char g_arcade_car_load_buffer_2_p1[0x8000];
extern int g_arcade_entry_mode_stack_entry[21];
extern signed char g_arcade_menu_exit_action;
extern unsigned char g_overlay_transition_state[32];
extern ArcadeRoster g_arcadeRaceRoster;
extern int g_arcade_race_course_image_ptr, g_arcade_race_uses_garage_car;
extern RaceOpts g_race_options;
extern char *g_license_test_table_directory;
extern int table_directory_mode;
extern char *override_table_directory;
extern char g_arcade_power_unit_text[], g_arcade_torque_unit_text[], g_arcadeRpmAxisUnitText[];
extern const char g_arcadeEarlyJpPackedTextRecords[];
extern unsigned char g_arcade_early_jp_text_record_buffer[], g_title_confirmed_list_selection;
extern const char g_arcadeUsPackedTextRecords[];
extern unsigned char g_arcade_us_text_record_buffer[], g_arcade_text_record_index;
extern const char g_arcadeExtendedPackedTextRecords[];
extern unsigned char g_arcade_text_record_buffer[];
extern unsigned char g_race_block_base;
extern unsigned int g_volume_base_lba;
extern unsigned char sequence_master_volume_setting;
extern unsigned char g_arcade_bgm_sequence[0x2bc];
extern int sound_buffer_state;
extern char g_arcade_bgm_sequence_buffer[];
extern int g_arcade_movie_work;
extern int g_arcade_movie_sprite_enabled;
extern struct ArcadeFlags g_arcade_movie_player_state;
extern unsigned char g_arcade_racing_prim_buffer[];
extern struct ArcadeFontTable g_arcade_title_font_table;
extern struct ArcadeFontTable g_arcade_caption_font_table;
extern struct ArcadeFontTable g_arcade_ui_font_table;
extern struct ArcadeFontTable g_arcade_small_font_table;
extern char arcade_record_pair_value_format[];
extern char arcade_lap_record_missing_text[];
extern struct RecordViewEntry g_record_first, g_record_second, g_record_third;
extern struct RecordView *g_record_view;
extern unsigned char g_arcadeRecordDefaultPromptText[];
extern unsigned char g_arcadeEmptyGarageMessage[];
extern unsigned char g_arcadeRecordLoadedRecordsPromptText[];
extern unsigned char g_arcadeRecordConfirmLoadPromptText[];
extern unsigned char g_arcadeRecordCardReadErrorText[];
extern unsigned char g_arcadeRecordInvalidBlockErrorText[];
extern unsigned char g_arcadeRecordLoadingPromptText[];
extern unsigned char g_arcadeRecordSelectCardPortPromptText[];
extern unsigned char g_arcadeRecordUnavailableCardPromptText[];
extern unsigned char g_arcadeRecordCheckingCardPromptText[];
extern unsigned char g_arcadeRecordCardStatusErrorText[];
extern unsigned char g_arcadeRecordMissingSavePromptText[];
extern char g_arcade_record_item0_prompt[];
extern char g_arcade_record_shared_first_choice[];
extern char g_arcade_record_shared_second_choice[];
extern char g_arcade_record_item1_prompt[];
extern char g_arcade_record_item1_first_choice[];
extern char g_arcade_record_item1_second_choice[];
extern char g_arcade_record_item2_prompt[];
extern char g_arcade_record_item3_prompt[];
extern char g_arcade_record_item4_prompt[];
extern char g_race_result_slot_notice_first_choice[];
extern char g_race_result_slot_notice_second_choice[];
extern char g_arcade_record_gauge_label_0[];
extern char g_arcade_record_gauge_label_1[];
extern int g_arcade_entry_mode_flag;
extern short g_arcade_selected_entry_mode;
extern short g_arcade_entry_table_0_count;
extern short g_arcade_entry_table_1_count;
extern short g_arcade_entry_table_2_count;
extern short g_arcade_entry_table_3_count;
extern short g_arcade_entry_table_4_count;
extern short g_arcade_entry_table_5_count;
extern short g_arcade_entry_table_6_count;
extern int __vt_10ArcadeMenu;
extern short race_wheel_offsets_by_car_flags[];
extern short g_arcade_course_movie_delay_timer;
extern short g_arcade_course_pending_movie_command;
extern unsigned char g_arcade_course_selection_state[48];
extern unsigned char g_arcade_course_label_element_1[32];
extern unsigned char g_arcade_course_label_element_2[28];
extern char g_arcade_record_pair_labels[];
extern char g_arcade_lap_record_label[];
extern int g_arcade_early_jp_lap_record_label;
extern char g_arcade_early_jp_record_pair_labels[];
extern int g_arcade_course_rank_flags;
extern int g_arcade_second_record_option_enabled;
extern int gArcadeCourseRecordList[];
extern int g_arcade_course_record_dialog_config[];
extern unsigned char g_arcade_course_record_dialog[60];
extern short g_arcade_course_record_list_count;
extern unsigned int g_arcade_record_indexed_row_sprite[];
extern unsigned int g_arcade_record_indexed_row_alternate_sprite[];
extern unsigned int gArcadeRecordUnindexedRowSprite[];
extern unsigned int gArcadeRecordUnindexedAlternateRowSprite[];
extern unsigned int gArcadeRecordRankSprites[];
extern unsigned int gArcadeRecordAlternateBadgeSprite[];
extern unsigned int gArcadeRecordRowMarkerSprite[];
extern unsigned char gArcadeRecordTextAndBoxFadeBase[];
extern unsigned char gArcadeRecordSpriteFadeBase[];
extern unsigned char gArcadeRecordRowLabelColor[];
extern unsigned char gArcadeRecordRowBackgroundColor[];
extern unsigned char gArcadeRecordRowHighlightColor[];
extern unsigned char gArcadeRecordMarkerDefaultColor[];
extern unsigned char gArcadeRecordMarkerUpperRankColor[];
extern unsigned int gArcadeRecordRowBoxColors[];
extern struct RecordChoice g_arcade_record_option_choices[];
extern int g_arcade_record_options_list[];
extern unsigned int gArcadeRecordListPanelSprites[];
extern unsigned char gArcadeRecordListCaptionColor[];
extern char g_arcade_course_record_list_caption[];
extern short g_arcade_selected_record_option;
extern unsigned int g_arcade_record_menu_center_sprite[];
extern char g_arcade_course_record_dialog_label[];
extern char g_arcade_record_choice_0_icon[];
extern char g_arcade_record_choice_1_icon[];
extern char g_arcade_course_record_heading[];
extern char g_arcade_car_spec_strings[];
extern struct PanelImage g_arcade_car_icon_images[];
extern struct PanelIcon g_arcade_menu_panel_icons[22], g_arcade_pair_panel_icons[18];
extern char g_arcade_class_short_label_0[], g_arcade_class_short_label_1[], g_arcade_class_short_label_2[], g_arcade_class_short_label_3[];
extern char g_arcade_class_long_label_0[], g_arcade_class_long_label_1[], g_arcade_class_long_label_2[], g_arcade_class_long_label_3[], g_arcade_dirt_class_caption[];
extern char g_arcade_option_a_prompt[], g_arcade_option_a_choice_0[], g_arcade_option_a_choice_1[];
extern char g_arcade_option_b_prompt[], g_arcade_option_b_choice_0[], g_arcade_option_b_choice_1[];
extern char g_arcade_menu_strings_2_second_text[];
extern const char arcade_dirt_class[];
extern int g_arcade_unavailable_rating_text;
extern char g_arcade_car_rating_row_labels[];
extern const char g_arcade_empty_caption[];
extern int race_hud_label_font_style;

/* Shared OVL2_ARCADE & Resident functions */
void *gpu_alloc_flat_triangle(void *ot, long color);
void *gpu_alloc_flat_line_vertices(void *ot, unsigned int color);
void *gpu_alloc_flat_polyline5(void *ot, unsigned int color);
unsigned long *allocGradientQuad(unsigned long *ot);
struct PairQuad *allocSpritePrim(void *ot, unsigned int color);
int menu_alloc_textured_sprite(void *ot, unsigned int color);
void arcade_draw_band(void *orderingTable, void *bandRect);
void play_menu_sfx(int index);
int measureSpacedText(void *font, char *s, int spacing);
int drawSpacedTextRightAligned(void *font, char *s, int x, int y, int spacing);
void drawTextWithFixedWidthDigitsRightAligned(void *font, char *s, int x, int y, int spacing, int digitXOffset, int mode);
void drawNumericTextRightAligned(void *font, char *s, int x, int y, int a, int b, int c, int d);
int crt_sprintf_gtos_alias(char *out, const char *fmt, ...);
int crt_strcat(char *dst, char *src);
int menu_get_gauge_transition_level(void *gauge);
void menu_draw_transition_gauge(void *gauge, unsigned long *ot, int x, int y);
void menu_advance_gauge_transition(void *gauge);
void menu_draw_gradient_box(void *ot, void *box, int level);
void slot_menu_open(void *menu);
void slot_menu_begin_close(void *menu);
int slot_menu_update(void *menu, unsigned int *input);
void slot_menu_draw(void *menu, unsigned long *ot, void *text);
void slot_button_draw(void *dialog, void *ot, void *text);
int initMenuDialog(void *dialog, void *config);
void openMenuDialog(void *dialog);
int updateMenuDialog(void *dialog, void *input);
void startMenuDialogClose(void *dialog);
void menu_clamp_selection(void *list, int lo, int hi);
void menu_reset_meter_slots(void *meter);
void level_meter_update(void *meter, int value);
void level_meter_draw(void *meter, unsigned int *ot);
unsigned char *card_get_saved_best_records(void *a, void *b);
void card_copy_saved_best_records(int a, unsigned char *b);
void card_init_game_save_header(unsigned char *buffer);
int get_lap_record_split_time(struct ArcadeLapRecord *rec, int split);
int format_lap_record_time(char *out, unsigned int time);
void volume_read_file(int index, void *data);
int load_sequence_buffer_file(struct ArcadeSequence *seq, int index, int arg, int mode);
void init_sequence_buffer(struct ArcadeSequence *seq, char *buffer, int size);
int get_asset_pack_size(int index);
unsigned int volume_file_sector(int index);
struct VolumeKey *volume_find_pair_by_key(unsigned int key);
unsigned int volume_entry_sector(int index);
unsigned int volume_entry_size(int index);
unsigned int compute_name_key(const unsigned char *s);
unsigned int find_wheel_volume_file_index(unsigned int key);
unsigned int initialize_car_record_from_id(unsigned int key, unsigned int dest);
void build_packed_car_record(void *source, void *paint);
void on_pre_update__11psxViewLoop(void *loop);
int __23psxViewLoopDoubleBuffer(void *menu);
int arcade_try_register_callback(ArcadeCallbackSlot *slot, int callback_address, int callback_arg);
int cd_stream_poll_completion(void);
void cd_stream_reset(void);
int cd_stream_get_status(void);
int cd_stream_cmd(int cmd);
int transfer_texture_page_clut_bank(unsigned int a, unsigned int b, unsigned int c);
int place_tim_on_texture_page(unsigned int a, unsigned int b, unsigned int c);
int blend_masked_clut_256(void *dst, void *src, unsigned int a, unsigned int b);
void inflate_stream_start(void *src, void *dst, unsigned int chunk, void *scratch);
void relocate_car_model_and_set_texture_page(void *buf, int page);
void get_default_wheel_geometry_params(void *buf, void *front, void *rear);
void build_front_and_rear_wheel_geometry(void *buf, void *front, void *rear);
int processTextureRect(void *rect, void *src, int mode);
unsigned int set_palette_entry_from_rgb555(void *buf, int index, unsigned int rgb);
void matrix_set_identity(void *m);
void matrix_rotate_local_y(void *m, int angle);
void matrix_rotate_local_x(void *m, int angle);
void matrix_translate_local(void *m, void *v);
void projection_set_bounds(void *view, int l, int r, int t, int b, int near_z, int far_z);
void camera_setup_render_target(void *view, void *m, void *ot, int depth);
int compute_scaled_front_wheel_height_delta(unsigned char *data);
void initialize_four_wheel_transforms(void *model);
void render_vehicle_model_lod(void *view, void *model, int mode);
int find_course_index(unsigned int a, ...);
unsigned int arcade_get_work_buffer(void);
void arcade_menu_forward_movie_command(unsigned int movieCommand, int commandParameter);
void arcade_menu_request_movie_stop(int arg);
void arcade_menu_draw_movie_sprite(int unusedReceiver, int ot, int x, int y, int alpha);
void resetTextureGlyphCache(void *state);
void texture_loader_rasterize_glyph_codes(void *state, const unsigned char *entries);
struct SpriteTile *findOrAllocateTextureGlyph(struct TextureState *state, int code);
unsigned long *enqueueTextureGlyphQuad(struct SpriteTile *glyph, unsigned long *ot, unsigned long color);

int arcade_record_wait_initial_delay(int phase);
int arcade_record_handle_error_prompt(int phase, unsigned long *ot);
int arcade_record_select_card_port(int phase);
int arcade_record_check_card_status(int phase);
int arcade_record_handle_unavailable_card(int phase);
int arcade_record_handle_missing_save(int phase);
int arcade_record_confirm_load(int phase);
int arcade_record_read_card_block(int phase, unsigned int *ot);
int arcade_record_handle_load_result(int phase);

void *arcade_construct_menu(void *menu);
void arcade_menu_set_root_page(ArcadeMenuPageSetup *setup, unsigned int root_pages);
int exec__14ScreenViewLoop(void *loop);
void overlay_return(int id);
int disp_wait_vsync(int mode);
unsigned int next_seeded_random(int *seed);
void overlay_switch_to_entry(int id, ...);
void ovl1_title_entry(void);
void movie_entry_ending(int mode);
void race_session_overlay_entry(int mode);
void load_overlay_with_callback(const char *src, char *dest);
CarPrepEntry *GTMenuPreparePackedCarEntry(CarPrepList *, int, int, int, int, int, int, void *);
RaceSetup *GTMenuCreateRaceSetupFromEvent(int, int, RaceDef *, void *, CarPick *, void *, CarPick *);
char *packed_directory_get_name_entry(void *tables, int id);
RaceDef *packed_directory_find_row_by_name(void *tables, const char *name);
void copy_string_to_second_16byte_field(RaceSetup *setup, const char *name);
void set_session_course_by_key(RaceSetup *setup, int key);
void *get_current_course_record(void);
char *stride_table_get_row(void *table, int row);
void *resolve_packed_event_row(int index);
void arcade_draw_graph_panel_item(void *arg1, void *arg2, void *arg3);
void arcade_record_draw_color_swatches(ArcadeRecord *rec, unsigned long *ot, int x, int y);
void arcade_update_graph_panel_item(void *item);
void arcade_init_graph_panel_item(void *out, const void *in);
void arcade_begin_graph_panel_item_exit(unsigned int item);
void arcade_hide_graph_panel_item(unsigned int arg1);
void arcade_start_graph_panel_item(struct ArcadeGraph *item);
void arcade_format_power_text(char *dst, int val);
void arcade_record_set_entries(ArcadeRecord *rec, int count, const short *entries);
int GetCarPartOwnershipStatus(struct BitSet *data, int part);
void arcade_draw_gradient(unsigned long *ot, void *grad);
void drawFontGlyph(void *font, int c, int x, int y);
int getGlyphAdvance(void *font, int c, int next);
unsigned long *gpu_alloc_flat_quad(unsigned long *ot, unsigned long rgb);
void arcade_draw_image_xy_scaled(void *draw, void *image, int x, int y, int shade, int scale, int blend);

#endif
