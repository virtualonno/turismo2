#ifndef RESIDENT_INTERNAL_H
#define RESIDENT_INTERNAL_H

#include "pad/pad_calibration.h"
#include "render/vector_copy.h"
#include "menu/level_meter.h"
#include "render/resident_render_api.h"
#include "car/car_prep_entry.h"

struct model_hdr {
    unsigned char pad_0x0[24];
    unsigned short clip_precision;
    unsigned short clip_scale;
};

struct UiAnimState;
struct UiAnimEvent;
struct UiList;
struct GlyphText;

struct TrackName {
    char *name;
};

struct KeyboardLayoutWords {
    int w[5];
};

struct KeyboardGaugeWords {
    int w[7];
};

struct KeyboardListWords {
    int w[13];
};

struct VsyncList;
struct VsyncHook;
struct StreamDriver;

extern unsigned char pad_analog_button_bit_map[32];

extern unsigned char cd_bcd_to_binary_table[];
extern unsigned char cd_binary_to_bcd_table[];
extern unsigned int cd_stream_ring_sector_callback(unsigned int sector);
extern unsigned char *cd_stream_wait_for_sector(void);
extern void cd_stream_pop_sector(void);
extern void cd_stream_reset_ring(void);

extern unsigned long *g_prim_buf_ptr;
extern unsigned int *g_prim_buf_end;
extern short gt_sin_tbl[];
extern char _edata[];
extern char _fbss[];

extern unsigned short *get_course_entry(int course_id);
extern unsigned int card_sector_checksum(const unsigned int *words);
extern unsigned long *allocGradientQuad(unsigned long *ot);
extern unsigned long *gpu_alloc_draw_mode(unsigned long *ot, int mode);
extern unsigned long *gpu_alloc_flat_line_vertices(unsigned long *ot, unsigned long rgb);
extern unsigned long *gpu_alloc_flat_quad(unsigned long *ot, unsigned long rgb);
extern unsigned long *gpu_alloc_flat_triangle(unsigned long *ot, long color);
extern unsigned int menu_interpolate_color(const unsigned char *start, const unsigned char *end, int step, int total);
extern void vsync_list_add(struct VsyncList *list, struct VsyncHook *hook);

extern int crt_sprintf_gtos_alias(char *dst, const char *fmt, ...);
extern void drawSpacedTextCentered(KeyText *font, const char *s, int x, int y, int spacing);
extern int drawTextWithFixedWidthDigits(KeyText *font, char *s, int x, int y, int spacing, int offset, int mode);
extern int measureTextWithFixedWidthDigits(KeyText *font, char *s, int spacing, int mode);
extern int measureSpacedText(KeyText *font, char *s, int spacing);
extern void drawFontGlyph(struct GlyphText *font, int c, int x, int y);
extern void initKeyText(KeyText *text, int style);
extern void applyFontStyle(Vec3 *destination, Vec3 *source);
extern void play_menu_sfx(int index);

struct ResidentSlots;
extern void menu_reset_meter_slots(struct ResidentSlots *meter);
extern void level_meter_update(struct LevelMeter *meter, int remaining);
extern void menu_draw_transition_gauge(short *gauge, unsigned long *draw, int x, int top);
extern int menu_get_gauge_transition_level(short *gauge);
extern void startMenuListOpen(struct UiAnimState *state);
extern void initMenuList(struct UiAnimState *state, int (*callback)(int, struct UiAnimEvent *, int), int arg);
extern int handleMenuListInput(struct UiAnimState *list, unsigned int *input);
extern void menu_advance_gauge_transition(short *p);
extern void setMenuListCursor(struct UiAnimState *state, int index);
extern void draw_ui_list(struct UiList *list, unsigned long *ot);

extern unsigned int card_has_replay_file(unsigned char *unused, int port);
extern unsigned char *card_find_dir_entry(int port, const char *name);
extern unsigned int card_begin_file_transfer(int command, int port, const char *name, unsigned char *buffer, int offset, int size, unsigned short *arg);

struct GearRatioBoundsState;
extern void process_gear_ratio_bounds(struct GearRatioBoundsState *state, unsigned short *ratios, unsigned short *min_ratios, unsigned short *max_ratios);
extern void SetupModelClipParameters(struct Frustum *context, unsigned int scale, unsigned int precision, unsigned int shift);

struct SlotItem;
struct SlotStyle;
struct SlotSet;
struct SlotMenu;
struct TextureGlyph;
struct TextureState;
extern void *DMACallback(int dma, void (*func)(void));
extern struct TextureGlyph *findOrAllocateTextureGlyph(struct TextureState *state, int code);
extern void gpu_dma_sync(void);
extern void initTextSlot(struct SlotItem *slot, struct SlotStyle *style, char *text);
extern void startTextSlotReveal(struct SlotItem *slot, int duration);
extern void startTextSlotFadeOut(struct SlotItem *slotData);
extern void updateTextSlotTimer(struct SlotItem *slot);
extern void slot_menu_open(struct SlotMenu *menuData);
extern void slot_menu_begin_close(struct SlotSet *set);
extern void slot_menu_draw(struct SlotMenu *menu, unsigned long *ot, KeyText *keyText);
extern void startMenuListClose(struct UiAnimState *list);
extern void transition_reset_glyph_cache(void);
extern void transition_cache_glyph_codes(unsigned int glyphCodesAddress);

