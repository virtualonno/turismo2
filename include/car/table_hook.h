#ifndef TABLE_HOOK_H
#define TABLE_HOOK_H

#include "car/car_prep_entry.h"

#ifdef __cplusplus
extern "C" {
#endif

/* The first word is the car ID. The 29 selected rows follow in the
 * order used by the settings filters rather than database directory order. */
typedef struct CarPartRows {
    unsigned int car_id;
    unsigned char *tables[29];
    unsigned short paint_variant_row;
    unsigned short override_setting;
    unsigned short gear_ratios[8];
    unsigned short final_drive;
    unsigned char target_speed_code, drivetrain_setting;
    unsigned char brake_controller_selectors[2];
    unsigned char setting_pair[2];
    unsigned char setting_selectors[32];
    unsigned char asc_selector, tcs_selector;
    CarPartSettingValues derived;
    unsigned short saved_final_drive;
    unsigned short saved_front_tire, saved_rear_tire;
} CarPartRows;

typedef struct AxleGripCurve {
    unsigned char count;
    unsigned char x[8], y[8];
} AxleGripCurve;

typedef struct SlipGripCurve {
    unsigned char count;
    unsigned char slip[6], x[6], y[6];
} SlipGripCurve;

typedef struct TireGripCurve {
    unsigned char count;
    unsigned char axis[4];
    unsigned char grip[4];
} TireGripCurve;

/* 448-byte physics/tuning specification consumed by race and GT-menu code. */
typedef struct CarSettingsSpec {
    unsigned char physics_base[68];
    unsigned char steering_point_count;
    unsigned char steering_curve_and_limits[18];
    unsigned char yaw_inertia;
    unsigned char pitch_roll_inertia[2];
    short mass_kg;
    unsigned char engine_steering_and_wheels[20];
    unsigned char suspension[2][12];
    unsigned char axle_grip_scale[2];
    unsigned char front_downforce, rear_downforce;
    unsigned char drivetrain, torque_scale;
    AxleGripCurve axle_grip[2];
    SlipGripCurve slip_grip[4];
    unsigned char reserved[26];
    unsigned char front_height_mm, rear_height_mm;
    unsigned char steering_rate_tens;
    unsigned char awd_split_percent;
    TireGripCurve tire_grip[4];
    unsigned char physics_tail[108];
    unsigned char auto_gearing_enabled;
    unsigned char target_speed_code;
    unsigned char override_settings[2];
    unsigned short scaled_override_setting;
    unsigned short performance_scale;
    unsigned char car_spec_tail[14];
} CarSettingsSpec;

int applyPackedTableOperations(const unsigned int *entry, int source, int dest);
int interpolateTableSetting(int first, int last, int count, int index);
void carSettingsTableNoOpHook(CarPartRows *rows, CarSettingsSpec *spec);

extern unsigned int gTableRow10CopyMap[4];
extern unsigned int gTableRow13CopyMap[4];
extern unsigned int gTableRow11BlockCopyMap[12];
extern unsigned int gTableRow14BlockCopyMap[12];
extern unsigned int gTableType11AddMap[2];
extern unsigned int gTableType14ScaleMap[2];
extern unsigned int gTableType16ScaleMap[3];

extern int buildCarSettingsTable(CarPartRows *rows, CarSettingsSpec *spec);
extern void copyCarValuesToDatabaseRecord(CarDatabaseRecord *record, const CarPartRows *rows);

/* One declaration is shared by resident, race, car-prep and GT-menu callers. */
extern int buildCarSettingsFromRecord(CarDatabaseRecord *record, CarSettingsSpec *spec);

#ifdef __cplusplus
}
#endif

#endif
