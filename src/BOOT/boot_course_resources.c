#include "boot_course_resources.h"
#include <strings.h>
#include "gt2_config.h"
#include "gt2_volume_ids.h"

char *boot_find_char_before_nul(char *s, int c)
{
    if (!*s)
        return 0;
    if ((c ^ *s) & 0xff)
        return boot_find_char_before_nul(s + 1, c);
    return s;
}

extern struct BootEntry {
    unsigned int offset;
    unsigned short index;
    unsigned char flags;
    char name[25];
} g_boot_volume_work_entries[];
extern unsigned short g_course_map_base_file_index;
extern unsigned short g_course_map_entry_count;
extern unsigned int g_asset_file_codes[];
extern struct BootEntry *boot_resolve_archive_path(char *path, struct BootEntry *dir);
extern unsigned int compute_name_key(const unsigned char *s);

void boot_build_course_map_index(void)
{
    struct BootEntry *entry, *base;
    int count;

    entry = boot_resolve_archive_path("/crsmap", 0);
    base = g_boot_volume_work_entries;
    entry = &base[entry->index];
    while ((entry->flags & 3) == 1)
        entry++;

    g_course_map_base_file_index = entry->index;
    count = 0;
    for (;;) {
        char name[32], *dot;

        if ((entry->flags & 3) == 1)
            break;
        strcpy(name, entry->name);
        dot = boot_find_char_before_nul(name, '.');
        if (dot)
            *dot = 0;
        g_asset_file_codes[count] = compute_name_key((unsigned char *)name);
        entry++;
        count++;
    }
    g_course_map_entry_count = count;
}

extern struct { char pad[6]; unsigned short count; } g_course_table;
extern void volume_read_file(unsigned int file_id, unsigned int destination);

static inline int is_course_index(unsigned int index, unsigned int count)
{
    return index < count;
}

/* After indexing course maps, load the resource table and convert each record's first word from a relative offset to an address based at the table header. */
void boot_init_course_resources(void)
{
    struct {
        char pad[6];
        unsigned short count;
    } *hdr;
    unsigned int base;
    unsigned int i;

    boot_build_course_map_index();
    base = (unsigned int)&g_course_table;
    hdr = (void *)base;
    volume_read_file(GT2_VOL_COURSE_TABLE, (void *)base);
    for (i = 0; is_course_index(i, hdr->count); ++i) {
        unsigned int *p = (unsigned int *)((char *)hdr + 8 + i * 24);
        *p += base;
    }
}
