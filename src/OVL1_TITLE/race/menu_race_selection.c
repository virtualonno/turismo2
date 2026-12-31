#include "race/race_block_base.h"
#include "menu/menu_color.h"
#include "menu/menu_race_data.h"

enum {
    TITLE_RACE_TABLE_DIRECTORY_OVERRIDE = 2,
    RACE_SETUP_PICK_SLOT_FIRST = 0,
    RACE_SETUP_PICK_SLOT_SECOND = 1,
    RACE_SETUP_ENTRY_TYPE_FIRST = 3,
    RACE_SETUP_ENTRY_TYPE_SECOND = 4,
    RACE_SETUP_SOURCE_CAR1 = 2
};

void GTMenuConvertRGB555ToHSV(unsigned short col, short *hsv)
{
    int r, g, b;
    int max, min;
    int s, h;

    r = col & 0x1f;
    g = (col & 0x3e0) >> 5;
    b = (col & 0x7c00) >> 10;
    max = GTMenuMaxOfThree(r, g, b);
    min = GTMenuMinOfThree(r, g, b);
    if (max == 0) {
        s = 0;
    } else {
        s = ((max - min) << 5) / max;
    }
    h = 0;
    if (s != 0) {
        int rc = ((max - r) << 5) / (max - min);
        int gc = ((max - g) << 5) / (max - min);
        int bc = ((max - b) << 5) / (max - min);

        if (r == max) {
            h = bc - gc;
        }
        if (g == max) {
            h = 64 + rc - bc;
        }
        if (b == max) {
            h = 128 + gc - rc;
        }
        h *= 60;
        while (h < 0) {
            h += 11520;
        }
        while (h >= 11520) {
            h -= 11520;
        }
    }
    hsv[0] = h >> 5;
    hsv[1] = s;
    hsv[2] = max;
}

static inline struct PackedTableDirectory *race_tables(int flag)
{
    struct PackedTableDirectory *t = g_license_test_table_directory;
    struct PackedTableDirectory *a = (struct PackedTableDirectory *)g_gtmenu_event_directory;
    if (flag != 0)
        t = a;
    return t;
}

int GTMenuPickRandomRaceCarAndColor(CarPick *dst, struct PackedTableDirectory *group, const ModelList *models,
                             int seed, CarPick *taken, int ntaken)
{
    short hsv[3];
    unsigned short *colors;
    unsigned char *ids;
    struct StrideTable *table;
    int tries;
    int count;
    unsigned int model;
    unsigned short color, chosen;
    int i;
    int car_id;
    unsigned char id;
    unsigned short col;
    unsigned int n, k;
    int r;
    int hit;
    int ok;
    struct StrideTable *t;

    if (table_directory_mode == TITLE_RACE_TABLE_DIRECTORY_OVERRIDE)
        t = &override_table_directory->tables[1];
    else
        t = &group->tables[1];
    tries = 64;
    table = t;
    count = count_nonzero_entries_after_header_16((const unsigned int *)models);
    if (count <= 0)
        return 0;
    goto pick;
retry:
    tries--;
pick:
    {
        k = next_seeded_random(seed) % count;
        color = models->data.entry[k] >> 26;
        model = models->data.entry[k];
        ok = is_car_available_in_current_region(*(int *)stride_table_get_row(table, (model & 0xffff) - 1)) == 1;
        if (!ok)
            goto pick;
    }
    for (i = 0; ; i++) {
        int cid;

        if (i >= ntaken)
            break;
        hit = taken[i].model == (model & 0xffff);
        cid = *(int *)stride_table_get_row(table, (model & 0xffff) - 1);
        hit |= taken[i].car_id == cid;
        if (hit) {
            r = next_seeded_random(seed);
            if (((r & 31) < 29) & (tries > 0))
                goto retry;
        }
    }
    chosen = model;
    car_id = *(int *)stride_table_get_row(table, (model & 0xffff) - 1);
    if (color != 0) {
        int color_code = g_five_character_decode_table[color];
        id = color_code;
        col = get_car_variant_value_by_code(car_id, (char)color_code);
    } else {
        n = get_car_variant_values_and_codes(car_id, &colors, &ids);
        i = 0;
        do {
            k = next_seeded_random(seed) % n;
            GTMenuConvertRGB555ToHSV(colors[k], hsv);
            if (hsv[1] > 5)
                break;
            i++;
        } while (i < 2);
        id = ids[k];
        col = colors[k];
    }
    dst->car_id = car_id;
    dst->color_id = id;
    dst->color_val = col;
    dst->model = chosen;
    return color;
}

void GTMenuAssignRaceCarColor(CarColorDst *rec, int x, int idx, int y)
{
    unsigned char b;
    unsigned short h;

    if (idx != 0) {
        int t = g_five_character_decode_table[idx & 0x3f];
        b = t;
        h = get_car_variant_value_by_code(x, (char)t);
    } else {
        unsigned short *hs;
        unsigned char *bs;
        unsigned int n;
        unsigned int i;

        n = get_car_variant_values_and_codes(x, &hs, &bs);
        i = next_seeded_random(y) % n;
        b = bs[i];
        h = hs[i];
    }
    rec->color_id = b;
    rec->color_val = h;
}

