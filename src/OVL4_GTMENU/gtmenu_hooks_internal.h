#ifndef GTMENU_HOOKS_INTERNAL_H
#define GTMENU_HOOKS_INTERNAL_H

#include "menu_draw.h"
#include "crt_string.h"
#include "gt2_config.h"
#include "gt2_volume_ids.h"
#include "gt2_text_layout.h"
#include "gt2_units.h"
#include "gt2_race_config.h"
#include <memory.h>
#include <string.h>
#include "game_state.h"
#include "car_parts.h"
#include "menu_display.h"
#include "menu_list_api.h"
#include "event_panel.h"
#include <strings.h>
#include "gtmenu_credit_format.h"
#include "garage_list.h"
#include "gtmenu_panel_cursor.h"
#include "gtmenu_music.h"
#include "gtmenu_entries.h"
#include "gtmenu_hooks.h"
#include "gtmenu_lookup.h"
#include "gtmenu_state_accessor.h"
#include "gtmenu_actions.h"
#include "gtmenu_storage.h"

extern CarSource g_gtmenu_car_parts_workspace;
extern unsigned char g_race_block_base;

struct GTMenuEventBattleWorkView {
    unsigned char _unk_0x00[2];
    unsigned short sort_key;
    unsigned char _unk_0x04[24];
    unsigned char prize_count;
    unsigned char before_steps[8971];
    unsigned short cur_step;
    unsigned short total_steps;
};

struct GTMenuCareerStatBlock {
    unsigned char _unk_0x00[0x50];
    unsigned int num;
    unsigned int den;
    unsigned int split_credits_hi;
    unsigned int split_credits_lo;
};

struct GTMenuLicenseRecordSlot {
    unsigned char _unk_0x00[1];
    signed char type;
    char rest[162];
};

struct GTMenuLicenseSaveView {
    unsigned char before_license_records[5144];
    struct GTMenuLicenseRecordSlot records[6][10];
};

struct BattleLoadWork {
    unsigned char entries[1500][6];
    short cur_step;
    short total_steps;
};

struct BattleEntry {
    unsigned char power_div10;
    unsigned char _unk_0x01[1];
    unsigned short key;
    short flags;
};

struct BattleWork {
    struct BattleEntry entries[1500];
    short cur_step;
    short total_steps;
    short slots[1500];
};

struct BattleResultList {
    int count;
    short slots[1500];
};

typedef struct { short x, y, w, h; } RowRect;
typedef struct { RowRect rect; int color, highlight_color; } RowBox;
typedef struct { short fields[3], selected; } RowList;
typedef struct { RowList *list; void *draw; int entry_state; short x, y, alpha; } RowContext;

struct GtMenuPanel {
    signed char active;
    int index, previous, older;
    int model_id, base_car_id;
    unsigned char _unk_0x18[16];
    char preview[1104];
    char animation[1];
};

struct GtMenuCursorRect {
    short x0;
    short y0;
    short x1;
    short y1;
    unsigned char _unk_0x08[3];
    unsigned char flags;
};

struct GlyphImage {
    unsigned uv, size;
    unsigned short page;
};

typedef struct {
    short x, y;
    unsigned char u, v;
    unsigned short clut, width, height;
} GTMenuCenteredSprite;

struct GTMenuGradientSwatch {
    short x, y, w, h;
    unsigned int c0, c1;
};

struct GTMenuPolyLineBox {
    unsigned int tag;
    short x0, y0;
    short x1, y1;
    short x2, y2;
    short x3, y3;
    short x4, y4;
};

struct GTMenuPreviewVector {
    long x, y, z;
};

struct GTMenuPreviewMatrix {
    short m[3][3];
    long t[3];
};

struct GTMenuPreviewModel {
    unsigned char active, flag1, flag2, flag3, shade;
    unsigned short tpage, clut;
    void *data;
    struct GTMenuPreviewMatrix coord;
    unsigned char work[64];
    struct GTMenuPreviewMatrix local;
};

struct GTMenuPreviewRenderState {
    unsigned short tpage, clut;
    unsigned char _unk_0x04[16];
    int fade;
    unsigned char _unk_0x18[4];
    signed char active;
    void *data;
    unsigned char _unk_0x24[8];
    char ring[312];
};

struct GTMenuPreviewDrawCtx {
    unsigned char _unk_0x00[8];
    unsigned long *ot;
};

