#ifndef BOOT_ISO_READER_H
#define BOOT_ISO_READER_H

/* The six BSS layouts place the next common after an eight-byte-rounded reader. */
struct IsoReader {
    unsigned char pad[360];
    unsigned int sector;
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
