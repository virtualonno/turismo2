#include "gtmenu/gtmenu_car_part_loader.h"
#include "car/car_part_loader.h"

/*
 * GT Mode garage inventory, tuning-part purchase/fitment, stock-car checks,
 * wheel shop exclusion list, and car wash/sell/trade handlers.
 */
#include "gtmenu_hooks_internal.h"
#include "gtmenu/gtmenu_garage_parts_and_shop.h"
#include "save/save_records_and_garage.h"

enum {
    GTMENU_PART_TIRE_FRONT = 19,
    GTMENU_PART_TIRE_REAR = 20,
    GTMENU_PART_BRAKE = 34
};

/* Keep the loader definitions after the work reset in preprocessing order. */

static void GTMenuUpdateGarageSetupAndStats(GarageEntry *entry, CarSource *car)
{
    CarPerformanceSummary stats;
    int flag;
    unsigned short bits;

    entry->setup = car->rec;
    compute_car_performance_summary(car, &stats);
    bits = entry->power & 0xc000;
    entry->power = bits | stats.power;
    entry->torque = stats.torque;
    bits = entry->weight_and_drive & 0xe000;
    entry->weight_and_drive = bits | stats.weight;
    entry->weight_and_drive = (entry->weight_and_drive & 0x1fff) | (stats.drive << 13);
    flag = car->grades.racing_mod > 0;
    entry->power = (entry->power & 0x7fff) | (flag << 15);
}

static void GTMenuApplySetting6AndCopySetup(struct GTMenuSetupCopyRecord *src, struct GTMenuSetupCopyRecord *dst)
{
    apply_car_part_selection((CarSource *)src, 6, ((CarSource *)src)->grades.transmission);
    src->flags |= 0xc0;
    *dst = *src;
}

static void GTMenuMapPartToSettingAndGrade(int index, short *out)
{
    int first = 0;
    int group = 0;

    switch (index) {
    case 35:
    case 36:
    case 37:
        first = 35;
        group = 0;
        break;
    case 1:
        first = 1;
        group = 1;
        break;
    case 2:
        first = 2;
        group = 2;
        break;
    case 13:
    case 14:
    case 15:
        first = 13;
        group = 6;
        break;
    case 3:
    case 4:
    case 5:
        first = 3;
        group = 7;
        break;
    case 10:
    case 11:
    case 12:
        first = 10;
        group = 8;
        break;
    case 33:
        first = 33;
        group = 9;
        break;
    case 6:
        first = 6;
        group = 10;
        break;
    case 32:
        first = 32;
        group = 11;
        break;
    case 9:
        first = 9;
        group = 12;
        break;
    case 29:
    case 30:
    case 31:
        first = 29;
        group = 13;
        break;
    case 7:
        first = 7;
        group = 14;
        break;
    case 46:
    case 47:
    case 48:
    case 49:
        first = 46;
        group = 15;
        break;
    case 16:
    case 17:
        first = 16;
        group = 16;
        break;
    case 26:
    case 27:
    case 28:
        first = 26;
        group = 17;
        break;
    case 18:
    case 19:
    case 20:
        first = 18;
        group = 18;
        break;
    case 34:
        first = 34;
        group = 19;
        break;
    case 0:
        first = 0;
        group = 20;
        break;
    case 38:
        first = 38;
        group = 21;
        break;
    case 21:
    case 22:
    case 23:
    case 24:
    case 25:
        first = 21;
        group = 22;
        break;
    }
    out[1] = index - first + 1;
    out[0] = group;
}


void GTMenuGarageCountLoop(void)
{
    int i = 0;
    int count = (short)g_gtmenu_garage.count;
    int more;

    do {
        more = i < count;
        i++;
    } while (more);
}

void GTMenuBuildCurrentCarSettings(void)
{
    unsigned char result[448];
    unsigned char table[448];
    unsigned char refs[200];
    CarRecord parts;
    int i;

    if (g_gtmenu_current_garage_car_index < 0)
        return;

    for (i = sizeof(parts); --i >= 0; )
        ;
    build_selected_car_part_refs(&g_gtmenu_car_parts_workspace, refs);
    buildCarSettingsTable(refs, table);
    parts = g_gtmenu_car_parts_workspace.rec;
    buildCarSettingsFromRecord(&parts, result);
    for (i = sizeof(result); --i >= 0; )
        ;
}

