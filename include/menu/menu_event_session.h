#ifndef MENU_EVENT_SESSION_H
#define MENU_EVENT_SESSION_H

#include "menu/menu_race_data.h"

#ifdef __cplusplus
extern "C" {
#endif

struct CarNameList;
struct CarIdList;
struct RaceSeriesGrid;
struct GTMenuEventPrizes;

extern unsigned char g_overlay_transition_state[];
void overlay_switch_to_entry(int mode, int entry, ...);
void overlay_switch_to_default_entry(int);
void race_session_overlay_entry(int);
unsigned int initialize_car_record_from_id(unsigned int key, CarRecord *dest);
unsigned int find_car_table5_row_by_variant(unsigned int, unsigned int, unsigned int);
int find_car_part_row_by_kind(int, int, unsigned int *);
unsigned int GTMenuEventRequiresPart45(unsigned int event_name);
void GTMenu_UpdatePart45Installation(int index, unsigned int row, int mask);
void gtmenu_build_car_name_list(struct CarNameList *, struct CarIdList *, int);
unsigned short *GTMenuLookupEvent(char *);
unsigned char *GTMenuPickRandomEventFallbackName(unsigned int *state);
unsigned int GTMenuFindEventIndexByName(char *name);
unsigned int GTMenuGetEventPowerLimit(unsigned int event_name);
unsigned int GTMenuEventAllowsMissingPart45(unsigned int event_name);
unsigned int GTMenuGetEventAspirationRequirement(unsigned int event_name);
unsigned int GTMenuHasGTWEventPrefix(unsigned int name_addr);
extern char g_gtmenu_car_availability_table[], g_gtmenu_text_table[];
extern char g_gtmenu_car_data_buffer[], g_gtmenu_shared_arena[];
extern char g_gtmenu_selected_event_name[];
extern unsigned int g_gtmenu_car_list_cycle_counter;
extern short g_gtmenu_free_race_battle_params[][2];
void GTMenuLoadRaceBlockRecord(void);
void GTMenuBuildEventNameSearchIndex(void);
unsigned int GTMenuLoadCarVariantTextTables(int, char *, int);
void gtmenu_load_and_filter_car_lists(unsigned int section_number, char *buffer);
void GTMenuBuildEventTables(void);
void __6GTMenu(void *);
void destroy_6GTMenu(void *, int) __asm__("_._6GTMenu");
void __13GTLoadingMenu(void *);
void destroy_13GTLoadingMenu(void *, int) __asm__("_._13GTLoadingMenu");
unsigned int GTMenuHasLEventPrefix(unsigned int name_addr);
int GTMenuGetGEventIndex(const char *name);
unsigned int GTMenuIsFreeRaceOrChampionship(const char *name);
unsigned int GTMenuGetFreeRaceIndex(const char *name);
void GTMenuBuildEventList(struct RaceSeriesGrid *, char *);
void GTMenuLoadEventPrizes(struct GTMenuEventPrizes *, char *);
void GTMenuPrepareLEventSession(const char *);
void GTMenuConfigureBattleMenu(short, short);
unsigned int GTMenuGetBattleModelList(void);
void __12GTBattleMenu(void *);
void destroy_12GTBattleMenu(void *, int) __asm__("_._12GTBattleMenu");
void ovl1_title_entry(void);
int exec__14ScreenViewLoop(void *);
void gpu_set_display_disable(unsigned disableDisplay);
extern unsigned short g_gtmenu_wheel_prefixes[];

#ifdef __cplusplus
}
#endif

#endif
