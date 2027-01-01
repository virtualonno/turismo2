#ifndef SOUND_DRIVER_H
#define SOUND_DRIVER_H

struct VolPair {
    short l;
    short r;
};

struct VoiceDesc {
    union {
        struct VolPair channels;
        unsigned int word;
    } vol;
    unsigned short pitch;
    unsigned short ssa;
    unsigned int adsr;
    unsigned short length;
    unsigned char prio;
    unsigned char rev;
};

struct Voice {
    unsigned char active;
    unsigned char playing;
    unsigned char keyon;
    unsigned char prio;
    unsigned char lock;
    unsigned char dirty;
    unsigned char trig;
    unsigned char stop;
    union {
        struct VolPair channels;
        unsigned int word;
    } vol;
    unsigned short pitch;
    unsigned short ssa;
    unsigned short adsr1;
    unsigned short adsr2;
    signed char *handle;
    unsigned int age;
    unsigned int timer;
    unsigned int elapsed;
    unsigned char rev;
};

struct SpuVoiceReg {
    unsigned short vol_l;
    unsigned short vol_r;
    unsigned short pitch;
    unsigned short ssa;
    unsigned short adsr1;
    unsigned short adsr2;
    unsigned short envx;
    unsigned short rpt;
};

struct SpuRegs {
    struct SpuVoiceReg v[24];
    unsigned short mvol_l;
    unsigned short mvol_r;
    unsigned short rvol_l;
    unsigned short rvol_r;
    unsigned short kon_lo;
    unsigned short kon_hi;
    unsigned short koff_lo;
    unsigned short koff_hi;
    unsigned short pmon_lo;
    unsigned short pmon_hi;
    unsigned short non_lo;
    unsigned short non_hi;
    unsigned short eon_lo;
    unsigned short eon_hi;
    unsigned short endx_lo;
    unsigned short endx_hi;
    unsigned short reserved_d0;
    unsigned short reverb_work_base;
    unsigned short irq_addr;
    unsigned short transfer_addr;
    unsigned short transfer_fifo;
    unsigned short cnt;
    unsigned short transfer_ctrl;
    unsigned short stat;
    unsigned short cd_vol_l;
    unsigned short cd_vol_r;
    unsigned short ext_vol_l;
    unsigned short ext_vol_r;
};

struct Sample {
    unsigned short spu_off;
    short vol;
    unsigned short base_note;
    unsigned short adsr1;
    unsigned char prio;
    unsigned char pan;
    unsigned char rev;
    unsigned char sample_flags;
    unsigned char min_note;
    unsigned char max_note;
    unsigned char bend_down;
    unsigned char bend_up;
    unsigned int adsr2_and_len;
};

struct Prog {
    unsigned char count;
    unsigned char pan;
    short vol;
    unsigned char samples[1];
};

struct InstBank {
    unsigned int magic;
    unsigned int base;
    unsigned int header_size;
    unsigned int spu_base;
    unsigned int spu_data_size;
    unsigned int spu_data;
    unsigned int sample_count;
    struct Sample *samples;
    unsigned int prog_count;
    struct Prog **progs;
};

struct EngineSampleEntry {
    short div;
    short min;
    short max;
    short vol;
    unsigned int mul;
    unsigned int spu_addr;
};

struct EngineBankGroup {
    unsigned int count;
    struct EngineSampleEntry *samples;
};

struct EngineSampleBank {
    unsigned int magic;
    unsigned int base;
    unsigned int header_size;
    unsigned int spu_base;
    unsigned int spu_data_size;
    unsigned int spu_data;
    struct EngineBankGroup groups[2];
};

struct EngineSoundChannel {
    signed char handle;
    signed char idx;
    signed char cur_idx;
    char reserved;
    union {
        struct VolPair channels;
        unsigned int word;
    } vol;
    unsigned short pitch;
    unsigned short ssa;
};

struct EngineSoundState {
    struct EngineSampleEntry *eng;
    unsigned char count;
    unsigned char prio;
    short base_scale;
    unsigned short rpm;
    short gain;
    short vol_l;
    short vol_r;
    struct EngineSoundChannel ch[2];
};

struct SpuVoiceState {
    unsigned char last_voice;
    unsigned char reverb_configured;
    unsigned char dirty_rev;
    short rate;
    short scale;
    struct Voice voices[24];
};

#define SEQ_BANK_MAGIC 0x47514553 /* "SEQG" */

struct SeqHdr {
    unsigned short vol;
    int tempo;
    unsigned int tracks[16];
};

struct SeqBank {
    int magic;
    unsigned int base;
    unsigned int count;
    struct SeqHdr entries[1];
};

struct GtosSeqFade {
    unsigned short count;
    short step;
    short dir;
    short err_dec;
    short err_inc;
    short err;
};

struct GtosSeqTrack {
    unsigned char *ptr;
    int delta;
    unsigned short vol;
    unsigned short cur_vol;
    short pitch;
    short fine_pitch;
    unsigned char pan;
    unsigned char prog;
    signed char sp;
    unsigned char *loop_ptr[4];
    unsigned char loop_cnt[4];
};

struct GtosSequence {
    struct GtosSequence *next;
    unsigned short vol;
    unsigned short cur_vol;
    int tempo;
    int acc;
    int step;
    unsigned int ticks;
    struct InstBank *inst;
    struct GtosSeqFade fade;
    struct GtosSeqTrack trk[16];
};