void GTMenuLoadGarageCarIntoRaceBlock(int index)
{
    unsigned char *base = g_race_block_base;
    CarSource *work = (CarSource *)(((unsigned int)base + 0xc6c0) & ~3);
    GarageSlot *garage = (GarageSlot *)(base + 0x3c74);
    GarageEntry *car;

    GTMenuResetCarWork(work);
    car = &garage->entries[index];
    load_car_parts_by_grade(work, car->car_id);
    load_car_record_grades(work, &car->setup);
}

static unsigned char s_gtmenu_two_column_text_layout[184] = {
    0, 0, 35, 0, 0, 0, 0, 0, 1, 0, 1, 0, 0, 0, 22, 0, 2, 0, 2,
    0, 0, 0, 44, 0, 3, 0, 39, 0, 0, 0, 66, 0, 4, 0, 39, 0, 0, 0,
    88, 0, 6, 0, 13, 0, 0, 0, 110, 0, 7, 0, 3, 0, 0, 0, 132, 0, 8,
    0, 10, 0, 0, 0, 154, 0, 9, 0, 33, 0, 0, 0, 176, 0, 10, 0, 6, 0,
    0, 0, 198, 0, 11, 0, 32, 0, 0, 0, 220, 0, 12, 0, 9, 0, 240, 0, 0,
    0, 13, 0, 29, 0, 240, 0, 22, 0, 14, 0, 7, 0, 240, 0, 44, 0, 15, 0,
    46, 0, 240, 0, 66, 0, 16, 0, 16, 0, 240, 0, 88, 0, 17, 0, 26, 0, 240,
    0, 110, 0, 18, 0, 18, 0, 240, 0, 132, 0, 19, 0, 34, 0, 240, 0, 154, 0,
    20, 0, 0, 0, 240, 0, 176, 0, 21, 0, 38, 0, 240, 0, 198, 0, 22, 0, 21,
    0, 240, 0, 220, 0, 255, 255, 0, 0, 0, 0, 0, 0,
};

void GTMenuDrawInstalledPartLabels(unsigned long *context, int x, int y)
{
    unsigned char *base = g_race_hud_second_record_base;
    CarSource *work = (CarSource *)(((unsigned int)base + 280) & ~3);
    struct GTMenuPartLabelLayoutEntry *entry = (struct GTMenuPartLabelLayoutEntry *)s_gtmenu_two_column_text_layout;
    int index, value;

next:
    index = entry->index;
    if (index < 0)
        return;
    value = ((short *)&work->grades)[index];
    if (value > 0) {
        int text = GTMenuGetIndexedDisplayText(entry->first + value - 1);
        gtmenu_draw_wtext_left(context, text, x + entry->x, y + entry->y, 0x606060, 0);
    }
    entry++;
    goto next;
}

static void GTMenuPopulateGarageCarWork(int index, unsigned int row)
{
    unsigned char *base = g_race_block_base;
    CarSource *work = (CarSource *)&g_gtmenu_car_parts_workspace;
    GarageSlot *garage = (GarageSlot *)(row * sizeof(GarageSlot) + 0x3c74 + base);
    GarageEntry *car;

    GTMenuResetCarWork(work);
    car = &garage->entries[index];
    load_car_parts_by_grade(work, car->car_id);
    load_car_record_grades(work, &car->setup);
}

void GTMenuLoadGarageCarByRow(int index, unsigned int row)
{
    GTMenuPopulateGarageCarWork(index, row);
}

unsigned int GTMenu_GetCarSetup(void)
{
    return (unsigned int)&g_gtmenu_car_parts_workspace;
}

unsigned int GTMenuHasSetting16Upgrades(void)
{
    return (int)count_available_setting_16_upgrades(&g_gtmenu_car_parts_workspace) > 0;
}


unsigned int GTMenuCountSetting16Upgrades(void)
{
    return count_available_setting_16_upgrades(&g_gtmenu_car_parts_workspace);
}


unsigned int GTMenu_SelectFirstUpgradeValue(void)
{
    CarSource *base = &g_gtmenu_car_parts_workspace;
    unsigned int ret;

    count_available_setting_16_upgrades(base);
    ret = base->racing_mod[1].model_id;
    g_gtmenu_part34_variant_index = 1;
    return ret;
}


