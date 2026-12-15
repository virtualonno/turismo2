#ifndef BOOT_ENTRY_H
#define BOOT_ENTRY_H

struct BootEntry {
    unsigned int offset;
    unsigned short index;
    unsigned char flags;
    char name[25];
};


struct BootEntry *boot_resolve_archive_path(char *path, struct BootEntry *dir);
#endif
