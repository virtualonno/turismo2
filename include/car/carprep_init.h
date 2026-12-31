#ifndef CARPREP_INIT_H
#define CARPREP_INIT_H

#include "car/table_hook.h"
#include "game_state.h"
#include "car/carprep_setup.h"
#include "race_ui/session_name.h"
#include "car/packed_lookup_api.h"
#include "car/packed_table_directory.h"
#include "car/stride_table.h"

extern GameState g_game_state;
extern unsigned char g_five_character_decode_table[];
extern int table_directory_mode;
extern struct TableDirectory *override_table_directory;
extern int g_gtmenu_event_directory;
extern RaceOpts g_race_options;

void carprep_clear_work_buffer(void *dst);
unsigned int get_car_variant_trailing_data(unsigned int car_code);
void build_packed_car_record(unsigned char *src, CarRecord *dst);
unsigned int get_car_variant_value_by_code(unsigned int car_code, unsigned int variant_code);
unsigned int get_car_variant_values_and_codes(unsigned int car_code, unsigned short **values_out, unsigned char **codes_out);
unsigned next_seeded_random(unsigned *state);
int count_nonzero_entries_after_header_16(const int *table);
unsigned int is_car_available_in_current_region(unsigned int car_code);
int disp_wait_vsync(int);
signed char *packed_directory_get_name_entry(struct PackedTableDirectory *tables, int id);

unsigned int resolve_packed_event_row(unsigned int packedEventReference);
void build_packed_car_record_with_overrides(unsigned char *src, CarRecord *dst);
struct PackedTableDirectory *load_car_data_table_directory(void *buffer, int size);
void race_session_overlay_entry(int);
void overlay_switch_to_entry(int mode, int entry, ...);

#endif
