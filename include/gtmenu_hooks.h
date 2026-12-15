#ifndef GTMENU_HOOKS_H
#define GTMENU_HOOKS_H

unsigned int gtmenu_handle_panel_cancel(unsigned char *menu);
unsigned int gtmenu_handle_panel_action(unsigned char *menu, unsigned int *box, int direction);
void GTMenuBuildCurrentCarSettings(void);
void GTMenuLoadGarageCarByRow(int arg1, unsigned int arg2);
unsigned int GTMenu_GetCarSetup(void);
unsigned int GTMenuHasSetting16Upgrades(void);
unsigned int GTMenu_SelectFirstUpgradeValue(void);
unsigned int GTMenu_SelectNextUpgradeValue(void);
int GTMenu_GetCarPurchasePrice(unsigned int arg1, unsigned int arg2, unsigned int arg3, unsigned int arg4);
int GTMenu_CheckCarPurchase(int arg0, int price, int player);
int GTMenu_PurchaseCar(unsigned int car_id, int color, int price, int player);
void GTMenu_SellGarageCar(int index, int player);
int GTMenu_GetCarPartPrice(unsigned int arg1, unsigned int arg2);
int GTMenu_CheckPartPurchase(int index, int part, int player);
int GTMenu_PurchaseCarPart(int index, int part, int player);
int GTMenu_InstallCarPart(int index, int part, int player, unsigned int variant);
void GTMenu_GetCarPartSettingRefs(int index, int part, int player, void *refs);
int GTMenu_CheckPurchaseAmount(int price, int player);
unsigned int GTMenu_HasAtLeast50RacePrizes(void);
unsigned int GTMenu_GetCarFlagText(unsigned int arg1);
int GTMenu_GetPrimaryCarText(int arg1);
unsigned int GTMenuHasLEventPrefix(unsigned int arg1);
unsigned int GTMenuFindEventIndexByName(char *name);
void *GTMenuPickRandomEventFallbackName(unsigned int *state);
void GTMenuDeactivateCarPreview(char *arg0);
void GTMenuLoadCarPreview(void *data, unsigned int id, int color, int index, int use_source, unsigned int source, int arg);
unsigned int GTMenu_IsPanelItemEligible(unsigned int arg1, unsigned int arg2, int *arg3);
void GTMenuInitPanelAnimationStyle(char *part);

#endif
