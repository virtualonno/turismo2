#ifndef CAR_PREP_ENTRY_H
#define CAR_PREP_ENTRY_H

typedef struct CarPartSettingValues {
    unsigned short selected_value;
    unsigned char first_setting;
    unsigned char color;
    unsigned char status_flags;
    unsigned char auto_setup_level;
} CarPartSettingValues;

typedef struct CarDatabaseRecord {
    int id;
    unsigned short fields[57];
    CarPartSettingValues derived;
    unsigned short saved_final_drive;
    unsigned short saved_front_tire, saved_rear_tire;
} CarDatabaseRecord;

/* The garage/save-facing spelling remains source-compatible with older callers. */
typedef CarDatabaseRecord CarRecord;

typedef struct {
    int car_id;
    int value;
    CarRecord rec;
    unsigned char active, type, group, flags;
    char name[64];
} CarPrepEntry;

static inline void set_entry_flags(CarPrepEntry *e, int f)
{
    e->flags = f;
}

static inline void set_active(CarPrepEntry *e, int a)
{
    e->active = a;
}

#endif
