#ifndef RACE_MENU_TEXT_H
#define RACE_MENU_TEXT_H

#include "gt2_config.h"
#include "gt2_timing.h"
#include "gt2_text_layout.h"

/* The race string bank is filled at run time. The two arcade revisions have
 * different string lengths; the remaining discs share the same offsets. */
extern struct RaceRecord g_race_text_table;
#define RACE_TEXT(normal, us, jp) ((char *)&g_race_text_table + GT2_TEXT_OFFSET(normal, us, jp))


#endif
