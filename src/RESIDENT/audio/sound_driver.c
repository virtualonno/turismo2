#include "boot/resident_boot_common.h"
#include "gt2_config.h"
#include "runtime/resident_hooks.h"
#include "audio/seq_control.h"
#include "audio/seq_fade.h"
#include "audio/sound_driver.h"
#include <memory.h>

struct SpuVoiceState g_sound_voice_state;

/* Poll all 24 SPU voice envelopes until they reach zero or the polling limit expires. */
void spu_wait_for_voice_silence(void)
{
    int timeout = 0;
    int i;
    int busy;

    if (g_sound_initialized) {
        while (1) {
            if (timeout > 0x675bff)
                break;
            busy = 0;
            for (i = 0; i < 24; i++) {
                if (SPU_REGS->v[i].envx)
                    busy = 1;
            }
            timeout++;
            if (!busy)
                break;
        }
    }
}

/* Stop all voices only when the sound driver is initialized. */
void call_voice_stop_all(void)
{
    if (g_sound_initialized)
        voice_stop_all();
}

/* Invalidate all voice handles and flush silence and key-off requests while normal sound updates are suspended. */
void voice_stop_all(void)
{
    int saved = g_sound_initialized;
    int i;
    struct Voice *v;

    g_sound_initialized = 0;
    for (i = 0, v = g_sound_voice_state.voices; i < 24; i++, v++) {
        v->dirty = 2;
        v->vol.word = 0;
        v->stop = 1;
        v->trig = 0;
        v->lock = 0;
        v->active = 0;
        if (v->handle != 0) {
            *v->handle = -1;
            v->handle = 0;
        }
    }
    sound_flush_voices();
    g_sound_initialized = saved;
}

typedef struct SoundEntry {
    unsigned short ssa;
    short volume;
    unsigned short base_note;
    unsigned short adsr1;
    unsigned char prio;
    unsigned char sound_priority_reserved[1];
    unsigned char rev;
    unsigned char sound_reverb_reserved[1];
    unsigned char note;
    int adsr;
} SoundEntry;
/* Play a bank entry with master-volume scaling and stereo pan. A negative priority selects the entry's default. */
static void sfx_play_entry(SoundEntry *entry, int pan, int vol, int prio)
{
    struct VoiceDesc param;

    if (vol == 0) {
        return;
    }
    vol = (g_race_block_base[0xb4] * vol) / 255;
    vol = (vol * entry->volume) >> 14;
    if (vol >= 0x4000) {
        vol = 0x3fff;
    }
    voice_pan_volume(&param.vol, vol, pan);
    param.pitch = (short)voice_note_to_pitch(entry->note << 8, entry->base_note);
    param.length = entry->adsr1;
    param.adsr = entry->adsr;
    param.ssa = entry->ssa;
    if (prio >= 0) {
        param.prio = prio;
    } else {
        param.prio = entry->prio;
    }
    param.rev = entry->rev;
    voice_play(0, &param);
}

void sound_effect_voice_init(void *sound, unsigned int sample_addr)
{
    struct SoundEffectVoiceState {
        unsigned int value;
        signed char index;
    } *entry = sound;

    entry->value = sample_addr;
    entry->index = -1;
}

struct SoundInstance {
    SoundEntry *entry;
    signed char handle;
};

void sound_effect_voice_stop(unsigned int sound_addr);

/* Start or update an effect voice using scaled stereo levels and pitch. Stop the voice when both scaled levels are zero. */
void sound_effect_voice_update(struct SoundInstance *sound, int left, int right, int prio, int pitch_scale)
{
    struct VoiceDesc param;
    int pitch;

    left = g_race_block_base[0xb4] * left / 255;
    right = g_race_block_base[0xb4] * right / 255;
    if (!(left | right)) {
        sound_effect_voice_stop((unsigned int)sound);
        return;
    }

    param.vol.channels.l = left < 0x4000 ? left : 0x3fff;
    param.vol.channels.r = right < 0x4000 ? right : 0x3fff;
    pitch = voice_note_to_pitch(sound->entry->note << 8, sound->entry->base_note) * pitch_scale >> 12;
    if (sound->handle >= 0) {
        if (prio >= 0)
            voice_set_priority(&sound->handle, prio);
        voice_set_pitch(&sound->handle, pitch);
        voice_set_volume(&sound->handle, &param.vol.channels);
    } else {
        param.pitch = pitch;
        param.length = sound->entry->adsr1;
        param.adsr = sound->entry->adsr;
        param.ssa = sound->entry->ssa;
        if (prio < 0)
            param.prio = sound->entry->prio;
        else
            param.prio = prio;
        param.rev = sound->entry->rev;
        voice_play(&sound->handle, &param);
    }
}

