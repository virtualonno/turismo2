/*
 * GT Mode garage inventory, tuning-part purchase/fitment, stock-car checks,
 * wheel shop exclusion list, and car wash/sell/trade handlers.
 */
#include "gtmenu_hooks_internal.h"

static void GTMenuResetCarWork(void *dst)
{
    memset(dst, -1, sizeof(CarSource));
}


/* This header emits the grade loaders after the work reset. */
#include "car_part_loader.h"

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

static void GTMenuApplySetting6AndCopySetup(void *arg1, void *arg2)
{
    struct Record {
        unsigned int data[30];
        unsigned char pad[2];
        unsigned char flags;
        unsigned char tail[9];
    };
    struct Record *src = arg1;
    struct Record *dst = arg2;

    apply_car_part_selection(arg1, 6, ((CarSource *)arg1)->grades.transmission);
    src->flags |= 0xc0;
    *dst = *src;
}

extern short g_gtmenu_current_garage_car_index;
void build_selected_car_part_refs(void *parts, void *refs);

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

extern GarageSlot g_gtmenu_garage;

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
    unsigned char *base = &g_race_block_base;
    void *work = (void *)(((unsigned int)base + 0xc6c0) & ~3);
    GarageSlot *garage = (GarageSlot *)(base + 0x3c74);
    GarageEntry *car;

    GTMenuResetCarWork(work);
    car = &garage->entries[index];
    load_car_parts_by_grade(work, car->car_id);
    load_car_record_grades(work, &car->setup);
}

extern unsigned char g_race_hud_second_record_base[];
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

void GTMenuDrawInstalledPartLabels(void *context, int x, int y)
{
    struct Entry {
        short index, first, x, y;
    };
    unsigned char *base = g_race_hud_second_record_base;
    unsigned char *work = (unsigned char *)(((unsigned int)base + 280) & ~3);
    struct Entry *entry = (struct Entry *)s_gtmenu_two_column_text_layout;
    int index, value;

next:
    index = entry->index;
    if (index < 0)
        return;
    value = *(short *)(index * 2 + work + 6064);
    if (value > 0) {
        int text = GTMenuGetIndexedDisplayText(entry->first + value - 1);
        gtmenu_draw_wtext_left(context, text, x + entry->x, y + entry->y, 0x606060, 0);
    }
    entry++;
    goto next;
}

static void GTMenuPopulateGarageCarWork(int index, unsigned int row)
{
    unsigned char *base = &g_race_block_base;
    void *work = &g_gtmenu_car_parts_workspace;
    GarageSlot *garage = (GarageSlot *)(row * sizeof(GarageSlot) + 0x3c74 + base);
    GarageEntry *car;

    GTMenuResetCarWork(work);
    car = &garage->entries[index];
    load_car_parts_by_grade(work, car->car_id);
    load_car_record_grades(work, &car->setup);
}

void GTMenuLoadGarageCarByRow(int arg1, unsigned int arg2)
{
    GTMenuPopulateGarageCarWork(arg1, arg2);
}

unsigned int GTMenu_GetCarSetup(void)
{
    return (unsigned int)&g_gtmenu_car_parts_workspace;
}

unsigned int count_available_setting_16_upgrades(void *car);

unsigned int GTMenuHasSetting16Upgrades(void)
{
    return (int)count_available_setting_16_upgrades(&g_gtmenu_car_parts_workspace) > 0;
}


unsigned int GTMenuCountSetting16Upgrades(void)
{
    return count_available_setting_16_upgrades(&g_gtmenu_car_parts_workspace);
}

extern short g_gtmenu_part34_variant_index;

unsigned int GTMenu_SelectFirstUpgradeValue(void)
{
    CarSource *base = &g_gtmenu_car_parts_workspace;
    unsigned int ret;

    count_available_setting_16_upgrades(base);
    ret = base->racing_mod[1].model_id;
    g_gtmenu_part34_variant_index = 1;
    return ret;
}

extern int g_gtmenu_car_aspiration_code;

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
    unsigned int var1;

    var1 = *(unsigned char *)&g_gtmenu_car_aspiration_code == 0;
    return var1;
}

extern short g_gtmenu_car_race_mod_setting;

