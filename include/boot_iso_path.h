#ifndef BOOT_ISO_PATH_H
#define BOOT_ISO_PATH_H

unsigned char *boot_resolve_iso_path(unsigned char *ctx, char *path);


unsigned char *boot_find_iso_directory_record(unsigned char *ctx, unsigned int sector, char *name);
#endif