/* Key off and release the voice owned by the sound instance. */
void sound_effect_voice_stop(unsigned int sound_addr)
{
    signed char *voice_handle = (signed char *)(sound_addr + 4);

    voice_key_off(voice_handle);
    voice_release(voice_handle);
}

typedef struct SequenceBufferEntry {
    unsigned int data_addr;
    unsigned int remaining_bytes;
    unsigned int saved_sound_buffer_state;
} SequenceBufferEntry;
int sound_buffer_state = 4112;

/* Record the destination region and snapshot the current sound-buffer state. */
void init_sequence_buffer(SequenceBufferEntry *entry, unsigned int data_addr, unsigned int remaining_bytes)
{
    unsigned int saved_state;

    saved_state = *(unsigned int *)&sound_buffer_state;
    entry->data_addr = data_addr;
    entry->remaining_bytes = remaining_bytes;
    entry->saved_sound_buffer_state = saved_state;
}


struct SequenceBufferDescriptor {
    unsigned int head[2];
    unsigned int saved_state;
};

/* Restore the descriptor's saved sound-buffer state and return the previous state. */
unsigned int restore_sequence_buffer_state(unsigned int entry_addr)
{
    unsigned int saved_state;
    unsigned int previous_state;

    saved_state = ((struct SequenceBufferDescriptor *)entry_addr)->saved_state;
    previous_state = set_sound_buffer_state(saved_state);
    return previous_state;
}

int stream_volume_sound_bank_by_index(int id, void *dst, unsigned int length, int mode);

/* Stream a bank into the descriptor's destination and advance the sound-buffer state using the loaded header. */
unsigned int load_sequence_buffer_file(unsigned int *entry, unsigned int file_key, unsigned int stream_mode, unsigned int mode)
{
    int (*load)();
    unsigned int result;

    if (mode)
        load = (int (*)())stream_volume_sound_bank_by_index;
    else
        load = (int (*)())&stream_volume_sound_bank;
    result = load(file_key, entry[0], entry[2], stream_mode);
    *(unsigned int *)&sound_buffer_state += (((unsigned int *)entry[0])[4] + 31) & ~15;
    return result;
}

static int sequence_buffer_cursor = 0;
static int sequence_buffer_remaining = 0;

/* Load at the current sequence-buffer cursor and consume the byte count returned by the loader. */
unsigned int load_next_sequence_buffer_file(unsigned int *entry, unsigned int file_key, unsigned int stream_mode, unsigned int mode)
{
    unsigned int offset = *(unsigned int *)&sequence_buffer_cursor;
    unsigned int remaining = *(unsigned int *)&sequence_buffer_remaining;
    unsigned int size;

    init_sequence_buffer(entry, offset, remaining);
    size = load_sequence_buffer_file(entry, file_key, stream_mode, mode);
    *(unsigned int *)&sequence_buffer_cursor = offset + size;
    *(unsigned int *)&sequence_buffer_remaining = remaining - size;
    return size;
}

struct SoundBankSampleTableRef {
    unsigned int header_words[7];
    unsigned int sample_table;
};

/* Return the address of the indexed 20-byte sample descriptor in the referenced bank. */
unsigned int sound_bank_get_sample(unsigned int bank_ref_addr, unsigned int sample_index)
{
    unsigned int sample_addr;

    sample_addr = (*(struct SoundBankSampleTableRef **)bank_ref_addr)->sample_table + sample_index * 20;
    return sample_addr;
}

/* Look up a bank sample and play it with the requested pan, volume and priority. */
void sound_play_panned(unsigned int bank_ref_addr, unsigned int sample_index, unsigned int pan, unsigned int volume, unsigned int priority)
{
    sfx_play_entry((SoundEntry *)sound_bank_get_sample(bank_ref_addr, sample_index), pan, volume, priority);
}

int set_sound_buffer_state(int value)
{
    int old = sound_buffer_state;
    sound_buffer_state = value;
    return old;
}

/* Set the starting cursor and available byte count for successive sequence-buffer loads. */
void set_sequence_buffer_region(unsigned int start_addr, unsigned int capacity_bytes)
{
    *(unsigned int *)&sequence_buffer_cursor = start_addr;
    *(unsigned int *)&sequence_buffer_remaining = capacity_bytes;
}

/* Rebase instrument-bank pointers in place and optionally relocate sample offsets in eight-byte SPU units. Reject invalid bank magic. */
struct InstBank *inst_bank_relocate(struct InstBank *b, unsigned int spu_addr)
{
    unsigned int delta;
    unsigned int i;

    if (b->magic != 0x54534e49) {
        return 0;
    }
    delta = (unsigned int)(unsigned long)b - b->base;
    b->base = (unsigned int)(unsigned long)b;
    b->spu_data += delta;
    b->samples = (struct Sample *)((char *)b->samples + delta);
    b->progs = (struct Prog **)((char *)b->progs + delta);
    for (i = 0; i < b->prog_count; i++) {
        b->progs[i] = (struct Prog *)((char *)b->progs[i] + delta);
    }
    if (spu_addr != 0) {
        unsigned int sdelta = spu_addr - b->spu_base;
        b->spu_base = spu_addr;
        for (i = 0; i < b->sample_count; i++) {
            b->samples[i].spu_off += sdelta >> 3;
        }
    }
    return b;
}

