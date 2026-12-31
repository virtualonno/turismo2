/* Car preparation overlay: part table loading, RGB555-to-HSV color selection, garage slot updates, and race setup entry construction. */
#include "game_state.h"
#include "car/car_parts.h"
#include "car/carprep_init.h"
#include "car/packed_table.h"
#include <string.h>
#include "car/car_part_loader.h"
#include "car/packed_table_directory.h"
#include "car/carprep_setup.h"
#include "race/race.h"
#include "race/race_block_base.h"
#include "arcade/arcade_dispatch.h"

enum {
    CARPREP_TABLE_DIRECTORY_OVERRIDE = 2,
    CARPREP_PICK_SLOT_FIRST = 0,
    CARPREP_PICK_SLOT_SECOND = 1,
    CARPREP_SETUP_KIND_FRONT = 2,
    CARPREP_SETUP_KIND_REAR = 3,
    CARPREP_SETUP_KIND_SPECIAL = 4,
    CARPREP_MENU_MODE_INITIAL = 0,
    CARPREP_MENU_MODE_EXIT = 6
};

static CarPrepState s_carprep_state_copy;
static unsigned char s_carprep_work_buffer[0xc8000];
static CarSource s_carprep_car_source;

static inline GarageEntry *get_garage_entry(GameState *gs, int a, int b)
{
    GarageSlot *slot = &gs->save.garages[a];
    return &slot->entries[b];
}


static void carprep_write_slot_specs(GarageEntry *dst, CarSource *src)
{
    CarPerformanceSummary spec;
    int tuned;
    unsigned short hi, lo;

    dst->setup = src->rec;
    compute_car_performance_summary(src, &spec);
    hi = dst->power & 0xc000;
    dst->power = hi | spec.power;
    dst->torque = spec.torque;
    lo = dst->weight_and_drive & 0xe000;
    dst->weight_and_drive = lo | spec.weight;
    dst->weight_and_drive = (dst->weight_and_drive & 0x1fff) | (spec.drive << 13);
    tuned = src->grades.racing_mod > 0;
    dst->power = (dst->power & 0x7fff) | (tuned << 15);
}

static void carprep_update_garage_parts(int a, int b, int c)
{
    GarageEntry *entry = get_garage_entry(&g_game_state, a, b);

    carprep_clear_work_buffer(&s_carprep_car_source);
    load_car_parts_by_grade(&s_carprep_car_source, entry->car_id);
    load_car_record_grades(&s_carprep_car_source, &entry->setup);
    if (c != 0) {
        apply_car_part_selection(&s_carprep_car_source, 3, 7);
        apply_car_part_selection(&s_carprep_car_source, 4, 7);
    } else if ((s_carprep_car_source.grades.front_tire == 7) | (s_carprep_car_source.grades.rear_tire == 7)) {
        apply_car_part_selection(&s_carprep_car_source, 3, 0);
        apply_car_part_selection(&s_carprep_car_source, 4, 0);
    }
    carprep_write_slot_specs(entry, &s_carprep_car_source);
}

static int carprep_max3(int a, int b, int c)
{
    if (a > b) {
        if (c > a)
            return c;
    } else {
        if (c > b)
            return c;
        return b;
    }
    return a;
}

static int carprep_min3(int a, int b, int c)
{
    if (a < b) {
        if (c < a)
            return c;
    } else {
        if (c < b)
            return c;
        return b;
    }
    return a;
}

static inline CarSettingsSpec *entry_data(GameState *gs, int i)
{
    return (CarSettingsSpec *)gs->entry_records[i];
}

