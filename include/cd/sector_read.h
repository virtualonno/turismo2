#ifndef SECTOR_READ_H
#define SECTOR_READ_H

struct SectorWindow;

struct SectorWindow *cd_stream_refill_inflate_sector(struct SectorWindow *window);

#endif