unsigned int GTMenu_SelectNextUpgradeValue(void)
{
    CarSource *base = &g_gtmenu_car_parts_workspace;
    int max = count_available_setting_16_upgrades(base);

    if (++g_gtmenu_part34_variant_index > max) {
        g_gtmenu_part34_variant_index = 1;
    }
    return base->racing_mod[g_gtmenu_part34_variant_index].model_id;
}

unsigned int GTMenu_IsCurrentCarTurbo(void)
{
    unsigned int is_turbo;

    is_turbo = *(unsigned char *)&g_gtmenu_car_aspiration_code == 0;
    return is_turbo;
}


unsigned int GTMenu_IsCurrentCarModified(void)
{
    unsigned int is_modified;

    is_modified = (int)g_gtmenu_car_race_mod_setting > 0;
    return is_modified;
}

unsigned int GTMenu_MeetsStockSettingsRequirement(void)
{
    CarSource *base = &g_gtmenu_car_parts_workspace;
    int ret = base->grades.suspension <= 0;

    if (base->grades.brakes > 0) {
        ret = 0;
    }
    if (base->grades.brake_controller > 0) {
        ret = 0;
    }
    if (base->grades.transmission > 0) {
        ret = 0;
    }
    if (base->grades.clutch > 0) {
        ret = 0;
    }
    if (base->grades.flywheel > 0) {
        ret = 0;
    }
    if (base->grades.driveshaft > 0) {
        ret = 0;
    }
    if (base->grades.computer > 0) {
        ret = 0;
    }
    if (base->grades.port_polish > 0) {
        ret = 0;
    }
    if (base->grades.engine_balance > 0) {
        ret = 0;
    }
    if (base->grades.na_tuning > 0) {
        ret = 0;
    }
    if (base->grades.displacement > 0) {
        ret = 0;
    }
    if (base->grades.turbo > 0) {
        ret = 0;
    }
    if (base->grades.intercooler > 0) {
        ret = 0;
    }
    if (base->grades.muffler > 0) {
        ret = 0;
    }
    if (base->grades.weight_reduction > 0) {
        ret = 0;
    }
    if (base->grades.racing_mod > 0) {
        ret = 0;
    }
    if (base->grades.asc > 0) {
        ret = 0;
    }
    if (base->grades.tcs > 0) {
        ret = 0;
    }
    if (base->grades.lsd > 0) {
        ret = 0;
    }
    return ret;
}

unsigned int GTMenu_HasCarModificationSetting(unsigned int car_id, CarRecord *settings)
{
    unsigned char *base = g_race_block_base;
    CarSource *work = (CarSource *)(((unsigned int)base + 0x10bd8) & ~3);

    GTMenuResetCarWork(work);
    load_car_parts_by_grade(work, car_id);
    load_car_record_grades(work, settings);
    GTMenuApplySetting6AndCopySetup(work, settings);
    return work->grades.racing_mod > 0;
}


struct GTMenuCarCatalogRowView {
    unsigned char pad_00[64];
    unsigned char has_parts;
    unsigned char pad_41[3];
    unsigned int purchase_price;
};

int GTMenu_GetCarPurchasePrice(unsigned int car_id)
{
    unsigned int table_dir;
    unsigned int entry_addr;
    unsigned int price;

    table_dir = get_car_data_table_directory();
    entry_addr = (unsigned int)table_directory_find_entry_by_key((struct TableDirectory *)table_dir, 30, car_id);
    if (entry_addr != 0) {
        price = ((struct GTMenuCarCatalogRowView *)entry_addr)->purchase_price;
        return price;
    }
    return 0;
}

static int s_gtmenu_car_lookup_ids[4] = { 2621479, 2752553, 2883627, -65491 };

unsigned char *GTMenu_BuildInitialCarPartFlags(unsigned int car_id, unsigned char *flags_out)
{
    unsigned int data = get_car_data_table_directory();
    unsigned int entry = (unsigned int)table_directory_find_entry_by_key((struct TableDirectory *)data, 30, car_id);
    int i, id;
    unsigned char *p;

    if (!((struct GTMenuCarCatalogRowView *)entry)->has_parts) {
        return 0;
    }
    i = 6;
    for (p = flags_out + i; i >= 0; i--) {
        *p-- = 0;
    }
    for (i = 0; (id = ((short *)&s_gtmenu_car_lookup_ids[0])[i]) >= 0; i++) {
        if (find_car_part_row_by_kind(id, car_id, 0) >= 0) {
            set_bitmap_bit_and_get_byte(id, (unsigned int)flags_out);
        }
    }
    return flags_out;
}

