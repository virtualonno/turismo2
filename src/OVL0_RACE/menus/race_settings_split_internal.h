#ifndef RACE_SETTINGS_SPLIT_INTERNAL_H
#define RACE_SETTINGS_SPLIT_INTERNAL_H

#include "race/race_block.h"
#include "../race_late_internal.h"
#include "render/draw_spaced_api.h"
#include "menu/menu_arrows_and_transitions.h"
#include "race_ui/race_settings.h"
#include "race_ui/race_settings_and_setup_menus.h"
#include "car/table_hook.h"

enum {
 RACE_SETTINGS_COMMAND_ACCEPT=0,RACE_SETTINGS_COMMAND_CANCEL=4,RACE_SETTINGS_COMMAND_CATEGORY_PREV=6,RACE_SETTINGS_COMMAND_CATEGORY_NEXT=7,RACE_SETTINGS_COMMAND_OPEN_SETUP=8,
 RACE_SETTINGS_MODE_BROWSE=0,RACE_SETTINGS_MODE_EDIT=1,RACE_SETTINGS_MODE_CONFIRM=2,RACE_SETTINGS_CHOICE_PAGE_BACK=-4,RACE_SETTINGS_CHOICE_CANCEL=-3,RACE_SETTINGS_CHOICE_IDLE=-2,RACE_SETTINGS_CHOICE_ACCEPT=-1,
 RACE_SETUP_FORMAT_TEXT=0,RACE_SETUP_FORMAT_INTEGER=1,RACE_SETUP_FORMAT_DECIMAL=2,RACE_SETUP_FORMAT_BOOLEAN=3,RACE_SETUP_FORMAT_TIME=4,RACE_SETUP_FORMAT_BAR=5,RACE_SETUP_FORMAT_PERCENT=6,RACE_SETUP_FORMAT_GEAR=7,
 RACE_SETUP_EVENT_ACCEPT=0,RACE_SETUP_EVENT_CANCEL=3,RACE_SETUP_EVENT_RESET=4,RACE_SETUP_EVENT_INCREMENT=6,RACE_SETUP_EVENT_DECREMENT=8,
 RACE_SETUP_ITEM_SUSPENSION=8,RACE_SETUP_ITEM_BRAKES=9,RACE_SETUP_ITEM_TRANSMISSION=10,RACE_SETUP_ITEM_DRIVETRAIN=11,RACE_SETUP_ITEM_TIRE=12,
 RACE_SETUP_MODE_BROWSE=0,RACE_SETUP_MODE_EDIT=1,RACE_SETUP_MODE_CONFIRM=2,RACE_SETUP_EXTRA_NONE=0,RACE_SETUP_EXTRA_PRIMARY=1,RACE_SETUP_EXTRA_SECONDARY=2,RACE_SETUP_EXTRA_TERTIARY=3,RACE_SETUP_EXTRA_QUATERNARY=4,RACE_SETUP_EXTRA_FINAL=5,
 RACE_SETUP_LIST_SELECTION_CHANGED=-3,RACE_SETUP_LIST_IDLE=-2,RACE_SETUP_LIST_CANCEL=-1,
 RACE_SETTINGS_RESULT_ERROR=-8,RACE_SETTINGS_RESULT_RETRY=-7,RACE_SETTINGS_RESULT_SAVE=-6,RACE_SETTINGS_RESULT_SETUP=-5,RACE_SETTINGS_RESULT_BACK=-4,RACE_SETTINGS_RESULT_IDLE=-2,RACE_SETTINGS_RESULT_CANCEL=-1,
 RACE_SETUP_RESULT_ERROR=-8,RACE_SETUP_RESULT_RETRY=-7,RACE_SETUP_RESULT_SAVE=-6,RACE_SETUP_RESULT_SETTINGS=-5,RACE_SETUP_RESULT_BACK=-4,RACE_SETUP_RESULT_IDLE=-2,RACE_SETUP_RESULT_CANCEL=-1
};

extern short g_race_settings_category_index RACE_BSS;
extern short g_race_settings_row_index RACE_BSS;
extern signed char g_race_settings_power_preview_enabled RACE_BSS;
extern int g_race_settings_menu_active RACE_BSS;
extern int g_race_settings_category_description RACE_BSS;
extern int g_race_settings_selection_description RACE_BSS;
extern unsigned short g_race_setup_category_index RACE_BSS;
extern unsigned short g_race_setup_row_index RACE_BSS;
extern unsigned short g_race_setup_slider_count RACE_BSS;
extern int g_race_setup_menu_active RACE_BSS;
extern int g_race_setup_category_description RACE_BSS;
extern int g_race_setup_item_description RACE_BSS;
extern int g_race_settings_menu_work_base RACE_BSS;

void race_settings_set_category_description(int);
void race_settings_set_item_description(int);
void race_apply_settings_part_choice(int, unsigned int, unsigned int);
int race_settings_count_rows(const SettingsPage *);
int race_settings_count_choices(const SettingsPage *, int);
void race_settings_draw_rows(RaceSettingsPage *, unsigned long *, int, int, int, int, int, int);
SettingsPage *race_settings_get_category_page(int);
unsigned int race_settings_get_category_count(void);
int race_settings_choice_list_callback(int, void *, int);
void race_settings_select_category(int *, int);
void race_settings_select_row(RaceSettingsMenuState *, int);
void race_settings_menu_init(short *, unsigned short, unsigned short);
void race_settings_begin_open(RaceSettingsMenuState *);
void race_settings_begin_close(RaceSettingsMenuState *);
int race_settings_update_menu(RaceSettingsMenuState *, TailPadInput *, int);
void race_settings_draw_menu(RaceSettingsMenuState *, unsigned int, unsigned int, unsigned int);
void race_init_settings_preview_loader(unsigned int, unsigned int);
void race_queue_settings_previews(RaceSettingsPreviewLoader *, int, unsigned, RaceSettingsPreviewKeyBytes *);
void race_clear_settings_previews(char *);
unsigned int race_step_settings_preview_loader(char *);
void race_get_settings_preview_maxima(unsigned int, RaceSettingsStatMaxima *);
char *race_settings_get_preview_primary_curve(char *, int);
unsigned int race_settings_get_preview_secondary_curve(unsigned int, unsigned int);
void race_settings_copy_preview_specs(unsigned int, struct InputStream *, unsigned int);
unsigned int race_settings_get_preview_power_ps(unsigned int, unsigned int);

#endif
