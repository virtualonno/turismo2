#ifndef ARCADE_SLOT_DATA_H
#define ARCADE_SLOT_DATA_H

typedef struct {
    unsigned char active;
    unsigned char bytes[3];
    void *data;
    short value;
} ArcadeSlot;

void arcade_send_movie_command(ArcadeSlot *slot, int unused, short value);

#endif
