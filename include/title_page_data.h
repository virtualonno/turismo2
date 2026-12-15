#ifndef TITLE_PAGE_DATA_H
#define TITLE_PAGE_DATA_H

#include "gt2_config.h"

/* The page descriptor is followed by the page's sixteen words of task state. */
struct TitlePageData {
    void *enter, *update, *draw;
    unsigned int banner_color;
    const char *title;
    int state[16];
};

/* Offsets into the selected language record unpacked by the title overlay. */
extern struct TitleRecord g_title_text_table;
#if GT2_EARLY_JP_ARCADE_LAYOUT
#define TITLE_LABEL(normal, us, jp) ((char *)&g_title_text_table + (jp))
#elif GT2_US_ARCADE
#define TITLE_LABEL(normal, us, jp) ((char *)&g_title_text_table + (us))
#else
#define TITLE_LABEL(normal, us, jp) ((char *)&g_title_text_table + (normal))
#endif

#endif