/* Derive channel pitch from RPM and gain, optionally limiting it to half through twice the previous pitch. */
void engine_sound_set_pitch(struct EngineSoundState *s, int ch_idx, unsigned int rpm, int limit)
{
    struct EngineSampleEntry *e;
    unsigned int x;

    e = &s->eng[s->ch[ch_idx].idx];
    x = (e->mul * rpm) / (unsigned int)(int)e->div;
    x = (x * (unsigned int)(int)s->gain) >> 12;
    if (x == 0) {
        x = 1;
    }
    if (limit != 0) {
        unsigned int cur = s->ch[ch_idx].pitch;
        if (x > cur * 2) {
            x = cur * 2;
        } else if (x < cur / 2) {
            x = cur / 2;
        }
    }
    s->ch[ch_idx].pitch = x;
}

/* Apply the RPM crossfade and stereo gains, optionally limiting each channel's level change to 4096. */
void engine_sound_set_volume(struct EngineSoundState *s, int ch_idx, int rpm, int limit)
{
    struct EngineSampleEntry *e;
    int other_idx;
    int ratio;
    int vl;
    int vr;

    e = s->ch[ch_idx].idx + s->eng;
    ratio = 0x4000;
    other_idx = s->ch[(ch_idx + 1) & 1].idx;
    if (other_idx >= 0) {
        struct EngineSampleEntry *other = other_idx + s->eng;
        if (rpm < e->min) {
            ratio = ((rpm - other->max) << 14) / (e->min - other->max);
        } else if (rpm > e->max) {
            ratio = ((other->min - rpm) << 14) / (other->min - e->max);
        }
    }
    ratio = (gt_sin_tbl[((unsigned int)(ratio << 10) >> 14) & 0xfff] * 0x3fff) >> 12;
    ratio = ((unsigned int)ratio * (unsigned int)(int)e->vol) >> 14;
    vl = ((unsigned int)(int)s->vol_l * (unsigned int)ratio) >> 14;
    vr = ((unsigned int)(int)s->vol_r * (unsigned int)ratio) >> 14;
    if (limit != 0) {
        int cur_l = s->ch[ch_idx].vol.channels.l;
        int cur_r = s->ch[ch_idx].vol.channels.r;
        if (vl > cur_l + 4096) {
            vl = cur_l + 4096;
        } else if (vl < cur_l - 4096) {
            vl = cur_l - 4096;
        }
        if (vr > cur_r + 4096) {
            vr = cur_r + 4096;
        } else if (vr < cur_r - 4096) {
            vr = cur_r - 4096;
        }
    }
    s->ch[ch_idx].vol.channels.l = vl;
    s->ch[ch_idx].vol.channels.r = vr;
}

/* Select one RPM-band sample or crossfade adjacent samples, retaining active voices when their sample assignments match. */
void engine_sound_update(struct EngineSoundState *s)
{
    int rpm;
    int i;
    struct EngineSampleEntry *prev;
    struct EngineSampleEntry *cur;
    int first_idx;

    rpm = s->rpm;
    if (rpm < 200) {
        rpm = 200;
    }
    prev = 0;
    cur = s->eng;
    for (i = 0; i < (int)s->count; i++, cur++) {
        if (rpm >= cur->min && rpm <= cur->max) {
            s->ch[0].idx = i;
            s->ch[1].idx = -1;
            break;
        }
        if (prev != 0 && rpm > prev->max && rpm < cur->min) {
            s->ch[0].idx = i - 1;
            s->ch[1].idx = i;
            break;
        }
        prev = cur;
    }
    first_idx = s->ch[0].idx;
    if (first_idx == s->ch[1].cur_idx || s->ch[1].idx == s->ch[0].cur_idx) {
        s->ch[0].idx = s->ch[1].idx;
        s->ch[1].idx = first_idx;
    }
    for (i = 0; i < 2; i++) {
        if (s->ch[i].idx == s->ch[i].cur_idx && s->ch[i].handle >= 0) {
            if (s->ch[i].idx >= 0) {
                engine_sound_set_pitch(s, i, rpm, 1);
                engine_sound_set_volume(s, i, rpm, 1);
                voice_set_pitch(&s->ch[i].handle, s->ch[i].pitch);
                voice_set_volume(&s->ch[i].handle, &s->ch[i].vol.channels);
            }
        } else {
            if (s->ch[i].handle >= 0) {
                voice_key_off(&s->ch[i].handle);
                voice_release(&s->ch[i].handle);
            }
            if (s->ch[i].idx >= 0) {
                struct VoiceDesc vp;
                engine_sound_set_pitch(s, i, rpm, 0);
                engine_sound_set_volume(s, i, rpm, 0);
                s->ch[i].ssa = s->eng[s->ch[i].idx].spu_addr >> 3;
                vp.vol.word = s->ch[i].vol.word;
                vp.pitch = s->ch[i].pitch;
                vp.ssa = s->ch[i].ssa;
                vp.adsr = 0x3000f;
                vp.prio = s->prio;
                vp.length = 0;
                vp.rev = 1;
                voice_play(&s->ch[i].handle, &vp);
            }
            s->ch[i].cur_idx = s->ch[i].idx;
        }
    }
}