struct RacingModModelRow {
    int car_id;
    int price;
    int model_id;
};

RaceSetup *GTMenuCreateRaceSetupFromEvent(int load, int flag, RaceDef *def, unsigned char *car1, CarPick *pick1, unsigned char *car2, CarPick *pick2)
{
    enum { RACE_SETUP_PICK_TYPE_SINGLE = 1 };
    CarPick picks[6];
    int seed;
    struct PackedTableDirectory *tables;
    RaceSetup *setup;
    const ModelList *models;
    CarPick *pick, *list;
    int npicks, n, i, j;
    unsigned char *gs;
    unsigned long base;

    /* Assemble the six-car RaceSetup block from event tables and randomized AI picks. */
    gs = (unsigned char *)&g_game_state;
    base = (unsigned long)gs;
    setup = (RaceSetup *)(0xbf7c + gs);
    tables = race_tables(flag);
    if (load == 0) {
        models = (const ModelList *)def;

        setup->initial_dirt_q12 = 0;
        seed = disp_wait_vsync(0);
        memset(setup, 0, sizeof(*setup));
        setup->tag = ((struct RaceBlockBase *)base)->tag;
        setup->kind[0] = 2;
        setup->kind[1] = 2;
        setup->kind[2] = 4;
        setup->kind[3] = 5;
        setup->b12 = 0;
        setup->b13 = def->opts.b[0] == 0;
        setup->b14 = 0;
        setup->b15 = def->opts.b[1];
        copy_string_to_second_16byte_field(setup, packed_directory_get_name_entry(tables, def->name_id));
        set_session_course_by_name(setup, packed_directory_get_name_entry(tables, def->desc_id));
        strcpy(setup->title, packed_directory_get_name_entry(tables, def->title_id));
        setup->event_index = -1;
        setup->garage_slot_a = -1;
        setup->garage_slot_b = -1;
        setup->power_limit = 0;
        setup->is_gtw_event = 0;
        setup->flags = (setup->flags | 1) & ~6;
        npicks = 0;
        if (pick1 != 0) {
            picks[0] = *pick1;
            picks[0].model = 0;
            npicks = 1;
        }
        if (pick2 != 0) {
            picks[npicks] = *pick2;
            picks[npicks].model = 0;
            npicks++;
        }
        {
            int count = count_nonzero_entries_after_header_16((const unsigned int *)def);
            if (count > 0)
                n = 6;
            else if (count <= 0)
                n = 6;
        }
        setup->count = n;
        list = picks;
        for (i = 0; ; i++) {
            CarPrepEntry *entry;
            unsigned char *row;
            int type, color;

            if (i >= n)
                break;
            pick = &list[i];
            entry = &setup->entries[i];
            color = 0;
            type = RACE_SETUP_PICK_TYPE_SINGLE;
            switch (i) {
            case RACE_SETUP_PICK_SLOT_FIRST:
                if (pick1 != 0)
                    type = RACE_SETUP_ENTRY_TYPE_FIRST;
                break;
            case RACE_SETUP_PICK_SLOT_SECOND:
                if (pick2 != 0)
                    type = RACE_SETUP_ENTRY_TYPE_SECOND;
                break;
            }
            memset(entry, 0, sizeof(*entry));
            if (i >= npicks) {
                color = GTMenuPickRandomRaceCarAndColor(pick, (struct PackedTableDirectory *)tables, models,
                                      (int)&seed, list, npicks++);
                pick->entry_flags = 0;
            }
            entry->car_id = pick->car_id;
            entry->value = (char)pick->color_id;
            set_active(entry, 1);
            entry->type = n - (i + 1);
            {
                void *src = car2;
                switch (type) {
                case RACE_SETUP_SOURCE_CAR1:
                case RACE_SETUP_ENTRY_TYPE_FIRST:
                    src = car1;
                case RACE_SETUP_ENTRY_TYPE_SECOND:
                    build_packed_car_record(src, &entry->rec);
                    break;
                default:
                    build_packed_car_record_with_overrides(resolve_packed_event_row(pick->model), &entry->rec);
                    row = (unsigned char *)table_lookup_row(5, entry->rec.fields[12]);
                    if (row[14] != 0) {
                        entry->car_id = ((struct RacingModModelRow *)row)->model_id;
                        GTMenuAssignRaceCarColor((CarColorDst *)pick, entry->car_id, color, (int)&seed);
                        entry->value = (char)pick->color_id;
                    }
                    break;
                }
            }
            if (flag != 0) {
                unsigned char *raw = (unsigned char *)&entry->rec;
                raw[122] |= 0x40;
            }
            entry->group = type;
            set_entry_flags(entry, pick->entry_flags);
            strcpy(entry->name, get_car_variant_trailing_data(entry->car_id));
        }
    } else {
        def = packed_directory_find_row_by_name(tables, setup->name);
    }
    g_race_options = def->opts;
    for (j = 0; ; j++) {
        CarPrepEntry *entry;

        if (j >= setup->count)
            break;
        entry = &setup->entries[j];
        buildCarSettingsFromRecord(&entry->rec, entry_data(&g_game_state, j));
    }
    return setup;
}
