#ifndef ARCADE_SEQUENCE_H
#define ARCADE_SEQUENCE_H

#include "audio/sound_driver.h"

struct ArcadeSequence {
    char *buffer;
    unsigned int remaining_bytes;
    unsigned int saved_sound_buffer_state;
    struct GtosSequence seq;
    struct SeqBank *bank;
    unsigned char playing;
};

extern int sound_buffer_state;
extern unsigned char sequence_master_volume_setting;
void init_sequence_buffer(void *entry, unsigned int data_addr, unsigned int remaining_bytes);
unsigned int load_sequence_buffer_file(unsigned int *entry, unsigned int file_key, unsigned int stream_mode, unsigned int mode);

void arcade_sequence_stop(struct ArcadeSequence *seq);
void arcade_load_sequence_assets(void);
void arcade_play_default_sequence(void);
void arcade_stop_default_sequence(void);

#endif
