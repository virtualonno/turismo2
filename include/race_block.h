#ifndef RACE_BLOCK_H
#define RACE_BLOCK_H

struct RaceBlock {
    char pad[64];
    int id;
    char rest[0xbf7c - 68];
};

#endif
