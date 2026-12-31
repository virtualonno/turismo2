#ifndef OVL2_ARCADE_INTERNAL_H
#define OVL2_ARCADE_INTERNAL_H

#include "menu/screen_transition.h"

#include "arcade/arcade_movie_close.h"
#include "render/sprite_payload.h"

#include "car/table_hook.h"
#include "render/vector_copy.h"
#include "rect.h"
#include "render/gradient_rect.h"
#include "menu/menu_draw.h"
#include "menu/menu_display.h"
#include "menu/menu_list_api.h"
#include "race_ui/race_key_text.h"
#include "arcade/record_view_entry.h"
#include "arcade/arcade_entry.h"
#include "arcade/arcade_record_menu.h"
#include "arcade/arcade_car_menu_api.h"
#include "arcade/arcade_menu_support.h"
#include "arcade/arcade_pair_state.h"
#include "arcade/arcade_record_flags.h"
#include "car/carprep_setup.h"
#include "car/car_parts.h"
#include "car/packed_table_directory.h"
#include "arcade_cpp_abi.h"
#include "render/bitmap_font.h"
#include "arcade/arcade_font_table.h"
#include "render/textured_quad.h"
#include "car/packed_lookup_api.h"
#include "routine_api.h"
#include "render/resident_render_api.h"
#include "arcade/arcade_ring.h"
#include "car/engine_curve.h"
#include "car/wheel_geometry.h"

struct ArcadeCallback;
struct ArcadeFlags;
struct ArcadeLoader;
struct ArcadeSequence;
struct TextureState;
struct TextureGlyph;
struct SpriteTile;
struct SlotSet;
struct MenuSlotSet;
struct MenuDialogState;
struct UiAnimState;
struct SessionCourse;
struct PanelSprite;
struct VolumeKey;
struct BitSet;

typedef struct ArcadeCallbackSlot {
    struct PsxViewLoopDoubleBufferFields view;
    char busy;
    int callback_fn;
    int callback_arg;
} ArcadeCallbackSlot;

typedef struct {
    unsigned short texturePage;
    unsigned short prim_reserved;
    unsigned int color_tag;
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
    unsigned char *movieInitData;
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
    short x, y, step, height;
    int segments;
    int color;
    int size;
};

struct ArcadeRecordMenuPanel {
    short width, height;
    unsigned short fade_code;
    short reserved_flags;
    unsigned int colors[4];
    short panelState;
    unsigned short menuTransitionState;
};

struct ArcadeRecordHandlerState {
    unsigned char cardContext[12];
    short *cardPortStatuses;
    short selectedPort;
    unsigned char cardSelectionContext[18];
    unsigned char *errorMessage;
    unsigned char *primaryPrompt;
    unsigned char *secondaryPrompt;
    short textStyle;
    short delayFrames;
    struct ArcadeRecordMenuPanel menuPanel;
    ScreenSlot menus[5];
    struct ArcadeLoadMeter transferMeter;
    unsigned char transferContext[32];
    short transferStatus;
    unsigned short transferStatusFlags;
    unsigned char *cardBlock;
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
    /* This card-page context is not read or written by OVL2's compiled
     * callers; its retail stride is fixed by unavailableCardSelection. */
    unsigned char unavailable_selection_context[147];
    short unavailableCardSelection;
    struct ArcadeRecordCardTransferSlot transferSlots[2];
    unsigned char *cardBlock;
};

struct ArcadeEntryAvailabilityFlags {
    unsigned char a : 1, b : 1, c : 1;
};

struct ArcadeEntryModeContext {
    struct PsxViewLoopDoubleBufferFields view;
    signed char busy;
    int (*callback)(unsigned char *, int, int);
    unsigned char *callback_arg;
    ViewOtLayer layers[6];
    unsigned char pads[2][100];
    unsigned char input[32];
    char *text;
    struct ArcadeCountdown *entry;
};

struct ArcadeMenuTextStyle {
    Vec3 font;
    unsigned int flags;
    unsigned long *draw;
    unsigned int color;
};

struct ArcadeTextRef {
    struct ArcadeMenuTextStyle *text;
};

struct ArcadeMenuPageHeader {
    int (*init)(unsigned char *, int);
    int (*update)(unsigned char *, int);
    void (*callback)(unsigned char *, unsigned char *);
    unsigned int color;
    char *title;
};

