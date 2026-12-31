#ifndef INCLUDE_RACE_SETTINGS_AND_SETUP_MENUS_H
#define INCLUDE_RACE_SETTINGS_AND_SETUP_MENUS_H

typedef struct RaceSetupValueRange {
    short value, min, max, index;
} RaceSetupValueRange;

typedef struct RaceSetupItemDescriptor {
    char *name;
    char *desc;
    char *unit;
    signed char index;
    unsigned char format;
} RaceSetupItemDescriptor;

typedef struct RaceSetupCategoryEntry {
    RaceSetupItemDescriptor *item;
    short id;
} RaceSetupCategoryEntry;

typedef struct RaceSetupCategoryPage {
    char *title;
    unsigned char *desc;
    unsigned int color;
    char icon;
    RaceSetupCategoryEntry entries[16];
} RaceSetupCategoryPage;

struct RaceLateHookContext;
extern const char g_race_setup_unitless_text[];
extern void race_draw_settings_menu_page(struct RaceLateHookContext *context, unsigned int unused, unsigned int draw_context, unsigned int draw_flags);
extern void race_draw_setup_menu_page(struct RaceLateHookContext *context, unsigned int unused, unsigned int unused_flags);
extern void race_init_settings_menu_page(void);
extern void race_init_setup_menu_page(void);
extern int race_update_settings_menu_page(int active);
extern int race_update_setup_menu_page(int active);

#endif /* INCLUDE_RACE_SETTINGS_AND_SETUP_MENUS_H */
