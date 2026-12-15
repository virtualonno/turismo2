#include "movie_loop.h"
#include "movie_player.h"
#include "movie_ring.h"

static MoviePlayer *g_movie_player;

static inline void (*gpu_set_sync_cb(void (*cb)(void)))(void)
{
    GpuSyncState *g = &g_gpu_sync_state;
    void (*prev)(void) = g->sync_cb;
    g->sync_cb = cb;
    return prev;
}

static inline void cd_stream_set_loop(int loop)
{
    g_cd_stream_state.filter.loop = loop;
}

static inline void cd_stream_set_range(int start, int end)
{
    g_cd_stream_state.filter.start_sector = start;
    g_cd_stream_state.filter.end_sector = end;
}

static inline void cd_stream_set_filter(int file, int channel)
{
    CdStreamFilter *f = &g_cd_stream_state.filter;
    f->file = file;
    f->channel = channel;
}

static inline void cd_stream_set_sector_cb(int (*cb)(int, int))
{
    g_cd_stream_state.filter.sector_cb = cb;
}

void movie_player_init(MoviePlayer *m, int is24)
{
    g_movie_player = m;
    m->frame_done_cb = 0;
    movie_ring_init(&m->ring);
    mdec_slice_init(&m->slice, is24);
    m->prev_gpu_cb = gpu_set_sync_cb(movie_gpu_sync_trampoline);
}

void movie_player_shutdown(MoviePlayer *m)
{
    g_gpu_sync_state.sync_cb = m->prev_gpu_cb;
}

void movie_player_set_ring(MoviePlayer *m, int capacity, unsigned long **frames)
{
    MovieRing *ring = &m->ring;

    ring->capacity = capacity;
    ring->frames = frames;
}

void movie_player_set_rl_buffers(MoviePlayer *m, unsigned long *buf0, unsigned long *buf1)
{
    m->rl_buf[0] = buf0;
    m->rl_buf[1] = buf1;
}

void movie_player_set_slice_buffers(MoviePlayer *m, int buf0, int buf1)
{
    MdecSlice *slice = &m->slice;

    slice->slice_buf[0] = buf0;
    slice->slice_buf[1] = buf1;
}

void movie_player_set_track(MoviePlayer *m, int track)
{
    int start = g_movie_sector_offsets[track];
    int count = g_movie_sector_offsets[track + 1] - start - 25;

    start += g_movie_base_lba;
    movie_player_set_sectors(m, start, count);
}

void movie_player_set_sectors(MoviePlayer *m, int first, int count)
{
    CdStreamState *cd;
    int end;

    cd_stream_reset();
    end = first + count;
    end -= 1;
    cd = &g_cd_stream_state;
    cd->filter.mode = 0xc0;
    cd->flags = 0x8000;
    cd_stream_set_loop(0);
    cd_stream_set_range(first, end);
    cd_stream_set_filter(1, 7);
    cd_stream_set_sector_cb(movie_sector_trampoline);
}

void movie_player_start(MoviePlayer *m)
{
    m->rl = 0;
    DecDCTReset(1);
    DecDCToutCallback(movie_dct_out_trampoline);
    movie_ring_start(&m->ring);
}

int movie_player_poll_status(MoviePlayer *m)
{
    int saved;
    int status;

    saved = irq_critical_lock(0);
    status = 1;
    if ((unsigned short)m->ring.count == 0) {
        if (m->ring.flags & 4) {
            status = 2;
        } else if (g_cd_stream_state.active == 0) {
            status = 3;
        }
    } else if (m->slice.state == 2) {
        status = 0;
    }
    irq_critical_lock(saved);
    return status;
}

void movie_player_stop(MoviePlayer *m)
{
    DecDCToutCallback(0);
    mdec_slice_stop(&m->slice);
    movie_ring_stop(&m->ring);
}

void movie_player_pause(MoviePlayer *m)
{
    cd_stream_cmd(6);
}

int movie_player_start_decode(MoviePlayer *m)
{
    unsigned long *rl = m->rl;

    if (rl == 0) {
        return 0;
    }
    mdec_slice_set_size(&m->slice, m->w, m->h);
    movie_decode_start(&m->slice, m->x, m->y, rl);
    return 1;
}

unsigned long *movie_player_vlc_frame(MoviePlayer *m, int x, int y)
{
    MovieRing *ring = &m->ring;
    unsigned short *frame;
    unsigned long *rl;
    unsigned long *next;

    frame = (unsigned short *)movie_ring_dequeue(ring);
    m->x = x;
    m->y = y;
    m->w = frame[2];
    m->h = frame[3];
    rl = m->rl_buf[0];
    next = m->rl_buf[1];
    m->rl_buf[1] = rl;
    m->rl_buf[0] = next;
    mdec_decode_bitstream(frame, (unsigned short *)rl);
    movie_ring_release(ring);
    m->rl = rl;
    return rl;
}

void movie_player_decode_then_vlc(MoviePlayer *m, int x, int y)
{
    movie_player_start_decode(m);
    movie_player_vlc_frame(m, x, y);
}

void movie_player_vlc_then_decode(MoviePlayer *m, int x, int y)
{
    movie_player_vlc_frame(m, x, y);
    movie_player_start_decode(m);
}

int movie_sector_trampoline(int a, int b)
{
    return movie_sector_cb(g_movie_player, a, b);
}

static inline unsigned char movie_player_slice_state(const volatile MoviePlayer *m)
{
    return m->slice.state;
}

int movie_sector_cb(MoviePlayer *m, int a, int b)
{
    MovieRing *ring = &m->ring;
    int flags = m->ring.flags;

    if (movie_player_slice_state(m) == 0) {
        m->ring.flags = flags | 8;
        return (flags & 4) ? 2 : 0;
    }
    return movie_ring_read_sector(ring) ? 2 : 0;
}

void movie_dct_out_trampoline(void)
{
    movie_dct_out_cb(g_movie_player);
}

void movie_dct_out_cb(MoviePlayer *m)
{
    MdecSlice *s = &m->slice;
    MovieRing *ring;
    int left;
    int is24;
    int x;

    left = m->slice.slices_left;
    is24 = m->slice.is24;
    gpu_load_image(s, (void *)m->slice.slice_buf[left & 1], 0);
    x = m->slice.x;
    x += s->w;
    left--;
    m->slice.slices_left = left;
    m->slice.x = x;
    ring = &m->ring;
    if (m->ring.flags & 8) {
        m->ring.flags &= ~8;
        movie_ring_read_sector(ring);
    }
    if (left == 0 || m->slice.state != 0) {
        m->slice.state = 1;
    } else {
        if (is24 == 0) {
            gpu_dma_sync();
        }
        DecDCTout((unsigned long *)m->slice.slice_buf[left & 1], m->slice.slice_words);
    }
}

void movie_gpu_sync_trampoline(void)
{
    movie_gpu_sync_cb(g_movie_player);
}

void movie_gpu_sync_cb(MoviePlayer *m)
{
    void (*cb)(void) = m->frame_done_cb;

    if (m->slice.state == 1) {
        m->slice.state = 2;
        if (cb != 0) {
            cb();
        }
    }
}
