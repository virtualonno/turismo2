#ifndef GT2_INFLATE_H
#define GT2_INFLATE_H

struct InflateEntry {
    struct InflateEntry *next;
    unsigned short value;
    unsigned char bits, op;
};
struct InflateState {
    struct InflateState *(*poll)(struct InflateState *), *(*refill)(struct InflateState *);
    unsigned short *input_start, *input, *input_end;
    unsigned bits;
    int remaining;
    struct InflateState *(*flush)(struct InflateState *);
    unsigned char *output_start, *output, *output_end;
    struct InflateEntry *pool_start, *pool_end;
    struct InflateEntry *pool, *literal, *distance;
    int lit_mask, dist_mask;
    unsigned extra;
};

struct SectorWindow;

void inflateGzipStream(struct InflateState *s);
int InflateCdStream(unsigned char *dest, int offset, unsigned size);
struct SectorWindow *cd_stream_refill_inflate_sector(struct SectorWindow *window);

#endif