extern const unsigned char g_empty_menu_text[];

struct PartData;
struct PartRefs;
struct TableDirectory;
struct ReplayDirectory;
struct ReplayEntry;
struct BarRange;
struct KeyEntry;
struct MenuDrawArgs;
struct SlotMenuSource;
struct TransitionTriple;
struct MenuSliderResetState;
struct DebugTextContext;
struct InstBank;
struct EngineSampleBank;

extern struct DebugTextContext g_debug_text_context;
extern struct TableDirectory *override_table_directory;
extern int table_directory_mode;
extern unsigned short packed_table_file_indices[][5];

extern void build_selected_car_part_refs(struct PartData *, struct PartRefs *);
extern int table_directory_find_index_by_key(struct TableDirectory *group, int table, unsigned int key);
extern void build_packed_car_record(unsigned char *source, CarRecord *paint);
extern void build_packed_car_record_with_overrides(unsigned char *source, CarRecord *dest);
extern unsigned int GetGameSaveBlockCount(unsigned char *unused_save);
extern void slot_menu_init(struct SlotMenu *, struct SlotMenuSource *, int);
extern void resetMenuSlider(struct MenuSliderResetState *);
extern int replay_menu_row_callback(int, struct MenuDrawArgs *, int);
extern void initMenuChoiceList(struct KeyEntry *, struct KeyboardLayoutWords *);
extern int find_course_index(int course_id);
extern unsigned int card_start_replay_directory_read(unsigned int directory_address, int port);
extern unsigned int ValidateReplayDirectory(struct ReplayDirectory *dir);
extern unsigned int countUsedSectors(unsigned int sector_table_address);
extern void menu_draw_range_bar(struct BarRange *, unsigned long *, int, int, int, int, int);
extern unsigned int WriteReplayDirectoryEntry(struct ReplayDirectory *, int, struct ReplayEntry *, const unsigned char *, unsigned int, short *);
extern unsigned int card_start_replay_file_creation(unsigned char *header, int port);
extern unsigned int card_start_replay_entry_read(struct ReplayDirectory *directory_buffer, int port, int index, unsigned char *buffer, unsigned short *blocks);
extern unsigned int ReadReplayDirectoryEntryData(struct ReplayDirectory *directory_address, int entry_index, unsigned int data_address);
extern void unpack_race_replay(unsigned int src, int player);
extern void TransposeMatrix3x3(short [3][3], MATRIX *);
extern void TransformLongVector3x3(long *, short [3][3], long *);
extern int ComputeSquareRoot(unsigned x, int fraction);
extern unsigned int get_asset_pack_size(int id);
extern struct InstBank *inst_bank_relocate(struct InstBank *b, unsigned int spu_addr);
extern struct EngineSampleBank *engine_bank_relocate(struct EngineSampleBank *b, unsigned int spu_addr);
extern void dma_wait_spu(void);
extern void race_reset_lap_log(unsigned int log_addr);
extern void render_vehicle_model_with_clip_parameters(void *model);
extern unsigned int card_get_saved_best_records(unsigned int unused, unsigned int base);
extern short g_wheel_key_table_count __attribute__((section(".sbss")));
extern short g_engine_id_table_count __attribute__((section(".sbss")));
extern int g_car_info_entry_count __attribute__((section(".sbss")));
extern unsigned short g_course_map_base_file_index;
extern unsigned short g_course_map_entry_count;

struct TitleMenuRecord;
extern unsigned char *g_title_load_state_ptr;
extern unsigned char g_titleLoadContinuePromptText[];
extern unsigned int g_title_menu_default_line_text[1];
extern unsigned char g_titleLoadReplayPromptText[], g_titleLoadGT1PromptText[];
extern unsigned char g_arcadeRecordConfirmLoadPromptText[];
extern unsigned char g_arcadeRecordCardReadErrorText[], g_titleLoadGT1ChecksumErrorText[];
extern struct TitleMenuRecord g_title_menu_record_b;
extern unsigned char g_titleLoadStandardCardSlotHeaderText[] __asm__("g_titleLoadMode0CardSlotHeaderText");
extern unsigned char g_titleLoadReplayCardSlotHeaderText[] __asm__("g_titleLoadMode1CardSlotHeaderText");
extern unsigned char g_titleLoadGT1CardSlotHeaderText[], g_arcadeRecordSelectCardPortPromptText[];
extern unsigned char g_arcadeRecordCheckingCardPromptText[], g_arcadeRecordCardStatusErrorText[];
extern unsigned char g_arcadeRecordUnavailableCardPromptText[];
extern unsigned char g_titleLoadGT1MissingSavePromptText[], g_arcadeRecordMissingSavePromptText[];

#endif
