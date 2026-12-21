#ifndef GTMENU_ACTIONS_H
#define GTMENU_ACTIONS_H

/* Preview state at panel + 40. Palette records start with a 32-byte
 * header, followed by one 576-byte CLUT record per available paint. */
typedef struct {
    unsigned short clut, page;
    unsigned char before_car[8];
    unsigned int car_id;
    signed char texture_page;
    signed char color;
    unsigned char before_size[6];
    short width, height;
    signed char loaded;
    unsigned char before_buffers[7];
    unsigned char *palette;
    unsigned char before_refresh[316];
    unsigned char refresh;
    unsigned char before_engine_text[587];
    unsigned int engine_text[3];
    unsigned char before_torque_text[16];
    int torque_text_index;
    char torque_text[1];
} CarPaletteState;
typedef struct {
    unsigned char before_animation[1362];
    unsigned char panel_animation_byte;
    unsigned char _unk_0x553[1];
    unsigned short panel_animation_value;
} GTMenuActionByteShortView;
typedef struct { int id, variant; int mods; char rest[117]; unsigned char type; unsigned char _unk_0x82[10]; int paint; unsigned char _unk_0x94[8]; unsigned short flags; char tail[8]; unsigned short value; } RowCar;
typedef struct { int count; RowCar cars[100]; int extra; short current; char tail[14]; } RowGarage;

struct GtMenuPanel;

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

int GTMenuGetCursorReturnTarget(const struct GtMenuPanel *panel);
int gtmenu_get_older_panel_target(const struct GtMenuPanel *panel);
unsigned int gtmenu_lookup_active_record_value(const struct GtMenuPanel *panel);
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
void GTMenuStartFastPanelAnimation(GTMenuActionByteShortView *);

#ifdef __cplusplus
}
#endif

#endif