static void carprep_rgb555_to_hsv(unsigned short col, short *hsv)
{
    int r, g, b;
    int max, min;
    int s, h;

    r = col & 0x1f;
    g = (col & 0x3e0) >> 5;
    b = (col & 0x7c00) >> 10;
    max = carprep_max3(r, g, b);
    min = carprep_min3(r, g, b);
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

static inline unsigned char lookup_color_id(int idx)
{
    return g_five_character_decode_table[idx & 0x3f];
}

static int carprep_pick_model_and_color(CarPick *dst, struct PackedTableDirectory *group, const ModelList *models,
                  int seed, CarPick *taken, int ntaken)
{
    short hsv[3];
    unsigned short *colors;
    unsigned char *ids;
    struct StrideTable *table;
    int tries;
    int count;
    unsigned int model;
    unsigned short color;
    int index;
    int i;
    int car_id;
    unsigned char id;
    unsigned short col;
    unsigned int n, k;
    int r;
    int hit;
    int ok;
    struct StrideTable *t;

    if (table_directory_mode == CARPREP_TABLE_DIRECTORY_OVERRIDE)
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
        if (!ok) goto pick;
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
car_id = *(int *)stride_table_get_row(table, (model & 0xffff) - 1);
    index = model;
    if (color != 0) {
        id = lookup_color_id(color);
        col = get_car_variant_value_by_code(car_id, (char)id);
    } else {
        n = get_car_variant_values_and_codes(car_id, &colors, &ids);
        i = 0;
        do {
            k = next_seeded_random(seed) % n;
            carprep_rgb555_to_hsv(colors[k], hsv);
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
    dst->model = index;
    return color;
}

static void carprep_select_car_color(CarColorDst *dst, int car_id, int color_index, int seed)
{
    unsigned short *colors;
    unsigned char *ids;
    unsigned char id;
    unsigned short col;

    if (color_index != 0) {
        id = lookup_color_id(color_index);
        col = get_car_variant_value_by_code(car_id, (char)id);
    } else {
        unsigned int count = get_car_variant_values_and_codes(car_id, &colors, &ids);
        unsigned int idx = next_seeded_random(seed) % count;
        id = ids[idx];
        col = colors[idx];
    }
    dst->color_id = id;
    dst->color_val = col;
}

static inline struct PackedTableDirectory *race_tables(int flag)
{
    struct PackedTableDirectory *t = g_license_test_table_directory;
    struct PackedTableDirectory *a = (struct PackedTableDirectory *)g_gtmenu_event_directory;
    if (flag != 0)
        t = a;
    return t;
}

/* Constructs the shared RaceSetup structure in car-prep mode: loads event
 * tables, selects randomized opponent models and colors, and packs six entries. */
RaceSetup *carprep_prepare_race_setup(int load, int flag, RaceDef *def, void *car1, CarPick *pick1, void *car2, CarPick *pick2)
{
    enum { CARPREP_ENTRY_TYPE_FIRST_PICK = 3, CARPREP_ENTRY_TYPE_SECOND_PICK = 4 };
    CarPick picks[6];
    int seed;
    struct PackedTableDirectory *tables;
    RaceSetup *setup;
    const ModelList *models;
    CarPick *pick, *list;
    int npicks, i, j, n;
    unsigned char *gs;
    unsigned long base;

    gs = (unsigned char *)&g_game_state;
    base = (unsigned long)gs;
    setup = (RaceSetup *)(gs + 0xbf7c);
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
            RacingModPart *row;
            int type, color;

            if (i >= n)
                break;
            pick = &list[i];
            entry = &setup->entries[i];
            color = 0;
            type = CARPREP_PICK_SLOT_SECOND;
            switch (i) {
            case CARPREP_PICK_SLOT_FIRST:
                if (pick1 != 0)
                    type = CARPREP_ENTRY_TYPE_FIRST_PICK;
                break;
            case CARPREP_PICK_SLOT_SECOND:
                if (pick2 != 0)
                    type = CARPREP_ENTRY_TYPE_SECOND_PICK;
                break;
            }
            memset(entry, 0, sizeof(*entry));
            if (i >= npicks) {
                color = carprep_pick_model_and_color(pick, (struct PackedTableDirectory *)tables, models,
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
                case CARPREP_SETUP_KIND_FRONT:
                case CARPREP_SETUP_KIND_REAR:
                    src = car1;
                case CARPREP_SETUP_KIND_SPECIAL:
                    build_packed_car_record(src, &entry->rec);
                    break;
                default:
                    build_packed_car_record_with_overrides(resolve_packed_event_row(pick->model), &entry->rec);
                    row = table_lookup_row(CAR_TABLE_RACING_MOD, entry->rec.fields[12]);
                    if (row->grade != 0) {
                        entry->car_id = row->model_id;
                        carprep_select_car_color((CarColorDst *)pick, entry->car_id, color, (int)&seed);
                        entry->value = (char)pick->color_id;
                    }
                    break;
                }
            }
            if (flag != 0)
            {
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

CarPrepEntry *carprep_set_list_entry(CarPrepList *list, int i, int type, int group, int flags, int id, int value, void *src)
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


static CarPrepEntry *carprep_set_entry_from_source(CarPrepEntryList *list, int i, int type, int group, int flags, GarageEntry *src, int a, int b)
{
    CarPrepEntry *entry = &list->entries[i];
    CarRecord *rec;
    CarSettingsSpec *data = entry_data(&g_game_state, i);
    if (type >= 0) {
        memset(entry, 0, sizeof(*entry));
        entry->active = 1;
        entry->type = type;
    }
    entry->group = group;
    entry->flags = flags;
    entry->car_id = src->model_id;
    entry->value = src->variant;
    entry->rec = src->setup;
    rec = &entry->rec;
    rec->derived.status_flags |= 0x40;
    strcpy(entry->name, get_car_variant_trailing_data(entry->car_id));
    list->garage_slot_a = a;
    list->garage_slot_b = b;
    buildCarSettingsFromRecord(rec, data);
    return entry;
}

static void carprep_populate_garage_entries(CarPrepState *state);
static void carprep_load_garage_car_source(int first, int second);

static inline GarageEntry *carprep_load_car(GameState *gs, int a, int b, int c)
{
    GarageSlot *slot = &gs->save.garages[a];
    carprep_update_garage_parts(a, b, c);
    return &slot->entries[b];
}

static void carprep_populate_garage_entries(CarPrepState *state)
{
    unsigned long base = (unsigned long)&g_game_state;
    CarPrepEntryList *list = (CarPrepEntryList *)(base + 0xbf7c);
    CarPrepEntryList *entries = list;
    int i, a;

    switch (state->mode) {
    case CARPREP_MENU_MODE_INITIAL:
        for (i = 0; ; i++) {
            if (i >= 2)
                return;
            a = state->slot_first[i];
            if (a >= 0) {
                carprep_set_entry_from_source(entries, i, i, i + 3, state->slot_flag[i],
                              carprep_load_car(&g_game_state, a, state->slot_second[i], state->force_parts), -1, -1);
            }
        }
        break;
    case CARPREP_MENU_MODE_EXIT:
        a = state->first;
        if (a >= 0) {
            carprep_set_entry_from_source(entries, 0, 0, 3, state->car_flag,
                          carprep_load_car(&g_game_state, a, state->second, state->force_parts), a, state->second);
        }
        break;
    case CARPREP_SETUP_KIND_SPECIAL:
        a = state->first;
        if (a >= 0) {
            GarageSlot *slot = &((GameState *)base)->save.garages[a];
            GarageEntry *entry;
            carprep_update_garage_parts(a, state->second, state->force_parts);
            entry = &slot->entries[state->second];
            carprep_set_entry_from_source(list, 0, -1, 3, state->car_flag, entry, a, state->second);
        }
        break;
    }
}

static void carprep_load_garage_car_source(int first, int second)
{
    unsigned long base = (unsigned long)&g_game_state;
    CarSource *dst = (CarSource *)((base + 0xc6c0) & ~3UL);
    GarageEntry *entry = get_garage_entry(&g_game_state, first, second);

    carprep_clear_work_buffer(dst);
    load_car_parts_by_grade(dst, entry->car_id);
    load_car_record_grades(dst, &entry->setup);
}

void carprep_run_overlay(void)
{
    unsigned long base = (unsigned long)&g_game_state;
    CarPrepState *state = (CarPrepState *)((base + 0xc6c0) & ~3UL);
    s_carprep_state_copy = *state;
    if (state->active) {
        g_license_test_table_directory = load_car_data_table_directory(s_carprep_work_buffer, 0xc8000);
        carprep_populate_garage_entries(&s_carprep_state_copy);
        if (state->mode == CARPREP_MENU_MODE_EXIT)
            carprep_load_garage_car_source(state->first, state->second);
    }
    overlay_switch_to_entry(0, race_session_overlay_entry, 0);
}
