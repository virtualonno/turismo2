#include <strings.h>

#include "boot/boot_iso_reader.h"
#include "boot/boot_startup.h"
#include "boot/boot_iso_record.h"

struct IsoReader;

struct BootIsoRootDirs {
    struct BootIsoDirRecord current_dir;
    struct BootIsoDirRecord root_dir;
    unsigned char status;
};

struct BootIsoVolumeDescriptor {
    unsigned char type;
    char magic[5];
    unsigned char version;
    unsigned char flags;
    char system_id[32];
    char volume_id[32];
    unsigned char zero_space[8];
    unsigned char volume_space_size[8];
    unsigned char escape_sequences[32];
    unsigned char volume_set_size[4];
    unsigned char volume_sequence_number[4];
    unsigned char logical_block_size[4];
    unsigned char path_table_size[8];
    unsigned char path_table_locations[16];
    struct BootIsoDirRecord root_dir;
};

/* Scan ISO volume descriptors beginning at sector 16. A primary descriptor supplies the root and current directory records. The routine returns -1 even after copying both records. */
int boot_init_iso_root_directory(unsigned char *ctx)
{
    struct BootIsoVolumeDescriptor *desc;
    int sector;

    ((struct IsoReader *)ctx)->sector = (unsigned int)-1;
    ((struct BootIsoRootDirs *)ctx)->status = 0;
    for (sector = 16; ; sector++) {
        desc = (struct BootIsoVolumeDescriptor *)boot_read_cached_iso_sector((struct IsoReader *)ctx, sector);
        if (!desc)
            return -1;
        if (strncmp(desc->magic, "CD001", 5)) {
            ((struct BootIsoRootDirs *)ctx)->status = 2;
            return -1;
        }
        if (desc->type == 255) {
            ((struct BootIsoRootDirs *)ctx)->status = 2;
            return -1;
        }
        if (desc->type == 1) {
            ((struct BootIsoRootDirs *)ctx)->root_dir = desc->root_dir;
            ((struct BootIsoRootDirs *)ctx)->current_dir = ((struct BootIsoRootDirs *)ctx)->root_dir;
            break;
        }
    }
    return -1;
}
