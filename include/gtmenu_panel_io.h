#ifndef GTMENU_PANEL_IO_H
#define GTMENU_PANEL_IO_H

#include "gt_menu.h"
#include "gtmenu_garage_rows.h"
#include "gt2_config.h"
struct GTGameState;
struct GTMenuStateBox;
struct GTMenuInitA;
struct GTMenuInitB;

#ifdef __cplusplus
extern "C" {
#endif

extern unsigned char g_gtmenu_ot_mem[];
extern GTMenu *g_current_gt_menu;
extern RowGarage g_gtmenu_garage;
extern struct GTGameState g_game_state;
extern struct GTMenuStateBox g_gtmenu_box_a;
extern struct GTMenuStateBox g_gtmenu_box_b;
extern unsigned char g_gtmenu_work_a[];
extern unsigned char g_gtmenu_work_b[];
extern unsigned char g_gtmenu_cursor_mem[];
#if GT2_HAS_GTMENU_LANGUAGE_TIM
extern short g_gtmenu_lang_tim[];
#endif

void GTMenuUploadTexturePage(void *, int);
void gtmenu_init_lookup_tables(void);
void load_packed_text_table(void *, int);
void gtmenu_init_cursor(void *);
void gtmenu_init_garage_list(void *, int);
void GTMenuInitItemPanel(void *, int);
void GTMenuLoadGarageCarByRow(int, int);
void GTMenuInitMusicPlayback(void);
void GTMenuInitEventPanelState(void *, GTMenuInitA *, GTMenuInitB *);
void gtmenu_refresh_cursor_target(void *);
void GTMenuUpdatePanelAnimation(void *);
void gtmenu_update_cursor(void *, GTMenu *, int);
int GTMenuHandleEntryPanelInput(void *, void *, int);
int GTMenuHandleItemPanelInput(void *, void *, int);
unsigned int gtmenu_handle_panel_action(unsigned char *, unsigned int *, int);
void GTMenuStopActiveMusic(void);
void GTMenuUpdateMusicChange(void);
void gtmenu_draw_cursor(void *, void *);
void GTMenuDrawDynamicPanelContent(void *, void *, int, void *, ViewOtLayer *);
int PlayMenuSound(int);
unsigned int GTMenuHasSetting16Upgrades(void);
unsigned int GTMenu_SelectFirstUpgradeValue(void);
unsigned int GTMenu_SelectNextUpgradeValue(void);
unsigned int GTMenu_HasAtLeast50RacePrizes(void);
unsigned int GTMenuHasLEventPrefix(unsigned int);
unsigned int GTMenuGetSelectedItemCarId(short *);
unsigned int GTMenuGetSelectedItemCarVariant(short *);
unsigned int GTMenuGetSelectedRecordValue24(short *);
unsigned int GTMenuGetCarTable29Value(unsigned int, unsigned int);
int GTMenuCheckEventEntryEligibility(char *, unsigned int *);
extern int g_gtmenu_panel_flags;
extern unsigned char g_gtmenu_action_record[], g_overlay_transition_state[];
extern char g_gtmenu_selected_event_name[];
unsigned int GTMenuGetWheelFilenameKey(char *);
unsigned int GetCarPartOwnershipStatus(unsigned int, int);

#ifdef __cplusplus
}
#endif

#endif
