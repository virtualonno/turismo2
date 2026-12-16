#include "gt2_config.h"
#include "gt2_text_layout.h"
#include "menu_race_data.h"
#include "overlay_transition_state.h"

struct TitleFade;
extern unsigned char g_overlay_transition_state[];
extern "C" void overlay_switch_to_entry(int, ...);
extern "C" void overlay_switch_to_default_entry(int);
extern "C" void race_session_overlay_entry(int);

extern "C" void GTMenuResetCarPartsCache(void *dst)
{
    memset(dst, -1, 0x17e8);
}

extern "C" unsigned int initialize_car_record_from_id(unsigned int, unsigned int);
extern "C" unsigned int find_car_table5_row_by_variant(unsigned int, unsigned int, unsigned int);
extern "C" int find_car_part_row_by_kind(int, int, unsigned int *);
extern "C" void *table_lookup_row(int, int);

struct Part12 { int id, value; unsigned char slot, data[3]; };
struct Part16 { int id, value; unsigned char slot, data[7]; };
struct Part20 { int id, value; unsigned char slot, data[11]; };
struct Part32 { int id, value; unsigned char slot, data[23]; };
struct Part36 { int id, value; unsigned char slot, data[27]; };
struct Part76 { int id, value; unsigned char slot, data[67]; };
struct Part4 { int id, value; unsigned char data[3], slot; };
struct Part5 { int id, value; unsigned char data[6], slot, tail[13]; };
struct Part22 { int id, value; unsigned short data, row24, row25, row26; };
struct Part23 { int id; unsigned short data, row24, row25, tail; };
struct Part24 { unsigned short data[2]; };
struct Part25 { unsigned short data[32]; };
struct Part26 { unsigned short data[4]; };
struct Part24Bytes { int data[6]; };
struct Parts {
    unsigned char pad[2440];
    Part76 part18[4];
    int index18[4];
    Part12 part0[2];
    int index0[2];
    Part16 part1[2];
    int index1[2];
    Part22 part22[10];
    int index22[10];
    Part24 data24_22[10];
    Part25 data25_22[10];
    Part26 data26_22[10];
    Part23 part23[10];
    int index23[10];
    Part24 data24_23[10];
    Part25 data25_23[10];
    Part36 part17[4];
    int index17[4];
    Part16 part15[4];
    int index15[4];
    Part12 part14[4];
    int index14[4];
    Part12 part16[2];
    int index16[2];
    Part12 part10[2];
    int index10[2];
    Part12 part7[2];
    int index7[2];
    Part12 part8[2];
    int index8[2];
    Part12 part11[4];
    int index11[4];
    Part12 part9[2];
    int index9[2];
    Part20 part12[5];
    int index12[5];
    Part12 part19[3];
    int index19[3];
    Part12 part20[4];
    int index20[4];
    Part4 part4[4];
    int index4[4];
    Part5 part5[5];
    int index5[5];
    Part16 part27[2];
    int index27[2];
    Part16 part28[2];
    int index28[2];
    Part32 part21[6];
    int index21[6];
    Part24Bytes part2;
    int index2;
    Part20 part3;
    int index3;
    Part76 part6;
    int index6;
    Part16 part13;
    int index13;
};

