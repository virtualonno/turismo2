#ifndef BOOT_DISC_INDEX_H
#define BOOT_DISC_INDEX_H

#include "boot/boot_iso_record.h"

#ifdef __cplusplus
extern "C" {
#endif

struct BootIsoDirRecord *boot_find_disc_file_record(char *path);
void boot_init_disc_file_index(const char *path);

extern int g_movie_base_lba;

#ifdef __cplusplus
}
#endif

#endif
