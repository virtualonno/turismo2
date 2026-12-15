#include "boot_iso_reader.h"

extern void cd_stream_seek_sector(char *, unsigned, unsigned);

/* Reuse the reader's single 2048-byte buffer when the sector number matches. A different sector replaces the buffer contents. */
char *boot_read_cached_iso_sector(struct IsoReader *ctx, unsigned int sector)
{
    if (ctx->sector != sector) {
        ctx->sector = sector;
        cd_stream_seek_sector(ctx->buf, sector, 2048);
    }
    return ctx->buf;
}
