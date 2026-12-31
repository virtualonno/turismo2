#ifndef ARCADE_CAR_SELECTION_H
#define ARCADE_CAR_SELECTION_H

typedef struct {
    char mode, kind, current, refresh;
    short timer;
} ArcadePlayerChoice;

typedef struct {
    int header[2];
    struct { char prefix[2], type, details[7]; } cars[100];
} ArcadeSummaryTable;

typedef struct {
    int list;
    void *draw;
    short x, y, shade, reserved, index;
    char *menu;
} ArcadeCarDrawItem;

typedef struct {
    unsigned char font[12];
    unsigned int flags;
    void *draw;
    unsigned int color;
} ArcadeRowText;

typedef struct {
    unsigned int colors[2];
    short x, y, width, height, duration, progress;
} ArcadeCarTransition;

#endif
