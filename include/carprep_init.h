#ifndef CARPREP_INIT_H
#define CARPREP_INIT_H

#include "game_state.h"
#include "carprep_setup.h"

extern GameState g_game_state;
extern unsigned char g_five_character_decode_table[];
extern int table_directory_mode;
extern struct TableDirectory *override_table_directory;
extern int g_gtmenu_event_directory;
extern int g_license_test_table_directory;
extern RaceOpts g_race_options;

void carprep_clear_work_buffer(void *dst);
char *get_car_variant_trailing_data(int id);
void build_packed_car_record(void *src, CarRecord *dst);
void buildCarSettingsFromRecord(CarRecord *rec, void *data);
unsigned short get_car_variant_value_by_code(int car_id, int color_id);
int get_car_variant_values_and_codes(int car_id, unsigned short **out_colors, unsigned char **out_ids);
unsigned int next_seeded_random(int seed);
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
int load_car_data_table_directory(void *buffer, int size);
void race_session_overlay_entry(int);
void overlay_switch_to_entry(int slot, void (*callback)(int), ...);

#endif
