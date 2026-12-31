#ifndef GTMENU_LICENSE_CAR_TABLE_H
#define GTMENU_LICENSE_CAR_TABLE_H

#include "car/table_hook.h"
#include "car/car_prep_entry.h"
#include "car/packed_table_directory.h"
#include "car/packed_lookup_api.h"
#include "car/stride_table.h"

struct TableDirectory;

struct GTMenuCarSpec {
    unsigned char name_row[4];
    unsigned int car_id_flags;
};

extern struct TableDirectory *override_table_directory;
extern int table_directory_mode;
extern CarRecord g_gtmenu_license_car_record;
extern char g_gtmenu_race_entry_state[];
extern unsigned short g_gtmenu_license_car_dyno_result[54];

unsigned int get_car_variant_trailing_data(unsigned int car_code);
unsigned int resolve_packed_event_row(unsigned int packedEventReference);
void build_packed_car_record(unsigned char *source, CarRecord *paint);

int crt_sprintf_gtos_alias(char *, const char *, ...);
void gtmenu_build_license_car_table(unsigned char *arg0);

#endif
