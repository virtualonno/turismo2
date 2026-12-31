#ifndef REPLAY_ENTRY_H
#define REPLAY_ENTRY_H

typedef struct ReplayEntry {
    char header[80];
    short first;
    short count;
    unsigned int size;
    unsigned int checksum;
} ReplayEntry;

#endif
