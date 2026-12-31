#ifndef SEQ_FADE_H
#define SEQ_FADE_H

#include "audio/sound_driver.h"

void seq_fade_start(struct GtosSeqFade *f, int from, int to, int ms);
int seq_fade_tick(struct GtosSeqFade *f);
void seq_set_volume_fade(struct GtosSequence *seq, unsigned short to, int time);
void seq_set_master_fade(unsigned short to, int time);

#endif
