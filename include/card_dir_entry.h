#ifndef CARD_DIR_ENTRY_H
#define CARD_DIR_ENTRY_H

struct CardDirEntry {
    unsigned int size;
    unsigned char block;
    unsigned char sectorFlag;
    unsigned char type;
    signed char nextBlockIndex;
    char name[24];
};

#endif
