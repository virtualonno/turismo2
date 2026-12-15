#include "boot_iso_path.h"
#include "boot_iso_current_directory.h"


/* Replace the current directory record with the first 34 bytes of the resolved record. Leave the current record unchanged if lookup fails. */
int boot_set_iso_current_directory(unsigned char *ctx, char *path)
{
    struct Record {
        unsigned char data[34];
    };
    struct Record *dir = (struct Record *)boot_resolve_iso_path(ctx, path);

    if (!dir)
        return -1;
    *(struct Record *)(34 + ctx) = *dir;
    return 0;
}
