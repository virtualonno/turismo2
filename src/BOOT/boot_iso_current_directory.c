#include "boot/boot_iso_path.h"
#include "boot/boot_startup.h"


struct BootIsoCurrentDirs {
    struct BootIsoDirRecord root_dir;
    struct BootIsoDirRecord current_dir;
};

/* Replace the current directory record with the first 34 bytes of the resolved record. Leave the current record unchanged if lookup fails. */
int boot_set_iso_current_directory(unsigned char *ctx, char *path)
{
    struct BootIsoDirRecord *dir = boot_resolve_iso_path(ctx, path);

    if (!dir)
        return -1;
    ((struct BootIsoCurrentDirs *)ctx)->current_dir = *dir;
    return 0;
}
