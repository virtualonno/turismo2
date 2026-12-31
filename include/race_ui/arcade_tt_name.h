#ifndef ARCADE_TT_NAME_H
#define ARCADE_TT_NAME_H

typedef struct ArcadeTTNameEntryField {
    unsigned char keyboard_state[28];
    short textLength, length, scale;
    char *text;
} ArcadeTTNameEntryField;

#endif
