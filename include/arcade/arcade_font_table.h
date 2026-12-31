#ifndef ARCADE_FONT_TABLE_H
#define ARCADE_FONT_TABLE_H

typedef struct ArcadeFontTable {
    char *data, *offsets;
    char count, index;
} ArcadeFontTable;

#endif