extern "C" void GTMenuBuildCarPartsCache(Parts *parts, int name)
{
    CarRecord car;
    int row, i, slot;

    /* Populate the 18-category part cache indexed by upgrade grade. */
    initialize_car_record_from_id(name, (unsigned int)&car);

    row = car.fields[7];
    Part76 *p0 = (Part76 *)table_lookup_row(18, row);
    slot = p0->slot;
    parts->part18[slot] = *p0;
    parts->index18[slot] = row;
    for (i = 0; i < 3; i++) {
        row = find_car_part_row_by_kind(35 + i, name, 0);
        if (row >= 0) {
            p0 = (Part76 *)table_lookup_row(18, row);
            parts->part18[i + 1] = *p0;
            parts->index18[i + 1] = row;
        }
    }

    row = car.fields[0];
    Part12 *p1 = (Part12 *)table_lookup_row(0, row);
    slot = p1->slot;
    parts->part0[slot] = *p1;
    parts->index0[slot] = row;
    for (i = 0; i < 1; i++) {
        row = find_car_part_row_by_kind(1 + i, name, 0);
        if (row >= 0) {
            p1 = (Part12 *)table_lookup_row(0, row);
            parts->part0[i + 1] = *p1;
            parts->index0[i + 1] = row;
        }
    }

    row = car.fields[1];
    Part16 *p2 = (Part16 *)table_lookup_row(1, row);
    slot = p2->slot;
    parts->part1[slot] = *p2;
    parts->index1[slot] = row;
    for (i = 0; i < 1; i++) {
        row = find_car_part_row_by_kind(2 + i, name, 0);
        if (row >= 0) {
            p2 = (Part16 *)table_lookup_row(1, row);
            parts->part1[i + 1] = *p2;
            parts->index1[i + 1] = row;
        }
    }

    row = car.fields[9];
        Part22 *base22 = (Part22 *)table_lookup_row(22, row);
        parts->part22[0] = *base22;
        parts->index22[0] = row;
        parts->part22[8] = *base22;
        parts->index22[8] = row;
        parts->part22[9] = *base22;
        parts->index22[9] = row;
        Part24 *detail24_22 = (Part24 *)table_lookup_row(24, base22->row24);
        parts->data24_22[0] = *detail24_22;
        parts->data24_22[8] = *detail24_22;
        parts->data24_22[9] = *detail24_22;
        Part25 *detail25_22 = (Part25 *)table_lookup_row(25, base22->row25);
        parts->data25_22[0] = *detail25_22;
        Part26 *detail26_22 = (Part26 *)table_lookup_row(26, base22->row26);
        parts->data26_22[0] = *detail26_22;
        parts->data26_22[8] = *detail26_22;
        parts->data26_22[9] = *detail26_22;
    for (i = 0; i < 7; i++) {
        row = find_car_part_row_by_kind(39 + i, name, 0);
        if (row >= 0) {
            base22 = (Part22 *)table_lookup_row(22, row);
            parts->part22[i + 1] = *base22;
            parts->index22[i + 1] = row;
            detail24_22 = (Part24 *)table_lookup_row(24, base22->row24);
            parts->data24_22[i + 1] = *detail24_22;
            detail25_22 = (Part25 *)table_lookup_row(25, base22->row25);
            parts->data25_22[i + 1] = *detail25_22;
            detail26_22 = (Part26 *)table_lookup_row(26, base22->row26);
            parts->data26_22[i + 1] = *detail26_22;
        }
    }

    row = car.fields[10];
        Part23 *base23 = (Part23 *)table_lookup_row(23, row);
        parts->part23[0] = *base23;
        parts->index23[0] = row;
        parts->part23[8] = *base23;
        parts->index23[8] = row;
        parts->part23[9] = *base23;
        parts->index23[9] = row;
        Part24 *detail24_23 = (Part24 *)table_lookup_row(24, base23->row24);
        parts->data24_23[0] = *detail24_23;
        parts->data24_23[8] = *detail24_23;
        parts->data24_23[9] = *detail24_23;
        Part25 *detail25_23 = (Part25 *)table_lookup_row(25, base23->row25);
        parts->data25_23[0] = *detail25_23;
        parts->data25_23[8] = *detail25_23;
        parts->data25_23[9] = *detail25_23;
    for (i = 0; i < 7; i++) {
        row = find_car_part_row_by_kind(39 + i, name, 0);
        if (row >= 0) {
            base23 = (Part23 *)table_lookup_row(23, row);
            parts->part23[i + 1] = *base23;
            parts->index23[i + 1] = row;
            detail24_23 = (Part24 *)table_lookup_row(24, base23->row24);
            parts->data24_23[i + 1] = *detail24_23;
            detail25_23 = (Part25 *)table_lookup_row(25, base23->row25);
            parts->data25_23[i + 1] = *detail25_23;
        }
    }

    row = car.fields[6];
    Part36 *p5 = (Part36 *)table_lookup_row(17, row);
    slot = p5->slot;
    parts->part17[slot] = *p5;
    parts->index17[slot] = row;
    for (i = 0; i < 3; i++) {
        row = find_car_part_row_by_kind(13 + i, name, 0);
        if (row >= 0) {
            p5 = (Part36 *)table_lookup_row(17, row);
            parts->part17[i + 1] = *p5;
            parts->index17[i + 1] = row;
        }
    }

    row = car.fields[20];
    Part16 *p6 = (Part16 *)table_lookup_row(15, row);
    slot = p6->slot;
    parts->part15[slot] = *p6;
    parts->index15[slot] = row;
    for (i = 0; i < 3; i++) {
        row = find_car_part_row_by_kind(3 + i, name, 0);
        if (row >= 0) {
            p6 = (Part16 *)table_lookup_row(15, row);
            parts->part15[i + 1] = *p6;
            parts->index15[i + 1] = row;
        }
    }

    row = car.fields[19];
    Part12 *p7 = (Part12 *)table_lookup_row(14, row);
    slot = p7->slot;
    parts->part14[slot] = *p7;
    parts->index14[slot] = row;
    for (i = 0; i < 3; i++) {
        row = find_car_part_row_by_kind(10 + i, name, 0);
        if (row >= 0) {
            p7 = (Part12 *)table_lookup_row(14, row);
            parts->part14[i + 1] = *p7;
            parts->index14[i + 1] = row;
        }
    }

    row = car.fields[21];
    Part12 *p8 = (Part12 *)table_lookup_row(16, row);
    slot = p8->slot;
    parts->part16[slot] = *p8;
    parts->index16[slot] = row;
    for (i = 0; i < 1; i++) {
        row = find_car_part_row_by_kind(33 + i, name, 0);
        if (row >= 0) {
            p8 = (Part12 *)table_lookup_row(16, row);
            parts->part16[i + 1] = *p8;
            parts->index16[i + 1] = row;
        }
    }

    row = car.fields[16];
    Part12 *p9 = (Part12 *)table_lookup_row(10, row);
    slot = p9->slot;
    parts->part10[slot] = *p9;
    parts->index10[slot] = row;
    for (i = 0; i < 1; i++) {
        row = find_car_part_row_by_kind(6 + i, name, 0);
        if (row >= 0) {
            p9 = (Part12 *)table_lookup_row(10, row);
            parts->part10[i + 1] = *p9;
            parts->index10[i + 1] = row;
        }
    }

    row = car.fields[13];
    Part12 *p10 = (Part12 *)table_lookup_row(7, row);
    slot = p10->slot;
    parts->part7[slot] = *p10;
    parts->index7[slot] = row;
    for (i = 0; i < 1; i++) {
        row = find_car_part_row_by_kind(32 + i, name, 0);
        if (row >= 0) {
            p10 = (Part12 *)table_lookup_row(7, row);
            parts->part7[i + 1] = *p10;
            parts->index7[i + 1] = row;
        }
    }

    row = car.fields[14];
    Part12 *p11 = (Part12 *)table_lookup_row(8, row);
    slot = p11->slot;
    parts->part8[slot] = *p11;
    parts->index8[slot] = row;
    for (i = 0; i < 1; i++) {
        row = find_car_part_row_by_kind(9 + i, name, 0);
        if (row >= 0) {
            p11 = (Part12 *)table_lookup_row(8, row);
            parts->part8[i + 1] = *p11;
            parts->index8[i + 1] = row;
        }
    }

    row = car.fields[17];
    Part12 *p12 = (Part12 *)table_lookup_row(11, row);
    slot = p12->slot;
    parts->part11[slot] = *p12;
    parts->index11[slot] = row;
    for (i = 0; i < 3; i++) {
        row = find_car_part_row_by_kind(29 + i, name, 0);
        if (row >= 0) {
            p12 = (Part12 *)table_lookup_row(11, row);
            parts->part11[i + 1] = *p12;
            parts->index11[i + 1] = row;
        }
    }

    row = car.fields[15];
    Part12 *p13 = (Part12 *)table_lookup_row(9, row);
    slot = p13->slot;
    parts->part9[slot] = *p13;
    parts->index9[slot] = row;
    for (i = 0; i < 1; i++) {
        row = find_car_part_row_by_kind(7 + i, name, 0);
        if (row >= 0) {
            p13 = (Part12 *)table_lookup_row(9, row);
            parts->part9[i + 1] = *p13;
            parts->index9[i + 1] = row;
        }
    }

    row = car.fields[18];
    Part20 *p14 = (Part20 *)table_lookup_row(12, row);
    slot = p14->slot;
    parts->part12[slot] = *p14;
    parts->index12[slot] = row;
    for (i = 0; i < 4; i++) {
        row = find_car_part_row_by_kind(46 + i, name, 0);
        if (row >= 0) {
            p14 = (Part20 *)table_lookup_row(12, row);
            parts->part12[i + 1] = *p14;
            parts->index12[i + 1] = row;
        }
    }

    row = car.fields[23];
    Part12 *p15 = (Part12 *)table_lookup_row(19, row);
    slot = p15->slot;
    parts->part19[slot] = *p15;
    parts->index19[slot] = row;
    for (i = 0; i < 2; i++) {
        row = find_car_part_row_by_kind(16 + i, name, 0);
        if (row >= 0) {
            p15 = (Part12 *)table_lookup_row(19, row);
            parts->part19[i + 1] = *p15;
            parts->index19[i + 1] = row;
        }
    }

    row = car.fields[22];
    Part12 *p16 = (Part12 *)table_lookup_row(20, row);
    slot = p16->slot;
    parts->part20[slot] = *p16;
    parts->index20[slot] = row;
    for (i = 0; i < 3; i++) {
        row = find_car_part_row_by_kind(26 + i, name, 0);
        if (row >= 0) {
            p16 = (Part12 *)table_lookup_row(20, row);
            parts->part20[i + 1] = *p16;
            parts->index20[i + 1] = row;
        }
    }

    row = car.fields[11];
    Part4 *p17 = (Part4 *)table_lookup_row(4, row);
    slot = p17->slot;
    parts->part4[slot] = *p17;
    parts->index4[slot] = row;
    for (i = 0; i < 3; i++) {
        row = find_car_part_row_by_kind(18 + i, name, 0);
        if (row >= 0) {
            p17 = (Part4 *)table_lookup_row(4, row);
            parts->part4[i + 1] = *p17;
            parts->index4[i + 1] = row;
        }
    }

    row = car.fields[12];
    Part5 *p18 = (Part5 *)table_lookup_row(5, row);
    slot = p18->slot;
    parts->part5[slot] = *p18;
    parts->index5[slot] = row;
    for (i = 1; i < 5; i++) {
        unsigned int value;
        row = find_car_table5_row_by_variant(name, (unsigned char)i, (unsigned int)&value);
        if (row >= 0) {
            p18 = (Part5 *)table_lookup_row(5, row);
            parts->part5[i] = *p18;
            parts->index5[i] = row;
        }
    }

    row = car.fields[24];
    Part16 *p19 = (Part16 *)table_lookup_row(27, row);
    slot = p19->slot;
    parts->part27[slot] = *p19;
    parts->index27[slot] = row;
    for (i = 0; i < 1; i++) {
        row = find_car_part_row_by_kind(i, name, 0);
        if (row >= 0) {
            p19 = (Part16 *)table_lookup_row(27, row);
            parts->part27[i + 1] = *p19;
            parts->index27[i + 1] = row;
        }
    }

    row = car.fields[25];
    Part16 *p20 = (Part16 *)table_lookup_row(28, row);
    slot = p20->slot;
    parts->part28[slot] = *p20;
    parts->index28[slot] = row;
    for (i = 0; i < 1; i++) {
        row = find_car_part_row_by_kind(38 + i, name, 0);
        if (row >= 0) {
            p20 = (Part16 *)table_lookup_row(28, row);
            parts->part28[i + 1] = *p20;
            parts->index28[i + 1] = row;
        }
    }

    row = car.fields[8];
    Part32 *p21 = (Part32 *)table_lookup_row(21, row);
    slot = p21->slot;
    parts->part21[slot] = *p21;
    parts->index21[slot] = row;
    for (i = 0; i < 5; i++) {
        row = find_car_part_row_by_kind(21 + i, name, 0);
        if (row >= 0) {
            p21 = (Part32 *)table_lookup_row(21, row);
            parts->part21[i + 1] = *p21;
            parts->index21[i + 1] = row;
        }
    }

    row = car.fields[2];
    parts->part2 = *(Part24Bytes *)table_lookup_row(2, row);
    parts->index2 = row;

    row = car.fields[3];
    parts->part3 = *(Part20 *)table_lookup_row(3, row);
    parts->index3 = row;

    row = car.fields[4];
    parts->part6 = *(Part76 *)table_lookup_row(6, row);
    parts->index6 = row;

    row = car.fields[5];
    parts->part13 = *(Part16 *)table_lookup_row(13, row);
    parts->index13 = row;
}

