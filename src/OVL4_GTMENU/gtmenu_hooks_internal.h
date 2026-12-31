#ifndef GTMENU_HOOKS_INTERNAL_H
#define GTMENU_HOOKS_INTERNAL_H

#include "cd/volume_directory.h"
#include "car/table_hook.h"
#include "menu/menu_draw.h"
#include "gt2_crt.h"
#include "gt2_config.h"
#include "gt2_volume_ids.h"
#include "gt2_text_layout.h"
#include "gt2_units.h"
#include "gt2_race_config.h"
#include <memory.h>
#include <string.h>
#include "game_state.h"
#include "car/car_parts.h"
#include "menu/menu_display.h"
#include "menu/menu_list_api.h"
#include "menu/event_panel.h"
#include "menu/key_box.h"
#include <strings.h>
#include "gtmenu/gtmenu_credit_format.h"
#include "gtmenu/garage_list.h"
#include "gtmenu/gtmenu_panel_cursor.h"
#include "gtmenu/gtmenu_music.h"
#include "gtmenu/gtmenu_entries.h"
#include "menu/cursor_image.h"
#include "render/sprite_payload.h"
#include "gtmenu/gtmenu_hooks.h"
#include "render/polyline_box.h"
#include "routine_api.h"
#include "gtmenu/gtmenu_lookup.h"
#include "gtmenu/gtmenu_state_accessor.h"
#include "gtmenu_actions.h"
#include "gtmenu_storage.h"
#include "gtmenu/gtmenu_battle_work.h"
#include "render/resident_render_api.h"
#include "car/wheel_geometry.h"
#include "runtime/vsync_list.h"
#include "race/race_game_state.h"

extern CarSource g_gtmenu_car_parts_workspace;
extern unsigned char g_race_block_base[88672];

struct GTMenuCareerStatBlock {
    unsigned char arcade_course_flags[64];
    int total_days;
    unsigned int career_flags;
    unsigned int total_races;
    unsigned int total_wins;
    unsigned int num;
    unsigned int den;
    unsigned int split_credits_hi;
    unsigned int split_credits_lo;
    unsigned char event_nibbles[256];
};

struct GTMenuLicenseRecordSlot {
    unsigned char flags;
    signed char type;
    char rest[162];
};

struct BattleLoadWork {
    unsigned char entries[1500][6];
    short cur_step;
    short total_steps;
};

struct BattleResultList {
    int count;
    short slots[1500];
};

typedef ViewRect RowRect;
typedef struct { RowRect rect; int color, highlight_color; } RowBox;
typedef struct { short fields[3], selected; } RowList;
typedef struct { RowList *list; unsigned long *draw; int entry_state; short x, y, alpha; } RowContext;

struct GtMenuCursorRect {
    short x0;
    short y0;
    short x1;
    short y1;
    unsigned char kind;
    unsigned char group_byte;
    unsigned char state_byte;
    unsigned char flags;
};

typedef struct CursorImage GlyphImage;

typedef struct {
    short x, y;
    unsigned char u, v;
    unsigned short clut, width, height;
} GTMenuCenteredSprite;

struct GTMenuGradientSwatch {
    short x, y, w, h;
    unsigned int c0, c1;
};


struct GTMenuPreviewVector {
    long x, y, z;
};

struct GTMenuPreviewMatrix {
    short m[3][3];
    long t[3];
};

struct GTMenuPreviewModel {
    unsigned char active, material_variant, brake_lights, draw_shadow, shade;
    unsigned short tpage, clut;
    unsigned int *data;
    struct GTMenuPreviewMatrix coord;
    unsigned char work[64];
    struct GTMenuPreviewMatrix local;
};

struct GTMenuPreviewDrawCtx {
    short min_ot;
    short max_ot;
    ViewOtLayer *next;
    unsigned long *ot;
};

struct GTMenuPreviewTriple {
    unsigned int words[3];
};

typedef struct {
    unsigned int car_id;
    unsigned short early_fields[3];
    unsigned short dimensions_id;
    unsigned short engine_id;
    unsigned short drivetrain_id;
    unsigned short mid_fields[6];
    unsigned short racing_mod_id;
} GTMenuPreviewGarageSetupView;