unsigned int GTMenu_IsCurrentCarModified(void)
{
    unsigned int var1;

    var1 = (int)g_gtmenu_car_race_mod_setting > 0;
    return var1;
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

unsigned int GTMenu_HasCarModificationSetting(unsigned int car_id, void *settings)
{
    unsigned char *base = &g_race_block_base;
    CarSource *work = (CarSource *)(((unsigned int)base + 0x10bd8) & ~3);

    GTMenuResetCarWork(work);
    load_car_parts_by_grade(work, car_id);
    load_car_record_grades(work, settings);
    GTMenuApplySetting6AndCopySetup(work, settings);
    return work->grades.racing_mod > 0;
}


int GTMenu_GetCarPurchasePrice(unsigned int arg1, unsigned int arg2, unsigned int arg3, unsigned int arg4)
{
    unsigned int var1;
    unsigned int var2;
    unsigned int var3;

    var1 = get_car_data_table_directory();
    var2 = table_directory_find_entry_by_key(var1, 30, arg1);
    if (var2 != 0) {
        var3 = *(unsigned int *)(void *)(var2 + 68);
        return var3;
    }
    return 0;
}

static int s_gtmenu_car_lookup_ids[4] = { 2621479, 2752553, 2883627, -65491 };
unsigned int set_bitmap_bit_and_get_byte(int index, unsigned int bitmap);

unsigned int GTMenu_BuildInitialCarPartFlags(unsigned int arg1, void *arg2, unsigned int arg3, unsigned int arg4)
{
    unsigned int data = get_car_data_table_directory();
    unsigned int entry = table_directory_find_entry_by_key(data, 30, arg1);
    int i, id;
    unsigned char *p;

    if (!*(unsigned char *)(entry + 64)) {
        return 0;
    }
    i = 6;
    for (p = (unsigned char *)arg2 + i; i >= 0; i--) {
        *p-- = 0;
    }
    for (i = 0; (id = ((short *)&s_gtmenu_car_lookup_ids[0])[i]) >= 0; i++) {
        if (find_car_part_row_by_kind(id, arg1, 0) >= 0) {
            set_bitmap_bit_and_get_byte(id, arg2);
        }
    }
    return (unsigned int)arg2;
}

unsigned int GTMenu_IsCarTable17ValueBelowThree(unsigned int arg1)
{
    CarRecord settings;
    unsigned char *row;

    initialize_car_record_from_id(arg1, &settings);
    row = table_lookup_row(CAR_TABLE_TRANSMISSION, settings.fields[6]);
    return row[9] < 3;
}

int GTMenu_CheckCarPurchase(int arg0, int price, int player)
{
    SaveData *save = (SaveData *)&g_race_block_base;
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
    SaveData *save = (SaveData *)&g_race_block_base;
    int settings[33];
    unsigned char colors[8];
    GarageSlot *garage;
    int flag_a;
    int flag_b;
    int success;
    unsigned char *color_ptr;

    garage = &save->garages[player];
    initialize_car_record_from_id(car_id, settings);
    flag_a = GTMenu_HasCarModificationSetting(car_id, settings);
    if (garage->credits < price) {
        return -1;
    }
    flag_b = GTMenu_IsCarTable17ValueBelowThree(car_id);
    color_ptr = ((unsigned char *(*)(unsigned int, void *))GTMenu_BuildInitialCarPartFlags)(car_id, colors);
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

extern unsigned int adjust_clamped_eight_digit_total(unsigned int arg1, unsigned int arg2);

void GTMenu_SellGarageCar(int index, int player)
{
    SaveData *save = (SaveData *)&g_race_block_base;
    GarageSlot *garage;
    GarageEntry *entry;
    int price;

    garage = &save->garages[player];
    entry = &garage->entries[index];
    price = ((int (*)(unsigned int))GTMenu_GetCarPurchasePrice)(entry->car_id);
    gtmenu_remove_car_entry((struct MenuList *)garage, index);
    adjust_clamped_eight_digit_total((unsigned int)garage, price / 4);
}

int GTMenu_GetCarPartPrice(unsigned int arg1, unsigned int arg2)
{
    unsigned int result;

    if (find_car_part_row_by_kind(arg2, arg1, &result) < 0) {
        result = -1;
    }
    return result;
}

extern int g_race_prize_tally_total;


int GTMenu_CheckPartPurchase(int index, int part, int player)
{
    SaveData *save = (SaveData *)&g_race_block_base;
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
    case 19:
        owned = GetCarPartOwnershipStatus((unsigned int)entry, 18) == 1;
        if (!owned)
            return -5;
        break;
    case 20:
        owned = GetCarPartOwnershipStatus((unsigned int)entry, 19) == 1;
        if (!owned)
            return -6;
        break;
    case 34:
        owned = GetCarPartOwnershipStatus((unsigned int)entry, 20) == 1;
        if (!owned)
            return -7;
        break;
    }
    return 1;
}

extern unsigned int set_record_bit_and_add_to_total(unsigned int, int, unsigned int);

int GTMenu_PurchaseCarPart(int index, int part, int player)
{
    SaveData *save = (SaveData *)&g_race_block_base;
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
    SaveData *save = (SaveData *)&g_race_block_base;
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

extern void build_car_part_refs_with_override(void *, void *, int, int);

void GTMenu_GetCarPartSettingRefs(int index, int part, int player, void *refs)
{
    SaveData *save = (SaveData *)&g_race_block_base;
    GarageSlot *garage = &save->garages[player];
    GarageEntry *entry;
    short pair[2];

    build_car_part_refs_with_override(&g_gtmenu_car_parts_workspace, refs, -1, 0);
    entry = &garage->entries[index];
    if (find_car_part_row_by_kind(part, entry->car_id, 0) < 0)
        return;
    if (part < 46) {
        if (part >= 39)
            return;
    }
    GTMenuMapPartToSettingAndGrade(part, pair);
    build_car_part_refs_with_override(&g_gtmenu_car_parts_workspace, refs, pair[0], pair[1]);
}

void GTMenu_UpdatePart45Installation(int index, unsigned int row, int mask)
{
    unsigned char *base = &g_race_block_base;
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
    SaveData *save = (SaveData *)&g_race_block_base;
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
    SaveData *save = (SaveData *)&g_race_block_base;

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
const char *g_gtmenu_excluded_car_codes[9] = {
    s_gtmenu_car_code_gb0cn, s_gtmenu_car_code_gbc3n, s_gtmenu_car_code_gbc8n, s_gtmenu_car_code_gb28n, s_gtmenu_car_code_gb2cn,
    s_gtmenu_car_code_gb52n, s_gtmenu_car_code_gb74n, s_gtmenu_car_code_gb84n, 0,
};
extern unsigned int encode_five_character_code(char *);

/* Excludes 8 licensed BMW models from the Wheel Shop (routes them to modal 0x8000001e). */
int GTMenu_IsCarOutsideExclusionList(unsigned int id)
{
    int i = 0;
    char *entry;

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
    unsigned int var1;

    var1 = *(int *)&g_race_prize_tally_total >= 50;
    return var1;
}

unsigned short g_gtmenu_missing_car_name[8] = { 'N', 'o', ' ', 'N', 'a', 'm', 'e', 0 };

static int s_gtmenu_car_flag_off_text = 0;
static int s_gtmenu_car_flag_on_text = 127;

unsigned int GTMenu_GetCarFlagText(unsigned int arg1)
{
    unsigned int result = (unsigned int)&s_gtmenu_car_flag_off_text;

    if (arg1)
        result = (unsigned int)&s_gtmenu_car_flag_on_text;
    return result;
}


int GTMenu_GetPrimaryCarText(int arg1)
{
    struct {
        char pad[60];
        unsigned short field_3c;
    } *entry;

    entry = (void *)table_directory_find_entry_by_key(get_car_data_table_directory(), 30, arg1);
    if (entry != 0) {
        return get_loaded_packed_text_entry(entry->field_3c);
    }
    return (int)g_gtmenu_missing_car_name;
}

int GTMenu_GetSecondaryCarText(int arg1)
{
    struct {
        char pad[62];
        unsigned short field_3e;
    } *entry;

    entry = (void *)table_directory_find_entry_by_key(get_car_data_table_directory(), 30, arg1);
    if (entry != 0) {
        return get_loaded_packed_text_entry(entry->field_3e);
    }
    return (int)g_gtmenu_missing_car_name;
}

extern int g_gtmenu_text_indices[25];


int GTMenuFindCarVariantIndex(int arg1, int arg2)
{
    int local0;
    signed char *arr;
    int count;
    int i;

    count = get_car_variant_values_and_codes(arg1, &local0, &arr);
    for (i = 0; i < count; i++) {
        if (arr[i] == arg2) {
            return i;
        }
    }
    return 0;
}

unsigned int GTMenuGetIndexedDisplayText(unsigned int index)
{
    return get_loaded_packed_text_entry(((short *)&g_gtmenu_text_indices[0])[index]);
}
