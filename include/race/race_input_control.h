#ifndef RACE_INPUT_CONTROL_H
#define RACE_INPUT_CONTROL_H

struct RaceCarInputSample;
struct RaceSimulationCarEntry;

extern unsigned short g_race_input_recording_frame_count;
extern unsigned char g_race_quit_flag;
extern int g_race_reset_request;

void race_update_primary_input_and_replay_cursor(struct RaceSimulationCarEntry *car, struct RaceCarInputSample *out);
void race_update_secondary_pad_input(struct RaceSimulationCarEntry *car, struct RaceCarInputSample *out);
int race_play_input_stream_controls(struct RaceSimulationCarEntry *car, struct RaceCarInputSample *out);

#endif
