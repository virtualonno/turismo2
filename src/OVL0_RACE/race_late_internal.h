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
    unsigned short field_0xa;
    unsigned char pad_0xc[2];
    unsigned short field_0xe;
    unsigned char pad_0x10[28];
    unsigned short field_0x2c;
} RaceSettingsOpenState;

typedef struct {
    unsigned char pad_0x0[14];
    unsigned short field_0xe;
    unsigned char pad_10[4];
    unsigned short field_14;
    unsigned char pad_16[2];
    unsigned short field_0x18;
    unsigned char pad_0x1a[18];
    unsigned short field_0x2c;
} RaceSettingsCloseState;

typedef struct {
    char pad_00[28];
    short field_1c;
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

#endif
