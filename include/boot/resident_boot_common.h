#ifndef RESIDENT_BOOT_COMMON_H
#define RESIDENT_BOOT_COMMON_H

#include "gt2_volume_ids.h"
#include "race/race.h"

#ifdef __cplusplus
extern "C" {
#endif

extern RaceOpts g_race_options;
extern unsigned char g_race_block_base[88672];
extern unsigned short g_sorted_lookup_values[328];
extern unsigned int g_volume_range_table[1122][2];
extern unsigned char g_course_table[5120];
extern unsigned char g_panned_sound_data[528];
extern unsigned short g_volume_file_indices[(GT2_VOL_PATH_COUNT + 7) & ~7];
extern unsigned int g_sorted_entry_codes[192];
extern unsigned int g_asset_file_codes[128];

#ifdef __cplusplus
}
#endif

#endif /* RESIDENT_BOOT_COMMON_H */
