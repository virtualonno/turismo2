#ifndef GTMENU_STATE_ACCESSOR_H
#define GTMENU_STATE_ACCESSOR_H

struct MenuCarData;

void GTMenuSetEntryPanelPosition(short *self, int a, int b);
void GTMenuSetEntryPanelEntry(short *state, int arg);
void GTMenuDrawEntryPanel(short *state, unsigned long *ot);
void GTMenuInitItemPanel(short *state, unsigned int unused);
void GTMenuSetItemPanelPosition(short *self, int a, int b);
void GTMenuSetItemPanelItem(short *state, unsigned int value, unsigned int index);
void GTMenuDrawItemPanel(short *state, unsigned long *ot);
unsigned int GTMenuGetSelectedItemCarId(short *list);
unsigned int GTMenuGetSelectedItemCarVariant(short *list);
unsigned int GTMenuGetSelectedRecordValue24(short *list);
void GTMenuSetPanelResourceBuffers(int arg, int base);
void GTMenuLoadRaceBlockTexturePage(unsigned char *pixels);
unsigned int gtmenu_lookup_panel_key_value(unsigned int key);
void GTMenuSetPanelEvent(int index, int event);
void GTMenuDrawEventPanels(unsigned int ot, unsigned int first, unsigned int last);
unsigned char *GTMenuGetPanelEntry(int index);
unsigned short *GTMenuLookupEvent(char *name);
int GTMenuLookupCarDataById(unsigned int id);
void GTMenuLoadCarData(struct MenuCarData *dest, int index);
unsigned int GTMenuGetCarTable29Value(unsigned int id, unsigned int alternate);
unsigned int *GTMenuEvaluatePanelEvent(int event, unsigned int packet);
unsigned int GTMenuCopyCarVariantText(unsigned int arg1, unsigned int arg2, unsigned int arg3);
unsigned int GTMenuGetItemTableEntry(unsigned int table, int index);
unsigned int GTMenuGetItemTable(void);

int PlayMenuSound(int sound);

extern int g_gtmenu_panel_index_table;
extern unsigned char g_gtmenu_item_row_fade_base_color[4];
extern unsigned char g_gtmenu_car_row_name_color[4];
extern unsigned char g_gtmenu_car_row_price_color[4];

extern unsigned int GTMenuLoadPanelResourceTables(unsigned int buffer, unsigned int capacity);

#endif
