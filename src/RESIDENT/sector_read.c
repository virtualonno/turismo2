#include "sector_read.h"

struct SectorWindow {
    int unk0[3];
    unsigned char *start;
    unsigned char *end;
};

extern void cd_stream_pop_sector(void);
extern unsigned char *cd_stream_wait_for_sector(void);

struct SectorWindow *cd_stream_refill_inflate_sector(struct SectorWindow *window)
{
    unsigned char *start;

    cd_stream_pop_sector();
    start = cd_stream_wait_for_sector();
    window->start = start;
    window->end = start + 2048;
    return window;
}
