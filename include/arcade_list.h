#ifndef ARCADE_LIST_H
#define ARCADE_LIST_H

struct ArcadeCallback;
struct ArcadeListState;

void arcade_request_list_image(unsigned int arg1, unsigned int arg2, unsigned int arg3);
void arcade_cancel_list_image_load(struct ArcadeListState *state, struct ArcadeCallback *cb);
void arcade_draw_list_image(struct ArcadeListState *state, void *draw, int x, int y, int level);

#endif
