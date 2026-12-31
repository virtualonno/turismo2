#ifndef TITLE_MENU_DATA_H
#define TITLE_MENU_DATA_H

#include "menu/menu_display.h"

typedef struct {
    unsigned int words[3];
} TitleMenuRecord;

typedef int (*TitleMenuHandler)(int, int);

extern struct TitlePageData g_title_menu_page_data_a;
extern struct TitlePageData g_title_menu_page_data_b;
extern struct TitlePageData g_title_menu_page_data_c;
extern char g_title_gt1_save_filename[16];

#endif
