#ifndef BOOT_ISO_READER_H
#define BOOT_ISO_READER_H

#include "boot/boot_iso_record.h"

/* The six BSS layouts place the next common after an eight-byte-rounded reader. */
struct IsoReader {
    struct BootIsoDirRecord root_dir;
    struct BootIsoDirRecord current_dir;
    unsigned char status;
    /* opaque-witness: raw split-sector ISO-9660 directory record reassembly staging area across sector boundaries. */
    unsigned char split_record_buf[291];
    unsigned int sector;
    /* opaque-witness: raw 2048-byte ISO-9660 sector cache read from CD and scanned as variable-length directory records. */
    char buf[2048];
} __attribute__((aligned(8)));


#ifdef __cplusplus
extern "C" {
#endif

char *boot_read_cached_iso_sector(struct IsoReader *ctx, unsigned int sector);

#ifdef __cplusplus
}
#endif

#endif
