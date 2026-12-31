#include "audio/seq_control.h"
#include "audio/seq_fade.h"
#include "audio/sound_driver.h"

struct GtosSequencer g_seq_state;

void seq_set_master_volume(unsigned short vol)
{
    struct GtosSequence *seq;

    g_seq_state.vol = vol;
    for (seq = g_seq_state.head; seq != 0; seq = seq->next) {
        seq_update_volumes(seq);
    }
}

void seq_unlink(struct GtosSequence *p)
{
    struct GtosSequence *prev = 0;
    struct GtosSequence *q = g_seq_state.head;
    while (q) {
        if (q == p) {
            if (prev) {
                prev->next = q->next;
            } else {
                g_seq_state.head = q->next;
            }
            return;
        }
        prev = q;
        q = q->next;
    }
}

void seq_open(struct GtosSequence *seq, struct SeqHdr *hdr, void *inst)
{
    int i;
    struct GtosSeqTrack *trk;

    seq_unlink(seq);
    seq->next = 0;
    seq->vol = hdr->vol;
    seq->cur_vol = (g_seq_state.vol * hdr->vol) >> 14;
    seq->inst = inst;
    seq->acc = seq->step = 480000000 / g_seq_state.rate;
    seq->tempo = hdr->tempo;
    for (i = 0; i < 16; i++) {
        trk = &seq->trk[i];
        trk->ptr = (unsigned char *)hdr->tracks[i];
        do {
            unsigned char b;
            if ((trk->delta = *trk->ptr++) & SEQ_VLQ_MORE) {
                trk->delta &= SEQ_VLQ_DATA_MASK;
                do {
                    unsigned int d = trk->delta << 7;
                    b = *trk->ptr++;
                    trk->delta = d + (b & SEQ_VLQ_DATA_MASK);
                } while (b & SEQ_VLQ_MORE);
            }
        } while (0);
        trk->vol = 0x4000;
        trk->cur_vol = seq->cur_vol;
        trk->pitch = 0;
        trk->pan = 0;
        trk->prog = 0;
        trk->sp = -1;
    }
}

void seq_link(struct GtosSequence *s)
{
    s->next = g_seq_state.head;
    g_seq_state.head = s;
}

void seq_update_volumes(struct GtosSequence *s)
{
    int i;
    int vol;
    struct GtosSeqTrack *t;

    vol = (g_seq_state.vol * s->vol) >> 14;
    s->cur_vol = vol;
    for (i = 0, t = s->trk; i < 16; i++, t++) {
        t->cur_vol = (vol * (unsigned int)t->vol) >> 14;
    }
}

void seq_play(struct GtosSequence *s)
{
    seq_unlink(s);
    seq_update_volumes(s);
    seq_link(s);
}

void seq_stop(struct GtosSequence *s)
{
    int i;
    struct GtosSeqSlot *p;
    seq_unlink(s);
    for (i = 0, p = g_seq_state.slots; i < 25; i++, p++) {
        if (p->seq == s) {
            p->seq = 0;
        }
    }
}

unsigned short voice_note_to_pitch(int note, int base)
{
    int oct = -2;
    int diff = note - base;
    int p;

    if (diff < 0) {
        while (diff < 0) {
            diff += 3072;
            oct--;
        }
    } else {
        while (diff >= 3072) {
            diff -= 3072;
            oct++;
        }
    }
    p = voice_pitch_table[(unsigned int)diff >> 3];
    return (oct > 0) ? (p << oct) : (p >> -oct);
}

void voice_play(signed char *handle, struct VoiceDesc *param)
{
    int idx = voice_alloc(param->prio);
    if (handle != 0) {
        *handle = idx;
    }
    if (idx >= 0) {
        g_sound_voice_state.voices[idx].active = 1;
        g_sound_voice_state.voices[idx].handle = handle;
        voice_start(idx, param);
    }
}
