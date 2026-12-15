#include "resident_boot_common.h"

#define BOOT_BSS __attribute__((section(".bss")))

/* kept: The preceding library BSS ends one word short of the race options; the linker joins units on four-byte boundaries. */
static unsigned int boot_bss_align_pad BOOT_BSS = 0;
unsigned char g_race_options[64] BOOT_BSS = { 0 };
unsigned char g_race_block_base[88672] BOOT_BSS = { 0 };
unsigned short g_sorted_lookup_values[328] BOOT_BSS = { 0 };
unsigned int g_volume_range_table[1122][2] BOOT_BSS = { { 0 } };
unsigned char g_course_table[5120] BOOT_BSS = { 0 };
unsigned char g_panned_sound_data[528] BOOT_BSS = { 0 };
unsigned short g_volume_file_indices[(GT2_VOL_PATH_COUNT + 7) & ~7] BOOT_BSS = { 0 };
unsigned int g_sorted_entry_codes[192] BOOT_BSS = { 0 };
unsigned int g_asset_file_codes[128] BOOT_BSS = { 0 };
