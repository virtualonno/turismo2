/* Car preparation overlay: part table loading, RGB555-to-HSV color selection, garage slot updates, and race setup entry construction. */
#include "game_state.h"
#include "car_parts.h"
#include "carprep_init.h"
#include "packed_table.h"
#include <string.h>

typedef struct {
    unsigned char pad[2];
    char mode;
    unsigned char pad_3[3];
    short first, second;
    unsigned char pad_a[14];
    char car_flag;
    unsigned char pad_19[135];
    short slot_first[2];
    short slot_second[2];
    unsigned char pad_a8[14];
    char slot_flag[2];
    unsigned char pad_b8[528];
    int active;
    int force_parts;
    unsigned char pad_2d0[4];
} CarPrepState;

static CarPrepState s_carprep_state_copy;
static unsigned char s_carprep_work_buffer[0xc8000];
static CarSource s_carprep_car_source;
extern GameState g_game_state;

static inline GarageEntry *get_garage_entry(GameState *gs, int a, int b)
{
    GarageSlot *slot = &gs->save.garages[a];
    return &slot->entries[b];
}

#include "car_part_loader.h"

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

typedef struct {
    unsigned char pad[92];
    CarPrepEntry entries[1];
} CarPrepList;

char *get_car_variant_trailing_data(int id);
void build_packed_car_record(void *src, CarRecord *dst);
void buildCarSettingsFromRecord(CarRecord *rec, void *data);

static inline void *entry_data(GameState *gs, int i)
{
    return gs->entry_records[i];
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

typedef struct {
    unsigned char pad[5];
    unsigned char color_id;
    unsigned short color_val;
} CarColorDst;

extern unsigned char g_five_character_decode_table[];
unsigned short get_car_variant_value_by_code(int car_id, int color_id);
int get_car_variant_values_and_codes(int car_id, unsigned short **out_colors, unsigned char **out_ids);
unsigned int next_seeded_random(int seed);

static inline unsigned char lookup_color_id(int idx)
{
    return g_five_character_decode_table[idx & 0x3f];
}

struct StrideTable {
    char *base;
    unsigned short stride;
};

struct TableDirectory {
    char header[6];
    unsigned short selector;
    struct StrideTable tables[1];
};

#include "packed_table_directory.h"

typedef struct {
    int car_id;
    signed char pad_4;
    unsigned char color_id;
    unsigned short color_val;
    unsigned short model;
} CarPick;

extern int table_directory_mode;
extern struct TableDirectory *override_table_directory;
int count_nonzero_entries_after_header_16(const unsigned int *models);
char *stride_table_get_row(struct StrideTable *table, int index);
int is_car_available_in_current_region(int car_id);

#include "carprep_setup.h"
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

    if (table_directory_mode == 2)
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
        color = models->entry[k] >> 26;
        model = models->entry[k];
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

extern int g_gtmenu_event_directory;
extern int g_license_test_table_directory;

#include "race.h"

extern RaceOpts g_race_options;
int disp_wait_vsync(int);
char *packed_directory_get_name_entry(void *tables, int id);
RaceDef *packed_directory_find_row_by_name(void *tables, char *name);
void copy_string_to_second_16byte_field(RaceSetup *setup, char *name);
void set_session_course_by_name(RaceSetup *setup, char *desc);
void *resolve_packed_event_row(int model);
void build_packed_car_record_with_overrides(void *src, CarRecord *dst);

static inline void *race_tables(int flag)
{
    void *t = (void *)g_license_test_table_directory;
    void *a = (void *)g_gtmenu_event_directory;
    if (flag != 0)
        t = a;
    return t;
}

RaceSetup *carprep_prepare_race_setup(int load, int flag, RaceDef *def, void *car1, CarPick *pick1, void *car2, CarPick *pick2)
{
    CarPick picks[6];
    int seed;
    void *tables;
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

        setup->field_58 = 0;
        seed = disp_wait_vsync(0);
        memset(setup, 0, sizeof(*setup));
        setup->tag = *(RaceTag *)(base + 1);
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
        setup->field_57c = -1;
        setup->field_582 = -1;
        setup->field_584 = -1;
        setup->field_586 = 0;
        setup->field_580 = 0;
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
            type = 1;
            switch (i) {
            case 0:
                if (pick1 != 0)
                    type = 3;
                break;
            case 1:
                if (pick2 != 0)
                    type = 4;
                break;
            }
            memset(entry, 0, sizeof(*entry));
            if (i >= npicks) {
                color = carprep_pick_model_and_color(pick, (struct PackedTableDirectory *)tables, models,
                                      (int)&seed, list, npicks++);
                pick->pad_4 = 0;
            }
            entry->car_id = pick->car_id;
            entry->value = (char)pick->color_id;
            set_active(entry, 1);
            entry->type = n - (i + 1);
            {
                void *src = car2;
                switch (type) {
                case 2:
                case 3:
                    src = car1;
                case 4:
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
            set_entry_flags(entry, pick->pad_4);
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

#include "arcade_dispatch.h"

static CarPrepEntry *carprep_set_entry_from_source(CarPrepEntryList *list, int i, int type, int group, int flags, GarageEntry *src, int a, int b)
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
    entry->car_id = src->model_id;
    entry->value = src->variant;
    entry->rec = src->setup;
    rec = &entry->rec;
    ((unsigned char *)rec)[122] |= 0x40;
    strcpy(entry->name, get_car_variant_trailing_data(entry->car_id));
    list->field_582 = a;
    list->field_584 = b;
    buildCarSettingsFromRecord(rec, data);
    return entry;
}

int load_car_data_table_directory(void *buffer, int size);
static void carprep_populate_garage_entries(CarPrepState *state);
static void carprep_load_garage_car_source(int first, int second);
void race_session_overlay_entry(int);
void overlay_switch_to_entry(int slot, void (*callback)(int), ...);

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
    case 0:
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
    case 6:
        a = state->first;
        if (a >= 0) {
            carprep_set_entry_from_source(entries, 0, 0, 3, state->car_flag,
                          carprep_load_car(&g_game_state, a, state->second, state->force_parts), a, state->second);
        }
        break;
    case 4:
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
        if (state->mode == 6)
            carprep_load_garage_car_source(state->first, state->second);
    }
    overlay_switch_to_entry(0, race_session_overlay_entry, 0);
}