/* Bind an engine sample group and initialize both playback channels without starting voices. */
void engine_sound_init(struct EngineSoundState *s, struct EngineSampleBank *bank, int idx, int prio)
{
    int i;
    s->prio = prio;
    s->count = bank->groups[idx].count;
    s->eng = bank->groups[idx].samples;
    s->gain = 0x1000;
    s->vol_l = 0x3fff;
    s->vol_r = 0x3fff;
    s->base_scale = 0x4000;
    for (i = 0; i < 2; i++) {
        s->ch[i].handle = -1;
        s->ch[i].idx = -1;
        s->ch[i].cur_idx = -1;
    }
}

/* Key off and release both active engine playback channels. */
void engine_sound_stop(struct EngineSoundState *s)
{
    int i;
    for (i = 0; i < 2; i++) {
        if (s->ch[i].handle >= 0) {
            voice_key_off(&s->ch[i].handle);
            voice_release(&s->ch[i].handle);
        }
    }
}

/* Set the priority for future engine voices and update any voices already playing. */
void engine_sound_set_priority(struct EngineSoundState *s, unsigned char prio)
{
    int i;
    s->prio = prio;
    for (i = 0; i < 2; i++) {
        if (s->ch[i].handle >= 0) {
            voice_set_priority(&s->ch[i].handle, prio);
        }
    }
}

/* Rebase both engine sample groups in place and optionally adjust their SPU addresses. Reject invalid bank magic. */
struct EngineSampleBank *engine_bank_relocate(struct EngineSampleBank *b, unsigned int spu_addr)
{
    unsigned int delta;
    int i;
    unsigned int j;
    struct EngineSampleEntry *p;

    if (b->magic != 0x4e474e45) {
        return 0;
    }
    delta = (unsigned int)(unsigned long)b - b->base;
    b->base = (unsigned int)(unsigned long)b;
    b->spu_data += delta;
    for (i = 0; i < 2; i++) {
        if (b->groups[i].samples != 0) {
            b->groups[i].samples = (struct EngineSampleEntry *)((char *)b->groups[i].samples + delta);
        }
    }
    if (spu_addr != 0) {
        unsigned int sdelta = spu_addr - b->spu_base;
        b->spu_base = spu_addr;
        for (i = 0; i < 2; i++) {
            for (j = 0, p = b->groups[i].samples; j < b->groups[i].count; j++, p++) {
                p->spu_addr += sdelta;
            }
        }
    }
    return b;
}

/* Commit pending voice changes when the sound driver is initialized. */
void sound_update(void)
{
    if (g_sound_initialized != 0) {
        sound_flush_voices();
    }
}

static int voice_flush_count = 0;
static int voice_keyon_mask = 0;

