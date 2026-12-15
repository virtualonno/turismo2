#include "movie_loop.h"
#include "movie_ring.h"
#include <memory.h>

void movie_ring_init(MovieRing *ring)
{
    memset(ring, 0, sizeof(*ring));
}

int irq_critical_lock(int state);
int cd_stream_cmd(int cmd);

int movie_ring_start(MovieRing *ring)
{
    int saved;
    int flags;
    unsigned long **frames;
    unsigned long *first;
    int ret;

    saved = irq_critical_lock(0);
    flags = ring->flags;
    frames = ring->frames;
    ring->read_index = 0;
    ring->write_index = 0;
    ring->count = 0;
    ring->flags = flags & 1;
    first = *frames;
    ring->frame = 0;
    ring->sector = 0;
    ring->write_ptr = first;
    ret = cd_stream_cmd(5);
    irq_critical_lock(saved);
    return ret;
}

void cd_stream_stop(void);

void movie_ring_stop(MovieRing *ring)
{
    int saved;

    saved = irq_critical_lock(0);
    ring->flags |= 4;
    cd_stream_stop();
    irq_critical_lock(saved);
}

int cd_get_sector(void *dst, int size);

int movie_ring_read_sector(MovieRing *s)
{
    union {
        int words[8];
        unsigned int uwords[8];
        unsigned short halves[16];
    } raw;
    unsigned int m0, m1;

    cd_get_sector(raw.words, 8);
    m0 = raw.halves[0];
    m1 = raw.halves[1];
    if (m0 != 0x160) {
        return 0;
    }
    if (m1 != 0x5349) {
        return 0;
    }
    {
        int flags;
        int cur_chunk;
        unsigned int cur_frame;
        int dst;
        int next_dst;
        short idx;
        short count;
        short max;
        unsigned int end_frame;
        unsigned int frame;
        int chunk;
        int total_chunks;

        flags = s->flags;
        cur_chunk = s->sector;
        cur_frame = s->frame;
        dst = (int)s->write_ptr;
        idx = s->write_index;
        count = s->count;
        max = s->capacity;
        next_dst = dst;
        if (flags & 4) {
            return 1;
        }
        end_frame = raw.uwords[4] & 0x3fffffff;
        frame = raw.uwords[2];
        chunk = raw.halves[2];
        total_chunks = raw.halves[3];

        if (chunk == 0) {
            flags &= ~2;
            if (count == max) {
                goto drop;
            }
            cur_frame = frame;
            dst = (int)s->frames[idx];
            cur_chunk = 0;
        } else {
            if ((flags & 2) || cur_frame != frame || cur_chunk != chunk) {
            drop:
                flags |= 2;
                if (frame >= end_frame) {
                    flags |= 4;
                }
                goto done;
            }
        }

        cur_chunk++;
        next_dst = dst + 0x7e0;
        if (chunk == total_chunks - 1) {
            idx++;
            count++;
            if (idx == max) {
                idx = 0;
            }
            next_dst = (int)s->frames[idx];
            if (frame >= end_frame) {
                flags |= 4;
            }
        }
        cd_get_sector((void *)dst, 504);

    done:
        s->flags = flags;
        s->sector = cur_chunk;
        s->frame = cur_frame;
        s->write_ptr = (unsigned long *)next_dst;
        s->write_index = idx;
        s->count = count;
                { int ret = flags & 4; return ret != 0; }
    }
}

int movie_ring_dequeue(MovieRing *ring)
{
    int saved;
    int index, count, capacity;
    unsigned long *frame;

    saved = irq_critical_lock(0);
    index = ring->read_index;
    count = ring->count;
    capacity = ring->capacity;
    frame = 0;
    if (count != 0) {
        frame = ring->frames[index];
        index++;
        if (index == capacity)
            index = 0;
        ring->read_index = index;
    }
    irq_critical_lock(saved);
    return (int)frame;
}

void movie_ring_release(MovieRing *ring)
{
    int saved;
    int count;

    saved = irq_critical_lock(0);
    count = ring->count;
    if (count != 0) {
        count--;
    }
    ring->count = count;
    irq_critical_lock(saved);
}
