#ifndef SPRITE_ENTRY_H
#define SPRITE_ENTRY_H

typedef struct SpriteEntry {
    short kind;
    short next;
    short size;
    short brightness;
    short angle;
    short decay;
    int x;
    int y;
    int z;
} SpriteEntry;

#endif
