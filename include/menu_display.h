#ifndef MENU_DISPLAY_H
#define MENU_DISPLAY_H

typedef struct {
    int words[6];
    short index;
    short reserved;
} TitleMenuStyle;

typedef struct {
    unsigned char reserved[125];
    unsigned char active;
    unsigned char reserved2[26];
} TitleMenuItem;

typedef struct {
    int words[14];
} TitleMenuLayout;

extern void slot_menu_init(TitleMenuItem *, unsigned int *, int);

#endif
