#include "menu_race_data.h"

typedef struct {
    unsigned char pad[92];
    CarPrepEntry entries[1];
} CarPrepList;

extern "C" CarPrepEntry *GTMenuPreparePackedCarEntry(CarPrepList *list, int i, int type, int group, int flags, int id, int value, void *src)
{
    CarPrepEntry *entry = &list->entries[i];
    if (type >= 0) {
        memset(entry, 0, sizeof(*entry));
        entry->active = 1;
        entry->type = type;
    }
    entry->group = group;
    entry->car_id = id;
    entry->flags = flags;
    entry->value = value;
    strcpy(entry->name, get_car_variant_trailing_data(entry->car_id));
    build_packed_car_record(src, &entry->rec);
    buildCarSettingsFromRecord(&entry->rec, entry_data(&g_game_state, i));
    return entry;
}

extern "C" CarPrepEntry *GTMenuPrepareGarageCarEntry(CarPrepEntryList *list, int i, int type, int group, int flags, CarPrepEntrySource *src, int a, int b)
{
    CarPrepEntry *entry = &list->entries[i];
    CarRecord *rec;
    void *data = entry_data(&g_game_state, i);
    if (type >= 0) {
        memset(entry, 0, sizeof(*entry));
        entry->active = 1;
        entry->type = type;
    }
    entry->group = group;
    entry->flags = flags;
    entry->car_id = src->car_id;
    entry->value = src->value;
    entry->rec = src->rec;
    rec = &entry->rec;
    ((unsigned char *)rec)[122] |= 0x40;
    strcpy(entry->name, get_car_variant_trailing_data(entry->car_id));
    list->field_582 = a;
    list->field_584 = b;
    buildCarSettingsFromRecord(rec, data);
    return entry;
}
