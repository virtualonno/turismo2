#include "gt2_config.h"
#include "gt2_text_layout.h"
#include "menu/menu_event_session.h"
#include "boot/overlay_transition_state.h"
#include "compiler.h"
#include "car/car_parts.h"
#include "race/race_block_base.h"
#include "race/race_game_state.h"

struct GTMenuGarageBlockView {
    struct RaceGarageEntry entries[100];
    unsigned char after_entries[8];
    short current_index;
};

typedef CarSource Parts;

extern "C" void GTMenuResetCarPartsCache(Parts *dst)
{
    memset(dst, -1, 0x17e8);
}

extern "C" void GTMenuBuildCarPartsCache(Parts *parts, int name)
{
    CarRecord car;
    int row, i, slot;

    /* Populate the 18-category part cache indexed by upgrade grade. */
    initialize_car_record_from_id(name, &car);

    row = car.fields[7];
    SuspensionPart *p0 = (SuspensionPart *)table_lookup_row(18, row);
    slot = p0->grade;
    parts->suspension[slot] = *p0;
    parts->suspension_id[slot] = row;
    for (i = 0; i < 3; i++) {
        row = find_car_part_row_by_kind(35 + i, name, 0);
        if (row >= 0) {
            p0 = (SuspensionPart *)table_lookup_row(18, row);
            parts->suspension[i + 1] = *p0;
            parts->suspension_id[i + 1] = row;
        }
    }

    row = car.fields[0];
    BasicTuningPart *p1 = (BasicTuningPart *)table_lookup_row(0, row);
    slot = p1->grade;
    parts->brakes[slot] = *p1;
    parts->brakes_id[slot] = row;
    for (i = 0; i < 1; i++) {
        row = find_car_part_row_by_kind(1 + i, name, 0);
        if (row >= 0) {
            p1 = (BasicTuningPart *)table_lookup_row(0, row);
            parts->brakes[i + 1] = *p1;
            parts->brakes_id[i + 1] = row;
        }
    }

    row = car.fields[1];
    ControllerTuningPart *p2 = (ControllerTuningPart *)table_lookup_row(1, row);
    slot = p2->grade;
    parts->brake_controller[slot] = *p2;
    parts->brake_controller_id[slot] = row;
    for (i = 0; i < 1; i++) {
        row = find_car_part_row_by_kind(2 + i, name, 0);
        if (row >= 0) {
            p2 = (ControllerTuningPart *)table_lookup_row(1, row);
            parts->brake_controller[i + 1] = *p2;
            parts->brake_controller_id[i + 1] = row;
        }
    }

    row = car.fields[9];
        FrontTirePart *base22 = (FrontTirePart *)table_lookup_row(22, row);
        parts->front_tire[0] = *base22;
        parts->front_tire_id[0] = row;
        parts->front_tire[8] = *base22;
        parts->front_tire_id[8] = row;
        parts->front_tire[9] = *base22;
        parts->front_tire_id[9] = row;
        TireParams *detail24_22 = (TireParams *)table_lookup_row(24, base22->params);
        parts->front_tire_params[0] = *detail24_22;
        parts->front_tire_params[8] = *detail24_22;
        parts->front_tire_params[9] = *detail24_22;
        TireCurve *detail25_22 = (TireCurve *)table_lookup_row(25, base22->curve);
        parts->front_tire_curve[0] = *detail25_22;
        TirePairData *detail26_22 = (TirePairData *)table_lookup_row(26, base22->pair);
        parts->tire_pair[0] = *detail26_22;
        parts->tire_pair[8] = *detail26_22;
        parts->tire_pair[9] = *detail26_22;
    for (i = 0; i < 7; i++) {
        row = find_car_part_row_by_kind(39 + i, name, 0);
        if (row >= 0) {
            base22 = (FrontTirePart *)table_lookup_row(22, row);
            parts->front_tire[i + 1] = *base22;
            parts->front_tire_id[i + 1] = row;
            detail24_22 = (TireParams *)table_lookup_row(24, base22->params);
            parts->front_tire_params[i + 1] = *detail24_22;
            detail25_22 = (TireCurve *)table_lookup_row(25, base22->curve);
            parts->front_tire_curve[i + 1] = *detail25_22;
            detail26_22 = (TirePairData *)table_lookup_row(26, base22->pair);
            parts->tire_pair[i + 1] = *detail26_22;
        }
    }

    row = car.fields[10];
        RearTirePart *base23 = (RearTirePart *)table_lookup_row(23, row);
        parts->rear_tire[0] = *base23;
        parts->rear_tire_id[0] = row;
        parts->rear_tire[8] = *base23;
        parts->rear_tire_id[8] = row;
        parts->rear_tire[9] = *base23;
        parts->rear_tire_id[9] = row;
        TireParams *detail24_23 = (TireParams *)table_lookup_row(24, base23->params);
        parts->rear_tire_params[0] = *detail24_23;
        parts->rear_tire_params[8] = *detail24_23;
        parts->rear_tire_params[9] = *detail24_23;
        TireCurve *detail25_23 = (TireCurve *)table_lookup_row(25, base23->curve);
        parts->rear_tire_curve[0] = *detail25_23;
        parts->rear_tire_curve[8] = *detail25_23;
        parts->rear_tire_curve[9] = *detail25_23;
    for (i = 0; i < 7; i++) {
        row = find_car_part_row_by_kind(39 + i, name, 0);
        if (row >= 0) {
            base23 = (RearTirePart *)table_lookup_row(23, row);
            parts->rear_tire[i + 1] = *base23;
            parts->rear_tire_id[i + 1] = row;
            detail24_23 = (TireParams *)table_lookup_row(24, base23->params);
            parts->rear_tire_params[i + 1] = *detail24_23;
            detail25_23 = (TireCurve *)table_lookup_row(25, base23->curve);
            parts->rear_tire_curve[i + 1] = *detail25_23;
        }
    }

    row = car.fields[6];
    TransmissionPart *p5 = (TransmissionPart *)table_lookup_row(17, row);
    slot = p5->grade;
    parts->transmission[slot] = *p5;
    parts->transmission_id[slot] = row;
    for (i = 0; i < 3; i++) {
        row = find_car_part_row_by_kind(13 + i, name, 0);
        if (row >= 0) {
            p5 = (TransmissionPart *)table_lookup_row(17, row);
            parts->transmission[i + 1] = *p5;
            parts->transmission_id[i + 1] = row;
        }
    }

    row = car.fields[20];
    ControllerTuningPart *p6 = (ControllerTuningPart *)table_lookup_row(15, row);
    slot = p6->grade;
    parts->clutch[slot] = *p6;
    parts->clutch_id[slot] = row;
    for (i = 0; i < 3; i++) {
        row = find_car_part_row_by_kind(3 + i, name, 0);
        if (row >= 0) {
            p6 = (ControllerTuningPart *)table_lookup_row(15, row);
            parts->clutch[i + 1] = *p6;
            parts->clutch_id[i + 1] = row;
        }
    }

    row = car.fields[19];
    BasicTuningPart *p7 = (BasicTuningPart *)table_lookup_row(14, row);
    slot = p7->grade;
    parts->flywheel[slot] = *p7;
    parts->flywheel_id[slot] = row;
    for (i = 0; i < 3; i++) {
        row = find_car_part_row_by_kind(10 + i, name, 0);
        if (row >= 0) {
            p7 = (BasicTuningPart *)table_lookup_row(14, row);
            parts->flywheel[i + 1] = *p7;
            parts->flywheel_id[i + 1] = row;
        }
    }

    row = car.fields[21];
    BasicTuningPart *p8 = (BasicTuningPart *)table_lookup_row(16, row);
    slot = p8->grade;
    parts->driveshaft[slot] = *p8;
    parts->driveshaft_id[slot] = row;
    for (i = 0; i < 1; i++) {
        row = find_car_part_row_by_kind(33 + i, name, 0);
        if (row >= 0) {
            p8 = (BasicTuningPart *)table_lookup_row(16, row);
            parts->driveshaft[i + 1] = *p8;
            parts->driveshaft_id[i + 1] = row;
        }
    }

    row = car.fields[16];
    BasicTuningPart *p9 = (BasicTuningPart *)table_lookup_row(10, row);
    slot = p9->grade;
    parts->computer[slot] = *p9;
    parts->computer_id[slot] = row;
    for (i = 0; i < 1; i++) {
        row = find_car_part_row_by_kind(6 + i, name, 0);
        if (row >= 0) {
            p9 = (BasicTuningPart *)table_lookup_row(10, row);
            parts->computer[i + 1] = *p9;
            parts->computer_id[i + 1] = row;
        }
    }

    row = car.fields[13];
    BasicTuningPart *p10 = (BasicTuningPart *)table_lookup_row(7, row);
    slot = p10->grade;
    parts->port_polish[slot] = *p10;
    parts->port_polish_id[slot] = row;
    for (i = 0; i < 1; i++) {
        row = find_car_part_row_by_kind(32 + i, name, 0);
        if (row >= 0) {
            p10 = (BasicTuningPart *)table_lookup_row(7, row);
            parts->port_polish[i + 1] = *p10;
            parts->port_polish_id[i + 1] = row;
        }
    }

    row = car.fields[14];
    BasicTuningPart *p11 = (BasicTuningPart *)table_lookup_row(8, row);
    slot = p11->grade;
    parts->engine_balance[slot] = *p11;
    parts->engine_balance_id[slot] = row;
    for (i = 0; i < 1; i++) {
        row = find_car_part_row_by_kind(9 + i, name, 0);
        if (row >= 0) {
            p11 = (BasicTuningPart *)table_lookup_row(8, row);
            parts->engine_balance[i + 1] = *p11;
            parts->engine_balance_id[i + 1] = row;
        }
    }

    row = car.fields[17];
    BasicTuningPart *p12 = (BasicTuningPart *)table_lookup_row(11, row);
    slot = p12->grade;
    parts->na_tuning[slot] = *p12;
    parts->na_tuning_id[slot] = row;
    for (i = 0; i < 3; i++) {
        row = find_car_part_row_by_kind(29 + i, name, 0);
        if (row >= 0) {
            p12 = (BasicTuningPart *)table_lookup_row(11, row);
            parts->na_tuning[i + 1] = *p12;
            parts->na_tuning_id[i + 1] = row;
        }
    }

    row = car.fields[15];
    BasicTuningPart *p13 = (BasicTuningPart *)table_lookup_row(9, row);
    slot = p13->grade;
    parts->displacement[slot] = *p13;
    parts->displacement_id[slot] = row;
    for (i = 0; i < 1; i++) {
        row = find_car_part_row_by_kind(7 + i, name, 0);
        if (row >= 0) {
            p13 = (BasicTuningPart *)table_lookup_row(9, row);
            parts->displacement[i + 1] = *p13;
            parts->displacement_id[i + 1] = row;
        }
    }

    row = car.fields[18];
    TurboPart *p14 = (TurboPart *)table_lookup_row(12, row);
    slot = p14->grade;
    parts->turbo[slot] = *p14;
    parts->turbo_id[slot] = row;
    for (i = 0; i < 4; i++) {
        row = find_car_part_row_by_kind(46 + i, name, 0);
        if (row >= 0) {
            p14 = (TurboPart *)table_lookup_row(12, row);
            parts->turbo[i + 1] = *p14;
            parts->turbo_id[i + 1] = row;
        }
    }

    row = car.fields[23];
    BasicTuningPart *p15 = (BasicTuningPart *)table_lookup_row(19, row);
    slot = p15->grade;
    parts->intercooler[slot] = *p15;
    parts->intercooler_id[slot] = row;
    for (i = 0; i < 2; i++) {
        row = find_car_part_row_by_kind(16 + i, name, 0);
        if (row >= 0) {
            p15 = (BasicTuningPart *)table_lookup_row(19, row);
            parts->intercooler[i + 1] = *p15;
            parts->intercooler_id[i + 1] = row;
        }
    }

    row = car.fields[22];
    BasicTuningPart *p16 = (BasicTuningPart *)table_lookup_row(20, row);
    slot = p16->grade;
    parts->muffler[slot] = *p16;
    parts->muffler_id[slot] = row;
    for (i = 0; i < 3; i++) {
        row = find_car_part_row_by_kind(26 + i, name, 0);
        if (row >= 0) {
            p16 = (BasicTuningPart *)table_lookup_row(20, row);
            parts->muffler[i + 1] = *p16;
            parts->muffler_id[i + 1] = row;
        }
    }

    row = car.fields[11];
    WeightReductionPart *p17 = (WeightReductionPart *)table_lookup_row(4, row);
    slot = p17->grade;
    parts->weight_reduction[slot] = *p17;
    parts->weight_reduction_id[slot] = row;
    for (i = 0; i < 3; i++) {
        row = find_car_part_row_by_kind(18 + i, name, 0);
        if (row >= 0) {
            p17 = (WeightReductionPart *)table_lookup_row(4, row);
            parts->weight_reduction[i + 1] = *p17;
            parts->weight_reduction_id[i + 1] = row;
        }
    }

    row = car.fields[12];
    RacingModPart *p18 = (RacingModPart *)table_lookup_row(5, row);
    slot = p18->grade;
    parts->racing_mod[slot] = *p18;
    parts->racing_mod_id[slot] = row;
    for (i = 1; i < 5; i++) {
        unsigned int value;
        row = find_car_table5_row_by_variant(name, (unsigned char)i, (unsigned int)&value);
        if (row >= 0) {
            p18 = (RacingModPart *)table_lookup_row(5, row);
            parts->racing_mod[i] = *p18;
            parts->racing_mod_id[i] = row;
        }
    }

    row = car.fields[24];
    ControllerTuningPart *p19 = (ControllerTuningPart *)table_lookup_row(27, row);
    slot = p19->grade;
    parts->asc[slot] = *p19;
    parts->asc_id[slot] = row;
    for (i = 0; i < 1; i++) {
        row = find_car_part_row_by_kind(i, name, 0);
        if (row >= 0) {
            p19 = (ControllerTuningPart *)table_lookup_row(27, row);
            parts->asc[i + 1] = *p19;
            parts->asc_id[i + 1] = row;
        }
    }

    row = car.fields[25];
    ControllerTuningPart *p20 = (ControllerTuningPart *)table_lookup_row(28, row);
    slot = p20->grade;
    parts->tcs[slot] = *p20;
    parts->tcs_id[slot] = row;
    for (i = 0; i < 1; i++) {
        row = find_car_part_row_by_kind(38 + i, name, 0);
        if (row >= 0) {
            p20 = (ControllerTuningPart *)table_lookup_row(28, row);
            parts->tcs[i + 1] = *p20;
            parts->tcs_id[i + 1] = row;
        }
    }

    row = car.fields[8];
    LsdPart *p21 = (LsdPart *)table_lookup_row(21, row);
    slot = p21->grade;
    parts->lsd[slot] = *p21;
    parts->lsd_id[slot] = row;
    for (i = 0; i < 5; i++) {
        row = find_car_part_row_by_kind(21 + i, name, 0);
        if (row >= 0) {
            p21 = (LsdPart *)table_lookup_row(21, row);
            parts->lsd[i + 1] = *p21;
            parts->lsd_id[i + 1] = row;
        }
    }

    row = car.fields[2];
    parts->body = *(BodyPart *)table_lookup_row(2, row);
    parts->body_id = row;

    row = car.fields[3];
    parts->dimensions = *(DimensionsPart *)table_lookup_row(3, row);
    parts->dimensions_id = row;

    row = car.fields[4];
    parts->engine = *(EnginePart *)table_lookup_row(6, row);
    parts->engine_id = row;

    row = car.fields[5];
    parts->drivetrain = *(DrivetrainPart *)table_lookup_row(13, row);
    parts->drivetrain_id = row;
}

