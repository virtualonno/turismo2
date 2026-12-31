#ifndef TITLE_PAGE_DATA_H
#define TITLE_PAGE_DATA_H

#include "gt2_config.h"
#include "gt2_text_layout.h"

/* The page descriptor is followed by the page's sixteen words of task state. */
struct TitlePageData {
    void *enter, *update, *draw;
    unsigned int banner_color;
    const char *title;
    int state[16];
};

/* Offsets into the selected language record unpacked by the title overlay. */
extern struct TitleGlobalTextRecord g_title_text_table;
#define TITLE_LABEL(normal, us, jp) ((char *)&g_title_text_table + GT2_TEXT_OFFSET(normal, us, jp))

#endif
