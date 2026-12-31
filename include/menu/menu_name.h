#ifndef MENU_NAME_H
#define MENU_NAME_H

#include "car/table_hook.h"
#include "race/race_game_state.h"
#include "race/race.h"
#include "car/packed_table_directory.h"
#include "car/packed_lookup_api.h"
#include "race_ui/session_name.h"
#include "car/stride_table.h"

struct TableDirectory;
extern struct TableDirectory *override_table_directory;
extern int table_directory_mode;
extern unsigned char g_five_character_decode_table[];
extern RaceOpts g_race_options;


unsigned int crt_strcmp(const char *, const char *);
signed char *packed_directory_get_name_entry(struct PackedTableDirectory *group, int row);
void build_packed_car_record(unsigned char *source, CarRecord *paint);
struct RaceSessionConfig *GTMenuBuildLicenseTestSessionConfig(const char *name);

#endif
