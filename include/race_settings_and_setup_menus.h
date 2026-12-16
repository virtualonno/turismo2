#ifndef INCLUDE_RACE_SETTINGS_AND_SETUP_MENUS_H
#define INCLUDE_RACE_SETTINGS_AND_SETUP_MENUS_H

typedef struct RaceSetupCategoryPage { char *title; unsigned char *desc; int listState; char icon, reserved[3]; struct { char **label; int value; } choices[1]; } RaceSetupCategoryPage;

#endif /* INCLUDE_RACE_SETTINGS_AND_SETUP_MENUS_H */
