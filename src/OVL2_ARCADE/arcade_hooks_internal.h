#ifndef ARCADE_HOOKS_INTERNAL_H
#define ARCADE_HOOKS_INTERNAL_H

#include "menu_draw.h"
#include "gt2_config.h"
#include "gt2_text_layout.h"
#include "gt2_hud_layout.h"
#include "gt2_units.h"
#include "arcade_record_pair.h"
#include "arcade_car_loader.h"
#include "arcade_car_info.h"
#include "arcade_car_selection.h"
#include "arcade_entry_modes.h"
#include "arcade_entry.h"
#include "arcade_hooks.h"
#include "arcade_menu_data.h"
#include "arcade_race_menu.h"
#include "arcade_list.h"
#include "arcade_pair_state.h"
#include "arcade_record_view.h"
#include "arcade_selection.h"
#include "arcade_sequence.h"
#include "arcade_course_spec.h"
#include "gt2_timing.h"
#include "screen_transition.h"
#include <memory.h>
#include "arcade_record_menu.h"

extern ArcadePlayerChoice g_arcade_pair_player_states[2];
struct ArcadeFontTable;
struct ArcadeEntryModeContext;
struct ArcadeStack;
struct ArcadeMenuContext;
struct ArcadeCountdown { int pad[5]; int timer, mode; };
typedef struct { long vx, vy, vz; } Vec3;

extern ArcadeRecordView g_arcade_course_record_pair_view;
extern ArcadeRecordView g_arcade_course_lap_record_view;
extern struct ArcadeFontTable g_arcade_caption_font_table, g_arcade_ui_font_table;
extern struct ArcadeFontTable g_arcade_small_font_table;
extern int g_arcade_countdown_next_entry[21];
extern char g_arcade_saved_car_info_name[];
extern unsigned char g_arcade_course_text_fade_start_color[];
extern unsigned char g_arcade_course_name_color[];
extern unsigned char g_arcade_marked_course_name_color[];
extern unsigned char g_arcade_course_record_label_color[];
extern unsigned int g_arcade_record_menu_config[];
extern int g_arcade_entry_mode_stack_entry[21];
extern int g_arcade_race_menu_entry[21];
extern int g_arcade_pair_menu_entry[21];
extern int g_arcade_level_menu_entry[21];
extern int g_arcade_class_menu_entry[21];
extern int g_arcade_dirt_menu_entry[21];
extern int g_arcade_class_car_selection_entry[21];
extern int g_arcade_group_car_selection_entry[21];
extern int g_arcade_pair_car_selection_entry[21];
extern int g_arcade_course_selection_entry[21];
extern int g_arcade_post_course_selection_entry[21];
extern int g_arcade_record_menu_entry[21];
extern int g_arcade_course_record_menu_entry[21];
extern int g_arcade_record_options_menu_entry[21];
extern int g_arcade_record_option_countdown_entry[21];

extern unsigned char g_race_block_base;
extern short g_arcade_main_menu_race_setting;
extern int g_arcade_require_flagged_car;
extern short g_arcade_selected_entry_mode;
extern int g_arcade_selected_car_class;
extern struct PanelImage g_arcade_menu_icon_images[];
extern char *g_arcade_car_info_names_by_kind[];
extern short *g_arcade_car_specs_by_kind[];
extern int g_arcade_title_ctx_ptr;
extern int g_title_ctx_ptr;
extern unsigned char g_arcade_slot1_car_summary_table[0x3f0];
extern char g_arcade_text_record_buffer[];
extern char g_arcade_page_heading_2[];
extern char g_arcade_page_heading_3[];
extern char g_arcade_page_heading_4[];
extern char g_arcade_page_heading_5[];
extern char g_arcade_page_heading_6[];
extern char g_arcade_pair_car_selection_heading[];
extern char g_arcade_record_view_heading[];
extern char g_arcade_page_heading_9[];

extern void play_menu_sfx(int);
extern void *ot_alloc_sprite(void *, unsigned);
extern void applyFontStyle(void *, void *);
extern void menu_draw_gradient_box(void *, void *, int);
extern int crt_sprintf_gtos_alias(char *, const char *, ...);
extern int menu_interpolate_color(unsigned char *, unsigned char *, int, int);
extern int menu_get_gauge_transition_level(void *);
extern void menu_draw_transition_gauge(void *, unsigned long *, int, int);

extern void arcade_init_entry_mode(struct ArcadeEntryModeContext *, int);
int arcade_update_stack_countdown(struct ArcadeStack *s);
void arcade_noop_hook(void);
unsigned int arcade_is_fourth_level_available(void);
void arcade_init_main_menu(unsigned int, unsigned int);
unsigned int arcade_update_main_menu(unsigned int, unsigned int);
unsigned int arcade_draw_main_menu(unsigned int, unsigned int);
void arcade_init_race_menu(unsigned int, unsigned int override);
unsigned int arcade_update_race_menu(struct ArcadeStack *s, int active);
unsigned int arcade_draw_race_menu(unsigned int, unsigned int);
void arcade_init_pair_menu(unsigned int);
unsigned int arcade_update_pair_menu(unsigned int, unsigned int);
unsigned int arcade_draw_pair_menu(unsigned int, unsigned int);
void arcade_init_level_menu(char *stack, int restore);
int arcade_update_level_menu(struct ArcadeStack *stack, int active);
unsigned int arcade_draw_level_menu(unsigned int, unsigned int);
void arcade_init_class_menu(unsigned int);
int arcade_update_class_menu(struct ArcadeStack *stack, int choice);
unsigned int arcade_draw_class_menu(unsigned int, unsigned int);
void arcade_init_dirt_menu(unsigned int);
int arcade_update_dirt_menu(struct ArcadeStack *stack, int choice);
unsigned int arcade_draw_dirt_menu(unsigned int, unsigned int);
void arcade_init_car_selection_menu(unsigned int menuAddress, unsigned int resume);
unsigned int arcade_update_car_selection_menu(struct ArcadeMenuContext *ctx, unsigned int inputEnabled);
unsigned int arcade_draw_car_selection_menu(unsigned int menuAddress, unsigned int layerAddress);
void arcade_init_saved_car_selection_menu(char *state, int resume);
unsigned int arcade_update_saved_car_selection_menu(struct ArcadeMenuContext *ctx, unsigned int inputEnabled);
void arcade_draw_single_player_car_selection(unsigned int menuAddress, unsigned int layerAddress);
void arcade_init_two_player_car_selection(char *state, int resume);
unsigned int arcade_update_two_player_car_selection(unsigned int menuAddress, unsigned int inputEnabled);
unsigned int arcade_draw_two_player_car_selection(char *state, char *ctx);

#endif
