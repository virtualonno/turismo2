#ifndef MENU_NAME_H
#define MENU_NAME_H

#include "race_game_state.h"

struct PackedTableDirectory;
struct TableDirectory;
struct StrideTable;
struct CarSpec;
struct CarSetup;

extern struct PackedTableDirectory *g_license_test_table_directory;
extern struct TableDirectory *override_table_directory;
extern int table_directory_mode;
extern unsigned char g_five_character_decode_table[];
extern struct CarSetup g_race_options;

struct CarSpec *packed_directory_find_row_by_name(void *group, const char *name);
unsigned int crt_strcmp(const char *, const char *);
signed char *packed_directory_get_name_entry(void *group, int row);
char *stride_table_get_row(struct StrideTable *table, int index);
void *resolve_packed_event_row(int model);
void build_packed_car_record(void *source, void *paint);
int buildCarSettingsFromRecord(void *paint, void *dst);
void copy_string_to_second_16byte_field(struct RaceSessionConfig *config, signed char *text);
void set_session_course_by_name(struct RaceSessionConfig *config, signed char *text);
struct RaceSessionConfig *GTMenuBuildLicenseTestSessionConfig(const char *name);

#endif
