#include <strings.h>

#include "boot_iso_reader.h"
#include "boot_iso_root_directory.h"
#include "boot_iso_record.h"

struct IsoReader;

/* Scan ISO volume descriptors beginning at sector 16. A primary descriptor supplies the root and current directory records. The routine returns -1 even after copying both records. */
int boot_init_iso_root_directory(unsigned char *ctx)
{
    unsigned char *desc;
    int sector;

    *(int *)(360 + ctx) = -1;
    ctx[68] = 0;
    for (sector = 16; ; sector++) {
        desc = (unsigned char *)boot_read_cached_iso_sector((struct IsoReader *)ctx, sector);
        if (!desc)
            return -1;
        if (strncmp((char *)desc + 1, "CD001", 5)) {
            ctx[68] = 2;
            return -1;
        }
        if (desc[0] == 255) {
            ctx[68] = 2;
            return -1;
        }
        if (desc[0] == 1) {
            *(struct BootIsoDirRecord *)(ctx + 34) = *(struct BootIsoDirRecord *)(desc + 156);
            *(struct BootIsoDirRecord *)ctx = *(struct BootIsoDirRecord *)(ctx + 34);
            break;
        }
    }
    return -1;
}