/* Retire expired voices and apply SPU key-offs before writing dirty voice registers and issuing key-ons. */
void sound_flush_voices(void)
{
    unsigned int dirty = 0, off = 0, on = 0, bit;
    struct SpuVoiceState *s = &g_sound_voice_state;
    struct Voice *v;
    struct SpuVoiceReg *reg;
    int i;

    voice_flush_count++;
    for (v = s->voices, bit = 1, i = 0; i < 24; i++, v++, bit <<= 1) {
        if (v->lock != 2) {
            if (v->playing && !v->trig && (!SPU_REGS->v[i].envx || v->elapsed > v->timer)) {
                v->playing = 0;
                v->stop = 1;
                if (v->active == 1) {
                    if (v->handle)
                        *v->handle = -1;
                    v->handle = 0;
                    v->active = 0;
                }
            }
            if (v->stop) {
                if (v->keyon) {
                    off |= bit;
                    v->keyon = 0;
                }
                v->stop = 0;
            }
            if (v->dirty)
                dirty |= bit;
            if (v->trig) {
                if (v->keyon)
                    off |= bit;
                on |= bit;
                v->keyon = 1;
                v->playing = 1;
                v->trig = 0;
            }
        }
        if (v->playing) {
            v->age++;
            if (v->timer)
                v->elapsed += SPU_REGS->v[i].pitch;
        }
    }
    if (off) {
        SPU_REGS->koff_hi = off >> 16;
        SPU_REGS->koff_lo = off;
        voice_keyon_mask &= ~off;
    }
    for (v = s->voices, reg = SPU_REGS->v; dirty; reg++, v++, dirty >>= 1) {
        if (dirty & 1) {
            int flags = v->dirty;
            v->dirty = 0;
            if (flags & 1)
                reg->pitch = v->pitch;
            if (flags & 2) {
                unsigned short l = v->vol.channels.l;
                unsigned short r = v->vol.channels.r;
                reg->vol_l = l & 0x7fff;
                reg->vol_r = r & 0x7fff;
            }
            if (flags & 4) {
                unsigned short adsr1 = v->adsr1;
                unsigned short adsr2 = v->adsr2;
                unsigned short ssa = v->ssa;
                reg->adsr1 = adsr1;
                reg->adsr2 = adsr2;
                reg->ssa = ssa;
            }
        }
    }
    if (on) {
        SPU_REGS->kon_lo = on;
        SPU_REGS->kon_hi = on >> 16;
        voice_keyon_mask |= on;
    }
    if (s->dirty_rev) {
        unsigned int rev = 0;
        for (v = s->voices, bit = 1, i = 23; i >= 0; i--, v++, bit <<= 1) {
            if (v->rev)
                rev |= bit;
        }
        SPU_REGS->eon_lo = rev;
        SPU_REGS->eon_hi = rev >> 16;
        s->dirty_rev = 0;
    }
}

/* For each matching program sample, find a free sequence slot and start a voice with the track's pitch bend and pan. */
void seq_note_on(struct GtosSequence *seq, struct GtosSeqTrack *trk, int note, int vel, int dur)
{
    struct InstBank *inst;
    struct Prog *prog;
    int v;
    int base_vol;
    int base_pan;
    int i;
    struct VoiceDesc vp;

    inst = seq->inst;
    prog = inst->progs[trk->prog];
    v = (int)(trk->cur_vol * prog->vol) >> 14;
    base_vol = (int)(v * seq_velocity_table[vel]) >> 14;
    base_pan = trk->pan + prog->pan;
    for (i = 0; i < (int)prog->count; i++) {
        struct Sample *smpl = &inst->samples[prog->samples[i]];
        if (note >= (int)smpl->min_note && note <= (int)smpl->max_note) {
            int idx = g_seq_state.next_slot;
            int cnt = 0;
            struct GtosSeqSlot *slot = &g_seq_state.slots[idx];
            do {
                idx++;
                slot++;
                if (idx == 25) {
                    idx = 0;
                    slot = g_seq_state.slots;
                }
                cnt++;
                if (slot->handle < 0) {
                    int vol = (int)(base_vol * smpl->vol) >> 14;
                    int pitch_note = note << 8;
                    int pan = base_pan + smpl->pan - 128;
                    int bend = trk->pitch;
                    g_seq_state.next_slot = idx;
                    if (pan < 0) {
                        pan = 0;
                    } else if (pan >= 128) {
                        pan = 127;
                    }
                    slot->seq = seq;
                    slot->trk = trk;
                    slot->prog = prog;
                    slot->smpl = smpl;
                    slot->gate = dur + seq->ticks;
                    slot->pitch = bend;
                    slot->note = note;
                    slot->vel = vel;
                    slot->vol = trk->cur_vol;
                    slot->pan = trk->pan;
                    vp.adsr = smpl->adsr2_and_len;
                    vp.ssa = smpl->spu_off;
                    vp.prio = smpl->prio;
                    vp.length = smpl->adsr1;
                    vp.rev = smpl->rev;
                    if (bend != 0) {
                        int range = (bend > 0) ? smpl->bend_up : smpl->bend_down;
                        pitch_note += (int)(bend * range) >> 5;
                    }
                    vp.pitch = voice_note_to_pitch(pitch_note, smpl->base_note);
                    voice_pan_volume(&vp.vol.channels, (vol * vol) >> 14, pan);
                    voice_play(&slot->handle, &vp);
                    break;
                }
            } while (cnt < 25);
        }
    }
}

