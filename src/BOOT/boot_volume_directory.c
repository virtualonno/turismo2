#include "boot_entry.h"
#include "boot_volume_directory.h"
#include "gt2_config.h"
#include "gt2_volume_ids.h"
#include <memory.h>

extern char *g_archive_paths[];
extern unsigned short g_archive_file_offset_indices[];
extern struct BootEntry g_boot_volume_work_entries[0xc0000 / sizeof(struct BootEntry)];

/* Cache the configured archive path indices. Missing paths retain 0xffff; a directory match selects the record immediately after its indexed start. */
void boot_build_archive_path_indices(void)
{
    char **paths = g_archive_paths;
    unsigned short *out = g_archive_file_offset_indices;

    for (;;) {
        struct BootEntry *entry;

        if (*paths == 0)
            break;
        entry = boot_resolve_archive_path(*paths, 0);
        *out = 0xffff;
        if (entry != 0) {
            if (entry->flags & 1) {
                struct BootEntry *root = g_boot_volume_work_entries;
                entry = &root[entry->index] + 1;
            }
            *out = entry->index;
        }
        paths++;
        out++;
    }
}

struct VolumeDirectory {
    char signature[8];
    unsigned short offset_count;
    unsigned short entry_count;
    unsigned int reserved;
    unsigned int offsets[(GT2_VOLUME_DIRECTORY_SIZE - 16) / 4];
};
extern struct VolumeDirectory g_volume_directory;
extern void resident_read_volume_data(void *, unsigned int, unsigned int);

/* Read the volume header and directory data into the archive buffer, retain the header separately, then move the directory from the sector-aligned second offset to the buffer base before resolving predefined paths. */
void boot_load_volume_directory(void)
{
    char *buf = (char *)g_boot_volume_work_entries;

    resident_read_volume_data(buf, 0, 0x80000 + sizeof(g_volume_directory));
    memcpy(&g_volume_directory, buf, sizeof(g_volume_directory));
    memcpy(g_boot_volume_work_entries, (char *)g_boot_volume_work_entries + (g_volume_directory.offsets[1] & ~2047U), 0x80000 + sizeof(g_volume_directory));
    boot_build_archive_path_indices();
}
