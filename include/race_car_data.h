#ifndef RACE_CAR_DATA_H
#define RACE_CAR_DATA_H

#include "engine_curve.h"

struct GearTable {
    char pad0[2];
    unsigned char count;
    char pad3[35];
    unsigned short limit;
    char pad28[44];
    int ratios[9];
};

struct RaceCarData {
    char pad[40];
    short field_28;
    char pad2a[82];
    EngineCurve engine;
    char pad2[536];
    int top_speed_q12;
    char pad348[40];
    struct GearTable gears;
    short scale[2];
    char pad3[40];
    int field_414[2];
    char pad41c[4];
    int field_420;
    char pad424[12];
    int base_resistance_load;
    char pad434[8];
    int aero_drag_coefficient;
    int resistance_load_coefficient_0;
    int resistance_load_coefficient_1;
    char pad448[21];
    unsigned char field_45d;
    char pad3b[2];
};

#endif
