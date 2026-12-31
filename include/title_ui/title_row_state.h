#ifndef TITLE_ROW_STATE_H
#define TITLE_ROW_STATE_H

struct TitleRowStyle {
    unsigned char flags;
    unsigned char brightness;
    signed int slide_offset : 16;
};

struct TitleRowState {
    char flags;
    short slide_offset;
    short x;
    short y;
    unsigned char brightness;
    char *entry;
    short timer;
    short brightness_scale;
};

#endif
