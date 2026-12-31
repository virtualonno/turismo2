#ifndef BOOT_ENTRY_H
#define BOOT_ENTRY_H

struct BootEntry {
    unsigned int offset;
    unsigned short index;
    unsigned char flags;
    char name[25];
};


#ifdef __cplusplus
extern "C" {
#endif

struct BootEntry *boot_resolve_archive_path(char *path, struct BootEntry *dir);

#ifdef __cplusplus
}
#endif

#endif
