#ifndef RACE_INPUT_CONTROL_H
#define RACE_INPUT_CONTROL_H

struct RaceInputControl;
struct RaceInputOwner;

void race_update_primary_input_and_replay_cursor(unsigned int arg1, unsigned int arg2);
void race_update_secondary_pad_input(struct RaceInputOwner *owner, struct RaceInputControl *out);
int race_play_input_stream_controls(struct RaceInputOwner *owner, struct RaceInputControl *out);

#endif