/* Consume due events on each active track until its next delta is positive or the track ends. */
void seq_step_tracks(struct GtosSequence *seq)
{
    int i;
    struct GtosSeqTrack *trk;

    for (i = 0, trk = seq->trk; i < 16; i++, trk++) {
        unsigned char *p = trk->ptr;
        if (p == 0) {
            continue;
        }
        trk->delta -= seq->ticks;
        while (trk->delta <= 0) {
            int cmd = *p++;
            if (cmd & SEQ_CMD_NOTE) {
                int vel = *p++;
                int dur;
                cmd &= SEQ_CMD_NOTE_MASK;
                dur = *p++;
                if (dur & SEQ_VLQ_MORE) {
                    int b;
                    dur &= SEQ_VLQ_DATA_MASK;
                    do {
                        b = *p++;
                        dur = (dur << 7) + (b & SEQ_VLQ_DATA_MASK);
                    } while (b & SEQ_VLQ_MORE);
                }
                seq_note_on(seq, trk, cmd, vel, dur + seq->ticks + trk->delta);
            } else if (cmd & SEQ_CMD_PITCH) {
                trk->pitch = (((cmd & SEQ_CMD_PITCH_MASK) << 8) | *p++) - 8192;
            } else if (cmd & SEQ_CMD_SHORT_LOOP) {
                int sp = trk->sp + 1;
                trk->loop_cnt[sp] = (cmd & SEQ_CMD_SHORT_LOOP_MASK) + 1;
                trk->loop_ptr[sp] = p;
                trk->sp = sp;
            } else {
                switch (cmd) {
                case SEQ_OP_END:
                    p = 0;
                    goto done_trk;
                case SEQ_OP_LOOP_BEGIN:
                    cmd = trk->sp + 1;
                    trk->loop_cnt[cmd] = *p++;
                    trk->loop_ptr[cmd] = p;
                    trk->sp = cmd;
                    break;
                case SEQ_OP_LOOP_END:
                    if (trk->loop_cnt[trk->sp] != 0) {
                        if (trk->loop_cnt[trk->sp] != SEQ_LOOP_INFINITE) {
                            trk->loop_cnt[trk->sp] = trk->loop_cnt[trk->sp] - 1;
                        }
                        p = trk->loop_ptr[trk->sp];
                    } else {
                        trk->sp--;
                    }
                    break;
                case SEQ_OP_PROGRAM:
                    trk->prog = *p++;
                    break;
                case SEQ_OP_VOLUME:
                    trk->vol = seq_velocity_table[*p++];
                    trk->cur_vol = (seq->cur_vol * trk->vol) >> 14;
                    break;
                case SEQ_OP_PAN:
                    trk->pan = *p++;
                    break;
                case SEQ_OP_TEMPO:
                    seq->tempo = (p[0] << 16) | (p[1] << 8) | p[2];
                    p += 3;
                    break;
                }
            }
            cmd = *p++;
            if (cmd & SEQ_VLQ_MORE) {
                int b;
                cmd &= SEQ_VLQ_DATA_MASK;
                do {
                    b = *p++;
                    cmd = (cmd << 7) + (b & SEQ_VLQ_DATA_MASK);
                } while (b & SEQ_VLQ_MORE);
            }
            trk->delta += cmd;
        }
done_trk:
        trk->ptr = p;
    }
}

/* Advance active sequences according to tempo, apply sequence and global fades, then update their voices. */
void seq_update(void)
{
    struct GtosSequence *s;

    if (g_sound_initialized == 0 || g_seq_initialized == 0) {
        return;
    }
    for (s = g_seq_state.head; s != 0; s = s->next) {
        s->ticks = 0;
        while (s->acc > 0) {
            s->ticks++;
            s->acc -= s->tempo;
        }
        s->acc += s->step;
        seq_step_tracks(s);
        if (s->fade.count != 0) {
            s->vol += seq_fade_tick(&s->fade);
            seq_update_volumes(s);
        }
    }
    if (g_seq_state.fade.count != 0) {
        g_seq_state.vol += seq_fade_tick(&g_seq_state.fade);
        for (s = g_seq_state.head; s != 0; s = s->next) {
            seq_update_volumes(s);
        }
    }
    seq_update_voices();
}


void seq_update_voices(void)
{
    struct GtosSeqSlot *p;
    int i;
    struct VolPair pair;
    struct VolPair *out;
    const unsigned short *velocity;

    i = 0;
    p = g_seq_state.slots;
    velocity = seq_velocity_table;
    out = &pair;
    for (; i < 25; i++, p++) {
        if (p->handle < 0)
            continue;
        if (!p->seq) {
            voice_key_off(&p->handle);
            voice_release(&p->handle);
            continue;
        }
        if (p->gate > 0) {
            p->gate -= p->seq->ticks;
            if (p->gate <= 0)
                voice_key_off(&p->handle);
        }
        if (p->trk->pitch != p->pitch) {
            struct Sample *smpl = p->smpl;
            int bend = p->trk->pitch > 0 ? smpl->bend_up : smpl->bend_down;
            int note = (p->note << 8) + ((bend * p->trk->pitch) >> 5);
            voice_set_pitch(&p->handle, voice_note_to_pitch(note, smpl->base_note));
            p->pitch = p->trk->pitch;
        }
        if (p->trk->cur_vol != p->vol || p->trk->pan != p->pan) {
            struct Prog *prog = p->prog;
            struct Sample *smpl = p->smpl;
            int vol, level, gain;
            int pan;
            level = p->trk->cur_vol * prog->vol >> 14;
            gain = level * velocity[p->vel] >> 14;
            vol = gain * smpl->vol >> 14;
            pan = smpl->pan + p->trk->pan + prog->pan;
            pan -= 128;
            if (pan < 0)
                pan = 0;
            else if (pan > 127)
                pan = 127;
            voice_pan_volume(out, vol * vol >> 14, pan);
            voice_set_volume(&p->handle, out);
            p->vol = p->trk->cur_vol;
            p->pan = p->trk->pan;
        }
    }
}

