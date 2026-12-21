#ifndef ARCADE_SEQUENCE_H
#define ARCADE_SEQUENCE_H

#include "sound_driver.h"

struct ArcadeSequence {
    char *buffer;
    unsigned char _unk_0x04[8];
    struct GtosSequence seq;
    struct SeqBank *bank;
    unsigned char playing;
    unsigned char _unk_0x2b9[3];
};

void arcade_sequence_stop(struct ArcadeSequence *seq);
void arcade_load_sequence_assets(void);
void arcade_play_default_sequence(void);
void arcade_stop_default_sequence(void);

#endif
