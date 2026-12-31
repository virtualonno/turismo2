#ifndef GTMENU_HOOKS_H
#define GTMENU_HOOKS_H

#include "arcade/arcade_ring.h"
#include "car/table_hook.h"
#include "car/engine_curve.h"
#include "render/resident_render_api.h"
#include "gtmenu/gtmenu_entries.h"

typedef struct GTMenuPreviewCarInfo {
    short car_type;
    unsigned short info_flags;
    int length_mm;
    int width_mm;
    int height_mm;
    int weight_kg;
    int displacement_cc;
    int drivetrain_code;
    unsigned int engine_text[3];
    unsigned int panel_id;
    int max_power;
    int power_rpm;
    int max_torque;
    int torque_text_index;
    unsigned short torque_text[64];
} GTMenuPreviewCarInfo;

typedef struct CarPaletteState {
    unsigned short clut;
    unsigned short page;
    int model;
    int texture;
    unsigned int car_id;
    signed char texture_page;
    signed char color;
    int anim_timer;
    short width;
    short height;
    signed char loaded;
    signed char current;
    unsigned int *model_buf;
    unsigned char *palette;
    unsigned short *work;
    ArcadeRing ring;
    signed char refresh;
    CarSettingsSpec spec;
    DynoCurve dyno;
    GTMenuPreviewCarInfo info;
} CarPaletteState;

typedef struct GTMenuPreviewCamera {
    struct DrawArea area;
    long pos_x;
    long pos_y;
    long pos_z;
    short pitch;
    short yaw;
    short roll;
    int target_x;
    int target_y;
    int target_z;
    short left;
    short top;
    short width;
    short height;
    short x0;
    short x1;
    short y0;
    short y1;
    short distance;
    short far_clip;
    signed char show_ring;
    signed char blend;
    unsigned long color;
} GTMenuPreviewCamera;

typedef GTMenuPreviewCamera GTMenuPartStyleView;

typedef struct GTMenuScene {
    signed char active;
    int index;
    int previous;
    int older;
    int model_id;
    int base_car_id;
    unsigned int *result;
    int event;
    int unused_slot;
    int packet;
    CarPaletteState preview;
    GTMenuPreviewCamera camera;
    short selection;
    signed char fast_anim_active;
    unsigned short fast_anim_countdown;
} GTMenuScene;

typedef struct GTMenuPanelInitBuffers {
    char *buf_a;
    char *buf_b;
    char *work_a;
} GTMenuPanelInitBuffers;

typedef struct GTMenuCarPreviewConfig {
    char *buffers[3];
    union {
        short texture_page_init;
        unsigned char texture_page;
    } tex;
    unsigned short clut;
    unsigned short page;
} GTMenuCarPreviewConfig;

typedef struct GTMenuEventPrizes {
    int championship_bonus;
    int prizes[6];
    unsigned char prize_count;
    struct CarMenuEntry prize_cars[4];
} GTMenuEventPrizes;

struct GTMenuPanelCursorItem {
    short x0;
    short y0;
    short x1;
    short y1;
    unsigned int flags;
    char name[62];
    unsigned char group;
    unsigned char slot;
};

#ifdef __cplusplus
extern "C" {
#endif

unsigned int gtmenu_handle_panel_cancel(unsigned char *menu);
unsigned int gtmenu_handle_panel_action(unsigned char *menu, unsigned int *box, int direction);
void GTMenuBuildCurrentCarSettings(void);
void GTMenuLoadGarageCarByRow(int arg1, unsigned int arg2);
unsigned int GTMenu_GetCarSetup(void);
unsigned int GTMenuHasSetting16Upgrades(void);
unsigned int GTMenu_SelectFirstUpgradeValue(void);
unsigned int GTMenu_SelectNextUpgradeValue(void);
int GTMenu_GetCarPurchasePrice(unsigned int car_id);
int GTMenu_CheckCarPurchase(int arg0, int price, int player);
int GTMenu_PurchaseCar(unsigned int car_id, int color, int price, int player);
void GTMenu_SellGarageCar(int index, int player);
int GTMenu_GetCarPartPrice(unsigned int arg1, unsigned int arg2);
int GTMenu_CheckPartPurchase(int index, int part, int player);
int GTMenu_PurchaseCarPart(int index, int part, int player);
int GTMenu_InstallCarPart(int index, int part, int player, unsigned int variant);
void GTMenu_GetCarPartSettingRefs(int index, int part, int player, CarPartRows *refs);
int GTMenu_CheckPurchaseAmount(int price, int player);
unsigned int GTMenu_HasAtLeast50RacePrizes(void);
unsigned int GTMenu_GetCarFlagText(unsigned int arg1);
int GTMenu_GetPrimaryCarText(int arg1);
unsigned int GTMenuHasLEventPrefix(unsigned int arg1);
unsigned int GTMenuFindEventIndexByName(char *name);
unsigned char *GTMenuPickRandomEventFallbackName(unsigned int *state);
void GTMenuDeactivateCarPreview(CarPaletteState *arg0);
void GTMenuLoadCarPreview(CarPaletteState *data, unsigned int id, int color, int index, int use_source, unsigned int source, int arg);
unsigned int GTMenu_IsPanelItemEligible(unsigned int item_addr);
void GTMenuInitPanelAnimationStyle(GTMenuPreviewCamera *part);

#ifdef __cplusplus
}
#endif

#endif