typedef struct {
    unsigned short max_power;
    unsigned short power_rpm;
    unsigned short max_torque;
    unsigned short torque_rpm;
} GTMenuPreviewSpecRecordView;

typedef struct {
    unsigned short header[4];
    unsigned short length_mm;
    unsigned short width_mm;
} GTMenuPreviewTable3Row;

typedef struct {
    unsigned short header[2];
    unsigned short engine_type_text;
    unsigned short aspiration_text;
    unsigned short valvetrain_text;
    unsigned short engine_fields[17];
    unsigned short displacement_cc;
} GTMenuPreviewTable6Row;

struct GTMenuCarInfo {
    unsigned short type;
    unsigned int values[9];
    unsigned int id;
    unsigned int extra[4];
};

struct GTMenuPreUpdateContext {
    unsigned int *vtable;
    unsigned char *prev_loop;
    struct VsyncHook vsync_hook;
    int frame_interval;
    unsigned char init_frames;
    unsigned char cur_buf;
    unsigned char num_buffers;
    unsigned char mode_dirty;
    unsigned char vsync_wait;
    unsigned char async_draw;
    unsigned char interlaced;
    unsigned char disp_mode;
    unsigned char disp_enabled;
    ViewRect draw_rect;
    ViewRect disp_rect;
    ViewOtPool ot_pool;
    ViewPrimBuf prim_buf;
    int frame_time_start;
    int frame_time_end;
    short buf_y[2];
    signed char phase;
    signed char exit_flag;
    short dirty_frames;
    signed char cb_active;
    int (*cb)(void *, int, int);
    unsigned char *cb_arg;
    ViewOtLayer layers[3];
    unsigned char pad_storage[200];
    unsigned int pad_out[2][4];
    unsigned int input_reserved;
    short input_delay;
    unsigned int pending_model_id;
    unsigned int pending_base_car_id;
    unsigned int pending_color;
    unsigned int pending_garage_index;
    signed char pending_configure_countdown;
    signed char pending_use_wheels;
    unsigned int pending_wheel_code;
    unsigned int pending_garage_value;
    int pending_event_index;
    unsigned int pending_event_keep;
    signed char state;
    unsigned int pending_wheel_source;
    signed char wheel_update_pending;
    signed char wheel_offset_index;
    short active_list_mode;
    unsigned char cursor[300];
    GTMenuScene scene;
    unsigned int pre_update_start_tick;
    unsigned int pre_update_end_tick;
};

struct GTMenuSetupCopyRecord {
    unsigned int data[30];
    unsigned short setup_flags_word;
    unsigned char flags;
    unsigned char tail[9];
};

struct GTMenuPartLabelLayoutEntry {
    short index, first, x, y;
};

struct GTMenuCarCatalogEntry {
    unsigned int catalog_fields[15];
    unsigned short primary_name_idx;
    unsigned short secondary_name_idx;
};

struct GTMenuEventRowSpec {
    unsigned short event_key;
    unsigned short row;
    unsigned char event_fields[65];
    unsigned char flag;
};

struct GTMenuLicenseTestEntry {
    unsigned char flags;
    char result;
    unsigned char record_bytes[162];
};

typedef struct {
    unsigned char event_header[71];
    unsigned char license_req;
    unsigned char event_body[45];
    unsigned char requires_dirt_tires;
    unsigned char allowed_car_list_id;
    unsigned char drivetrain_req;
    unsigned short prize_1st;
    unsigned short prize_2nd;
    unsigned short prize_3rd;
    unsigned short prize_4th;
    unsigned short prize_5th;
    unsigned short prize_6th;
    unsigned int prize_cars[4];
    unsigned short entry_flags;
    unsigned short power_limit;
    unsigned short championship_bonus;
    unsigned char aspiration_req;
    unsigned char race_mod_req;
} GTMenuPackedEventRow;

struct GTMenuEventReqFlags {
    unsigned short bit0 : 1;
    unsigned short license : 3;
    unsigned short drivetrain : 3;
    unsigned short aspiration : 2;
    unsigned short race_mod : 2;
};

struct GTMenuEventReqBits {
    unsigned short bits;
};

struct GTMenuRaceFileEntry {
    const char *name;
    int value;
};

