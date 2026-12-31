#ifndef SEQ_CONTROL_H
#define SEQ_CONTROL_H

#include "audio/sound_driver.h"

void seq_unlink(struct GtosSequence *p);
void seq_link(struct GtosSequence *s);
void seq_update_volumes(struct GtosSequence *s);


unsigned short voice_note_to_pitch(int note, int base);
void voice_play(signed char *handle, struct VoiceDesc *param);
#endif
