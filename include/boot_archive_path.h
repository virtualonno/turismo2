#ifndef BOOT_ARCHIVE_PATH_H
#define BOOT_ARCHIVE_PATH_H

#include "boot_entry.h"

extern struct BootEntry g_boot_volume_work_entries[0xc0000 / sizeof(struct BootEntry)];

#endif