typedef struct {
    unsigned char bytes[GT2_GTMENU_RECORD_BYTES];
} GTMenuPanelTextRecord;

struct GTMenuDynamicPanelItem {
    short x, y, right, bottom;
    unsigned flags;
    char name[62];
    unsigned char type, slot;
};

typedef struct {
    unsigned short archive, texture, index, offsets;
} GTMenuPageFiles;

struct GTMenuItemCarEntry {
    int id;
    union { unsigned int word; signed char bytes[4]; } value;
};

typedef struct {
    short count;
    unsigned short selected;
} GTMenuItemPanelSelectionState;

struct GTMenuPanelKeyValueEntry {
    unsigned int key;
    unsigned int value;
};

struct GTMenuVolumeDirectory {
    unsigned int header[4];
    unsigned int offsets[1];
};

struct GTMenuRawPanelEntry {
    int words[19];
};

typedef struct {
    unsigned char *sector_buffer;
    unsigned char *dest;
    unsigned char *stripe_buffer;
    unsigned int bytes_read;
    int offset;
    int byte_count;
    unsigned int stripe_bytes;
    short x;
    short y;
    short width;
    short height;
    unsigned char phase;
    unsigned char received_sector;
} GTMenuTextureStreamState;

struct MenuTable29Entry {
    unsigned int id;
    unsigned short wheel_flags;
    unsigned char racing_wheel_color;
    unsigned char stock_wheel_color;
};

struct MenuCarData {
    unsigned int id;
    unsigned short car_fields[12];
    unsigned short row;
    unsigned short extra_fields[13];
    unsigned short index;
};

struct GTMenuGlyphTile {
    unsigned int tag, color;
    short x, y, w, h;
};

struct GTMenuGlyphSprite {
    unsigned int tag, color;
    short x0, y0;
    unsigned char u0, v0;
    unsigned short clut;
    short w, h;
};

struct GTMenuGroupSprite {
    unsigned int tag, color, xy;
    unsigned short uv, clut;
    unsigned int wh;
};

struct GTMenu;
struct CursorImage;
struct PanelSprite;
struct NibbleTable;

