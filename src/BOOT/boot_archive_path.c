#include "boot_entry.h"
#include "boot_course_resources.h"

/* Reused as the 768 KiB logo primitive buffer before the directory is loaded. */
struct BootEntry g_boot_volume_work_entries[0xc0000 / sizeof(struct BootEntry)];

char *crt_strncpy_no_pad(char *dst, const char *src, int limit);
unsigned int crt_strcmp(const char *a, const char *b);

/* Resolve absolute paths from the archive root and relative paths from the supplied entry list. Each intermediate entry's index selects the next list. Flag 0x80 marks its last entry. */
struct BootEntry *boot_resolve_archive_path(char *path, struct BootEntry *dir)
{
    char part[256];
    char *slash;
    struct BootEntry *root = g_boot_volume_work_entries;

    unsigned char next = path[1];

    if (*path == '/') {
        if (!next)
            return root;
        path++;
        dir = 0;
    }
    if (!dir)
        dir = root;
    while ((slash = boot_find_char_before_nul(path, '/')) != 0) {
        int len = slash - path;
        crt_strncpy_no_pad(part, path, len);
        part[len] = 0;
        dir = boot_resolve_archive_path(part, dir);
        if (!dir)
            return 0;
        dir = &g_boot_volume_work_entries[dir->index];
        path = slash + 1;
    }
    for (;;) {
        if (!crt_strcmp(dir->name, path))
            return dir;
        if (dir->flags & 128)
            return 0;
        dir++;
    }
}
