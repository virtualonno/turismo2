#include "cd/sector_read.h"
#include "../resident_internal.h"

struct SectorWindow {
    unsigned char sector_window_state[12];
    unsigned char *start;
    unsigned char *end;
};

struct SectorWindow *cd_stream_refill_inflate_sector(struct SectorWindow *window)
{
    unsigned char *start;

    cd_stream_pop_sector();
    start = cd_stream_wait_for_sector();
    window->start = start;
    window->end = start + 2048;
    return window;
}