extern int g_gtmenu_text_indices[];
extern int g_gtmenu_total_race_count;
extern int g_gtmenu_total_win_count;
extern int g_gtmenu_event_code_count;
extern GarageSlot g_gtmenu_garage;
extern short gtmenu_garage_highlight_timer;
extern char g_gtmenu_display_power_format[];
extern int g_gtmenu_hundredths_format;
extern int g_gtmenu_panel_entry_count;
extern struct GTMenu *g_current_gt_menu;
extern struct CursorImage g_gtmenu_cursor_images[2];
extern struct CursorImage g_gtmenu_glyph_a[];
extern short race_wheel_offsets_by_car_flags[];
extern int g_gtmenu_requested_music_id;
extern short g_gtmenu_music_start_countdown;
extern short g_gtmenu_music_active;
extern struct MenuEvent g_gtmenu_event_records[248];
extern int g_gtmenu_event_eligible_car_ids[1000];
extern unsigned g_gtmenu_icons_24x24[][3], g_gtmenu_icons_40x26[][3], g_gtmenu_icon_16x20[];
extern int g_gtmenu_panel_flags;
extern char g_gtmenu_event_power_limit_format[];
extern signed char g_title_first_unlock_records[][164];
extern signed char g_title_second_unlock_records[][164];
extern signed char g_license_ic_rank_records[][164];
extern signed char g_license_ib_rank_records[][164];
extern signed char g_license_ia_rank_records[][164];
extern unsigned g_gtmenu_icon_40x24[], g_gtmenu_wide_icons_84px[][3];
extern unsigned char g_gtmenu_action_record[];
extern char g_gtmenu_car_dimension_format[], g_gtmenu_display_weight_format[], g_gtmenu_multiplied_displacement_format[], g_gtmenu_displacement_format[], g_gtmenu_power_ps_format[], g_gtmenu_power_rpm_format[], g_gtmenu_torque_format[];
extern unsigned g_gtmenu_icons_40x72[5][3];
extern char g_gtmenu_car_spec_label_0[];
extern char g_gtmenu_car_spec_label_1[];
extern char g_gtmenu_car_spec_label_2[];
extern char g_gtmenu_car_spec_label_3[];
extern char g_gtmenu_car_spec_label_4[];
extern unsigned char g_arcade_course_rank_flags[];
extern GTMenuPanelTextRecord g_gtmenu_panel_text_record;
extern unsigned char g_overlay_transition_state[32];
extern int g_gtmenu_active_panel_ptr;
extern unsigned char g_gtmenu_panel_music_selection;
extern int g_gtmenu_item_highlight_frame;
extern int g_gtmenu_item_panel_car_entries;
extern unsigned short g_archive_file_offset_indices[];
extern struct GTMenuVolumeDirectory g_volume_directory;
extern unsigned short g_cd_stream_sector_byte_offset;
extern char g_gtmenu_panel_entries[][76];
extern int g_gtmenu_car_variant_text_indices;
extern int g_gtmenu_car_variant_text_table;
extern int g_gtmenu_car_variant_text_is_byte_encoded;
extern struct TableDirectory *override_table_directory;
extern short g_gtmenu_current_garage_car_index;
extern unsigned char g_race_hud_second_record_base[];
extern short g_gtmenu_part34_variant_index;
extern int g_gtmenu_car_aspiration_code;
extern short g_gtmenu_car_race_mod_setting;
extern int g_race_prize_tally_total;
extern const char *g_gtmenu_sorted_event_names[248];
extern short g_gtmenu_event_name_char_index[256];
extern int g_gtmenu_event_directory;
extern int g_license_s_rank_records;
extern int g_gtmenu_panel_record_value_format;
extern short g_title_ctx_ptr;
extern struct GTMenuStateBox g_gtmenu_box_b;
unsigned int crt_strcmp(const char *lhs, const char *rhs);
int get_packed_record_nibble(struct NibbleTable *table, int index);
unsigned int get_loaded_packed_text_entry(unsigned int index);
unsigned int get_car_variant_values_and_codes(unsigned int car_code, unsigned short **values_out, unsigned char **codes_out);
int get_car_data_table_directory(void);
unsigned int *table_directory_find_entry_by_key(struct TableDirectory *table, int kind, unsigned int id);
unsigned next_seeded_random(unsigned *state);
int crt_sprintf_gtos_alias(char *buffer, const char *format, ...);
unsigned int menu_interpolate_color(const unsigned char *, const unsigned char *, int, int);
unsigned long *gpu_alloc_draw_mode(unsigned long *ot, int mode);
void menu_draw_gradient_box(unsigned long *, short *, int);
int ComputeSquareRoot(unsigned x, int fraction);
unsigned char *table_lookup_row(int table, int row);
unsigned int initialize_car_record_from_id(unsigned int id, CarRecord *record);
void drawSemiTransparentGradientRect(unsigned long *, struct GradientRect *);
unsigned long *gpu_alloc_flat_polyline5(unsigned long *ot, unsigned int color);
long *matrix_set_identity(long *m);
struct ArcadeRacingModel;
void initialize_four_wheel_transforms(struct ArcadeRacingModel *);
void volume_read_entry(int, void *);
struct CarModelResource;
void relocate_car_model_and_set_texture_page(struct CarModelResource *model_address, unsigned int page);
void get_default_wheel_geometry_params(CarModelWheelDimensions *, WheelGeometryParams *, WheelGeometryParams *);
void build_front_and_rear_wheel_geometry(unsigned int, short *, short *);
unsigned int load_wheel_file_by_code(unsigned int packed_wheel_code, unsigned int destination);
unsigned int place_tim_on_texture_page(unsigned int tim_address, unsigned int texture_page, unsigned int upload_clut);
unsigned int set_palette_entry_from_rgb555(unsigned int *, int, unsigned int);
int frame_timer_read(void);
void on_pre_update__11psxViewLoop(void *);
unsigned int adjust_clamped_eight_digit_total(unsigned int, unsigned int);
struct PartData;
struct PartRefs;
void build_car_part_refs_with_override(struct PartData *, struct PartRefs *, int, int);
int disp_wait_vsync(int);
signed char *packed_directory_get_name_entry(struct PackedTableDirectory *directory, int row);
unsigned int compute_name_key(const unsigned char *);
int format_lap_record_time(char *out, unsigned int time);
void load_overlay_with_callback(const char *src, char *dest);
int race_load_arc_data(int file, unsigned int buffer);
void gpu_dma_sync(void);
void gpu_load_image(void *rect, void *pixels, int flags);
int cd_stream_cmd(int);
unsigned int crt_memcpy(void *dst, const void *src, unsigned int size);
int gtmenu_texture_stream_sector_callback(unsigned int sector, unsigned int *header);
int table_directory_find_index_by_key(struct TableDirectory *group, int table, unsigned int key);
unsigned int get_asset_pack_size(int id);
unsigned int find_car_table_entry_index(unsigned int);
unsigned int find_car_variant_index(unsigned int table, unsigned int ch);

