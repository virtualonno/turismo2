#ifndef INCLUDE_RACE_SETTINGS_MENU_H
#define INCLUDE_RACE_SETTINGS_MENU_H

typedef struct RaceSettingsPartRow { char *label; int recordData; struct RaceSettingsPartChoice *choices; short id; signed char icon; unsigned char flags; } RaceSettingsPartRow;

typedef struct RaceSettingsCategoryPage { char *title; unsigned char *desc; unsigned int color; signed char icon; unsigned char _unk_0x0d[3]; struct RaceSettingsPartRow rows[8]; } RaceSettingsCategoryPage;

typedef struct RaceSetupCategoryEntry { struct RaceSettingItem *item; short id; } RaceSetupCategoryEntry;

typedef struct RaceSettingsCategoryRow { char *label; int recordData; struct RaceSettingsPartChoice *choices; short id; signed char icon; unsigned char flags; } RaceSettingsCategoryRow;

#endif /* INCLUDE_RACE_SETTINGS_MENU_H */
