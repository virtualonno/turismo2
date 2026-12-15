#include "gt2_config.h"
#include "gt2_race_config.h"

struct NamedCode {
    const char *name;
    int code;
};

#define RACE_FILE_BASE GT2_RACE_FILE_BASE

NamedCode g_menu_race_file_codes[28] = {
    { "DON0001", RACE_FILE_BASE + 2 },
    { "DO20001", RACE_FILE_BASE + 0 },
    { "DOT0001", RACE_FILE_BASE + 6 },
    { "DO30001", RACE_FILE_BASE + 1 },
    { "DO70001", RACE_FILE_BASE + 8 },
    { "DOC0001", RACE_FILE_BASE + 4 },
    { "DRN0001", RACE_FILE_BASE + 3 },
    { "DRT0001", RACE_FILE_BASE + 7 },
    { "DRC0001", RACE_FILE_BASE + 5 },
    { "DON0002", RACE_FILE_BASE + 11 },
    { "DO20002", RACE_FILE_BASE + 9 },
    { "DOT0002", RACE_FILE_BASE + 15 },
    { "DO30002", RACE_FILE_BASE + 10 },
    { "DO70002", RACE_FILE_BASE + 17 },
    { "DOC0002", RACE_FILE_BASE + 13 },
    { "DRN0002", RACE_FILE_BASE + 12 },
    { "DRT0002", RACE_FILE_BASE + 16 },
    { "DRC0002", RACE_FILE_BASE + 14 },
    { "DON0003", RACE_FILE_BASE + 20 },
    { "DO20003", RACE_FILE_BASE + 18 },
    { "DOT0003", RACE_FILE_BASE + 24 },
    { "DO30003", RACE_FILE_BASE + 19 },
    { "DO70003", RACE_FILE_BASE + 26 },
    { "DOC0003", RACE_FILE_BASE + 22 },
    { "DRN0003", RACE_FILE_BASE + 21 },
    { "DRT0003", RACE_FILE_BASE + 25 },
    { "DRC0003", RACE_FILE_BASE + 23 },
    { 0, -1 },
};
extern "C" int crt_strcmp(const char *, const char *);

extern "C" int GTMenuLookupValueByName(const char *name)
{
#if GT2_US_ARCADE
    enum { default_file = 151 };
#elif GT2_EARLY_JP_ARCADE_LAYOUT
    enum { default_file = 55 };
#else
    enum { default_file = 166 };
#endif
    int i;

    for (i = 0; g_menu_race_file_codes[i].name != 0; i++) {
        if (crt_strcmp(name, g_menu_race_file_codes[i].name) == 0) {
            return g_menu_race_file_codes[i].code;
        }
    }
    return default_file;
}
