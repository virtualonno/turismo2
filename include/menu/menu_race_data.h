#ifndef MENU_RACE_DATA_H
#define MENU_RACE_DATA_H

#include <memory.h>
#include "game_state.h"
#include "cd/volume_directory.h"
#include "car/table_hook.h"
#include "menu/menu_assets.h"
#include "car/car_prep_entry.h"
#include "car/carprep_setup.h"
#include "car/packed_table_directory.h"
#include "car/packed_lookup_api.h"
#include "race/race.h"
#include "race/race_game_state.h"
#include "race_ui/session_name.h"
#include "car/stride_table.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef GameState CarPrepGameState;

extern int table_directory_mode;
extern struct TableDirectory *override_table_directory;
extern int g_gtmenu_event_directory;
extern RaceOpts g_race_options;
extern struct RaceGameState g_game_state;
extern unsigned char g_title_race_table_buffer[];
char *strcpy(char *, const char *);
int count_nonzero_entries_after_header_16(const int *table);
unsigned int is_car_available_in_current_region(unsigned int car_code);
int disp_wait_vsync(int);
signed char *packed_directory_get_name_entry(struct PackedTableDirectory *tables, int id);

unsigned int resolve_packed_event_row(unsigned int packedEventReference);
void build_packed_car_record_with_overrides(unsigned char *source, CarRecord *dest);
void build_packed_car_record(unsigned char *src, CarRecord *dst);
unsigned int get_car_variant_trailing_data(unsigned int car_code);
unsigned char *table_lookup_row(int, int);
int load_gtmenu_event_directory(void *buffer, int size);
struct PackedTableDirectory *load_car_data_table_directory(void *buffer, int size);
struct PackedTableDirectory *load_mode1_combined_table_directory(void *buffer, int size);
struct PackedTableDirectory *load_mode3_combined_table_directory(void *buffer, int size);
void copy_replay_data_to_second_slot(unsigned char *replay_data);

/* Returns the selected 448-byte car preparation record in place. The caller must supply an index from 0 through 5. */
static inline CarSettingsSpec *entry_data(struct RaceGameState *gs, int i)
{
    return (CarSettingsSpec *)((CarPrepGameState *)gs)->entry_records[i];
}

typedef struct {
    int garage_id, value;
    CarRecord rec;
    int car_id;
} CarPrepEntrySource;

RaceSetup *GTMenuCreateRaceSetupFromEvent(int, int, RaceDef *, unsigned char *, CarPick *, unsigned char *, CarPick *);
CarPrepEntry *GTMenuPrepareGarageCarEntry(CarPrepEntryList *, int, int, int, int, CarPrepEntrySource *, int, int);
int GTMenuLookupValueByName(const char *);
unsigned int crt_strcmp(const char *lhs, const char *rhs);
void initialize_regional_car_table(char *, int);
extern unsigned char g_race_block_base[88672];

CarPrepEntry *GTMenuPreparePackedCarEntry(CarPrepList *list, int i, int type, int group, int flags, int id, int value, unsigned char *src);

extern unsigned char g_five_character_decode_table[64];
unsigned int get_car_variant_value_by_code(unsigned int car_code, unsigned int variant_code);
unsigned int get_car_variant_values_and_codes(unsigned int car_code, unsigned short **values_out, unsigned char **codes_out);
unsigned next_seeded_random(unsigned *state);

int GTMenuPickRandomRaceCarAndColor(CarPick *dst, struct PackedTableDirectory *group, const ModelList *models,
                             int seed, CarPick *taken, int ntaken);
void GTMenuAssignRaceCarColor(CarColorDst *rec, int x, int idx, int y);

#ifdef __cplusplus
}
#endif

#endif
