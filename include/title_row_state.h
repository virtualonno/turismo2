#ifndef TITLE_ROW_STATE_H
#define TITLE_ROW_STATE_H

struct TitleRowState {
    char flags;
    char reserved_after_flags;
    short slide_offset;
    short x;
    short y;
    unsigned char brightness;
    char reserved_after_brightness[3];
    char *entry;
    short timer;
    short brightness_scale;
};

#endif