struct CarPartState {
    CarRecord rec;
    unsigned char pad[5932];
    unsigned short values[27];
};

static inline unsigned char lookup_part_slot(int table, unsigned short row, int offset)
{
    return ((unsigned char *)table_lookup_row(table, row))[offset];
}

extern "C" void GTMenuLoadInstalledPartSlots(CarPartState *car, const CarRecord *record)
{
    car->rec = *record;
    car->values[0] = lookup_part_slot(18, record->fields[7], 8);
    car->values[1] = lookup_part_slot(0, record->fields[0], 8);
    car->values[2] = lookup_part_slot(1, record->fields[1], 8);
    car->values[3] = lookup_part_slot(22, record->fields[9], 8);
    car->values[4] = lookup_part_slot(23, record->fields[10], 4);
    car->values[6] = lookup_part_slot(17, record->fields[6], 8);
    car->values[7] = lookup_part_slot(15, record->fields[20], 8);
    car->values[8] = lookup_part_slot(14, record->fields[19], 8);
    car->values[9] = lookup_part_slot(16, record->fields[21], 8);
    car->values[10] = lookup_part_slot(10, record->fields[16], 8);
    car->values[11] = lookup_part_slot(7, record->fields[13], 8);
    car->values[12] = lookup_part_slot(8, record->fields[14], 8);
    car->values[13] = lookup_part_slot(11, record->fields[17], 8);
    car->values[14] = lookup_part_slot(9, record->fields[15], 8);
    car->values[15] = lookup_part_slot(12, record->fields[18], 8);
    car->values[16] = lookup_part_slot(19, record->fields[23], 8);
    car->values[17] = lookup_part_slot(20, record->fields[22], 8);
    car->values[18] = lookup_part_slot(4, record->fields[11], 11);
    car->values[19] = lookup_part_slot(5, record->fields[12], 14);
    car->values[20] = lookup_part_slot(27, record->fields[24], 8);
    car->values[21] = lookup_part_slot(28, record->fields[25], 8);
    car->values[22] = lookup_part_slot(21, record->fields[8], 8);
    car->values[23] = lookup_part_slot(2, record->fields[2], 8);
    car->values[24] = 0;
    car->values[25] = 0;
    car->values[26] = lookup_part_slot(13, record->fields[5], 4);
}