unsigned int GTMenu_IsCarTable17ValueBelowThree(unsigned int car_id)
{
    CarRecord settings;
    unsigned char *row;

    initialize_car_record_from_id(car_id, &settings);
    row = table_lookup_row(CAR_TABLE_TRANSMISSION, settings.fields[6]);
    return row[9] < 3;
}

int GTMenu_CheckCarPurchase(int unused_car_id, int price, int player)
{
    SaveData *save = (SaveData *)g_race_block_base;
    GarageSlot *garage = &save->garages[player];

    if (garage->credits < price) {
        return -1;
    }
    if (garage->count == 100) {
        return -2;
    }
    return 1;
}

struct MenuList;
struct CarSettings;

int GTMenu_PurchaseCar(unsigned int car_id, int color, int price, int player)
{
    SaveData *save = (SaveData *)g_race_block_base;
    int settings[33];
    unsigned char colors[8];
    GarageSlot *garage;
    int flag_a;
    int flag_b;
    int success;
    unsigned char *color_ptr;

    garage = &save->garages[player];
    initialize_car_record_from_id(car_id, (CarRecord *)settings);
    flag_a = GTMenu_HasCarModificationSetting(car_id, settings);
    if (garage->credits < price) {
        return -1;
    }
    flag_b = GTMenu_IsCarTable17ValueBelowThree(car_id);
    color_ptr = GTMenu_BuildInitialCarPartFlags(car_id, colors);
    success = gtmenu_add_car_entry((struct MenuList *)garage, car_id, color, (struct CarSettings *)settings, price, flag_a, flag_b, color_ptr) == 1;
    if (success) {
        garage->credits -= price;
        return 1;
    }
    return -2;
}

unsigned int GTMenu_GetCarSalePrice(int unused_car_id)
{
    return 0;
}

void GTMenu_SellGarageCar(int index, int player)
{
    SaveData *save = (SaveData *)g_race_block_base;
    GarageSlot *garage;
    GarageEntry *entry;
    int price;

    garage = &save->garages[player];
    entry = &garage->entries[index];
    price = GTMenu_GetCarPurchasePrice(entry->car_id);
    gtmenu_remove_car_entry((struct MenuList *)garage, index);
    adjust_clamped_eight_digit_total((unsigned int)garage, price / 4);
}

int GTMenu_GetCarPartPrice(unsigned int car_id, unsigned int part_id)
{
    unsigned int result;

    if (find_car_part_row_by_kind(part_id, car_id, &result) < 0) {
        result = -1;
    }
    return result;
}



int GTMenu_CheckPartPurchase(int index, int part, int player)
{
    SaveData *save = (SaveData *)g_race_block_base;
    GarageSlot *garage = ({ GarageSlot *slot = &save->garages[player]; slot; });
    GarageEntry *entry = &garage->entries[index];
    int price;
    int owned;

    price = GTMenu_GetCarPartPrice(entry->car_id, part);
    if (find_car_part_row_by_kind(part, entry->car_id, 0) < 0)
        return -8;
    if (garage->credits < price)
        return -1;
    if (GetCarPartOwnershipStatus((unsigned int)entry, part))
        return -3;

    switch (part) {
    case GTMENU_PART_TIRE_FRONT:
        owned = GetCarPartOwnershipStatus((unsigned int)entry, 18) == 1;
        if (!owned)
            return -5;
        break;
    case GTMENU_PART_TIRE_REAR:
        owned = GetCarPartOwnershipStatus((unsigned int)entry, 19) == 1;
        if (!owned)
            return -6;
        break;
    case GTMENU_PART_BRAKE:
        owned = GetCarPartOwnershipStatus((unsigned int)entry, 20) == 1;
        if (!owned)
            return -7;
        break;
    }
    return 1;
}