static inline unsigned char lookup_part_slot(int table, unsigned short row, int offset)
{
    return ((unsigned char *)table_lookup_row(table, row))[offset];
}

extern "C" void GTMenuLoadInstalledPartSlots(Parts *car, const CarRecord *record)
{
    car->rec = *record;
    ((unsigned short *)&car->grades)[0] = lookup_part_slot(18, record->fields[7], 8);
    ((unsigned short *)&car->grades)[1] = lookup_part_slot(0, record->fields[0], 8);
    ((unsigned short *)&car->grades)[2] = lookup_part_slot(1, record->fields[1], 8);
    ((unsigned short *)&car->grades)[3] = lookup_part_slot(22, record->fields[9], 8);
    ((unsigned short *)&car->grades)[4] = lookup_part_slot(23, record->fields[10], 4);
    ((unsigned short *)&car->grades)[6] = lookup_part_slot(17, record->fields[6], 8);
    ((unsigned short *)&car->grades)[7] = lookup_part_slot(15, record->fields[20], 8);
    ((unsigned short *)&car->grades)[8] = lookup_part_slot(14, record->fields[19], 8);
    ((unsigned short *)&car->grades)[9] = lookup_part_slot(16, record->fields[21], 8);
    ((unsigned short *)&car->grades)[10] = lookup_part_slot(10, record->fields[16], 8);
    ((unsigned short *)&car->grades)[11] = lookup_part_slot(7, record->fields[13], 8);
    ((unsigned short *)&car->grades)[12] = lookup_part_slot(8, record->fields[14], 8);
    ((unsigned short *)&car->grades)[13] = lookup_part_slot(11, record->fields[17], 8);
    ((unsigned short *)&car->grades)[14] = lookup_part_slot(9, record->fields[15], 8);
    ((unsigned short *)&car->grades)[15] = lookup_part_slot(12, record->fields[18], 8);
    ((unsigned short *)&car->grades)[16] = lookup_part_slot(19, record->fields[23], 8);
    ((unsigned short *)&car->grades)[17] = lookup_part_slot(20, record->fields[22], 8);
    ((unsigned short *)&car->grades)[18] = lookup_part_slot(4, record->fields[11], 11);
    ((unsigned short *)&car->grades)[19] = lookup_part_slot(5, record->fields[12], 14);
    ((unsigned short *)&car->grades)[20] = lookup_part_slot(27, record->fields[24], 8);
    ((unsigned short *)&car->grades)[21] = lookup_part_slot(28, record->fields[25], 8);
    ((unsigned short *)&car->grades)[22] = lookup_part_slot(21, record->fields[8], 8);
    ((unsigned short *)&car->grades)[23] = lookup_part_slot(2, record->fields[2], 8);
    ((unsigned short *)&car->grades)[24] = 0;
    ((unsigned short *)&car->grades)[25] = 0;
    ((unsigned short *)&car->grades)[26] = lookup_part_slot(13, record->fields[5], 4);
}

