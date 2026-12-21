#ifndef GTMENU_LICENSE_CAR_TABLE_H
#define GTMENU_LICENSE_CAR_TABLE_H

#include "car_prep_entry.h"

struct PackedTableDirectory;
struct StrideTable;
struct TableDirectory;

struct CarSpec {
    unsigned char _unk_0x00[4];
    unsigned int car_id_flags;
};

extern struct TableDirectory *override_table_directory;
extern int table_directory_mode;
extern struct PackedTableDirectory *g_license_test_table_directory;
extern CarRecord g_gtmenu_license_car_record;
extern char g_gtmenu_race_entry_state[];
extern unsigned short g_gtmenu_license_car_dyno_result[54];

char *get_car_variant_trailing_data(int);
void *resolve_packed_event_row(int);
void build_packed_car_record(void *source, void *paint);
int buildCarSettingsFromRecord(void *, void *);
char *stride_table_get_row(struct StrideTable *table, int index);
struct CarSpec *packed_directory_find_row_by_name(void *, const char *);
int crt_sprintf_gtos_alias(char *, const char *, ...);
void gtmenu_build_license_car_table(void *arg0);

#endif