int GTMenu_PurchaseCarPart(int index, int part, int player)
{
    SaveData *save = (SaveData *)g_race_block_base;
    GarageSlot *garage = &save->garages[player];
    GarageEntry *entry = &garage->entries[index];
    int price = GTMenu_GetCarPartPrice(entry->car_id, part);
    int result = GTMenu_CheckPartPurchase(index, part, player);

    if (result != 1)
        return result;
    set_record_bit_and_add_to_total((unsigned int)entry, part, price);
    garage->credits -= price;
    return 1;
}

int GTMenu_InstallCarPart(int index, int part, int player, unsigned int variant)
{
    SaveData *save = (SaveData *)g_race_block_base;
    GarageSlot *garage = &save->garages[player];
    GarageEntry *entry = &garage->entries[index];
    unsigned int value;
    short pair[2];
    int owned = GetCarPartOwnershipStatus((unsigned int)entry, part) == 1;

    if (!owned)
        return -4;
    if (find_car_part_row_by_kind(part, entry->car_id, 0) < 0)
        return -8;

    switch (part) {
    case 34:
        apply_car_part_selection(&g_gtmenu_car_parts_workspace, 19, g_gtmenu_part34_variant_index);
        value = g_gtmenu_car_parts_workspace.racing_mod[g_gtmenu_part34_variant_index].model_id;
        entry->variant = variant;
        entry->model_id = value;
        GTMenuUpdateGarageSetupAndStats(&garage->entries[index], &g_gtmenu_car_parts_workspace);
        break;
    case 39:
    case 40:
    case 41:
    case 42:
    case 43:
    case 44:
    case 45:
        apply_car_part_selection(&g_gtmenu_car_parts_workspace, 3, part - 38);
        apply_car_part_selection(&g_gtmenu_car_parts_workspace, 4, part - 38);
        GTMenuUpdateGarageSetupAndStats(&garage->entries[index], &g_gtmenu_car_parts_workspace);
        break;
    default:
        GTMenuMapPartToSettingAndGrade(part, pair);
        apply_car_part_selection(&g_gtmenu_car_parts_workspace, pair[0], pair[1]);
        GTMenuUpdateGarageSetupAndStats(&garage->entries[index], &g_gtmenu_car_parts_workspace);
        break;
    }
    return 1;
}

void GTMenu_GetCarPartSettingRefs(int index, int part, int player, CarPartRows *refs)
{
    enum { CAR_PART_OVERRIDE_NONE = -1 };
    SaveData *save = (SaveData *)g_race_block_base;
    GarageSlot *garage = &save->garages[player];
    GarageEntry *entry;
    short pair[2];

    build_car_part_refs_with_override((struct PartData *)&g_gtmenu_car_parts_workspace, (struct PartRefs *)refs, CAR_PART_OVERRIDE_NONE, 0);
    entry = &garage->entries[index];
    if (find_car_part_row_by_kind(part, entry->car_id, 0) < 0)
        return;
    if (part < 46) {
        if (part >= 39)
            return;
    }
    GTMenuMapPartToSettingAndGrade(part, pair);
    build_car_part_refs_with_override((struct PartData *)&g_gtmenu_car_parts_workspace, (struct PartRefs *)refs, pair[0], pair[1]);
}

void GTMenu_UpdatePart45Installation(int index, unsigned int row, int mask)
{
    unsigned char *base = g_race_block_base;
    GarageSlot *garage = (GarageSlot *)(row * sizeof(GarageSlot) + 0x3c74 + base);
    GarageEntry *entry;
    CarSource *car;

    GTMenuPopulateGarageCarWork(index, row);
    entry = &garage->entries[index];
    if (mask & GetCarPartOwnershipStatus((unsigned int)entry, 45)) {
        GTMenu_InstallCarPart(index, 45, 0, 0);
    } else {
        car = &g_gtmenu_car_parts_workspace;
        if ((car->grades.front_tire == 7) | (car->grades.rear_tire == 7)) {
            apply_car_part_selection(car, 3, 0);
            apply_car_part_selection(car, 4, 0);
            GTMenuUpdateGarageSetupAndStats(entry, car);
        }
    }
}

struct MenuCarData;

