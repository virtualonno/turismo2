#ifndef MENU_DISPLAY_H
#define MENU_DISPLAY_H

typedef struct {
    int word0;
    unsigned short code;
    unsigned short reserved_06;
    int words[4];
    short index;
    short reserved;
} TitleMenuStyle;

typedef struct {
    unsigned char reserved[125];
    unsigned char active;
    unsigned char reserved2[22];
    short value;
    unsigned char reserved3[2];
} TitleMenuItem;

typedef struct {
    int words[14];
} TitleMenuLayout;

extern void slot_menu_init(TitleMenuItem *, unsigned int *, int);

#endif
