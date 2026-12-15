#ifndef RACE_BLOCK_BASE_H
#define RACE_BLOCK_BASE_H

struct RaceBlockBase {
    unsigned char useSpacedText;
    unsigned char _unk_0x01[15475];
    short first;
    unsigned char _unk_0x3c76[16422];
    short second;
    unsigned char _unk_0x7c9e[16422];
    char selection[8];
};

#endif