extern "C" int GTMenuEventRequiresPart45(char *);
extern "C" void GTMenu_UpdatePart45Installation(int, int, int);
extern "C" void gtmenu_build_car_name_list(void *, void *, int);
extern "C" void GTMenuBuildGEventSessionConfig(char *name, int mode)
{
    void *tables = (void *)g_license_test_table_directory;
    unsigned char *base = &g_race_block_base;
    RaceSetup *setup = (RaceSetup *)(0xbf7c + base);
    RaceDef *def = packed_directory_find_row_by_name(tables, name);
    unsigned char *garage = base + 15476;
    int index = *(short *)(garage + 16408);
    CarPrepEntrySource *car = (CarPrepEntrySource *)(garage + (index * 164 + 4));
    void *src, *parts, *list;
    int slot;
    unsigned int enabled = 1;
    memset(setup, 0, sizeof(*setup));
    setup->tag = *(RaceTag *)(base + 1);
    setup->kind[0] = 2;
    setup->kind[1] = 1;
    setup->kind[2] = mode;
    setup->b13 = enabled;
    setup->b14 = 0;
    copy_string_to_second_16byte_field(setup, packed_directory_get_name_entry(tables, def->name_id));
    set_session_course_by_name(setup, packed_directory_get_name_entry(tables, def->desc_id));
    strcpy(setup->title, packed_directory_get_name_entry(tables, def->title_id));
    setup->kind[3] = 5;
    setup->b12 = 0;
    setup->b15 = enabled;
    setup->count = enabled;
    setup->field_57c = -1;
    setup->field_582 = -1;
    setup->field_584 = -1;
    setup->field_586 = 0;
    setup->field_580 = 0;
    setup->flags |= enabled;
    setup->flags &= ~6;
    slot = 0;
    g_race_options = def->opts;
    GTMenu_UpdatePart45Installation(index, slot, GTMenuEventRequiresPart45(name));
    GTMenuPrepareGarageCarEntry((CarPrepEntryList *)setup, 0, -1, 3, 0, car, slot, index);
    unsigned char *listBase = &g_race_block_base;
    list = (void *)((unsigned long)(listBase + 0xc6c0) & ~3);
    switch (mode) {
    case 7: src = (void *)(listBase + 14984); break;
    case 8: src = (void *)(listBase + 15148); break;
    case 9: src = (void *)(listBase + 15312); break;
    }
    gtmenu_build_car_name_list(list, src, car->car_id);
    unsigned char *partsBase = &g_race_block_base;
    parts = (void *)((unsigned long)(partsBase + 0x10bd8) & ~3);
    GTMenuResetCarPartsCache(parts);
    GTMenuBuildCarPartsCache((Parts *)parts, car->garage_id);
    GTMenuLoadInstalledPartSlots((CarPartState *)parts, &car->rec);
}