/* Initialize SPU master volume and voice state once, using a default update rate of 60. */
void sound_init(void)
{
    if (g_sound_initialized == 0) {
        struct SpuRegs *spu = SPU_REGS;
        spu->mvol_l = 0x3fff;
        spu->mvol_r = 0x3fff;
        memset(&g_sound_voice_state, 0, sizeof(g_sound_voice_state));
        g_sound_voice_state.last_voice = 23;
        sound_set_rate(60);
        g_sound_initialized = 1;
    }
}

/* Set the voice update rate and its eight-bit fractional scale relative to 60. */
void sound_set_rate(int rate)
{
    g_sound_voice_state.rate = rate;
    g_sound_voice_state.scale = (rate << 8) / 60;
}

/* Initialize the sequencer once with full volume, 25 free slots and a default tick rate of 60. */
void seq_driver_init(void)
{
    int i;
    struct GtosSeqSlot *p;

    if (g_seq_initialized == 0) {
        memset(&g_seq_state, 0, sizeof(g_seq_state));
        g_seq_state.head = 0;
        g_seq_state.vol = 0x3fff;
        g_seq_state.next_slot = 0;
        p = g_seq_state.slots;
        for (i = 0; i < 25; i++, p++) {
            p->handle = -1;
        }
        seq_set_rate(60);
        g_seq_initialized = 1;
    }
}

/* Set the sequencer tick rate. */
void seq_set_rate(int tick_rate)
{
    g_seq_state.rate = tick_rate;
}

int g_sound_initialized = 0;
int g_seq_initialized = 0;
static unsigned short spu_reverb_work_bases[10] = {
    65534, 64296, 64536, 63224, 61956, 59972, 57640, 53240, 53240, 63616,
};
static unsigned short spu_reverb_presets[10][32] = {
    {
        0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
        0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
        0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
    },
    {
        0x007d, 0x005b, 0x6d80, 0x54b8, 0xbed0, 0x0000, 0x0000, 0xba80, 0x5800, 0x5300, 0x04d6,
        0x0333, 0x03f0, 0x0227, 0x0374, 0x01ef, 0x0334, 0x01b5, 0x0000, 0x0000, 0x0000, 0x0000,
        0x0000, 0x0000, 0x0000, 0x0000, 0x01b4, 0x0136, 0x00b8, 0x005c, 0x8000, 0x8000,
    },
    {
        0x0033, 0x0025, 0x70f0, 0x4fa8, 0xbce0, 0x4410, 0xc0f0, 0x9c00, 0x5280, 0x4ec0, 0x03e4,
        0x031b, 0x03a4, 0x02af, 0x0372, 0x0266, 0x031c, 0x025d, 0x025c, 0x018e, 0x022f, 0x0135,
        0x01d2, 0x00b7, 0x018f, 0x00b5, 0x00b4, 0x0080, 0x004c, 0x0026, 0x8000, 0x8000,
    },
    {
        0x00b1, 0x007f, 0x70f0, 0x4fa8, 0xbce0, 0x4510, 0xbef0, 0xb4c0, 0x5280, 0x4ec0, 0x0904,
        0x076b, 0x0824, 0x065f, 0x07a2, 0x0616, 0x076c, 0x05ed, 0x05ec, 0x042e, 0x050f, 0x0305,
        0x0462, 0x02b7, 0x042f, 0x0265, 0x0264, 0x01b2, 0x0100, 0x0080, 0x8000, 0x8000,
    },
    {
        0x00e3, 0x00a9, 0x6f60, 0x4fa8, 0xbce0, 0x4510, 0xbef0, 0xa680, 0x5680, 0x52c0, 0x0dfb,
        0x0b58, 0x0d09, 0x0a3c, 0x0bd9, 0x0973, 0x0b59, 0x08da, 0x08d9, 0x05e9, 0x07ec, 0x04b0,
        0x06ef, 0x03d2, 0x05ea, 0x031d, 0x031c, 0x0238, 0x0154, 0x00aa, 0x8000, 0x8000,
    },
    {
        0x01a5, 0x0139, 0x6000, 0x5000, 0x4c00, 0xb800, 0xbc00, 0xc000, 0x6000, 0x5c00, 0x15ba,
        0x11bb, 0x14c2, 0x10bd, 0x11bc, 0x0dc1, 0x11c0, 0x0dc3, 0x0dc0, 0x09c1, 0x0bc4, 0x07c1,
        0x0a00, 0x06cd, 0x09c2, 0x05c1, 0x05c0, 0x041a, 0x0274, 0x013a, 0x8000, 0x8000,
    },
    {
        0x033d, 0x0231, 0x7e00, 0x5000, 0xb400, 0xb000, 0x4c00, 0xb000, 0x6000, 0x5400, 0x1ed6,
        0x1a31, 0x1d14, 0x183b, 0x1bc2, 0x16b2, 0x1a32, 0x15ef, 0x15ee, 0x1055, 0x1334, 0x0f2d,
        0x11f6, 0x0c5d, 0x1056, 0x0ae1, 0x0ae0, 0x07a2, 0x0464, 0x0232, 0x8000, 0x8000,
    },
    {
        0x0001, 0x0001, 0x7fff, 0x7fff, 0x0000, 0x0000, 0x0000, 0x8100, 0x0000, 0x0000, 0x1fff,
        0x0fff, 0x1005, 0x0005, 0x0000, 0x0000, 0x1005, 0x0005, 0x0000, 0x0000, 0x0000, 0x0000,
        0x0000, 0x0000, 0x0000, 0x0000, 0x1004, 0x1002, 0x0004, 0x0002, 0x8000, 0x8000,
    },
    {
        0x0001, 0x0001, 0x7fff, 0x7fff, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x1fff,
        0x0fff, 0x1005, 0x0005, 0x0000, 0x0000, 0x1005, 0x0005, 0x0000, 0x0000, 0x0000, 0x0000,
        0x0000, 0x0000, 0x0000, 0x0000, 0x1004, 0x1002, 0x0004, 0x0002, 0x8000, 0x8000,
    },
    {
        0x0017, 0x0013, 0x70f0, 0x4fa8, 0xbce0, 0x4510, 0xbef0, 0x8500, 0x5f80, 0x54c0, 0x0371,
        0x02af, 0x02e5, 0x01df, 0x02b0, 0x01d7, 0x0358, 0x026a, 0x01d6, 0x011e, 0x012d, 0x00b1,
        0x011f, 0x0059, 0x01a0, 0x00e3, 0x0058, 0x0040, 0x0028, 0x0014, 0x8000, 0x8000,
    },
};

