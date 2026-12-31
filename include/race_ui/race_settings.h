#ifndef RACE_SETTINGS_H
#define RACE_SETTINGS_H

#include "race_ui/race_key_text.h"

#include "race/race_late_hooks.h"
#include "race_ui/race_tail_menu.h"

extern MenuDataPair g_race_font_small;
extern char g_titleSaveSelectionStatusLabels[];

extern void call_late_menu(void);
extern void race_init_result_menu_dispatch(int mode);
extern int race_update_result_menu_dispatch(void);
extern void race_draw_result_menu_dispatch(void);
extern void race_init_result_menu_page(int keep);
extern int race_update_result_menu_page(int active);
extern void race_draw_result_menu_page(TailPage *page);
extern void race_init_retry_menu_page(int keep);
extern int race_update_retry_menu_page(int active);
extern void race_draw_retry_menu_page(TailPage *page);
extern int race_update_late_menu_page(int active);
extern void race_draw_late_menu_page(TailPage *page);
extern void race_init_prize_entry_page(void);
extern int gt_update_result_prize_entry_page(void);
extern int gt_update_post_race_prize_entry_page(void);
extern int gt_update_alternate_result_prize_entry_page(void);
extern void race_draw_prize_entry_page(void);
extern void gt_init_result_prize_page(void);
extern void gt_init_post_race_prize_page(void);
extern void gt_init_alternate_result_prize_page(void);
extern int race_update_prize_results_page(int active);

extern SettingsPage *g_race_all_settings_pages[];
extern SetupPage *g_race_auto_gear_setup_by_count[];
extern SetupPage g_race_brake_setup_page;
extern SetupPage g_race_downforce_setup_page;
extern char *g_race_gear_names[];
extern SetupPage *g_race_gear_setup_by_count[];
extern SetupPage g_race_misc_setup_page;
extern unsigned int g_race_settings_menu_layout[];
extern SettingsPage *g_race_settings_pages_without_na_tuning[];
extern SettingsPage *g_race_settings_pages_without_turbo[];
extern struct RaceResultsPanel g_race_settings_panel;
extern struct RaceWidget g_race_settings_text_widget;
extern int g_race_setup_color_blue;
extern int g_race_setup_color_charcoal;
extern int g_race_setup_color_gray_80;
extern unsigned int g_race_setup_menu_layout[];
extern RacePage g_race_setup_menu_page;
extern struct RaceResultsPanel g_race_setup_panel;
extern SetupPage g_race_suspension_setup_single_damper;
extern SetupPage g_race_suspension_setup_split_dampers;
extern SetupLabel g_setup_asc_label;
extern SetupLabel g_setup_ayc_label;
extern SetupLabel g_setup_lsd_acceleration_label;
extern SetupLabel g_setup_lsd_deceleration_label;
extern SetupLabel g_setup_lsd_initial_torque_label;
extern SetupLabel g_setup_tcs_label;

#endif
