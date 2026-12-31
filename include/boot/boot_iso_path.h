#ifndef BOOT_ISO_PATH_H
#define BOOT_ISO_PATH_H

#include "boot/boot_iso_record.h"

#ifdef __cplusplus
extern "C" {
#endif

struct BootIsoDirRecord *boot_resolve_iso_path(unsigned char *ctx, char *path);
struct BootIsoDirRecord *boot_find_iso_directory_record(unsigned char *ctx, unsigned int sector, char *name);

#ifdef __cplusplus
}
#endif

#endif
