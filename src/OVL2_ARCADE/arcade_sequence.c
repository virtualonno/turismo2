#include "gt2_config.h"
#include "arcade_sequence.h"
#include "sound_driver.h"
#include <memory.h>

struct ArcadeSequence {
    char *buffer;
    char pad4[8];
    struct GtosSequence seq;
    struct SeqBank *bank;
    unsigned char playing;
    char pad_2b9[3];
};

void volume_read_file(int index, void *data);

int load_sequence_buffer_file(struct ArcadeSequence *seq, int index, int arg, int mode);

void init_sequence_buffer(struct ArcadeSequence *seq, char *buffer, int size);

static void arcade_sequence_init(struct ArcadeSequence *seq, char *buffer, int buffer_size)
{
    memset(seq, 0, sizeof(*seq));
    init_sequence_buffer(seq, buffer, buffer_size);
}

static void arcade_sequence_stop_if_playing(struct ArcadeSequence *seq);

void arcade_sequence_stop(struct ArcadeSequence *seq)
{
    arcade_sequence_stop_if_playing(seq);
}

static void arcade_load_seq_data(struct ArcadeSequence *seq, int sequence_file_index)
{
    int sequence_data_size = load_sequence_buffer_file(seq, sequence_file_index, 0, 1);
    seq->bank = (struct SeqBank *)(seq->buffer + ((sequence_data_size + 3) & ~3));
}

static void arcade_load_seq_bank(struct ArcadeSequence *seq, int bank_file_index)
{
    volume_read_file(bank_file_index, seq->bank);
    seq_bank_relocate(seq->bank);
}

extern unsigned char sequence_master_volume_setting;

static void arcade_sequence_play_entry(struct ArcadeSequence *seq, int bank_entry_index)
{
    arcade_sequence_stop_if_playing(seq);
    seq_set_master_volume((sequence_master_volume_setting << 14) / 255);
    seq_open(&seq->seq, &seq->bank->entries[bank_entry_index], seq->buffer);
    seq_play(&seq->seq);
    seq->playing = 1;
}

static void arcade_sequence_stop_if_playing(struct ArcadeSequence *seq)
{
    if (seq->playing) {
        seq_stop(&seq->seq);
    }
    seq->playing = 0;
}

extern unsigned char g_arcade_bgm_sequence[0x2bc];

extern int sound_buffer_state;
extern char g_arcade_bgm_sequence_buffer[];

int set_sound_buffer_state(int value);

void arcade_load_sequence_assets(void)
{
#if GT2_US_ARCADE
    enum { seqData = 220, seqBank = 219 };
#elif GT2_EARLY_JP_ARCADE_LAYOUT
    enum { seqData = 124, seqBank = 123 };
#else
    enum { seqData = 235, seqBank = 234 };
#endif
    int saved_sound_buffer_state = sound_buffer_state;

    arcade_sequence_init((struct ArcadeSequence *)g_arcade_bgm_sequence, g_arcade_bgm_sequence_buffer, 18432);
    arcade_load_seq_data((struct ArcadeSequence *)g_arcade_bgm_sequence, seqData);
    arcade_load_seq_bank((struct ArcadeSequence *)g_arcade_bgm_sequence, seqBank);
    set_sound_buffer_state(saved_sound_buffer_state);
}

void arcade_play_default_sequence(void)
{
    arcade_sequence_play_entry((struct ArcadeSequence *)g_arcade_bgm_sequence, 0);
}

void arcade_stop_default_sequence(void)
{
    arcade_sequence_stop_if_playing((struct ArcadeSequence *)g_arcade_bgm_sequence);
}
