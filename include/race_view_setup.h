#ifndef RACE_VIEW_SETUP_H
#define RACE_VIEW_SETUP_H

struct RaceStreamView;

void race_draw_minimap(char *sim, void *ot, int x, int y, int player);
void race_music_request_default_loop(struct RaceStreamView *state);
void race_music_request_mode_track(struct RaceStreamView *state);

#endif