extern "C" void *table_lookup_row(int kind, int id);
extern "C" unsigned int next_seeded_random(int);
extern "C" int get_car_variant_values_and_codes(int, unsigned short **, unsigned char **);

typedef struct {
    unsigned int count;
    short models[1];
} ShortModelList;

extern "C" void GTMenuBuildRandomCarEntry(CarPrepEntry *entry, int type, int seed, ShortModelList *list)
{
    unsigned int count = list->count;
    unsigned int n;
    unsigned short *colors;
    unsigned char *ids;
    int car_id;
    int model;
    int id;
    int ok;
    struct PackedTableDirectory *group;
    struct StrideTable *table;
    CarRecord *rec;

    memset(entry, 0, sizeof(*entry));
retry:
    model = list->models[next_seeded_random(seed) % count % count];
    build_packed_car_record_with_overrides(resolve_packed_event_row(model + 1), &entry->rec);
    group = (struct PackedTableDirectory *)g_gtmenu_event_directory;
    if (table_directory_mode == 2)
        table = &override_table_directory->tables[1];
    else
        table = &group->tables[1];
    car_id = *(int *)stride_table_get_row(table, model);
    ok = is_car_available_in_current_region(car_id) == 1;
    if (!ok)
        goto retry;
    id = entry->rec.fields[12];
    if (id > 0)
        car_id = ((int *)table_lookup_row(5, id))[2];
    n = get_car_variant_values_and_codes(car_id, &colors, &ids);
    {
        char c = ids[next_seeded_random(seed) % n];
        entry->car_id = car_id;
        entry->active = 1;
        entry->type = type;
        entry->group = 1;
        entry->flags = 0;
        entry->value = c;
    }
    strcpy(entry->name, get_car_variant_trailing_data(car_id));
    rec = &entry->rec;
    ((unsigned char *)rec)[122] |= 0x40;
}