struct GtosSeqSlot {
    struct GtosSequence *seq;
    struct GtosSeqTrack *trk;
    struct Prog *prog;
    struct Sample *smpl;
    int gate;
    unsigned short vol;
    short pitch;
    unsigned char note;
    unsigned char vel;
    unsigned char pan;
    signed char handle;
};

struct GtosSequencer {
    struct GtosSequence *head;
    unsigned short rate;
    unsigned short vol;
    unsigned char next_slot;
    struct GtosSeqFade fade __attribute__((aligned(4)));
    struct GtosSeqSlot slots[25];
};

#define SEQ_CMD_NOTE            0x80
#define SEQ_CMD_NOTE_MASK       0x7f
#define SEQ_CMD_PITCH           0x40
#define SEQ_CMD_PITCH_MASK      0x3f
#define SEQ_CMD_SHORT_LOOP      0x20
#define SEQ_CMD_SHORT_LOOP_MASK 0x1f
#define SEQ_VLQ_MORE            0x80
#define SEQ_VLQ_DATA_MASK       0x7f
#define SEQ_OP_END              0
#define SEQ_OP_LOOP_BEGIN       1
#define SEQ_OP_LOOP_END         2
#define SEQ_OP_PROGRAM          3
#define SEQ_OP_VOLUME           4
#define SEQ_OP_PAN              5
#define SEQ_OP_TEMPO            6
#define SEQ_LOOP_INFINITE       255

/* Decode a 7-bit-per-byte variable-length quantity from a track stream pointer. */
#define SEQ_READ_VLQ(ptr, dst) \
    do { \
        unsigned char _vlq_b; \
        if (((dst) = *(ptr)++) & SEQ_VLQ_MORE) { \
            (dst) &= SEQ_VLQ_DATA_MASK; \
            do { \
                _vlq_b = *(ptr)++; \
                (dst) = ((dst) << 7) + (_vlq_b & SEQ_VLQ_DATA_MASK); \
            } while (_vlq_b & SEQ_VLQ_MORE); \
        } \
    } while (0)

extern int g_sound_initialized;
extern int g_seq_initialized;
extern struct SpuVoiceState g_sound_voice_state;
extern struct GtosSequencer g_seq_state;
extern const unsigned short voice_pitch_table[384];
extern const unsigned short voice_pan_table[128];
extern short gt_sin_tbl[];

#define SPU_REGS ((struct SpuRegs *)0x1f801c00)

void sound_init(void);
void sound_set_rate(int rate);
void voice_stop_all(void);
struct InstBank *inst_bank_relocate(struct InstBank *b, unsigned int spu_addr);
void engine_sound_set_pitch(struct EngineSoundState *s, int ch_idx, unsigned int rpm, int limit);
void engine_sound_set_volume(struct EngineSoundState *s, int ch_idx, int rpm, int limit);
void engine_sound_update(struct EngineSoundState *s);
void engine_sound_init(struct EngineSoundState *s, struct EngineSampleBank *bank, int idx, int prio);
void engine_sound_stop(struct EngineSoundState *s);
void engine_sound_set_priority(struct EngineSoundState *s, unsigned char prio);
struct EngineSampleBank *engine_bank_relocate(struct EngineSampleBank *b, unsigned int spu_addr);
void sound_update(void);
void sound_flush_voices(void);
void seq_driver_init(void);
void seq_set_rate(int tick_rate);
void seq_note_on(struct GtosSequence *seq, struct GtosSeqTrack *trk, int note, int vel, int dur);
void seq_step_tracks(struct GtosSequence *seq);
void seq_update(void);
void seq_update_voices(void);
void spu_set_reverb_enable(int on);
void spu_set_reverb_volume(int left, int right);
void voice_pan_volume(struct VolPair *dst, int vol, int pan);
struct SeqBank *seq_bank_relocate(struct SeqBank *b);
void seq_set_master_volume(unsigned short vol);
void seq_open(struct GtosSequence *s, struct SeqHdr *hdr, void *inst);
void seq_play(struct GtosSequence *s);
void seq_stop(struct GtosSequence *s);
void voice_set_priority(signed char *handle, unsigned char prio);
void voice_set_pitch(signed char *handle, unsigned short pitch);
void voice_set_volume(signed char *handle, struct VolPair *vol);
void voice_key_off(signed char *handle);
void voice_release(signed char *handle);
int voice_alloc(unsigned char prio);
void voice_start(int idx, struct VoiceDesc *param);


void call_voice_stop_all(void);

typedef struct SequenceBufferEntry {
    unsigned int data_addr;
    unsigned int remaining_bytes;
    unsigned int saved_sound_buffer_state;
} SequenceBufferEntry;

struct SoundInstance;

extern int set_sound_buffer_state(int value);
extern void spu_wait_for_voice_silence(void);
void init_sequence_buffer(SequenceBufferEntry *entry, unsigned int data_addr, unsigned int remaining_bytes);
unsigned int sound_bank_get_sample(int *bank_ref, unsigned int sample_index);
void sound_effect_voice_update(struct SoundInstance *sound, int left, int right, int prio, int pitch_scale);
void sound_effect_voice_stop(struct SoundInstance *sound);

extern void sound_play_panned(unsigned int bank_ref_addr, unsigned int sample_index, unsigned int pan, unsigned int volume, unsigned int priority);
extern void play_menu_sfx(int index);

#endif
