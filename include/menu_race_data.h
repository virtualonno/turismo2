#ifndef MENU_RACE_DATA_H
#define MENU_RACE_DATA_H

#include <sys/types.h>
#include <libgte.h>
#include <libgpu.h>

extern "C" void volume_read_file(int, void *);
extern "C" void get_asset_pack_size(int);

struct StrideTable {
    char *base;
    unsigned short stride;
};

struct TableDirectory {
    char header[6];
    unsigned short selector;
    struct StrideTable tables[1];
};

struct PackedTableDirectory {
    char header[6];
    unsigned short selector;
    char reserved[240];
    struct StrideTable tables[1];
};

typedef struct {
    int car_id;
    signed char pad_4;
    unsigned char color_id;
    unsigned short color_val;
    unsigned short model;
} CarPick;

#include "car_prep_entry.h"

#include "carprep_setup.h"

typedef struct {
    unsigned char pad[90];
    unsigned char count;
    unsigned char pad_5b;
    CarPrepEntry entries[6];
    unsigned char pad_53c[70];
    short field_582, field_584;
} CarPrepEntryList;

typedef struct {
    unsigned char pad_00[0x14fda];
    unsigned char entry_records[6][448];
} CarPrepGameState;

#include "race.h"

extern int table_directory_mode;
extern struct TableDirectory *override_table_directory;
extern int g_gtmenu_event_directory;
extern int g_license_test_table_directory;
extern RaceOpts g_race_options;
extern CarPrepGameState g_game_state;
extern unsigned char g_title_race_table_buffer[];
extern "C" void *memset(void *, int, unsigned int);
extern "C" char *strcpy(char *, const char *);
extern "C" int count_nonzero_entries_after_header_16(const unsigned int *models);
extern "C" char *stride_table_get_row(struct StrideTable *table, int index);
extern "C" int is_car_available_in_current_region(int car_id);
extern "C" int disp_wait_vsync(int);
extern "C" char *packed_directory_get_name_entry(void *tables, int id);
extern "C" RaceDef *packed_directory_find_row_by_name(void *tables, char *name);
extern "C" void copy_string_to_second_16byte_field(RaceSetup *setup, char *name);
extern "C" void set_session_course_by_name(RaceSetup *setup, char *desc);
extern "C" void *resolve_packed_event_row(int model);
extern "C" void build_packed_car_record_with_overrides(void *src, CarRecord *dst);
extern "C" void build_packed_car_record(void *src, CarRecord *dst);
extern "C" void buildCarSettingsFromRecord(CarRecord *rec, void *data);
extern "C" char *get_car_variant_trailing_data(int id);
extern "C" void *table_lookup_row(int, int);
extern "C" int load_gtmenu_event_directory(void *buffer, int size);
extern "C" int load_car_data_table_directory(void *buffer, int size);
extern "C" int load_mode1_combined_table_directory(void *buffer, int size);
extern "C" int load_mode3_combined_table_directory(void *buffer, int size);
extern "C" void copy_replay_data_to_second_slot(void *buffer);
extern "C" void volume_read_file_alt(int, signed char *);

static inline void *entry_data(CarPrepGameState *gs, int i)
{
    return gs->entry_records[i];
}

typedef struct {
    int field_0, value;
    CarRecord rec;
    int car_id;
} CarPrepEntrySource;

extern "C" RaceSetup *GTMenuCreateRaceSetupFromEvent(int, int, RaceDef *, void *, CarPick *, void *, CarPick *);
extern "C" CarPrepEntry *GTMenuPrepareGarageCarEntry(CarPrepEntryList *, int, int, int, int, CarPrepEntrySource *, int, int);
extern "C" int GTMenuLookupValueByName(const char *);
extern "C" int crt_strcmp(const char *, const char *);
extern "C" void initialize_regional_car_table(void *, int);
extern unsigned char g_race_block_base;

#endif