extern "C" void GTMenuBuildGEventSessionConfig(char *name, int mode)
{
    struct PackedTableDirectory *tables = (struct PackedTableDirectory *)g_license_test_table_directory;
    unsigned char *base = g_race_block_base;
    RaceSetup *setup = (RaceSetup *)(0xbf7c + base);
    RaceDef *def = (RaceDef *)packed_directory_find_row_by_name((struct PackedTableDirectory *)tables, name);
    unsigned char *garage = base + 15476;
    int index = ((GTMenuGarageBlockView *)garage)->current_index;
    CarPrepEntrySource *car = (CarPrepEntrySource *)(garage + (index * 164 + 4));
    struct CarIdList *src;
    Parts *parts;
    struct CarNameList *list;
    int slot;
    unsigned int enabled = 1;
    memset(setup, 0, sizeof(*setup));
    setup->tag = ((struct RaceBlockBase *)base)->tag;
    setup->kind[0] = 2;
    setup->kind[1] = 1;
    setup->kind[2] = mode;
    setup->b13 = enabled;
    setup->b14 = 0;
    copy_string_to_second_16byte_field(setup, (const char *)packed_directory_get_name_entry(tables, def->name_id));
    set_session_course_by_name((struct SessionCourse *)setup, (const unsigned char *)packed_directory_get_name_entry(tables, def->desc_id));
    strcpy(setup->title, (const char *)packed_directory_get_name_entry(tables, def->title_id));
    setup->kind[3] = 5;
    setup->b12 = 0;
    setup->b15 = enabled;
    setup->count = enabled;
    setup->event_index = -1;
    setup->garage_slot_a = -1;
    setup->garage_slot_b = -1;
    setup->power_limit = 0;
    setup->is_gtw_event = 0;
    setup->flags |= enabled;
    setup->flags &= ~6;
    slot = 0;
    g_race_options = def->opts;
    GTMenu_UpdatePart45Installation(index, slot, GTMenuEventRequiresPart45(GT2_ADDR(name)));
    GTMenuPrepareGarageCarEntry((CarPrepEntryList *)setup, 0, -1, 3, 0, car, slot, index);
    unsigned char *listBase = g_race_block_base;
    list = (struct CarNameList *)((unsigned long)(listBase + 0xc6c0) & ~3);
    switch (mode) {
    case 7: src = (struct CarIdList *)(listBase + 14984); break;
    case 8: src = (struct CarIdList *)(listBase + 15148); break;
    case 9: src = (struct CarIdList *)(listBase + 15312); break;
    }
    gtmenu_build_car_name_list(list, src, car->car_id);
    unsigned char *partsBase = g_race_block_base;
    parts = (Parts *)((unsigned long)(partsBase + 0x10bd8) & ~3);
    GTMenuResetCarPartsCache(parts);
    GTMenuBuildCarPartsCache(parts, car->garage_id);
    GTMenuLoadInstalledPartSlots(parts, &car->rec);
}