struct GTMenuPreviewCameraView {
    short x, y, w, h;
    char work[148];
    struct GTMenuPreviewVector position;
    short angle1, angle2;
    unsigned char _unk_0xac[16];
    short left, top, width, height;
    short x0, x1, y0, y1, distance, far_clip;
    signed char show_ring, blend;
    unsigned long color;
};

struct GTMenuPreviewTriple {
    unsigned int words[3];
};

typedef struct {
    unsigned char _unk_0x00[10];
    unsigned short dimensions_id;
    unsigned short engine_id;
    unsigned short drivetrain_id;
    unsigned char _unk_0x10[12];
    unsigned short racing_mod_id;
} GTMenuPreviewGarageSetupView;

typedef struct {
    unsigned short max_power;
    unsigned short power_rpm;
    unsigned short max_torque;
    unsigned short torque_rpm;
} GTMenuPreviewSpecRecordView;

typedef struct {
    unsigned char _unk_0x00[8];
    unsigned short length_mm;
    unsigned short width_mm;
} GTMenuPreviewTable3Row;

typedef struct {
    unsigned char _unk_0x00[4];
    unsigned short engine_type_text;
    unsigned short aspiration_text;
    unsigned short valvetrain_text;
    unsigned char _unk_0x0a[34];
    unsigned short displacement_cc;
} GTMenuPreviewTable6Row;

struct GTMenuPreviewLoadState {
    unsigned char _unk_0x00[4];
    int model, texture;
    unsigned int id;
    signed char page, color;
    unsigned char _unk_0x12[2];
    int value;
    short width, height;
    char ready;
    signed char current;
    unsigned char _unk_0x1e[2];
    unsigned int *palette;
    unsigned char *images;
    unsigned short *work;
    unsigned char ring_work[314];
    unsigned char spec[448];
    unsigned char record[110];
    unsigned char info[1];
};

struct GTMenuCarInfo {
    unsigned short type;
    unsigned int values[9];
    unsigned int id;
    unsigned int extra[4];
};

struct GTMenuPreUpdateContext {
    unsigned char _unk_0x00[64];
    int frame_skip_counter;
    unsigned char _unk_0x44[46];
    short dirty_frames;
    signed char cb_active;
    unsigned char _unk_0x75[3];
    int (*cb)(void *, int, int);
    void *cb_arg;
    unsigned char _unk_0x80[24];
    unsigned int ot;
    unsigned char before_pending[260];
    unsigned int pending_model_id;
    unsigned int pending_base_car_id;
    unsigned int pending_color;
    unsigned int pending_garage_index;
    signed char pending_configure_countdown;
    signed char pending_use_wheels;
    unsigned char _unk_0x1b2[2];
    unsigned int pending_wheel_code;
    unsigned int pending_garage_value;
    int pending_event_index;
    unsigned int pending_event_keep;
    signed char state;
    unsigned char _unk_0x1c5[3];
    unsigned int pending_wheel_source;
    signed char wheel_update_pending;
    signed char wheel_offset_index;
    short active_list_mode;
    unsigned char cursor[300];
    unsigned char panel[40];
    unsigned char preview[1328];
    unsigned int pre_update_start_tick;
    unsigned int pre_update_end_tick;
};

struct GTMenuSetupCopyRecord {
    unsigned int data[30];
    unsigned char _unk_0x78[2];
    unsigned char flags;
    unsigned char tail[9];
};

struct GTMenuPartLabelLayoutEntry {
    short index, first, x, y;
};

struct GTMenuCarCatalogEntry {
    unsigned char _unk_0x00[60];
    unsigned short primary_name_idx;
    unsigned short secondary_name_idx;
};

struct GTMenuBuiltEventList {
    unsigned char _unk_0x00[2];
    short count;
    unsigned int hashes[6];
    short flags[6];
    char names[6][16];
};

struct GTMenuEventRowSpec {
    unsigned char _unk_0x00[2];
    unsigned short row;
    unsigned char _unk_0x04[65];
    unsigned char flag;
};

struct GTMenuLicenseTestEntry {
    unsigned char _unk_0x00[1];
    char result;
    unsigned char _unk_0x02[162];
};

