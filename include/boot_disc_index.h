#ifndef BOOT_DISC_INDEX_H
#define BOOT_DISC_INDEX_H

#ifdef __cplusplus
extern "C" {
#endif

void *boot_find_disc_file_record(char *path);
void boot_init_disc_file_index(const char *path);

#ifdef __cplusplus
}
#endif

#endif
