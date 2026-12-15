#ifndef RACE_MENU_TEXT_H
#define RACE_MENU_TEXT_H

#include "gt2_config.h"

/* The race string bank is filled at run time. The two arcade revisions have
 * different string lengths; the remaining discs share the same offsets. */
extern struct RaceRecord g_race_text_table;
#if GT2_US_ARCADE
#define RACE_TEXT(normal, us_arcade, jp_arcade) ((char *)&g_race_text_table + (us_arcade))
#elif GT2_EARLY_JP_ARCADE_LAYOUT
#define RACE_TEXT(normal, us_arcade, jp_arcade) ((char *)&g_race_text_table + (jp_arcade))
#else
#define RACE_TEXT(normal, us_arcade, jp_arcade) ((char *)&g_race_text_table + (normal))
#endif
#if GT2_LOCALE_EU
#define RACE_TIMING(ntsc, pal) (pal)
#else
#define RACE_TIMING(ntsc, pal) (ntsc)
#endif

#endif
