#include "gt2_config.h"
#include "gt2_volume_ids.h"
#include "gt2_race_config.h"
#include "inflate.h"
#include "inflate_tables.h"
#include "load_gtzip_tim.h"
#include "runtime_hooks.h"
#include "sector_read.h"

struct SectorWindow;
extern void cd_stream_reset_ring(void);
extern unsigned char *cd_stream_wait_for_sector(void);
extern void cd_stream_poll_completion(void);
extern void cd_stream_wait_idle(void);
struct StreamDriver;
extern struct StreamDriver g_cd_stream_state;

#define WINDOW_SECTORS GT2_GTZIP_WINDOW_SECTORS

typedef struct InflateState *(*InflateFn)(struct InflateState *);

static __inline__ void stream_init(struct InflateState *s, InflateFn refill, unsigned char *in, int avail,
                                   unsigned char *out, char *pool, int pool_size)
{
    if (!refill || !avail)
        avail = -1;
    else
        avail = (avail + 1) & ~1;
    s->refill = refill;
    s->input_start = (unsigned short *)in;
    s->input = (unsigned short *)in;
    s->input_end = (unsigned short *)(in + avail);
    s->flush = 0;
    s->output_start = out;
    s->output = out;
    s->output_end = out - 1;
    s->pool_start = (struct InflateEntry *)pool;
    s->pool_end = (struct InflateEntry *)(pool + pool_size);
}

__asm__(
    ".text\n"
    ".align 2\n"
    ".globl cd_stream_inflate_sector_with_buffers\n"
    "cd_stream_inflate_sector_with_buffers:\n"
    "\tsll $5, $5, 11\n"
);

static int InflateCdStreamWithBuffers(unsigned char *dest, int offset, unsigned size, unsigned char *window,
                  int windowSectors, char *inflatePool, int inflatePoolSize)
{
    struct InflateState inflateState;
    int firstSector, endSectorExclusive;
    int offsetInSector;

    check_stack_heap_gap();
    offsetInSector = offset & 0x7ff;
    firstSector = offset >> 11;
    endSectorExclusive = (offset + size + 2047) >> 11;
    inflateState.poll = 0;
    stream_init(&inflateState, (InflateFn)cd_stream_refill_inflate_sector, window + offsetInSector, 2048 - offsetInSector, dest, inflatePool, inflatePoolSize);
    ((unsigned char *)&g_cd_stream_state)[0x20] = 0;
    ConfigureCdStreamWindow(window, windowSectors, firstSector, endSectorExclusive);
    cd_stream_reset_ring();
    cd_stream_wait_command7();
    cd_stream_wait_for_sector();
    inflateGzipStream(&inflateState);
    cd_stream_poll_completion();
    cd_stream_wait_idle();
    return 1;
}

__asm__(
    ".text\n"
    ".align 2\n"
    ".globl cd_stream_inflate_sector\n"
    "cd_stream_inflate_sector:\n"
    "\tsll $5, $5, 11\n"
);

int InflateCdStream(unsigned char *dest, int offset, unsigned size)
{
    unsigned char window[WINDOW_SECTORS * 2048];
    char inflatePool[12288];

    return InflateCdStreamWithBuffers(dest, offset, size, window, WINDOW_SECTORS, inflatePool, sizeof(inflatePool));
}