/* Load the SPU reverb preset and return its work area size in bytes. Modes 7 and 8 take delay; mode 7 also takes feedback. */
unsigned int spu_set_reverb_mode(int mode, ...)
{
    struct SpuRegs *spu = SPU_REGS;
    int *args = &mode + 1;
    unsigned int m = mode & 255;
    unsigned int *src;
    unsigned short *dst;
    int i;

    if (m == 7 || m == 8) {
        int delay;
        args++;
        delay = (args[-1] * 8192U) / 127;
        spu_reverb_presets[m][10] = delay - spu_reverb_presets[m][0];
        delay >>= 1;
        spu_reverb_presets[m][11] = delay - spu_reverb_presets[m][1];
        spu_reverb_presets[m][12] = spu_reverb_presets[m][13] + delay;
        spu_reverb_presets[m][16] = spu_reverb_presets[m][17] + delay;
        spu_reverb_presets[m][26] = spu_reverb_presets[m][28] + delay;
        spu_reverb_presets[m][27] = spu_reverb_presets[m][29] + delay;
    }
    if (m == 7) {
        int feedback = *args;
        spu_reverb_presets[7][7] = ((feedback + (feedback << 7)) << 8) / 127;
    }

    spu->rvol_l = 0;
    spu->rvol_r = 0;
    spu->cnt &= 0xff7f;
    spu->reverb_work_base = spu_reverb_work_bases[m];
    src = (unsigned int *)spu_reverb_presets[m];
    dst = (unsigned short *)spu + 224;
    for (i = 3; i != -1; i--) {
        unsigned int a = src[0], b = src[1], c = src[2], d = src[3];
        dst[0] = a;
        dst[2] = b;
        dst[4] = c;
        dst[6] = d;
        dst[1] = a >> 16;
        dst[3] = b >> 16;
        dst[5] = c >> 16;
        dst[7] = d >> 16;
        src += 4;
        dst += 8;
    }
    spu->cnt |= 0x80;
    g_sound_voice_state.reverb_configured = 1;
    return (65536 - spu_reverb_work_bases[m]) * 8;
}

/* Set the SPU reverb enable bit without changing the other control bits. */
void spu_set_reverb_enable(int on)
{
    struct SpuRegs *spu = SPU_REGS;
    spu->cnt = (spu->cnt & 0xff7f) | ((on & 1) << 7);
}

/* Set the left and right SPU reverb return levels. */
void spu_set_reverb_volume(int left, int right)
{
    SPU_REGS->rvol_l = left;
    SPU_REGS->rvol_r = right;
}
