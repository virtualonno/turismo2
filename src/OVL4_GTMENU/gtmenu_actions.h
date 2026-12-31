#ifndef GTMENU_ACTIONS_H
#define GTMENU_ACTIONS_H

#include "gtmenu/gtmenu_garage_rows.h"
#include "gtmenu/gtmenu_hooks.h"

/* The transaction record is distinct from the panel's navigation history. */
typedef struct GtMenuRecord {
    short type;
    short reserved;
    int sale_index;
    int switch_index;
    int car_id;
    int variant;
    int part_car_index;
    int part_id;
    int current_power;
    int preview_power;
    int ownership;
    int wheel_car_index;
    int wheel_code;
    int price;
} GtMenuRecord;

#ifdef __cplusplus
extern "C" {
#endif

int GTMenuGetCursorReturnTarget(const GTMenuScene *panel);
int gtmenu_get_older_panel_target(const GTMenuScene *panel);
unsigned int gtmenu_lookup_active_record_value(const GTMenuScene *panel);
void gtmenu_clear_record_type_and_price(GtMenuRecord *rec);
void gtmenu_clear_record_type(GtMenuRecord *rec);
void gtmenu_reset_transaction_stage(GtMenuRecord *rec);
int gtmenu_reset_transaction_stage_and_check_sale(GtMenuRecord *rec);
int gtmenu_execute_transaction_stage(GtMenuRecord *rec);
int gtmenu_evaluate_transaction_action(GtMenuRecord *rec);
void gtmenu_set_garage_car_record(GtMenuRecord *rec, int index);
void gtmenu_set_type7_record(GtMenuRecord *rec, int index);
void gtmenu_set_car_purchase_record(GtMenuRecord *rec, unsigned int id, unsigned int price);
void gtmenu_set_fixed_price_purchase_record(GtMenuRecord *rec, int wheel_code);
void gtmenu_set_type5_record(GtMenuRecord *rec);
void gtmenu_set_current_car_part_record(GtMenuRecord *rec, int part);
void gtmenu_compute_part_power_preview(GtMenuRecord *rec, int part);

void GTMenuLoadGarageCarIntoRaceBlock(int);
int GTMenu_IsCarOutsideExclusionList(unsigned int);
int GTMenuFindCarVariantIndex(int, int);
unsigned int GTMenuCheckGroupPrerequisite(unsigned int, unsigned int *);
int GTMenuCheckEventEntryEligibility(char *, unsigned int *);
unsigned int GTMenuGetPreviewCarVariantCode(CarPaletteState *);
void GTMenuCyclePreviewCarColor(CarPaletteState *preview, int step);
void GTMenuStartFastPanelAnimation(GTMenuScene *);

#ifdef __cplusplus
}
#endif

#endif
