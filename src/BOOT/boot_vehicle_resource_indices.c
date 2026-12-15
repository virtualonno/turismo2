#include "boot_entry.h"
#include "boot_volume_key.h"
#include "gt2_config.h"
#include "boot_wheel_filename_key.h"
#include "boot_decimal_prefix.h"
#include "boot_core.h"

extern struct BootEntry g_boot_volume_work_entries[];
extern struct VolumeKey g_volume_range_table[];
extern short g_volume_range_table_count;
extern unsigned int encode_five_character_code(const char *);

/* Use the first filename of each four-file car object group to derive its key. Store a trailing index four positions beyond the last group start. */
void boot_build_car_object_index(void)
{
    struct BootEntry *entry, *base;
    int count;

    entry = boot_resolve_archive_path("/carobj", 0);
    base = g_boot_volume_work_entries;
    entry = &base[entry->index];
    while ((entry->flags & 3) == 1)
        entry++;

    count = 0;
    for (;;) {
        g_volume_range_table[count].key = encode_five_character_code(entry->name);
        g_volume_range_table[count].index = entry->index;
        g_volume_range_table[count].logo = 0;
        count++;
        if (entry[3].flags & 0x80)
            break;
        entry += 4;
    }
    g_volume_range_table_count = count;
    g_volume_range_table[g_volume_range_table_count].index = g_volume_range_table[g_volume_range_table_count - 1].index + 4;
}

extern struct VolumeKey *volume_find_pair_by_key(unsigned int);

/* Associate paired logo files with car keys, applying the regional filename exclusions. Unmatched cars use the first logo index. */
void boot_assign_car_logo_indices(void)
{
    struct BootEntry *entry, *first, *base;
    struct VolumeKey *key;
    unsigned int id;
    int i, fallback;

    entry = boot_resolve_archive_path("/carlogo", 0);
    base = g_boot_volume_work_entries;
    entry = &base[entry->index];
    while ((entry->flags & 3) == 1)
        entry++;
    first = entry;
    for (;;) {
        id = encode_five_character_code(entry->name);
#if GT2_LOCALE_US
        switch ((unsigned char)entry->name[5]) {
        case 'p':
        case 'q':
            break;
        default:
            key = volume_find_pair_by_key(id);
            if (key)
                key->logo = entry->index;
        }
#elif GT2_JP_GT_MODE
        switch ((unsigned char)entry->name[5]) {
        case 'n':
        case 'o':
        case 'p':
        case 'q':
            break;
        default:
            key = volume_find_pair_by_key(id);
            if (key)
                key->logo = entry->index;
        }
#else
        key = volume_find_pair_by_key(id);
        if (key)
            key->logo = entry->index;
#endif
        if (entry[1].flags & 0x80)
            break;
        entry += 2;
    }
    fallback = first->index;
    for (i = 0; i < g_volume_range_table_count; i++) {
        if (!g_volume_range_table[i].logo)
            g_volume_range_table[i].logo = fallback;
    }
}

extern unsigned int g_sorted_entry_codes[];
extern short g_wheel_key_table_count;

void boot_build_wheel_key_table(void)
{
    struct BootEntry *entry = boot_resolve_archive_path("/carwheel", 0);
    struct BootEntry *root = g_boot_volume_work_entries;
    int count;

    entry = root + entry->index;
    while ((entry->flags & 3) == 1)
        entry++;
    count = 0;
    for (;;) {
        g_sorted_entry_codes[count++] = boot_pack_wheel_filename_key(entry->name);
        if (entry->flags & 0x80)
            break;
        entry++;
    }
    g_wheel_key_table_count = count;
}

extern short g_sorted_lookup_values[];
extern short g_engine_id_table_count;

/* Parse the decimal prefix of the first filename in each nine-entry engine group. Stop at the last group or when its first filename byte exceeds '9'. */
void boot_build_engine_id_table(void)
{
    struct BootEntry *entry = boot_resolve_archive_path("/engine", 0);
    struct BootEntry *root = g_boot_volume_work_entries;
    int count;

    entry = root + entry->index;
    while ((entry->flags & 3) == 1)
        entry++;
    count = 0;
    while ((unsigned char)entry->name[0] <= '9') {
        g_sorted_lookup_values[count++] = boot_parse_decimal_prefix(entry->name);
        if (entry[8].flags & 0x80)
            break;
        entry += 9;
    }
    g_engine_id_table_count = count;
}

void boot_init_vehicle_resource_indices(void)
{
    boot_build_case_insensitive_char_map();
    boot_resource_init_noop();
    boot_build_car_object_index();
    boot_assign_car_logo_indices();
    boot_build_wheel_key_table();
    boot_build_engine_id_table();
}