typedef struct ShortModelList {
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
    model = list->models[next_seeded_random((unsigned *)(unsigned long)seed) % count % count];
    build_packed_car_record_with_overrides((unsigned char *)(unsigned long)resolve_packed_event_row(model + 1), &entry->rec);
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
        char c = ids[next_seeded_random((unsigned *)(unsigned long)seed) % n];
        entry->car_id = car_id;
        entry->active = 1;
        entry->type = type;
        entry->group = 1;
        entry->flags = 0;
        entry->value = c;
    }
    strcpy(entry->name, (char *)(unsigned long)get_car_variant_trailing_data(car_id));
    rec = &entry->rec;
    rec->derived.status_flags |= 0x40;
}

#if !GT2_COMPRESSED_LICENSE_FILES
#define GTMENU_LOAD_SPECIAL_REPLAY(vol) volume_read_file((vol), g_gtmenu_text_table)
#else
#define GTMENU_LOAD_SPECIAL_REPLAY(vol) volume_inflate_file((vol), (signed char *)g_gtmenu_text_table)
#endif

#if !GT2_GARAGE_ONLY_TIRE_UPDATE
#define GTMENU_UPDATE_PART45_BEFORE_MODE(index, special) GTMenu_UpdatePart45Installation((index), 0, (special))
#define GTMENU_UPDATE_PART45_IN_GARAGE(index, special)
#else
#define GTMENU_UPDATE_PART45_BEFORE_MODE(index, special)
#define GTMENU_UPDATE_PART45_IN_GARAGE(index, special) GTMenu_UpdatePart45Installation((index), 0, (special))
#endif

