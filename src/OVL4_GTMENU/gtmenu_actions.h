#ifndef GTMENU_ACTIONS_H
#define GTMENU_ACTIONS_H

typedef struct {
    unsigned char pad_0x0[12];
    unsigned int field_0xc;
    unsigned char pad_0x10;
    signed char field_0x11;
    unsigned char pad_0x12[10];
    signed char field_0x1c;
} CarPaletteState;
typedef struct {
    unsigned char pad_0x0[1362];
    unsigned char field_0x552;
    unsigned char pad_0x553;
    unsigned short field_0x554;
} GTMenuActionByteShortView;
typedef struct { int id, variant; int mods; char rest[117]; unsigned char type; char pad130[10]; int paint; char pad[8]; unsigned short flags; char tail[8]; unsigned short value; } RowCar;
typedef struct { int count; RowCar cars[100]; int extra; short current; char tail[14]; } RowGarage;

#ifdef __cplusplus
extern "C" {
#endif

void GTMenuLoadGarageCarIntoRaceBlock(int);
int GTMenu_IsCarOutsideExclusionList(unsigned int);
int GTMenuFindCarVariantIndex(int, int);
unsigned int GTMenuCheckGroupPrerequisite(unsigned int, unsigned int *);
int GTMenuCheckEventEntryEligibility(char *, unsigned int *);
unsigned int GTMenuGetPreviewCarVariantCode(CarPaletteState *);
void GTMenuCyclePreviewCarColor(unsigned char *, int);
void GTMenuStartFastPanelAnimation(GTMenuActionByteShortView *);

#ifdef __cplusplus
}
#endif

#endif