extern char g_gtmenu_text_table[];
extern "C" RaceDef *GTMenuLookupEvent(char *);
extern "C" RaceSetup *GTMenuCreateRaceSetupFromEvent(int, int, RaceDef *, void *, CarPick *, void *, CarPick *);
extern "C" char *GTMenuPickRandomEventFallbackName(int *);
extern "C" int GTMenuFindEventIndexByName(char *);
extern "C" int GTMenuGetEventPowerLimit(char *);
extern "C" int GTMenuEventAllowsMissingPart45(char *);
extern "C" int GTMenuGetEventAspirationRequirement(char *);
extern "C" int GTMenuHasGTWEventPrefix(char *);
extern "C" void GTMenuBuildEventSessionConfig(unsigned int arg1, int mode, int flags, unsigned int arg4)
{
    void *tables = (void *)g_license_test_table_directory;
    int special = GTMenuEventRequiresPart45((char *)arg1);
    unsigned char *garage = &g_race_block_base + 15476;
    int index = *(short *)(garage + 16408);
    int seed = disp_wait_vsync(0);
    RaceDef *def = GTMenuLookupEvent((char *)arg1);
    RaceSetup *setup = GTMenuCreateRaceSetupFromEvent(0, 1, def, 0, 0, 0, 0);
    int *state = &seed;
    if (!crt_strcmp(packed_directory_get_name_entry(tables, def->desc_id), "none"))
        set_session_course_by_name(setup, GTMenuPickRandomEventFallbackName(state));
    if (arg4 && (flags & 1)) {
        setup->count = 6;
        for (int i = 0; i < 6; i++) {
            CarPrepEntry *entry = &setup->entries[i];
            GTMenuBuildRandomCarEntry(entry, 5 - i, (int)&seed, (ShortModelList *)arg4);
        }
        g_race_options = def->opts;
        for (int j = 0; j < setup->count; j++) {
            CarPrepEntry *entry = &setup->entries[j];
            buildCarSettingsFromRecord(&entry->rec, entry_data(&g_game_state, j));
        }
    }
    if (special) {
        setup->count = 1;
#if !GT2_COMPRESSED_LICENSE_FILES
        volume_read_file(GTMenuLookupValueByName((char *)arg1), g_gtmenu_text_table);
#else
        volume_read_file_alt(GTMenuLookupValueByName((char *)arg1), (signed char *)g_gtmenu_text_table);
#endif
        copy_replay_data_to_second_slot(g_gtmenu_text_table);
        g_race_options = def->opts;
        for (int k = 0; k < setup->count; k++) {
            CarPrepEntry *entry = &setup->entries[k];
            buildCarSettingsFromRecord(&entry->rec, entry_data(&g_game_state, k));
        }
    }

#if !GT2_GARAGE_ONLY_TIRE_UPDATE
    GTMenu_UpdatePart45Installation(index, 0, special);
#endif
    if (!mode) {
#if GT2_GARAGE_ONLY_TIRE_UPDATE
        GTMenu_UpdatePart45Installation(index, 0, special);
#endif
        CarPrepEntrySource *car = (CarPrepEntrySource *)(garage + (index * 164 + 4));
        GTMenuPrepareGarageCarEntry((CarPrepEntryList *)setup, 0, -1, 3, 0, car, 0, index);
    }
    setup->kind[1] = 1;
    setup->kind[2] = 1;
    if (special)
        setup->kind[2] = 10;
    if (mode)
        setup->kind[2] = 12;
    setup->field_57c = GTMenuFindEventIndexByName((char *)arg1);
    setup->field_586 = GTMenuGetEventPowerLimit((char *)arg1);
    int enabled = GTMenuEventAllowsMissingPart45((char *)arg1);
    setup->flags = (setup->flags & ~1) | (enabled != 0);
    setup->flags = (setup->flags & ~6) | ((GTMenuGetEventAspirationRequirement((char *)arg1) & 3) << 1);
    setup->field_580 = GTMenuHasGTWEventPrefix((char *)arg1);
    if (arg4 && (flags & 1))
        setup->field_586 = (*(unsigned short *)(garage + index * 164 + 156) & 0x3fff) + 5;
    unsigned char *base = &g_race_block_base;
    void *parts = (void *)((unsigned long)(base + 0x10bd8) & ~3);
    if (special)
        parts = (void *)((unsigned long)(base + 0xc6c0) & ~3);
    GTMenuResetCarPartsCache(parts);
    if (!mode) {
        CarPrepEntrySource *car = (CarPrepEntrySource *)(garage + (index * 164 + 4));
        GTMenuBuildCarPartsCache((Parts *)parts, car->garage_id);
        GTMenuLoadInstalledPartSlots((CarPartState *)parts, &car->rec);
    }
}

