#ifndef MENU_EVENT_SESSION_H
#define MENU_EVENT_SESSION_H

#include "menu_race_data.h"

#ifdef __cplusplus
extern "C" {
#endif

extern unsigned char g_overlay_transition_state[];
void overlay_switch_to_entry(int, ...);
void overlay_switch_to_default_entry(int);
void race_session_overlay_entry(int);
unsigned int initialize_car_record_from_id(unsigned int, unsigned int);
unsigned int find_car_table5_row_by_variant(unsigned int, unsigned int, unsigned int);
int find_car_part_row_by_kind(int, int, unsigned int *);
int GTMenuEventRequiresPart45(char *);
void GTMenu_UpdatePart45Installation(int, int, int);
void gtmenu_build_car_name_list(void *, void *, int);
RaceDef *GTMenuLookupEvent(char *);
char *GTMenuPickRandomEventFallbackName(int *);
int GTMenuFindEventIndexByName(char *);
int GTMenuGetEventPowerLimit(char *);
int GTMenuEventAllowsMissingPart45(char *);
int GTMenuGetEventAspirationRequirement(char *);
int GTMenuHasGTWEventPrefix(char *);
extern char g_gtmenu_car_availability_table[], g_gtmenu_text_table[];
extern char g_gtmenu_car_data_buffer[], g_gtmenu_shared_arena[];
extern char g_gtmenu_selected_event_name[];
extern unsigned int g_gtmenu_car_list_cycle_counter;
extern short g_gtmenu_free_race_battle_params[][2];
void GTMenuLoadRaceBlockRecord(void);
void GTMenuBuildEventNameSearchIndex(void);
void GTMenuLoadCarVariantTextTables(int, void *, int);
void gtmenu_load_and_filter_car_lists(int, void *);
void GTMenuBuildEventTables(void);
void __6GTMenu(void *);
void destroy_6GTMenu(void *, int) __asm__("_._6GTMenu");
void __13GTLoadingMenu(void *);
void destroy_13GTLoadingMenu(void *, int) __asm__("_._13GTLoadingMenu");
int GTMenuHasLEventPrefix(char *);
int GTMenuGetGEventIndex(char *);
int GTMenuIsFreeRaceOrChampionship(char *);
int GTMenuGetFreeRaceIndex(char *);
void GTMenuBuildEventList(void *, char *);
void GTMenuLoadEventPrizes(void *, char *);
void GTMenuPrepareLEventSession(const char *);
void GTMenuConfigureBattleMenu(short, short);
unsigned int GTMenuGetBattleModelList(void);
void __12GTBattleMenu(void *);
void destroy_12GTBattleMenu(void *, int) __asm__("_._12GTBattleMenu");
void ovl1_title_entry(void);
int exec__14ScreenViewLoop(void *);
void gpu_set_display_disable(int);
extern unsigned short g_gtmenu_wheel_prefixes[];

#ifdef __cplusplus
}
#endif

#endif