void GTMenuDrawInstalledPartLabels(unsigned long *context, int x, int y);
unsigned int GTMenuCountSetting16Upgrades(void);
unsigned int GTMenu_IsCurrentCarTurbo(void);
unsigned int GTMenu_IsCurrentCarModified(void);
unsigned int GTMenu_MeetsStockSettingsRequirement(void);
unsigned int GTMenu_HasCarModificationSetting(unsigned int car_id, CarRecord *settings);
unsigned char *GTMenu_BuildInitialCarPartFlags(unsigned int car_id, unsigned char *flags_out);
unsigned int count_available_setting_16_upgrades(unsigned char *car_state);
void build_selected_car_part_refs(struct PartData *parts, struct PartRefs *refs);
unsigned int GTMenu_IsCarTable17ValueBelowThree(unsigned int car_id);
unsigned int GTMenuGetIndexedDisplayText(unsigned int index);

void GTMenuQueueMusicChange(int track_id);
unsigned int GTMenuIsLicenseGroupComplete(unsigned int group);
int GTMenuGetHighestCompletedLicenseGroup(void);
int GTMenuGetEventLicenseIndex(int index);
int GTMenuGetEventPowerLimitByIndex(unsigned int index);
unsigned int GTMenuGetEventPrizeCredits(int index, int slot);
unsigned int GTMenuGetEventCreditValue(int index);

unsigned int GTMenuGetRaceCount(void);
unsigned int GTMenuGetWinCount(void);
unsigned int GTMenuGetWinPercentageHundredths(void);
unsigned int GTMenuGetRaceStatRatioHundredths(void);
int GTMenuGetCompletionPercentHundredths(void);
unsigned int GTMenuGetSavedSplitCredits(unsigned int *first, unsigned int *second);
int GTMenuGetGarageCarCount(void);
void GTMenuSumGarageCarCredits(unsigned int *high, unsigned int *low);
int GTMenuFindMostPowerfulGarageCarIndex(void);
int GTMenuCountLicenseTestsByGrade(int type);

void GTMenuCopyPreviewCarVariantText(CarPaletteState *preview, unsigned int dest);
unsigned int gtmenu_draw_centered_car_preview_sprite(CarPaletteState *preview, unsigned int ot, int center_x, int center_y);
void gtmenu_draw_car_color_swatches(CarPaletteState *preview, unsigned int ot, int x, int y);
void gtmenu_render_car_preview(CarPaletteState *state, struct GTMenuPreviewDrawCtx *draw, GTMenuPreviewCamera *camera);
void gtmenu_init_car_preview(CarPaletteState *state, const GTMenuCarPreviewConfig *config);
void gtmenu_ensure_current_garage_car_preview(CarPaletteState *data);
unsigned int gtmenu_get_preview_engine_text_first(CarPaletteState *preview);
unsigned int gtmenu_get_preview_engine_text_third(CarPaletteState *preview);
unsigned int gtmenu_get_preview_torque_rpm_text(CarPaletteState *preview);

void GTMenuDrawCurrentEventPanels(GTMenuScene *menu, unsigned int ot);
void GTMenuSwitchPanelEvent(GTMenuScene *panel, int index, unsigned int keep);
unsigned int GTMenuFindItemPanelCursorTarget(GTMenuScene *panel);
unsigned int GTMenuFindEntryPanelCursorTarget(GTMenuScene *panel);
void GTMenuApplyPendingPreviewColor(CarPaletteState *preview);

#endif
