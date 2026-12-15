#ifndef ARCADE_MENU_SUPPORT_H
#define ARCADE_MENU_SUPPORT_H

typedef struct {
    unsigned char pad_0x0[464];
    unsigned int pages;
    unsigned char pad_0x1d4[60];
    unsigned char page_index;
} ArcadeMenuPageSetup;

#endif
