#ifndef GTMENU_PANEL_IO_H
#define GTMENU_PANEL_IO_H

#include "gtmenu/gt_menu.h"
#include "gtmenu/gtmenu_panel_cursor.h"
#include "gtmenu/gtmenu_garage_rows.h"
#include "car/car_parts.h"
#include "game_state.h"
#include "gt2_config.h"
struct GTMenuStateBox;

#ifdef __cplusplus
extern "C" {
#endif

extern unsigned char g_gtmenu_ot_mem[];
extern GTMenu *g_current_gt_menu;
extern RowGarage g_gtmenu_garage;
extern SaveData g_game_state;
extern struct GTMenuStateBox g_gtmenu_box_a;
extern struct GTMenuStateBox g_gtmenu_box_b;
extern unsigned char g_gtmenu_work_a[];
extern unsigned char g_gtmenu_work_b[];
extern unsigned char g_gtmenu_cursor_mem[];
#if GT2_HAS_GTMENU_LANGUAGE_TIM
extern short g_gtmenu_lang_tim[];
#endif

void GTMenuUploadTexturePage(char *, int);
void gtmenu_init_lookup_tables(void);
void load_packed_text_table(char *, int);
void gtmenu_init_cursor(MenuCursor *);
void gtmenu_init_garage_list(struct GTMenuStateBox *, int);
void GTMenuInitItemPanel(short *, unsigned int);
void GTMenuLoadGarageCarByRow(int index, unsigned int row);
unsigned int GTMenuInitMusicPlayback(void);
void GTMenuInitEventPanelState(GTMenuScene *, GTMenuPanelInitBuffers *, const GTMenuCarPreviewConfig *);
void GTMenuUpdatePanelAnimation(unsigned int panel_addr);
void gtmenu_update_cursor(MenuCursor *, unsigned char *, int);
int GTMenuHandleEntryPanelInput(struct GTMenuStateBox *, int *, int);
int GTMenuHandleItemPanelInput(struct GTMenuStateBox *, int *, int);
unsigned int gtmenu_handle_panel_action(unsigned char *, unsigned int *, int);
void GTMenuStopActiveMusic(void);
void GTMenuUpdateMusicChange(void);
void gtmenu_draw_cursor(MenuCursor *, unsigned long *);
void GTMenuDrawDynamicPanelContent(char *, char *, int, unsigned long *, ViewOtLayer *);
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

#ifdef __cplusplus
}
#endif

#endif