int GTMenu_PurchaseGarageCarSetup(int index, unsigned int id, int price, int player)
{
    SaveData *save = (SaveData *)g_race_block_base;
    GarageSlot *garage = &save->garages[player];
    int result = GTMenu_CheckPurchaseAmount(price, player);

    if (result != 1) {
        return result;
    }
    GTMenuLoadCarData((struct MenuCarData *)&g_gtmenu_car_parts_workspace, GTMenuLookupCarDataById(id));
    GTMenuUpdateGarageSetupAndStats(&garage->entries[index], &g_gtmenu_car_parts_workspace);
    garage->credits -= price;
    return 1;
}

int GTMenu_CheckPurchaseAmount(int price, int player)
{
    SaveData *save = (SaveData *)g_race_block_base;

    if (save->garages[player].credits < price) {
        return -1;
    }
    return 1;
}

static const char s_gtmenu_car_code_gb0cn[] = "gb0cn";
static const char s_gtmenu_car_code_gbc3n[] = "gbc3n";
static const char s_gtmenu_car_code_gbc8n[] = "gbc8n";
static const char s_gtmenu_car_code_gb28n[] = "gb28n";
static const char s_gtmenu_car_code_gb2cn[] = "gb2cn";
static const char s_gtmenu_car_code_gb52n[] = "gb52n";
static const char s_gtmenu_car_code_gb74n[] = "gb74n";
static const char s_gtmenu_car_code_gb84n[] = "gb84n";
static const char *g_gtmenu_excluded_car_codes[9] = {
    s_gtmenu_car_code_gb0cn, s_gtmenu_car_code_gbc3n, s_gtmenu_car_code_gbc8n, s_gtmenu_car_code_gb28n, s_gtmenu_car_code_gb2cn,
    s_gtmenu_car_code_gb52n, s_gtmenu_car_code_gb74n, s_gtmenu_car_code_gb84n, 0,
};

/* Excludes 8 licensed BMW models from the Wheel Shop (routes them to modal 0x8000001e). */
int GTMenu_IsCarOutsideExclusionList(unsigned int id)
{
    int i = 0;
    const char *entry;

    while ((entry = g_gtmenu_excluded_car_codes[i]) != 0) {
        if (id == encode_five_character_code(entry)) {
            return 0;
        }
        i++;
    }
    return 1;
}

unsigned int GTMenu_HasAtLeast50RacePrizes(void)
{
    unsigned int reached;

    reached = *(int *)&g_race_prize_tally_total >= 50;
    return reached;
}

static unsigned short g_gtmenu_missing_car_name[8] = { 'N', 'o', ' ', 'N', 'a', 'm', 'e', 0 };

static int s_gtmenu_car_flag_off_text = 0;
static int s_gtmenu_car_flag_on_text = 127;

unsigned int GTMenu_GetCarFlagText(unsigned int flag)
{
    unsigned int result = (unsigned int)&s_gtmenu_car_flag_off_text;

    if (flag)
        result = (unsigned int)&s_gtmenu_car_flag_on_text;
    return result;
}


int GTMenu_GetPrimaryCarText(int car_id)
{
    struct GTMenuCarCatalogEntry *entry;

    entry = (struct GTMenuCarCatalogEntry *)table_directory_find_entry_by_key((struct TableDirectory *)get_car_data_table_directory(), 30, car_id);
    if (entry != 0) {
        return get_loaded_packed_text_entry(entry->primary_name_idx);
    }
    return (int)g_gtmenu_missing_car_name;
}

int GTMenu_GetSecondaryCarText(int car_id)
{
    struct GTMenuCarCatalogEntry *entry;

    entry = (struct GTMenuCarCatalogEntry *)table_directory_find_entry_by_key((struct TableDirectory *)get_car_data_table_directory(), 30, car_id);
    if (entry != 0) {
        return get_loaded_packed_text_entry(entry->secondary_name_idx);
    }
    return (int)g_gtmenu_missing_car_name;
}

int GTMenuFindCarVariantIndex(int car_id, int variant_code)
{
    int values;
    signed char *arr;
    int count;
    int i;

    count = get_car_variant_values_and_codes(car_id, &values, &arr);
    for (i = 0; i < count; i++) {
        if (arr[i] == variant_code) {
            return i;
        }
    }
    return 0;
}

unsigned int GTMenuGetIndexedDisplayText(unsigned int index)
{
    return get_loaded_packed_text_entry(((short *)&g_gtmenu_text_indices[0])[index]);
}