extern char g_gtmenu_car_availability_table[], g_gtmenu_text_table[], g_gtmenu_car_data_buffer[], g_gtmenu_shared_arena[], g_gtmenu_selected_event_name[];
extern unsigned int g_gtmenu_car_list_cycle_counter;
extern short g_gtmenu_free_race_battle_params[][2];
extern "C" void GTMenuLoadRaceBlockRecord();
extern "C" void GTMenuBuildEventNameSearchIndex();
extern "C" void GTMenuLoadCarVariantTextTables(int, void *, int);
extern "C" void gtmenu_load_and_filter_car_lists(int, void *);
extern "C" void GTMenuBuildEventTables();
extern "C" void __6GTMenu(void *);
extern "C" void destroy_6GTMenu(void *, int) __asm__("_._6GTMenu");
extern "C" void __13GTLoadingMenu(void *);
extern "C" void destroy_13GTLoadingMenu(void *, int) __asm__("_._13GTLoadingMenu");
extern "C" int GTMenuHasLEventPrefix(char *);
extern "C" int GTMenuGetGEventIndex(char *);
extern "C" int GTMenuIsFreeRaceOrChampionship(char *);
extern "C" int GTMenuGetFreeRaceIndex(char *);
extern "C" void GTMenuBuildEventList(void *, char *);
extern "C" void GTMenuLoadEventPrizes(void *, char *);
extern "C" void GTMenuPrepareLEventSession(const char *);
extern "C" void GTMenuConfigureBattleMenu(int, int);
extern "C" int GTMenuGetBattleModelList();
extern "C" void __12GTBattleMenu(void *);
extern "C" void destroy_12GTBattleMenu(void *, int) __asm__("_._12GTBattleMenu");
extern "C" void ovl1_title_entry(void);
extern "C" int exec__14ScreenViewLoop(void *);
extern "C" void gpu_set_display_disable(int);
extern "C" void GTMenuRunAndDispatchSession()
{
    char task[2152];
    int result;
    GTMenuLoadRaceBlockRecord();
    GTMenuBuildEventNameSearchIndex();
    initialize_regional_car_table(g_gtmenu_car_availability_table, 0xc800);
    GTMenuLoadCarVariantTextTables(GT2_CAR_VARIANT_BYTE_ENCODED, g_gtmenu_text_table, GT2_GTMENU_TEXT_BYTES);
    gtmenu_load_and_filter_car_lists(g_gtmenu_car_list_cycle_counter / 10 % 60, g_gtmenu_car_data_buffer);
    g_license_test_table_directory = load_car_data_table_directory(g_gtmenu_car_data_buffer, 0xc8000);
    g_gtmenu_event_directory = load_gtmenu_event_directory(g_gtmenu_shared_arena, 0x2c4c0);
    GTMenuBuildEventTables();
    __6GTMenu(task);
    do {
        result = exec__14ScreenViewLoop(task);
        if (result >= 2) continue;
        if (result >= 0) break;
    } while (1);
    destroy_6GTMenu(task, 2);
    __13GTLoadingMenu(task);
    do {
        result = exec__14ScreenViewLoop(task);
        if (result >= 2) continue;
        if (result >= 0) break;
    } while (1);
    gpu_set_display_disable(1);
    destroy_13GTLoadingMenu(task, 2);
    switch (((OverlayTransitionState *)&g_overlay_transition_state)->action) {
    case 4:
        overlay_switch_to_entry(1, ovl1_title_entry, 0);
        break;
    case 3:
        g_gtmenu_event_directory = load_gtmenu_event_directory(g_gtmenu_shared_arena, 0x2c4c0);
        GTMenuBuildEventSessionConfig((unsigned)g_gtmenu_selected_event_name, 1, 0, 0);
        ((OverlayTransitionState *)&g_overlay_transition_state)->mode = 4;
        ((OverlayTransitionState *)&g_overlay_transition_state)->flag = 3;
        overlay_switch_to_entry(0, race_session_overlay_entry, 0);
        break;
    case 2: {
        char *name = g_gtmenu_selected_event_name;
        int mode;
        if (GTMenuHasLEventPrefix(name)) {
            unsigned char *base = &g_race_block_base;
            unsigned *stats = (unsigned *)(base + 184);
            stats[16]++;
            unsigned char *data = base + 0xbccc;
            g_gtmenu_event_directory = load_gtmenu_event_directory(g_gtmenu_shared_arena, 0x2c4c0);
            GTMenuLoadEventPrizes(data, name);
            g_license_test_table_directory = load_mode3_combined_table_directory(g_gtmenu_shared_arena, 0x2c4c0);
            GTMenuPrepareLEventSession(name);
        } else if ((mode = GTMenuGetGEventIndex(name)) >= 0) {
            g_gtmenu_event_directory = load_gtmenu_event_directory(g_gtmenu_shared_arena, 0x2c4c0);
            GTMenuBuildGEventSessionConfig(name, mode);
        } else {
            unsigned char *base = &g_race_block_base;
            unsigned *stats = (unsigned *)(base + 184);
            stats[16]++;
            g_gtmenu_event_directory = load_gtmenu_event_directory(g_gtmenu_shared_arena, 0x2c4c0);
            GTMenuBuildEventList(base + 0xc514, name);
            GTMenuLoadEventPrizes(base + 0xbccc, name);
            if (GTMenuIsFreeRaceOrChampionship(name)) {
                int index = GTMenuGetFreeRaceIndex(name);
                GTMenuConfigureBattleMenu(g_gtmenu_free_race_battle_params[index][0], g_gtmenu_free_race_battle_params[index][1]);
                __12GTBattleMenu(task);
                do {
                    result = exec__14ScreenViewLoop(task);
                    if (result >= 2) continue;
                    if (result >= 0) break;
                } while (1);
                destroy_12GTBattleMenu(task, 2);
                GTMenuBuildEventSessionConfig((unsigned)g_gtmenu_selected_event_name, 0, 1, GTMenuGetBattleModelList());
            } else {
                GTMenuBuildEventSessionConfig((unsigned)name, 0, 0, 0);
            }
        }
        ((OverlayTransitionState *)&g_overlay_transition_state)->mode = 4;
        ((OverlayTransitionState *)&g_overlay_transition_state)->flag = 3;
        overlay_switch_to_entry(0, race_session_overlay_entry, 0);
        break;
    }
    default:
        ((OverlayTransitionState *)&g_overlay_transition_state)->mode = 0;
        ((OverlayTransitionState *)&g_overlay_transition_state)->flag = 0;
        overlay_switch_to_default_entry(1);
    }
    overlay_switch_to_default_entry(1);
}

extern unsigned short g_gtmenu_wheel_prefixes[];
extern "C" unsigned int GTMenuGetWheelFilenameKey(char *s)
{
    unsigned int result = 0;
    int code = s[0] | (s[1] << 8);
    int entry, i, number, type;

    for (i = 0; (entry = g_gtmenu_wheel_prefixes[i]) != 0; i++) {
        if (entry == code)
            break;
    }
    code = i;
    number = (s[2] - '0') * 100;
    number += (s[3] - '0') * 10;
    number += s[4] - '0';
    switch (s[6]) {
    case '4': type = 1; break;
    case '5': type = 2; break;
    case '6': type = 3; break;
    default: type = 0; break;
    }
    result = (result << 4) | code;
    result = (result << 12) | number;
    result = (result << 3) | type;
    return (result << 13) | s[7];
}
