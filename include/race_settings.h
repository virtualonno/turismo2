#ifndef RACE_SETTINGS_H
#define RACE_SETTINGS_H

#include "race_late_hooks.h"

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
