#include "menu/menu_race_data.h"
#include "compiler.h"

extern "C" RaceSetup *title_prepare_event_race_setup(void)
{
    unsigned long base = (unsigned long)&g_game_state;
    RaceSetup *setup = (RaceSetup *)(base + 0xbf7c);
    RaceDef *def = (RaceDef *)packed_directory_find_row_by_name((struct PackedTableDirectory *)g_gtmenu_event_directory, setup->name);
    int i;

    g_race_options = def->opts;
    for (i = 0; ; i++) {
        CarPrepEntry *entry;

        if (i >= setup->count)
            return setup;
        entry = &setup->entries[i];
        buildCarSettingsFromRecord(&entry->rec, entry_data(&g_game_state, i));
    }
}

extern "C" RaceSetup *title_prepare_license_race_setup(void)
{
    unsigned long base = (unsigned long)&g_game_state;
    RaceSetup *setup = (RaceSetup *)(base + 0xbf7c);
    RaceDef *def = (RaceDef *)packed_directory_find_row_by_name((struct PackedTableDirectory *)g_license_test_table_directory, setup->name);
    int i;

    g_race_options = def->opts;
    for (i = 0; ; i++) {
        CarPrepEntry *entry;

        if (i >= setup->count)
            return setup;
        entry = &setup->entries[i];
        buildCarSettingsFromRecord(&entry->rec, entry_data(&g_game_state, i));
    }
}

extern "C" int title_prepare_arcade_race_setup(void)
{
    unsigned long base = (unsigned long)&g_game_state;
    RaceSetup *setup = (RaceSetup *)(0xbf7c + base);
    RaceDef *def = (RaceDef *)packed_directory_find_row_by_name((struct PackedTableDirectory *)g_license_test_table_directory, setup->name);
    int ret = 0;
    int i;

    g_race_options = def->opts;
    for (i = 0; i < setup->count; i++) {
        CarRecord &rec = setup->entries[i].rec;

        if ((((unsigned char *)&rec)[122] >> 6) & 1) {
            ret = 1;
        } else {
            buildCarSettingsFromRecord(&rec, entry_data(&g_game_state, i));
        }
    }
    return ret;
}

extern "C" void title_prepare_garage_race_entries(void)
{
    unsigned long base = (unsigned long)&g_game_state;
    CarPrepEntryList *list = (CarPrepEntryList *)(0xbf7c + base);
    int i;

    for (i = 0; i < list->count; i++) {
        CarRecord *rec = &list->entries[i].rec;

        if ((rec->derived.status_flags >> 6) & 1) {
            buildCarSettingsFromRecord(rec, entry_data(&g_game_state, i));
        }
    }
}

unsigned int g_title_menu_default_line_text[1] = { 0 };

unsigned char g_title_race_table_buffer[0x30000] PSX_COMMON;