extern "C" void GTMenuBuildEventSessionConfig(unsigned int event_name_addr, int mode, int flags, unsigned int model_list_addr)
{
    struct PackedTableDirectory *tables = (struct PackedTableDirectory *)g_license_test_table_directory;
    int special = GTMenuEventRequiresPart45(GT2_ADDR(event_name_addr));
    unsigned char *garage = g_race_block_base + 15476;
    int index = ((GTMenuGarageBlockView *)garage)->current_index;
    int seed = disp_wait_vsync(0);
    RaceDef *def = (RaceDef *)GTMenuLookupEvent((char *)event_name_addr);
    RaceSetup *setup = GTMenuCreateRaceSetupFromEvent(0, 1, def, 0, 0, 0, 0);
    int *state = &seed;
    if (!crt_strcmp((const char *)packed_directory_get_name_entry(tables, def->desc_id), "none"))
        set_session_course_by_name((struct SessionCourse *)setup, (const unsigned char *)GTMenuPickRandomEventFallbackName((unsigned *)state));
    if (model_list_addr && (flags & 1)) {
        setup->count = 6;
        for (int i = 0; i < 6; i++) {
            CarPrepEntry *entry = &setup->entries[i];
            GTMenuBuildRandomCarEntry(entry, 5 - i, (int)(unsigned long)&seed, (ShortModelList *)(unsigned long)model_list_addr);
        }
        g_race_options = def->opts;
        for (int j = 0; j < setup->count; j++) {
            CarPrepEntry *entry = &setup->entries[j];
            buildCarSettingsFromRecord(&entry->rec, entry_data(&g_game_state, j));
        }
    }
    if (special) {
        setup->count = 1;
        GTMENU_LOAD_SPECIAL_REPLAY(GTMenuLookupValueByName((char *)event_name_addr));
        copy_replay_data_to_second_slot((unsigned char *)g_gtmenu_text_table);
        g_race_options = def->opts;
        for (int k = 0; k < setup->count; k++) {
            CarPrepEntry *entry = &setup->entries[k];
            buildCarSettingsFromRecord(&entry->rec, entry_data(&g_game_state, k));
        }
    }

    GTMENU_UPDATE_PART45_BEFORE_MODE(index, special);
    if (!mode) {
        GTMENU_UPDATE_PART45_IN_GARAGE(index, special);
        CarPrepEntrySource *car = (CarPrepEntrySource *)(garage + (index * 164 + 4));
        GTMenuPrepareGarageCarEntry((CarPrepEntryList *)setup, 0, -1, 3, 0, car, 0, index);
    }
    setup->kind[1] = 1;
    setup->kind[2] = 1;
    if (special)
        setup->kind[2] = 10;
    if (mode)
        setup->kind[2] = 12;
    setup->event_index = GTMenuFindEventIndexByName((char *)(unsigned long)event_name_addr);
    setup->power_limit = GTMenuGetEventPowerLimit(GT2_ADDR(event_name_addr));
    int enabled = GTMenuEventAllowsMissingPart45(GT2_ADDR(event_name_addr));
    setup->flags = (setup->flags & ~1) | (enabled != 0);
    setup->flags = (setup->flags & ~6) | ((GTMenuGetEventAspirationRequirement(GT2_ADDR(event_name_addr)) & 3) << 1);
    setup->is_gtw_event = GTMenuHasGTWEventPrefix(GT2_ADDR(event_name_addr));
    if (model_list_addr && (flags & 1))
        setup->power_limit = (((struct RaceGarageEntry *)(garage + index * 164))->flags & 0x3fff) + 5;
    unsigned char *base = g_race_block_base;
    Parts *parts = (Parts *)((unsigned long)(base + 0x10bd8) & ~3);
    if (special)
        parts = (Parts *)((unsigned long)(base + 0xc6c0) & ~3);
    GTMenuResetCarPartsCache(parts);
    if (!mode) {
        CarPrepEntrySource *car = (CarPrepEntrySource *)(garage + (index * 164 + 4));
        GTMenuBuildCarPartsCache(parts, car->garage_id);
        GTMenuLoadInstalledPartSlots(parts, &car->rec);
    }
}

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
        overlay_switch_to_entry(1, (int)(unsigned long)ovl1_title_entry, 0);
        break;
    case 3:
        g_gtmenu_event_directory = load_gtmenu_event_directory(g_gtmenu_shared_arena, 0x2c4c0);
        GTMenuBuildEventSessionConfig((unsigned)g_gtmenu_selected_event_name, 1, 0, 0);
        ((OverlayTransitionState *)&g_overlay_transition_state)->mode = 4;
        ((OverlayTransitionState *)&g_overlay_transition_state)->flag = 3;
        overlay_switch_to_entry(0, (int)(unsigned long)race_session_overlay_entry, 0);
        break;
    case 2: {
        char *name = g_gtmenu_selected_event_name;
        int mode;
        if (GTMenuHasLEventPrefix(GT2_ADDR(name))) {
            unsigned char *base = g_race_block_base;
            unsigned *stats = (unsigned *)(base + 184);
            stats[16]++;
            unsigned char *data = base + 0xbccc;
            g_gtmenu_event_directory = load_gtmenu_event_directory(g_gtmenu_shared_arena, 0x2c4c0);
            GTMenuLoadEventPrizes((struct GTMenuEventPrizes *)data, name);
            g_license_test_table_directory = load_mode3_combined_table_directory(g_gtmenu_shared_arena, 0x2c4c0);
            GTMenuPrepareLEventSession(name);
        } else if ((mode = GTMenuGetGEventIndex(name)) >= 0) {
            g_gtmenu_event_directory = load_gtmenu_event_directory(g_gtmenu_shared_arena, 0x2c4c0);
            GTMenuBuildGEventSessionConfig(name, mode);
        } else {
            unsigned char *base = g_race_block_base;
            unsigned *stats = (unsigned *)(base + 184);
            stats[16]++;
            g_gtmenu_event_directory = load_gtmenu_event_directory(g_gtmenu_shared_arena, 0x2c4c0);
            GTMenuBuildEventList((struct RaceSeriesGrid *)(base + 0xc514), name);
            GTMenuLoadEventPrizes((struct GTMenuEventPrizes *)(base + 0xbccc), name);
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
        overlay_switch_to_entry(0, (int)(unsigned long)race_session_overlay_entry, 0);
        break;
    }
    default:
        ((OverlayTransitionState *)&g_overlay_transition_state)->mode = 0;
        ((OverlayTransitionState *)&g_overlay_transition_state)->flag = 0;
        overlay_switch_to_default_entry(1);
    }
    overlay_switch_to_default_entry(1);
}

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
