#ifndef ARCADE_PAIR_STATE_H
#define ARCADE_PAIR_STATE_H

typedef struct {
    short id;
    void *data;
    signed char slot;
    short width[2];
    short height[2];
    unsigned char reserved2[2];
    int keys[2];
    signed char valid[2];
    short index[2];
    signed char pending[2];
    unsigned char reserved3;
    signed char state;
    signed char active;
    signed char cancel;
    void *buffer;
} ArcadePairState;

#ifdef __cplusplus
extern "C" {
#endif

void arcade_upload_pending_pair_images(ArcadePairState *pair, int force);
void arcade_reset_image_pair(ArcadePairState *pair);
void arcade_request_pair_image(ArcadePairState *pair, int index, int key);
void arcade_draw_pair_image(ArcadePairState *pair, void *draw, int key, int x, int y, int shade, int center, int scale);

#ifdef __cplusplus
}
#endif

#endif
