#ifndef MENU_RACE_DATA_H
#define MENU_RACE_DATA_H

#include "volume_directory.h"
#include "table_hook.h"
#include "menu_assets.h"
#include "car_prep_entry.h"
#include "carprep_setup.h"
#include "packed_table_directory.h"
#include "race.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    unsigned char _unk_0x00[90];
    unsigned char count;
    unsigned char _unk_0x5b[1];
    CarPrepEntry entries[6];
    unsigned char _unk_0x53c[70];
    short garage_slot_a, garage_slot_b;
} CarPrepEntryList;

typedef struct {
    unsigned char pad_00[0x14fda];
    unsigned char entry_records[6][448];
} CarPrepGameState;

extern int table_directory_mode;
extern struct TableDirectory *override_table_directory;
extern int g_gtmenu_event_directory;
extern int g_license_test_table_directory;
extern RaceOpts g_race_options;
extern CarPrepGameState g_game_state;
extern unsigned char g_title_race_table_buffer[];
void *memset(void *, int, unsigned int);
char *strcpy(char *, const char *);
int count_nonzero_entries_after_header_16(const unsigned int *models);
char *stride_table_get_row(struct StrideTable *table, int index);
int is_car_available_in_current_region(int car_id);
int disp_wait_vsync(int);
char *packed_directory_get_name_entry(void *tables, int id);
RaceDef *packed_directory_find_row_by_name(void *tables, char *name);
void copy_string_to_second_16byte_field(RaceSetup *setup, char *name);
void set_session_course_by_name(RaceSetup *setup, char *desc);
void *resolve_packed_event_row(int model);
void build_packed_car_record_with_overrides(void *src, CarRecord *dst);
void build_packed_car_record(void *src, CarRecord *dst);
char *get_car_variant_trailing_data(int id);
void *table_lookup_row(int, int);
int load_gtmenu_event_directory(void *buffer, int size);
int load_car_data_table_directory(void *buffer, int size);
int load_mode1_combined_table_directory(void *buffer, int size);
int load_mode3_combined_table_directory(void *buffer, int size);
void copy_replay_data_to_second_slot(void *buffer);

/* Returns the selected 448-byte car preparation record in place. The caller must supply an index from 0 through 5. */
static inline void *entry_data(CarPrepGameState *gs, int i)
{
    return gs->entry_records[i];
}

typedef struct {
    int garage_id, value;
    CarRecord rec;
    int car_id;
} CarPrepEntrySource;

RaceSetup *GTMenuCreateRaceSetupFromEvent(int, int, RaceDef *, void *, CarPick *, void *, CarPick *);
CarPrepEntry *GTMenuPrepareGarageCarEntry(CarPrepEntryList *, int, int, int, int, CarPrepEntrySource *, int, int);
int GTMenuLookupValueByName(const char *);
int crt_strcmp(const char *, const char *);
void initialize_regional_car_table(void *, int);
extern unsigned char g_race_block_base;

CarPrepEntry *GTMenuPreparePackedCarEntry(CarPrepList *list, int i, int type, int group, int flags, int id, int value, void *src);

extern unsigned char g_five_character_decode_table[64];
int get_car_variant_value_by_code(int, char);
unsigned int get_car_variant_values_and_codes(int, unsigned short **, unsigned char **);
unsigned int next_seeded_random(int);

int GTMenuPickRandomRaceCarAndColor(CarPick *dst, struct PackedTableDirectory *group, const ModelList *models,
                             int seed, CarPick *taken, int ntaken);
void GTMenuAssignRaceCarColor(CarColorDst *rec, int x, int idx, int y);

#ifdef __cplusplus
}
#endif

#endif
