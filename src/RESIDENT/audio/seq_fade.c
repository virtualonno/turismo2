#include "audio/seq_fade.h"
#include "audio/sound_driver.h"

void seq_fade_start(struct GtosSeqFade *f, int from, int to, int ms)
{
    int diff = to - from;
    int neg;
    int ticks;
    int step;
    int rem;
    int dir;

    if (diff == 0) {
        f->count = 0;
        return;
    }
    if (diff > 0) {
        neg = 0;
    } else {
        neg = 1;
        diff = -diff;
    }
    ticks = (ms * (int)g_seq_state.rate) / 1000;
    if (ticks == 0) {
        ticks = 1;
    }
    step = diff / ticks;
    rem = diff % ticks;
    if (rem != 0) {
        dir = 1;
    } else {
        dir = 0;
    }
    if (neg != 0) {
        step = -step;
        dir = -dir;
    }
    f->step = step;
    f->dir = dir;
    f->err_dec = rem;
    f->err_inc = ticks;
    f->err = ticks >> 1;
    f->count = ticks;
}

int seq_fade_tick(struct GtosSeqFade *f)
{
    int delta;

    if (f->count == 0) {
        return 0;
    }
    f->count--;
    delta = f->step;
    if (f->dir != 0) {
        f->err -= f->err_dec;
        if (f->err_dec < 0) {
            delta += f->dir;
            f->err += f->err_inc;
        }
    }
    return delta;
}

void seq_set_volume_fade(struct GtosSequence *seq, unsigned short to, int time)
{
    seq->fade.count = 0;
    seq_fade_start(&seq->fade, seq->vol, to, time);
}

void seq_set_master_fade(unsigned short to, int time)
{
    g_seq_state.fade.count = 0;
    seq_fade_start(&g_seq_state.fade, g_seq_state.vol, to, time);
}