struct ArcadeMenuPageOwner {
    struct PsxViewLoopDoubleBufferFields view;
    signed char busy;
    int (*callback)(unsigned char *, int, int);
    unsigned char *callback_arg;
    ViewOtLayer layers[6];
    unsigned char pads[2][100];
    unsigned char input[32];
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


struct ArcadeEntryView {
    unsigned short tpage;
    unsigned short clut;
    unsigned short volume_entry;
    unsigned short entry_reserved;
    int id;
    char texture_page_index;
    char index;
    char active;
    char initialized;
    char loading;
    char loaded;
    int wheel_volume_file_index;
    char callback_registered;
    char callback_pending;
    char ready_to_complete;
    char decode_stage;
    char owns_loader;
    char cancel_pending;
    char model_ready;
    char texture_ready;
    char wheel_data_available;
    char changed;
    int model_bytes_available;
    int size0;
    int texture_bytes_available;
    int size1;
    int wheel_bytes_available;
    int wheel_file_size;
    int inflate_offset;
    char *model_buffer;
    unsigned short *entry;
};

struct ArcadeCallback {
    struct PsxViewLoopDoubleBufferFields view;
    char active;
    void (*notify)(unsigned char *, int, int);
    unsigned char *context;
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
    unsigned char *src0, *src1;
    unsigned short *work;
    unsigned char *scratch;
};

struct ArcadeCarLoaderCtx {
    unsigned short tpage;
    unsigned short clut;
    unsigned short volume_entry;
    unsigned short entry_reserved;
    int car_id;
    char page;
    signed char variant_index;
    char load_complete;
    char load_initialized;
    char load_phase;
    char loaded;
    int wheel_volume_file_index;
    char active;
    char callback_pending;
    char done;
    char stage;
    char owns_loader;
    char cancel_pending;
    char model_ready;
    char texture_ready;
    char available;
    unsigned char palette_dirty;
    unsigned int count0, size0, count1, size1;
    unsigned int wheel_bytes_read, wheel_file_size;
    unsigned int offset;
    struct ArcadeCarLoaderBuffers buffers;
    ArcadeRing ring;
    CarRecord car_record;
    CarSettingsSpec spec;
    DynoCurve dyno;
    int compute_max_power;
    short index;
};

struct ArcadeCarPaletteState {
    unsigned short tpage;
    unsigned short clut;
    unsigned short volume_entry;
    unsigned short entry_reserved;
    int car_id;
    char texture_page_index;
    char variant_index;
    char load_complete;
    char load_initialized;
    char load_phase;
    char has_custom_wheels;
    int wheel_volume_file_index;
    char callback_registered;
    char callback_pending;
    char ready_to_complete;
    char decode_stage;
    char owns_loader;
    char cancel_pending;
    char model_ready;
    char texture_ready;
    char wheel_ready;
    unsigned char palette_dirty;
    int stream_progress[7];
    char *model_buffer;
    char *texture_buffer;
    char *compressed_model;
    char *compressed_texture;
    int wheel_tim;
};

struct ArcadeCarView {
    struct ArcadeEntryView selection;
    char *compressed_model;
    char *compressed_texture;
    unsigned short *wheel_tim;
    unsigned char *inflate_scratch;
    ArcadeRing ring;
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
    unsigned char active, material_variant, brake_lights, draw_shadow, gloss_intensity;
    unsigned short tpage, clut;
    unsigned char *data;
    struct ArcadePreviewMatrix coord;
    char work[64];
    struct ArcadePreviewMatrix local;
};

struct ArcadePreviewEntry {
    unsigned short tpage, clut;
    char rowMode[10], active;
    char load_initialized;
    char load_phase;
    char has_custom_wheels;
    int wheel_volume_file_index;
    char load_flags[10];
    int stream_progress[7];
    unsigned char *data;
    char *texture_buffer;
    char *compressed_model;
    char *compressed_texture;
    unsigned short *wheel_tim;
    unsigned char *inflate_scratch;
    char ring[1];
};

struct ArcadePreviewDrawTarget {
    short min_ot, max_ot;
    ViewOtLayer *next;
    char *ot;
};

struct ArcadePreviewSettings {
    unsigned int active_flags;
    struct Rect view;
    char work[148];
    struct ArcadePreviewVector position;
    short angle, tilt;
    short roll;
    int target_x, target_y, target_z;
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
    unsigned char part_flags[8];
    unsigned short finish_time;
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
    unsigned long *draw;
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
    short width, height;
    short level;
    short flags;
    unsigned int colors[4];
    short state;
};

struct ArcadeRecordMenuInitConfig {
    unsigned int work_buf;
    int title_ctx;
    short *card_ctx;
};

struct ArcadeGroupSaveEntry {
    signed char data[164];
};

struct ArcadeCourseGroupSaveData {
    unsigned char options[182];
    unsigned char options_align[2];
    unsigned char career[352];
    unsigned char course_records[128][36];
    struct ArcadeGroupSaveEntry groups[1][10];
};

struct ArcadeRankFlagBits {
    unsigned char b0 : 1;
    unsigned char b1 : 1;
    unsigned char b2 : 1;
};

struct ArcadeCourseRecordMeta {
    unsigned char *ptr;
    int entry_color;
    int kind;
    int idx;
};

struct ArcadeRankFlagsSave {
    unsigned char options[182];
    unsigned char options_align[2];
    struct ArcadeRankFlagBits flags[1];
};

struct ArcadeCourseRecordRow {
    char *label;
    char alternate, highlight, marker;
    int color;
    int index;
};

struct ArcadeCourseRecordListState {
    short count;
    unsigned short wrap_flags;
    short page_step;
    short cursor;
    short width, height, spacing, list_flags, x, y;
    short fade_duration;
    unsigned short flags;
    short next_row, row_timer, row_delay;
    unsigned char active;
    unsigned char active_align;
    short step, blink;
    short fade_timer;
    short fade_state;
    int (*callback)(int, void *, int);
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
    unsigned char *state;
    unsigned int *style, *image;
    int index;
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

typedef struct ArcadeLayerElement {
    short step;
    short start_frame, duration;
    short w, h, count;
    unsigned short flags;
    unsigned int leftColor;
    unsigned int rightColor;
    unsigned int fadeColor;
} ArcadeLayerElement;

struct ArcadeGradientFade {
    short step;
    short start_frame, duration;
    short w, h, count;
    unsigned short flags;
    unsigned char from0[4] __attribute__((aligned(4)));
    unsigned char from1[4];
    unsigned char to[4];
};

typedef struct ArcadeLayerElementConfig {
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
    short origin_x, origin_y;
    short x, y;
    signed char bytes[3];
    int font;
    int values[3];
    short shorts[3];
    short curve_align;
    short *left_data, *right_data;
    short frame;
    short curve_metrics[8];
    short loopEndFrame;
};

struct ArcadeGraph {
    signed char mode, duration;
    short x, y, w, h;
    signed char label_margin, spacing, size;
    Vec3 *font;
    unsigned char left[4], right[4], bottom[4];
    short limit, max_power, max_torque;
    short *leftData, *rightData;
    short frame, maxLeft, countLeft, stepLeft, maxRight, countRight, stepRight, count, samples;
    short loopEndFrame;
};

struct ArcadeLineSegment {
    short x0, y0, x1, y1;
};

struct ArcadeGarageRawPage {
    short count;
    short reserved;
    unsigned char cars[100][164];
};

struct ArcadeGarageRawRecord {
    unsigned int first, second;
    ArcadeGarageCarModel data;
};

typedef struct {
    unsigned int flags;
    struct DrawArea area;
    unsigned int pos_x;
    unsigned int pos_y;
    unsigned int position;
    unsigned short angle;
    unsigned short phase;
    unsigned short roll;
    unsigned int target_x;
    unsigned int target_y;
    unsigned int target_z;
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

typedef SpritePayload ArcadeCarIconSpritePayload;

struct ArcadeMenuState {
    int (*init)(unsigned char *, int);
    int (*update)(unsigned char *, int);
    void (*draw)(unsigned char *, unsigned char *);
    unsigned int banner_color;
    char *title;
    int delay, mode, current, refresh, timer, wait;
};

struct ArcadeSavedMenuState {
    int (*init)(unsigned char *, int);
    int (*update)(unsigned char *, int);
    void (*draw)(unsigned char *, unsigned char *);
    unsigned int banner_color;
    char *title;
    int timer, delay, mode, refresh, wait;
};

struct ArcadePairMenuTimers {
    int (*init)(unsigned char *, int);
    int (*update)(unsigned char *, int);
    void (*draw)(unsigned char *, unsigned char *);
    unsigned int banner_color;
    char *title;
    int start, delay, prompt;
};

struct ArcadeCarSelection {
    unsigned short tpage;
    unsigned short clut;
    unsigned short volume_entry;
    unsigned short entry_reserved;
    int id;
    char slot_state, index, ready, busy;
    char load_phase, has_custom_wheels;
    int wheel_volume_file_index;
    char load_flags[10];
    int stream_progress[7];
    char *model_buffer, *texture_buffer, *compressed_model, *compressed_texture;
    unsigned short *wheel_tim;
    unsigned char *inflate_scratch;
    ArcadeRing ring;
    CarRecord car_record;
    CarSettingsSpec spec;
    char data[4];
};

struct ArcadeMenuContext {
    struct PsxViewLoopDoubleBufferFields view;
    signed char busy;
    int (*callback)(unsigned char *, int, int);
    unsigned char *callback_arg;
    ViewOtLayer layers[6];
    unsigned char pads[2][100];
    int input[2][4];
    KeyText *font;
    struct ArcadeMenuState *state;
    int previous;
    int pages[16];
    signed char page_index;
    short trans_timer;
    signed char trans_reverse;
    unsigned long *ot;
    int update_count;
    int page_frames;
    struct ArcadeLoader loader;
    struct ArcadeCarSelection *sel[2];
    int car_load_slots[2];
    int asset_pack_ready;
    ArcadePairState preview[2];
};

struct ArcadeColorBox {
    short x, y, w, h;
    int color;
};

struct ArcadeSavedListPanel {
    short count;
    unsigned short wrap_flags;
    short page_step;
    short selected;
    short width, height, spacing, list_flags, x, y;
    short duration;
    unsigned short flags;
    short next_row, row_timer, row_delay;
    unsigned char active;
    unsigned char active_align;
    short step, blink;
    short timer, phase;
    int (*callback)(int, void *, int);
    char *menu;
};

struct ArcadeSavedListRow {
    struct ArcadeSavedListPanel *panel;
    char *state;
    int recordData;
    short x, y, level;
    short row_index;
    char active;
};

struct ArcadeSelectionDialogHandler {
    int (*init)(unsigned char *, int);
    int (*update)(unsigned char *, int);
    void (*fn)(unsigned int, unsigned int);
    char *state;
};

struct ArcadeCaptionWidget {
    Vec3 font;
    short flags;
    short x __attribute__((aligned(4)));
    short y;
    int label;
    unsigned int start_color, end_color;
    char *text;
    char rest[8];
};

struct ArcadePairCarSelectionSlot {
    short list_params[5];
    short index, count;
    short mode_flags;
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
    Vec3 *font;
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
    unsigned char kind;
    unsigned char code, rank, flags;
    short x, y, value;
};

struct ArcadeSummaryEntry {
    char data[10];
};

struct ArcadeCarSummaryTable {
    short count;
    short selected;
    struct ArcadeSourceTable *src;
    struct ArcadeSummaryEntry items[100];
};

struct ArcadeSourceEntry {
    unsigned short data[82];
};

struct ArcadeSourceTable {
    short count;
    short reserved;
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
    unsigned short flags;
    signed char height;
    Vec3 *font_mode;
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
    short x;
    short y;
    unsigned int start;
    unsigned int end;
    Vec3 *font_mode;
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
    short x, y;
    unsigned char start[4], end[4];
    Vec3 *font_mode;
    char *text;
    short timer, duration, length;
};

struct ArcadeDrawFont {
    unsigned char *glyph_data;
    unsigned char *glyph_offsets;
    unsigned char digit_width;
    int mode;
    unsigned long *ot;
    int color;
    int glyph_state;
    unsigned char thick;
};

typedef struct {
    unsigned char caption_style[32];
    char *text;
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
    unsigned char speed, fade_rate;
    short delay, shadow_spread;
    unsigned short holdFrames;
    unsigned short effectFrames;
} ArcadeListCaptionTiming;

typedef struct {
    short count, first;
    unsigned char flags;
    short spread;
    unsigned short x;
    unsigned short y;
} ArcadeIconPositionView;

struct ArcadePanelIconStyle {
    unsigned char flags;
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
extern int table_directory_mode;
extern struct TableDirectory *override_table_directory;
extern char g_arcade_power_unit_text[], g_arcade_torque_unit_text[], g_arcadeRpmAxisUnitText[];
extern const char g_arcadeEarlyJpPackedTextRecords[];
extern unsigned char g_arcade_early_jp_text_record_buffer[], g_title_confirmed_list_selection;
extern const char g_arcadeUsPackedTextRecords[];
extern unsigned char g_arcade_us_text_record_buffer[], g_arcade_text_record_index;
extern const char g_arcadeExtendedPackedTextRecords[];
extern unsigned char g_arcade_text_record_buffer[];
extern unsigned char g_race_block_base[88672];
extern unsigned int g_volume_base_lba;
extern unsigned char g_arcade_bgm_sequence[0x2bc];
extern char g_arcade_bgm_sequence_buffer[];
extern ArcadeMovie g_arcade_movie_work;
extern unsigned char g_arcade_movie_sprite_enabled;
extern struct ArcadeFlags g_arcade_movie_player_state;
extern unsigned char g_arcade_racing_prim_buffer[];
extern struct ArcadeFontTable g_arcade_title_font_table;
extern struct ArcadeFontTable g_arcade_caption_font_table;
extern struct ArcadeFontTable g_arcade_ui_font_table;
extern struct ArcadeFontTable g_arcade_small_font_table;
extern char arcade_record_pair_value_format[];
extern char arcade_lap_record_missing_text[];
extern struct RecordViewEntry g_record_first, g_record_second, g_record_third;
extern ScreenTransitionState *g_screen_transition_state;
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
extern struct ResidentBitmapFont race_hud_label_font_style;

/* Shared OVL2_ARCADE & Resident functions */
unsigned long *gpu_alloc_flat_triangle(unsigned long *ot, long color);
unsigned long *gpu_alloc_flat_line_vertices(unsigned long *ot, unsigned long rgb);
unsigned long *gpu_alloc_flat_polyline5(unsigned long *ot, unsigned int color);
unsigned long *allocGradientQuad(unsigned long *ot);
unsigned long *allocSpritePrim(unsigned long *ot, unsigned long color);
unsigned int *menu_alloc_textured_sprite(unsigned int *ot, unsigned int color);
void arcade_draw_band(unsigned long *orderingTable, struct GradientRect *bandRect);
void play_menu_sfx(int index);
int measureSpacedText(KeyText *font, char *s, int spacing);
void drawTextWithFixedWidthDigitsRightAligned(KeyText *font, char *s, int x, int y, int spacing, int digitXOffset, int mode);
int crt_sprintf_gtos_alias(char *out, const char *fmt, ...);
char *crt_strcat(char *dest, const char *src);
int menu_get_gauge_transition_level(short *gauge);
void menu_draw_transition_gauge(short *gauge, unsigned long *ot, int x, int y);
void menu_advance_gauge_transition(short *p);
void menu_draw_gradient_box(unsigned long *ot, short *box, int level);
struct SlotMenu;
struct SlotButton;
struct MenuDialog;
struct MenuDialogConfig;
void slot_menu_open(struct SlotMenu *menu);
void slot_menu_begin_close(struct SlotSet *menu);
int slot_menu_update(struct MenuSlotSet *menu, unsigned int *input);
void slot_menu_draw(struct SlotMenu *menu, unsigned long *ot, KeyText *text);
void slot_button_draw(struct SlotButton *dialog, unsigned long *ot, KeyText *text);
void initMenuDialog(struct MenuDialog *dialogStorage, struct MenuDialogConfig *configData);
unsigned int openMenuDialog(unsigned int dialogAddress);
struct MenuDialogState;
int updateMenuDialog(struct MenuDialogState *dialog, const unsigned int *input);
void startMenuDialogClose(struct MenuDialogState *dialog);
void menu_clamp_selection(short *menu, int low, int high);
struct ResidentSlots;
struct LevelMeter;
void menu_reset_meter_slots(struct ResidentSlots *meter);
void level_meter_update(struct LevelMeter *meter, int value);
unsigned int card_get_saved_best_records(unsigned int unused, unsigned int base);
void card_copy_saved_best_records(int a, unsigned char *b);
void card_init_game_save_header(unsigned char *buffer);
int get_lap_record_split_time(struct SlotSet *rec, int split);
int format_lap_record_time(char *out, unsigned int time);
unsigned int get_asset_pack_size(int id);
unsigned int volume_file_sector(int index);
unsigned int volume_entry_sector(int index);
unsigned int volume_entry_size(int index);
unsigned int compute_name_key(const unsigned char *s);
unsigned int find_wheel_volume_file_index(unsigned int key);
unsigned int initialize_car_record_from_id(unsigned int key, CarRecord *dest);
void build_packed_car_record(unsigned char *source, CarRecord *paint);
void on_pre_update__11psxViewLoop(void *loop);
int __23psxViewLoopDoubleBuffer(void *menu);
int arcade_try_register_callback(ArcadeCallbackSlot *slot, int callback_address, int callback_arg);
int cd_stream_poll_completion(void);
void cd_stream_reset(void);
int cd_stream_get_status(void);
int cd_stream_cmd(int cmd);
void transfer_texture_page_clut_bank(unsigned int clut_data, unsigned int texture_page, unsigned int clut_bank_index);
unsigned int place_tim_on_texture_page(unsigned int tim_address, unsigned int texture_page, unsigned int upload_clut);
void blend_masked_clut_256(unsigned short *dst, unsigned short *src, unsigned int target_rgb, unsigned int blend_weight);
struct InflateWorkspace;
int inflate_stream_start(unsigned char *in, unsigned char *out, unsigned int out_size, struct InflateWorkspace *workspace);
struct CarModelResource;
void relocate_car_model_and_set_texture_page(struct CarModelResource *model_address, unsigned int page);
void get_default_wheel_geometry_params(CarModelWheelDimensions *dimensions, WheelGeometryParams *front_params, WheelGeometryParams *rear_params);
void build_front_and_rear_wheel_geometry(unsigned int buf, short *front, short *rear);
int processTextureRect(RECT *rect, u_short *src, int mode);
unsigned int set_palette_entry_from_rgb555(unsigned int *palette, int index, unsigned int color);
long *matrix_set_identity(long *m);
MATRIX *matrix_rotate_local_x(MATRIX *m, int angle);
void camera_setup_render_target(struct DrawArea *view, MATRIX *m, u_long *ot, int depth);
struct ArcadeRacingModel;
void initialize_four_wheel_transforms(struct ArcadeRacingModel *model);
unsigned int arcade_get_work_buffer(void);
void arcade_menu_forward_movie_command(unsigned int movieCommand, int commandParameter);
void arcade_menu_request_movie_stop(int arg);
void arcade_menu_draw_movie_sprite(int unusedReceiver, int ot, int x, int y, int alpha);
void resetTextureGlyphCache(struct TextureState *state);
void texture_loader_rasterize_glyph_codes(struct TextureState *state, const unsigned char *entries);
struct TextureGlyph *findOrAllocateTextureGlyph(struct TextureState *state, int code);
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

int *arcade_construct_menu(int *menu);
void arcade_menu_set_root_page(int *setup, unsigned int root_pages);
int exec__14ScreenViewLoop(void *loop);
void overlay_return(int id);
int disp_wait_vsync(int mode);
unsigned next_seeded_random(unsigned *state);
void ovl1_title_entry(void);
void movie_entry_ending(int mode);
void race_session_overlay_entry(int mode);
void load_overlay_with_callback(const char *src, char *dest);
CarPrepEntry *GTMenuPreparePackedCarEntry(CarPrepList *, int, int, int, int, int, int, unsigned char *);
RaceSetup *GTMenuCreateRaceSetupFromEvent(int, int, RaceDef *, unsigned char *, CarPick *, unsigned char *, CarPick *);
signed char *packed_directory_get_name_entry(struct PackedTableDirectory *tables, int id);
void set_session_course_by_key(struct SessionCourse *setup, int key);
struct StrideTable;
char *stride_table_get_row(struct StrideTable *table, int row);
void arcade_draw_graph_panel_item(struct ArcadeGraph *item, unsigned long *orderingTable, KeyText *textContext);
void arcade_record_draw_color_swatches(ArcadeRecord *rec, unsigned long *ot, int x, int y);
void arcade_update_graph_panel_item(struct ArcadeGraph *item);
void arcade_init_graph_panel_item(struct ArcadeGraphInitEntry *out, const struct ArcadeGraphInitParams *in);
void arcade_begin_graph_panel_item_exit(unsigned int item);
void arcade_hide_graph_panel_item(unsigned int arg1);
void arcade_start_graph_panel_item(struct ArcadeGraph *item);
void arcade_format_power_text(char *dst, int val);
void arcade_record_set_entries(ArcadeRecord *rec, int count, const short *entries);
void arcade_draw_gradient(unsigned long *ot, struct GradientRect *grad);
struct GlyphText;
void drawFontGlyph(struct GlyphText *font, int c, int x, int y);
int getGlyphAdvance(struct GlyphText *font, int c, int next);
unsigned long *gpu_alloc_flat_quad(unsigned long *ot, unsigned long rgb);
void arcade_draw_image_xy_scaled(unsigned long *draw, struct ArcadeScaledImage *image, int x, int y, int shade, int scale, int blend);

#endif