typedef struct {
    unsigned char _unk_0x00[71];
    unsigned char license_req;
    unsigned char _unk_0x48[45];
    unsigned char requires_dirt_tires;
    unsigned char allowed_car_list_id;
    unsigned char drivetrain_req;
    unsigned short prize_1st;
    unsigned short prize_2nd;
    unsigned short prize_3rd;
    unsigned short prize_4th;
    unsigned short prize_5th;
    unsigned short prize_6th;
    unsigned char _unk_0x84[18];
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

struct GTMenuPanelCursorItem {
    unsigned char _unk_0x00[8];
    unsigned int flags;
    unsigned char _unk_0x0c[62];
    unsigned char group;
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
    unsigned char _unk_0x00[156];
    unsigned int pos_x;
    unsigned int pos_y;
    unsigned int pos_z;
    unsigned short pitch;
    unsigned short yaw;
    unsigned short roll;
    unsigned char _unk_0xae[2];
    unsigned int target_x;
    unsigned int target_y;
    unsigned int target_z;
    unsigned char _unk_0xbc[16];
    unsigned short distance;
    unsigned char _unk_0xce[2];
    unsigned char show_ring;
    unsigned char blend;
    unsigned char _unk_0xd2[2];
    unsigned int color;
} GTMenuPartStyleView;

struct GTMenuPanelInitBuffers {
    int a, b, c;
};

struct GtMenuEventPanel {
    char active;
    int index, previous, older, spare[2];
    unsigned int *result;
    int event, unused_slot, packet;
    char data[1320];
    short selection;
};

typedef struct {
    unsigned short archive, texture, index, offsets;
} GTMenuPageFiles;

struct GTMenuItemCarEntry {
    int id;
    unsigned int value;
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
    unsigned char _unk_0x04[2];
    unsigned char racing_wheel_color;
    unsigned char stock_wheel_color;
};

struct MenuCarData {
    unsigned int id;
    unsigned char _unk_0x04[24];
    unsigned short row;
    unsigned char _unk_0x1e[26];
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

typedef struct {
    unsigned int buffers[3];
    unsigned char texture_page;
    unsigned short clut, page;
} GTMenuCarPreviewConfig;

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
extern struct GlyphImage g_gtmenu_glyph_a[];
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
int get_packed_record_nibble(void *table, int index);
unsigned int get_loaded_packed_text_entry(unsigned int index);
unsigned int get_car_variant_values_and_codes(unsigned int car_code, void *values_out, void *codes_out);
int get_car_data_table_directory(void);
unsigned int *table_directory_find_entry_by_key(struct TableDirectory *table, int kind, unsigned int id);
unsigned int next_seeded_random(unsigned int *state);
int crt_sprintf_gtos_alias(char *buffer, const char *format, ...);
int buildCarSettingsFromRecord(void *record, void *out);
int buildCarSettingsTable(void *input, void *out);
unsigned int GetCarPartOwnershipStatus(unsigned int car, int part);
char *get_car_variant_trailing_data(int id);
int get_car_variant_value_by_code(int, int);
unsigned int menu_interpolate_color(const unsigned char *, const unsigned char *, int, int);
void drawAnimatedKeyBoxHighlight(void *, RowBox *, int);
unsigned long *gpu_alloc_draw_mode(unsigned long *ot, int mode);
void menu_draw_gradient_box(void *, RowBox *, int);
void DrawColoredBox(void *, int, RowRect *);
int ComputeSquareRoot(unsigned x, int fraction);
struct PanelSprite *ot_alloc_sprite(void *, unsigned);
void *resolve_packed_event_row(int model);
void *table_lookup_row(int table, int row);
unsigned int initialize_car_record_from_id(unsigned int id, void *record);
void build_packed_car_record_with_overrides(void *source, int *dest);
unsigned short compute_car_max_power(void *spec, unsigned short *dyno);
void drawSemiTransparentGradientRect(unsigned int, void *);
void *gpu_alloc_flat_polyline5(unsigned int, unsigned int);
void *matrix_set_identity(void *);
void *matrix_rotate_local_y(void *, int);
void *matrix_rotate_local_x(void *, int);
void *matrix_translate_local(void *, void *);
void projection_set_bounds(void *, int, int, int, int, int, int);
void camera_setup_render_target(void *, void *, void *, int);
int compute_scaled_front_wheel_height_delta(void *);
void initialize_four_wheel_transforms(void *);
void render_vehicle_model_lod(void *, void *, int);
void drawArcadeRing(void *, unsigned long *, void *, int, unsigned long);
unsigned short *volume_find_pair_by_key(unsigned int);
void volume_read_entry(int, void *);
void volume_read_entry_alt(int, void *);
void *tim_upload_clut_to_rect(void *, void *);
void *tim_upload_pixels_to_rect(void *, void *);
void relocate_car_model_and_set_texture_page(void *, int);
void get_default_wheel_geometry_params(void *, void *, void *);
void build_front_and_rear_wheel_geometry(void *, void *, void *);
void processTextureRect(void *, void *, int);
unsigned int load_wheel_file_by_code(unsigned int, void *);
unsigned int place_tim_on_texture_page(void *, int, int);
unsigned int set_palette_entry_from_rgb555(unsigned int *, int, unsigned int);
int frame_timer_read(void);
void on_pre_update__11psxViewLoop(void *);
unsigned int adjust_clamped_eight_digit_total(unsigned int, unsigned int);
void build_car_part_refs_with_override(void *, void *, int, int);
unsigned int encode_five_character_code(const char *);
int disp_wait_vsync(int);
struct CarSpec *packed_directory_find_row_by_name(void *directory, const char *name);
signed char *packed_directory_get_name_entry(void *directory, int row);
unsigned int compute_name_key(const unsigned char *);
int format_lap_record_time(char *out, unsigned int time);
int ot_layer_set_clip(void *layer, void *rect);
void load_overlay_with_callback(const void *src, void *dst);
int race_load_arc_data(int file, unsigned int buffer);
void volume_read_file_alt(int, char *);
void gpu_dma_sync(void);
void gpu_load_image(void *rect, void *pixels, int flags);
int cd_stream_cmd(int);
unsigned int crt_memcpy(void *dst, const void *src, unsigned int size);
int gtmenu_texture_stream_sector_callback(unsigned int sector, unsigned int *header);
int table_directory_find_index_by_key(unsigned int, unsigned int, unsigned int);
unsigned int get_asset_pack_size(int id);
unsigned int find_car_table_entry_index(unsigned int);
unsigned int find_car_variant_index(unsigned int table, unsigned int ch);

void GTMenuDrawInstalledPartLabels(void *context, int x, int y);
unsigned int GTMenuCountSetting16Upgrades(void);
unsigned int GTMenu_IsCurrentCarTurbo(void);
unsigned int GTMenu_IsCurrentCarModified(void);
unsigned int GTMenu_MeetsStockSettingsRequirement(void);
unsigned int GTMenu_HasCarModificationSetting(unsigned int car_id, void *settings);
unsigned int GTMenu_BuildInitialCarPartFlags(unsigned int arg1, void *arg2, unsigned int arg3, unsigned int arg4);
unsigned int GTMenu_IsCarTable17ValueBelowThree(unsigned int arg1);
unsigned int GTMenuGetIndexedDisplayText(unsigned int index);

void GTMenuQueueMusicChange(int arg1);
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

void GTMenuCopyPreviewCarVariantText(CarPaletteState *state, unsigned int arg2);
unsigned int gtmenu_draw_centered_car_preview_sprite(CarPaletteState *preview, unsigned int ot, int center_x, int center_y);
void gtmenu_draw_car_color_swatches(CarPaletteState *preview, unsigned int ot, int x, int y);
void gtmenu_render_car_preview(void *state, void *draw, void *camera);
unsigned int gtmenu_init_car_preview(unsigned char *state, const GTMenuCarPreviewConfig *config);
void gtmenu_ensure_current_garage_car_preview(void *data);
unsigned int gtmenu_get_preview_engine_text_first(CarPaletteState *preview);
unsigned int gtmenu_get_preview_engine_text_third(CarPaletteState *preview);
unsigned int gtmenu_get_preview_torque_rpm_text(CarPaletteState *preview);

void GTMenuDrawCurrentEventPanels(unsigned char *menu, unsigned int ot);
struct GtMenuEventPanel;
void GTMenuSwitchPanelEvent(struct GtMenuEventPanel *panel, int index, unsigned int keep);
unsigned int GTMenuFindItemPanelCursorTarget(void *panel);
unsigned int GTMenuFindEntryPanelCursorTarget(void *panel);
void GTMenuApplyPendingPreviewColor(CarPaletteState *preview);

#endif
