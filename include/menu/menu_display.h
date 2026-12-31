#ifndef MENU_DISPLAY_H
#define MENU_DISPLAY_H

typedef struct {
    int dimensions;
    unsigned short code;
    unsigned short flags;
    int words[4];
    short index;
    short reserved;
} TitleMenuStyle;

typedef struct {
    unsigned char reserved[125];
    unsigned char active;
    unsigned char slot_tail[22];
    short value;
    short item_reserved;
} TitleMenuItem;

typedef struct {
    int words[14];
} TitleMenuLayout;

struct SlotMenu;
struct SlotMenuSource;
extern void slot_menu_init(struct SlotMenu *, struct SlotMenuSource *, int);

#endif
